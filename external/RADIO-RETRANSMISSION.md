# Field radio retransmission

A pair of radios can cover a dead zone when the site can hear the caller and the listener can hear the site. A bare mast only moves the antenna. The paired station demodulates a call on one frequency and keys its other transmitter on a different frequency. Terrain reflections still apply independently on each path.

## Place a station

Pick one [US PRC-77 example](../prefabs/Systems/Radio/). Both start on the stock US network at **46.0 MHz on A and 58.0 MHz on B**. Use ordinary FM handsets on that network. No global tower replacement or automatic deployment runs in a mission.

| Prefab | Setup |
| --- | --- |
| [Radio_Repeater_US.et](../prefabs/Systems/Radio/Radio_Repeater_US.et) | Place the centre on level ground. Leave room for the two RC-292 antennas at local X offsets of −8 and +8 m. Both are wired. |
| [Radio_Repeater_US_Field.et](../prefabs/Systems/Radio/Radio_Repeater_US_Field.et) | Place two free RC-292s on opposite sides, each about 8 m from the control box. Provide clear ground for each mast. This version starts unplugged. |

1. For a field set, connect a compatible carried radio at the first antenna. Walk the cable end to the paired radios. Use **Move antenna cable to A**. Repeat with a second antenna and **B**. The operator gets the portable antenna back on transfer. Each mast has one cable end.
2. Read the action on the control box. **Linked** means both sets are ready. **A to B** and **B to A** indicate a keyed output. Power off, a poor frequency pair and unplugged cables have different indications.
3. To change either side, tune and select a radio in the G menu. At the controls, use **Tune A from selected radio** or **Tune B from selected radio**. The server checks the operator, distance, real radio, network, dial, frequency raster and the prior setting. A stale request cannot overwrite a fresh tune.
4. Key the input radio normally. Someone tuned to the output can hear the recovered signal if both links open. Release before replying. With two-way operation the first usable direction owns the patch until it closes. A stronger caller can capture the active input. The link does not mix the two directions.
5. The disconnect actions return each field mast to standalone use. Switching off keeps the physical connections. Destroying one aerial breaks the route and leaves the other connected. Destroying either set takes the pair out of service.

The stock Conflict coverage system, long-range hotkey and existing radio bindings are unchanged. Direct callers stay on their own frequencies. The system never retunes listeners to rescue a closed path. The separate field art package supplies the COM201B, OE-254/GRC and the RT-1523 installation. It requires the corresponding device assets and compatible model IDs. The two US examples above have no dependency on that package.

## What the engine does

See [Who receives a radio call?](RADIO-TRANSPORT.md) for the 127-receiver checks, overlapping towers, live tuning choices, the 55 km return path and private service options.

On Reforger Server 1.9.0.42, [RelayTransceiver](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceRelayTransceiver.html) extends delivery on the **original** network and frequency. A receiver tuned to the other dial did not see a translated message. “Any frequency” relaxed the relay's input tuning check. In the checked 75 m + 75 m path with 100 m native ranges, the far receiver reported 0.4375, equal to 1 − (75/100)². Shortening the first range to 77 m still returned 0.4375. Both hops matter to reachability. That final native quality alone cannot describe how much noise was recovered upstream.

The stock testing prefab contains an ordinary transceiver. The Conflict relay uses an actual relay transceiver and participates in separate campaign logic. Read-only Ghidra inspection of the native radio dispatcher, neighbor selection, relay flag and VoN routing informed the tests. Address labels and function signatures may change with game builds. Slider uses public scripts, native inventory and radio delivery. It has no binary patches, address dependencies or server plugin.

## How the two links work

- **Admission.** [Radio messages](../scripts/game/Radio/GRAY_RelayRadio.c) can wake a registered station only through a validated, still-keyed player report. Matching nonempty game network, usable radio, current dial, power and distance policy still apply. Spectator, intercom and helper transports cannot originate a retransmission. A probe is never an input report.
- **Receive at the site.** The [input port](../scripts/game/Radio/GRAY_RetransmissionPort.c) uses the same field solver as a handset. It measures from the caller's antenna to this receiver's reference point. Its carrier includes the configured hardware, terrain, reflections, pose, cover and environmental losses. The server evaluates a call once per site, independently of listener count. The squelch opening and holding margins belong to that receiver.
- **Capture.** A simultaneous start is resolved after native delivery returns. Strongest usable received power wins, with the current carrier preferred on an exact tie. Interference-enabled calls include competing power. An incompatible signal may interfere without being forwarded. A foreign-only carrier gets no terrain survey until there is a wanted signal at that receiver. The existing foreign-key survey covers configured faction networks. There is no attempt to decrypt, transcode or confer access.
- **Transmit from the other antenna.** A new native message on the output frequency discovers eligible listeners. Each listener has at most one private relay return. Receiver checks continue during the call. Retuning, power loss, switching mode, destruction, unplugging, ownership loss, release or report expiry closes the corresponding route. No periodic site work remains after the last live input expires.
- **Receive at the listener.** The [return](../scripts/game/Radio/GRAY_RepeaterReceiver.c) binds one validated sender to the actual output dial. The second field calculation starts at the site's output antenna even when the original caller is standing beside the listener. Frequency display, equipment, volume, ears, local half duplex and receiver gates follow the destination. Replicated effects use the same route. Nearby listeners already assigned to a portable loudspeaker retain its position and public volume. A speaker grants no transmitter rights.
- **Audio.** In linear units, let each recovered receiver have noise-to-signal ratio `n = 1 / (10^(SINAD_dB/10) − 1)`. For open links the [analog cascade](../scripts/game/Radio/GRAY_RepeatedSignal.c) returns `10 log10(1 + 1/(n₁ + n₂))`. It combines hiss, impulsive noise and rival contributions by their share of total noise power. Two 10 dB SINAD receivers yield 7.40 dB. This approximation assumes normalized recovered speech and uncorrelated receiver noise. It does not propagate carrier phase between two independent transmitters. Coherent ground reflection belongs inside each leg.

### Boundaries

The third internal storage slot is a receive-only media path, separate from the public speaker and wired headset. The native receiver listens on the source frequency and the normal callbacks map only the approved caller to the real output. The original sender must still be inside the engine's VoN delivery envelope to that listener. The normal map-wide envelope is helpful here. A server-imposed short delivery cap can prevent media even when both calculated RF hops open. No script can recreate a missing voice packet.

This version supports one linked pair per path. A listener with an active return keeps it until it ends. There is no mesh routing, arbitrary multi-site combining, same-frequency boost, private-key bridge, raw microphone rebroadcast or frequency-hopping synthesis. A mute callback, script message or debug meter alone cannot prove audible VoN. Use the [test record](RADIO-EXPERIMENTS.md#field-retransmission) before approving a public release.

## Author a site

Use a replicated entity with two ordinary radio transceivers, one [GRAY_Retransmitter](../scripts/game/Radio/GRAY_Retransmitter.c), two independent `GRAY_SiteFeed` profiles and the example actions. Set each radio's native frequency limits and resolution. The kit owns its radio model, transmit power, connector family and optional installed antenna data. Both dials use the same game network. The carrier logic requires the host's custom radio processing.

| Field | Meaning |
| --- | --- |
| `m_A`, `m_B` | First and second native dials. Each requires a resolvable FM voice kit. |
| `m_bTwoWay` | On by default. Off permits only A as the input. |
| `m_bFieldCables` | On requires two separate, free-standing cabled antennas. Otherwise use a child `Port`, a named `MastName`, or an explicitly installed `Offset` and `HeightCm`. |
| `m_bCheckSpacing` | On by default. Checks the radio-specific spacing and image rules. Disable only to represent an installation whose isolation is provided elsewhere. Identical frequencies, unusable channels, missing cables and invalid bands still fail. |
| `m_bAmplified` | Selects the more restrictive power-amplifier column of the installation table. Transmit power itself comes from the kit. |
| `GRAY_GroundAntenna` | `m_iHeightCm` is measured to the RF reference, `m_fGainDbi` is installed gain after feed loss and `m_fCable` includes the vertical run. A station cannot use the operator reach allowance. `Socket`, `LowKHz` and `HighKHz` enforce connector and band. Zero leaves that band edge unspecified. |

Set `GRAY_RadioKit.Waveform` independently of the player's local `Speech` processing. For a multimode device, override `SCR_RadioComponent.GRAY_Waveform(BaseTransceiver dial)` using the active preset on that dial. The test includes FM voice, AM, digital and hopping modes. An adapter or matching audio sound does not convert one to another. These admission checks apply to this relay. They are not a replacement for a multiband modem on unrelated direct paths.

For a paired RT-1523F in single-channel analog voice, use the equipment's 30.000–87.975 MHz dial at 25 kHz steps, VHF FM and the correct power choice. A standalone COM201B or OE-254/GRC uses `Port = FREE` and 30000–88000 kHz. The adapter must match the radio. The model package's 0.94 m and 9.5 m RF references differ from the visible tips. Mast height and cable loss are independent of the radio's output wattage. Check the actual dial and the chosen feed on both legs. No conversion of offset presets to another net is implied.

For destructible props, enable the native damage component on **each** free mast and the station. The examples use `SCR_DestructionMultiPhaseComponent` from `DestructionMultiPhase_Base.ct` with `Enabled 1`, a static model body and the small destructible response. Check for an actual damage manager in Play. A visible mesh and a replication component alone only validate placement. Verify that packing or destroying a connected item clears the correct side during a call.

## Mission backend

Mission scripts can observe the server's authorized state transitions without polling players. Read `Available()` and `Fault()` when installing a control, then register the hooks you need. Fetch the current state once on subscription and remove listeners on teardown.

| Interface | Use |
| --- | --- |
| `site.GetOnCarrierChanged()` | Server invoker with `(site, inputKHz, outputKHz)`. Both frequencies are zero on loss. A stronger sender on the same frequency does not retrigger the direction. Use for a local busy lamp, recorder counters or a mission objective. |
| `site.Direction()` | Last replicated direction. Zero is idle, 1 means A to B and 2 means B to A. No player identifiers are sent to the panel. |
| `site.Connect(side, mast)`, `site.Unplug(side)` | Server-side physical operations. Zero selects A and one selects B. The optional operator argument to Connect transfers a real cable from a carried radio after rechecking proximity. |
| `site.GetOnCablesChanged()` | Invoker with `(site)`. Read both `Connected(side)` values and `AntennaEntity(side)` for local cable presentation. A connected mast can be temporarily outside replication relevance. Retry while visible and never substitute a nearby antenna. |
| `site.Current()`, `site.Sinad()`, `site.Lead()` | Inspect only on the authoritative server during a live call. Use for controlled diagnostics. Avoid publishing player identities, positions or an intelligence feed. |

A keyed output proves reception at the site. It does **not** prove any particular listener received the call. Require an explicit response for an objective that depends on two-way contact. Keep alarms and scripted messages on a separate mission-authorized transport. Do not manufacture a player, bypass speaking permissions or count an outgoing probe as incoming speech.

For scripted reports, the [VoN component](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceVoNComponent.html) exposes `SoundEventPriority`. The stock AI communication handler passes an event name, signal values and priority. A Ghidra check of the registered function confirmed the event-based path. It does not take recorded player samples. Keep that mechanism separate from the [live voice stream](https://community.bistudio.com/wiki/Arma_Reforger%3AAudio%3A_Voice_over_Network). In the control test a carrier acquisition and release produced exactly one event each. A reverse call on a one-way site produced no additional acquisition.

### Using the relay in a mission

| Idea | What to use | What to check |
| --- | --- | --- |
| Restore a communications site | On each cable change, read both plugs. At the objective, recheck `Available()` on the server. | A powered pair with the wrong frequency separation is still out of service. |
| Signal lamp on a field box | Initialize it from `Direction()`. On acquisition light the receiving side. Clear it on loss. | The edge reports a recovered signal. A mere transmitter nearby cannot light it. |
| Receive-only broadcast direction | Clear `m_bTwoWay`. Put the authorized caller on A and the intended receivers on B. | The cable cannot repeat B back to A. A separate B transmitter can still interfere. |
| Radio-check objective | Record a successful A-to-B carrier, its release and a subsequent B-to-A carrier. | This demonstrates both paths into the site. Require a mission response to confirm that a listener understood. |
| Contested relay | Allow an opposing team to interrupt the mast or power, or compete for the channel with an ordinary transmitter. | Never publish opposing audio or player identity through the mission event. A stronger incompatible input can bury the authorized signal. |

The following is the event pattern used by the isolated diagnostic. Keep a reference to the station while subscribed. Read the current direction during setup, since an existing carrier does not retrigger on subscription.

```c
// Inside a mission component running on the server.
protected GRAY_Retransmitter m_Station;
protected int m_Direction;

void WatchStation(GRAY_Retransmitter station)
{
    if (m_Station)
        m_Station.GetOnCarrierChanged().Remove(OnCarrier);
    m_Station = station;
    m_Direction = 0;
    if (!m_Station)
        return;
    m_Station.GetOnCarrierChanged().Insert(OnCarrier);
    m_Direction = m_Station.Direction();
}

protected void OnCarrier(GRAY_Retransmitter site, int inputKHz, int outputKHz)
{
    m_Direction = site.Direction();
}
```

Call `WatchStation(null)` on teardown. Keep event handlers short. Queue any changes to power, tuning or physical connections until the radio callback has returned.

## Evidence and assumptions

- [TM 11-5820-667-12, chapter 6 and figure 6-19](https://www.radiomanual.info/schemi/Surplus_NATO/AN-PRC-77_RT-841_serv_user_TM11-5820-667-12_1987.pdf#page=55) gives the PRC-77's 3 MHz minimum and frequency restrictions. [TM 11-5820-667-35](https://www.radiomanual.info/schemi/Surplus_NATO/AN-PRC-77_serv_TM11-5820-667-35_1968.pdf#page=21) explains the 11.5 MHz intermediate frequency. The [spacing model](../scripts/game/Radio/GRAY_RetransmissionSpacing.c) checks the oscillator and primary image in five-channel chart cells with the injection side changing at 53 MHz. This is a subset of the full spur chart.
- [TM 11-5820-498-12, MK-456/GRC](https://radionerds.com/images/8/86/TM-11-5820-498-12.pdf#page=123) describes separating the actual sets by the 50 ft cable. The example with external masts uses **15.24 m between radiating references as a gameplay proxy**. The cabinets are adjacent. The check is an installation rule, never a fitted attenuation.
- [ATP 6-02.53, paragraphs 3-48 through 3-51 and table 3-3](https://rdl.train.army.mil/catalog-ws/view/100.ATSC/0C45D378-25E0-438E-8881-749EF51DE080-1452191121290/atp6_02x53.pdf#page=36) supplies single-channel SINCGARS planning distances. Below 10 MHz spacing the table allows greater physical separation according to power. Between rows the code uses the stricter row. It rejects sub-1 MHz spacing on this path.
- [RC-292 manual](https://www.radiomanual.info/schemi/Surplus_Accessories/RC-292_antenna_serv_user_TM11-5820-348-15_1989.pdf#page=12), [COM201B data sheet](https://caes.com/sites/default/files/documents/productbrief-COM201B.pdf#page=2), [OE-254/GRC figure 1-1](https://www.radionerds.com/images/4/4c/TM_11-5985-357-13.pdf#page=10) and [SINCGARS operator manual](https://www.liberatedmanuals.com/TM-11-5820-890-10-8.pdf#page=24) inform the physical and channel limits. Net installed gains still depend on the authored feeder and installation.
