# Read one host session. No profile writes, uploads, player names or per-player output.
[CmdletBinding()]
param(
    [Parameter(Position=0)]
    [string] $Directory = '.',
    [long] $SessionUtc = 0,
    [ValidateRange(5,300)] [int] $IntervalSeconds = 10
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Read-SliderRows([string] $Name, [string] $LastField, [long] $Session) {
    $path = Join-Path $Directory $Name
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) {
        if ($Name -eq 'RadioServerV8.csv') { throw "No $Name in $Directory" }
        return
    }
    $bad = 0
    Import-Csv -LiteralPath $path | ForEach-Object {
        if (!$_.PSObject.Properties['session_utc'] -or !$_.PSObject.Properties[$LastField]) {
            throw "Unexpected columns in $Name. Use the matching release."
        }
        if ($_.session_utc -notmatch '^[1-9]\d*$') {
            $bad++
        } elseif (!$Session -or [long]$_.session_utc -eq $Session) {
            # A stopped host can leave a torn final row. Do not count blanks as zero.
            if ($_.$LastField -notmatch '^-?\d+$' -or $_.elapsed_ms -notmatch '^[1-9]\d*$' -or
                $_.end_utc -notmatch '^[1-9]\d*$' -or
                @($_.PSObject.Properties.Value -notmatch '^-?\d+(\.\d+)?([Ee][+-]?\d+)?$').Count) {
                $bad++
            } else {
                $_
            }
        }
    }
    if ($bad) {
        $flags.Add("Skipped $bad incomplete or invalid rows in $Name.")
        Write-Warning $flags[$flags.Count - 1]
    }
}

function Get-SliderTotal([object[]] $Rows, [string] $Name) {
    [long]$total = 0
    foreach ($row in $Rows) { $total += [long]$row.$Name }
    return $total
}

function Get-SliderPeak([object[]] $Rows, [string] $Name) {
    [long]$peak = 0
    foreach ($row in $Rows) { $peak = [Math]::Max($peak, [long]$row.$Name) }
    return $peak
}

$flags = [System.Collections.Generic.List[string]]::new()
$server = @(Read-SliderRows 'RadioServerV8.csv' 'previous_flush_ms' $SessionUtc)
if (!$server.Count) { throw 'No complete server windows for the selected session.' }
if (!$SessionUtc) {
    $SessionUtc = [long]$server[-1].session_utc
    $server = @($server | Where-Object { [long]$_.session_utc -eq $SessionUtc })
}
$clients = @(Read-SliderRows 'RadioClientsV4.csv' 'loss_ppm' $SessionUtc)
$direct = @(Read-SliderRows 'DirectVoiceV1.csv' 'peak_traces' $SessionUtc)
$duration = Get-SliderTotal $server 'elapsed_ms'
$frames = Get-SliderTotal $server 'frames'
$received = Get-SliderTotal $server 'client_rows'
$fullMs = 1000 * $IntervalSeconds
$work = 0L
$empty = 0
$gap = 0
foreach ($row in $server) {
    $ms = [long]$row.dispatch_ms + [long]$row.drain_ms + [long]$row.relay_ms + [long]$row.speaker_ms + [long]$row.station_ms
    $work += $ms
    if (![int]$row.players -or [int]$row.client_slots) { $empty = 0 }
    elseif ([int]$row.elapsed_ms -ge $fullMs) { $empty++ }
    $gap = [Math]::Max($gap, $empty)
    $row | Add-Member -NotePropertyName RadioMs -NotePropertyValue $ms
}
$worst = $server | Sort-Object { [int]$_.worst_frame_ms } -Descending | Select-Object -First 1
$radio = $server | Sort-Object { [int]$_.peak_work_ms } -Descending | Select-Object -First 1
if ($gap -ge 2) { $flags.Add('At least two occupied windows have no listener reports. Check spawn state and log output.') }
if ($clients.Count -ne $received) { $flags.Add("Expected $received client rows. Found $($clients.Count). Check rotation and write errors.") }
if ($direct.Count -ne $clients.Count) { $flags.Add('Direct and client row counts differ. Check the matching session and client versions.') }
if ([int]$worst.worst_frame_ms -ge 250) { $flags.Add('Server hitch of at least 250 ms. Compare the same frame with measured radio work.') }
$full = @($server | Where-Object { [int]$_.elapsed_ms -ge $fullMs })
$slow = @($full | Where-Object { [double]$_.fps -lt 15 })
if (!$full.Count) { $flags.Add('No complete interval. Check IntervalSeconds and collect more data.') }
if ($slow.Count) { $flags.Add('Server below 15 FPS for at least one full interval.') }
if ([int]$radio.peak_work_ms -ge 25 -or @($full | Where-Object { $_.RadioMs * 10 -ge [int]$_.elapsed_ms }).Count) { $flags.Add('Radio work reached 25 ms in one frame or 10% of a full interval. Inspect the peak breakdown.') }
if ((Get-SliderPeak $server 'previous_flush_ms') -ge 50) { $flags.Add('Slow recorder flush. Check disk and server log.') }
foreach ($name in 'dropped','expired','hardware_start_limited','panel_checks_limited','client_reports_rejected') {
    if (Get-SliderTotal $server $name) { $flags.Add("Review $name in the server log.") }
}
if (!(Get-SliderPeak $server 'players')) { $flags.Add('No players at sample boundaries. This run cannot establish player coverage.') }
if ((Get-SliderTotal $clients 'shared_unmarked_frames')) { $flags.Add('Unresolved shared voice overlap. Compare with listener reports and voice.shared-level warnings.') }
if ((Get-SliderTotal $clients 'overdue_callbacks')) { $flags.Add('Late radio callbacks. Check latency and first words.') }
if ($flags.Count -eq 0) { $flags.Add('No major thresholds crossed in recorded windows. Verify mission completion separately.') }

[pscustomobject][ordered]@{
    SessionUtc = $SessionUtc
    StartUtc = [DateTimeOffset]::FromUnixTimeSeconds($SessionUtc).UtcDateTime.ToString('u')
    LastSampleUtc = [DateTimeOffset]::FromUnixTimeSeconds([long]$server[-1].end_utc).UtcDateTime.ToString('u')
    Windows = $server.Count
    Seconds = [Math]::Round($duration / 1000.0, 1)
    PeakPlayers = Get-SliderPeak $server 'players'
    AverageFPS = [Math]::Round(1000.0 * $frames / $duration, 2)
    WindowsBelow15FPS = $slow.Count
    SlowFrames50Ms = Get-SliderTotal $server 'slow_frames'
    SlowFramesWithRadioQuarter = Get-SliderTotal $server 'slow_radio_frames'
    WorstFrameMs = [int]$worst.worst_frame_ms
    WorstAfterFirstWindowMs = Get-SliderPeak @($server | Select-Object -Skip 1) 'worst_frame_ms'
    RadioOnWorstFrameMs = [int]$worst.worst_frame_radio_ms
    WorstFrameWindowEndUtc = [long]$worst.end_utc
    MeasuredRadioMsPerSecond = [Math]::Round(1000.0 * $work / $duration, 2)
    PeakRadioFrameMs = [int]$radio.peak_work_ms
    PeakRadioWindowEndUtc = [long]$radio.end_utc
    PeakBreakdownMs = "dispatch=$($radio.peak_dispatch_ms) queue=$($radio.peak_drain_ms) relay=$($radio.peak_relay_ms) speakers=$($radio.peak_speaker_ms) stations=$($radio.peak_station_ms)"
    PeakAllocationKB = Get-SliderPeak $server 'allocation_kb'
    LastMinusFirstKB = [long]$server[-1].allocation_kb - [long]$server[0].allocation_kb
    PeakPriorFlushMs = Get-SliderPeak $server 'previous_flush_ms'
    PeakInterferenceQueue = Get-SliderPeak $server 'peak_depth'
    PeakInterferenceAgeMs = Get-SliderPeak $server 'peak_age_ms'
    LastInterferenceQueue = [int]$server[-1].waiting
    ExpiredInterference = Get-SliderTotal $server 'expired'
    DroppedInterference = Get-SliderTotal $server 'dropped'
    FirstReportsLimited = Get-SliderTotal $server 'hardware_start_limited'
    HardwareReports = Get-SliderTotal $server 'reports'
    RelayBatchesLimited = Get-SliderTotal $server 'relay_limited'
    StationChecks = Get-SliderTotal $server 'station_checks'
    EndpointsIssued = Get-SliderTotal $server 'endpoints_issued'
    EndpointsRevoked = Get-SliderTotal $server 'endpoints_revoked'
    PeakActiveSpeakers = Get-SliderPeak $server 'peak_sources'
    PeakStandbyPanels = Get-SliderPeak $server 'peak_standby'
    PanelChecksLimited = Get-SliderTotal $server 'panel_checks_limited'
    PeakReportingPlayers = Get-SliderPeak $server 'client_slots'
    RejectedReports = Get-SliderTotal $server 'client_reports_rejected'
    ClientRows = $clients.Count
    PeakClientWorkMs = Get-SliderPeak $clients 'peak_mod_ms'
    KeyedFrames = Get-SliderTotal $clients 'keyed_frames'
    RadioCallbacks = Get-SliderTotal $clients 'radio_callbacks'
    DirectRows = $direct.Count
    DirectAcousticPasses = Get-SliderTotal $direct 'acoustic_passes'
    LateCallbacks = Get-SliderTotal $clients 'overdue_callbacks'
    OverlappingUnmarkedFrames = Get-SliderTotal $clients 'shared_unmarked_frames'
    Review = $flags -join ' '
}
