# Radio propagation experiment

This is a local diagnostic in builds with `ENABLE_DIAG`. It predicts direct-path loss independently of native reception. It changes no audio, channels, reach, recipient lists or network traffic.

## Try it

With a controlled character, open **GameCode → Radio propagation** in the engine diagnostic menu. Set **Source → Look ahead** and face a ridge. Enable **Hold path**, then raise **TX antenna** from 1.5 to 30 m. Watch the clearance and margin change without increasing the scan counter.

* **Look ahead** projects a virtual ground transmitter along the horizontal camera bearing at 250, 500, 1,000, 2,000 or 5,000 m. The header shows 3D antenna separation. Auto uses 46 MHz.
* **Source → Pin here** fixes a virtual transmitter at the current position. Walk away at least 2 m. Switch Off and back to place another pin. Auto uses 46 MHz.
* **Source → Last receive** follows the latest eligible Slider radio callback for 1.5 seconds. Auto uses its frequency. Native Q is the callback value. Without a replicated sender body the panel can show Q but cannot plot the path. Intercom and Slider spectator chat are excluded. Overlapping voices can switch the selected sender.
* **Hold path** freezes the endpoints and last observation. The other controls still recalculate the prediction. Release Hold to track movement or new traffic. Changing source clears an active hold.
* **TX antenna / RX antenna** set offsets above the transmitter and receiver origins. AGL shows actual height above the sampled ground. On vehicles this is an approximation.
* **Test MHz** changes only the prediction. Compare 38, 46, 46.2 and 54 MHz without moving. The 32 and 68 MHz extremes also fit the stock AN/PRC-68. The R-148 covers 38–54 MHz. Both have 200 kHz steps.
* **Active model** controls simulated squelch. **Models** shows the five predictions side by side. The header describes the terrain even if the active model ignores it. **Profile** shows Hybrid, Free space and either Single edge or the active alternative.
* **Link budget** selects 82, 92 or 102 dB of tolerable total path loss on the default 1 W link. These are illustrative gameplay settings. Squelch opens at +3 dB and closes below 0 dB. Open clarity is margin divided by 18 dB, clamped to 0–1. Changes to the band, budget, model or radio conditions start a fresh gate decision.
* **Terrain segments** caps the number of intervals at 64, 128 (default) or 256. Sampling aims for 10 m until the cap. The point count includes both endpoints. Last scan time includes analysis and tuning, excludes rendering, and uses an integer millisecond clock.
* **World trace** independently shows the direct line, dominant edges or both horizons. Green means open and red means closed. The gold polyline connects sampled points for inspection. Use **Compact** or **Hidden** for less overlay. **Source → Off** stops measurements and clears history.

## Diagnostic panels

| Panel | What to try | What to look for |
| --- | --- | --- |
| Profile | Hold a ridge and raise TX | The path clears while the scan count stays fixed. |
| Models | Compare flat ground, one hill and two separated hills | Total loss and margin use a common profile. The bars show only added terrain loss in dB. |
| Frequency sweep | Hold the link, compare Flat and 54 MHz antenna match | The 181 points span 32–68 MHz in 200 kHz steps without new terrain queries. White marks the selected channel within the band. Gold marks the opening threshold when visible. A negative peak means even the strongest channel falls short. |
| Receiver | Toggle one condition at a time | Read down from TX power through signed gains and losses to required RX power. Compare both directions and check the limiting factor. |
| History | Change height, switch models or move past a crest | Green shows predicted clarity. Gold requires a fresh eligible callback at the observed frequency with both bodies resolved and Hold off. Blank means missing data. Series can span settings and different speakers. Peak calculation and scan counters cover the source session. The graph shows up to 30 s. |
| Coverage | Stop moving and compare models at one TX | Automatic hold, north up, TX at the white center. Each cell predicts a receiver above local terrain. Radius is half the width along each axis. Four cells per frame, 157 frames to finish. Percentage counts the 624 off-center cells at or above +3 dB. Header and world trace still describe the original link. |

Coverage and sweep report potential margin, including any selected rival. A keyed receiver stays closed even with positive margin. Coverage is a sampled square, independent of native delivery range. It omits the time between frame slices from its accumulated calculation time. Leave Coverage to resume tracking unless Hold is enabled.

### Radio conditions

These are controlled experiments. They do not inspect radio hardware, nearby structures or other talkers.

* **TX power / Return power** independently select 1, 0.1, 5 or 25 W. The return prediction uses the same path and noise floor without the rival. Compare 25 W outbound and 1 W return to expose a one-way link.
* **Antenna match** applies a single link penalty of 10 log₁₀(1 + ((MHz − center) / 12)²) dB or zero for Flat. **Polarization** applies 0, 3.01, 6.02 or 18 dB of loss. The crossed setting is deliberately bounded.
* **Obstruction** assigns 0, 4, 8, 14 or 24 dB of extra loss. Brush, cabin, building and hull labels are placeholders for sensitivity testing.
* **Ground reflection** adds one phase-inverted ray over a flat plane using local endpoint heights. Moderate and Strong use amplitudes 0.45 and 0.7 before distance, clearance and terrain-spread damping. A blocked direct ray disables it. No surface materials, ray casts or multiple reflections are inferred.
* **Noise floor** sets a receiver threshold of max(−100 dBm, floor + 10 dB) plus a gameplay reserve of 130 − budget dB. At default settings this reduces to budget minus path loss for the margin. A **Rival at RX** also requires a 6 dB carrier advantage. The tighter constraint wins. **Receiver PTT** tests half-duplex blocking without keying a microphone.

### Saving data

Select **CSV contents**, then toggle **Save CSV now**. The selection persists. The action resets after the next measurement and a short header message reports the export. Use a valid path for Snapshot or Band sweep. History can also be saved while waiting for the next packet. The files append under the active Workbench profile. No audio, player identity, encryption key or map coordinates are exported.

* `RadioPropagation.csv` contains one selected row or 181 rows for the band. Group a sweep by session time within a run. Terrain columns contain losses above free space. Add the signed reflection term and subtract the positive antenna, tilt and cover losses. The receiver preset, antenna, tilt, cover and reflection indices follow the menu order from zero. −200 dBm means no rival. Only a live, matching snapshot can have native Q.
* `RadioHistory.csv` contains the preceding 120 valid readings at most, oldest first. Age is relative to export time. Includes held status, selected model, frequency, distance, budget, limiting factor, predicted margin, simulated gate and clarity, callback quality if available, cache use and calculation time. Gaps can extend the exported interval past 30 s. Save a snapshot alongside history for detailed settings.
* Repeated exports can overlap. Session time resets on restart. Use a fresh file per formal run or keep the run boundaries separately. Native Q and predicted clarity have different meanings. Do not treat their numerical difference as calibration error.

## Reading the profile

TX is always on the left. Elevation is exaggerated to fit. The blue envelope represents the first Fresnel zone. At the most restrictive sample, ray clearance is the signed vertical gap and Fresnel clearance divides that gap by the local zone radius. **Negative** means the ridge crosses the direct ray. **0–60%** indicates partial intrusion even with geometric line of sight. **100%** means the lower envelope just clears terrain. A gold marker shows the dominant edge and a blue marker shows the additional contributing edge.

Each horizon is the distance from its own endpoint to the steepest obstruction, or the full horizontal span on a clear link. Effective height is the antenna elevation minus the average ground over the nearest 10% of the path, capped at ten interior samples. It may be negative in a hollow. Terrain spread is the 90th minus 10th percentile after removing a fitted linear slope. These two descriptive measurements do not add another penalty.

The live estimate assumes a direct link, even for mounted radios or traffic delivered by a relay. It cannot recover a missing transmission. Pin and Look ahead work beyond native delivery range.

## What Reforger supplies

Reforger 1.9.0.42, installed catalogue `a4f826b06e224e898e558bc89603208a`. The stock equipment resources under `Prefabs/Items/Equipment/Radios` give both handhelds a 1,300 m transmit range. Native `RadioManagerEntity.GetTransceiversInRange` returns powered transceivers. No listener scan is needed here. Use the existing receive callback, native delivery, tuning and radio management.

Ghidra on the dedicated server binary (SHA-256 prefix `38944c818993237b`) indicates the following. These are inferred internals, not script APIs. Static analysis had warnings and errors, so the direct-link behavior was checked separately in Play.

| Function | Observation |
| --- | --- |
| `1405cc660` | Candidate filter compares squared 3D distance with squared transmit range. |
| `1405c94e0` | Computes 1 − distance² / range². Handles additional radio paths and retains higher quality on duplicate routes. |
| `1405c9920` | Checks channel equality and radio network eligibility before forwarding the quality and frequency pair. |
| `140282780` | Voice routing reaches the same candidate builder via `1405c94d0` and caches radio state. |
| Client `1407edb10` | Resolves TransmissionQuality alongside VoN resources. Slider already uses stock Sounds/VON/Von.sig for noise, bit crushing and gain. |

The 1.9.0.42 client (SHA-256 prefix `3a157961087761b1`) appears to cache a stream per speaker in `1402a1e90`. The stream constructor resolves TransmissionQuality at offset 0x50. In `1402a2ad0`, packet processing reaches `1407ee060` and `1407ee780`, which write the incoming quality to that audio source and cache it at 0x68. A later dispatch through `1402a42a0` receives the same value. This suggests the receive notification is late for changing that packet. The generated VoNComponent interface exposes no corresponding stream-quality setter. The existing per-body marker in GRAY_SpeakerGain has other owners and lacks a body outside replication. Leave native routing, the marker and the shared bus intact while testing independent controls.

## Measurements

Embedded Play on Everon in GraySliderIntegration with VoiceVolumeSliderDev, no GC or ACE dependencies. Two powered stock AN/PRC-68s exchanged ScriptedRadioMessage instances. Each row tested 38, 46, 46.2 and 54 MHz. A separate 54 MHz transmit / 38 MHz receive control never delivered. Quality was read from OnDelivery, not captured voice.

| Separation | Native Q at all four settings |
| ---: | ---: |
| 100 m | 0.994083 |
| 650 m | 0.750000 |
| 1,000 m | 0.408284 |
| 1,250 m | 0.075444 |
| 1,300 m | 0, delivered |
| 1,350 m | No delivery |

At x = 1600 and 2600, z = 5400, both antennas at y = 96.1875 m, the selected ridge rose 17.80 m above the ray. The endpoints were 82.06 and 3.00 m above ground. Raising both by 247 m cleared the ridge. Two low, two high and two more low trials all returned Q = 0.408284 at every matched frequency. An earlier altitude sweep with uncertain ground clearance was excluded.

| MHz | Clear loss in dB | Ridge loss including free space in dB |
| ---: | ---: | ---: |
| 38 | 64.04 | 75.16 |
| 46 | 65.70 | 77.28 |
| 46.2 | 65.74 | 77.33 |
| 54 | 67.10 | 79.09 |

The loss columns are Enforce model outputs at the test coordinates. Moving one channel changed the prediction by about 0.05 dB on the obstructed path. Moving above the ridge recovered 11.58 dB at 46 MHz. Large channel-to-channel penalties would misrepresent this model.

## Comparing models

[ACRE2's C++ implementation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Arma/signal/models/los_simple.cpp) combines free-space attenuation, antenna gains, internal losses and terrain diffraction. Its [default multipath mode](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) also considers reflected paths and combines their amplitudes by phase. ACRE2's debug tools are described in [Radio Signal Debugging](https://acre2.idi-systems.com/wiki/frameworks/radio-signal-debugging).

All five rows start with [ITU-R P.525](https://www.itu.int/rec/R-REC-P.525/en) free-space loss. Single edge adds the dominant [P.526](https://www.itu.int/rec/R-REC-P.526/en) knife edge selected by normalized obstruction. Hybrid borrows the idea of [independent terminal horizons](https://github.com/NTIA/itm/blob/master/src/FindHorizons.cpp) and [terrain spread](https://github.com/NTIA/itm/blob/master/src/ComputeDeltaH.cpp) from NTIA. It is a game approximation with no ITM dependency or claim of physical calibration.

* To avoid charging flat ground as a ridge, the first edge ramps from zero to full weight over 0–3 m of height above the line joining the ground endpoints.
* If the direct ray is blocked, each distinct horizon is tested on its own antenna-to-primary subpath. The strongest additional contribution wins. Each candidate is half its knife-edge loss capped at 8 dB, weighted from zero to full over a 1–5 m valley below the chord joining the peaks. A single plateau contributes only once.
* Comparing candidates after weighting matters. An earlier version picked the higher normalized obstruction before weighting and lost 4.4 dB of predicted attenuation on the second 5 km path below.

**Alternative terrain calculations.** The [Deygout comparison](https://www.xirio-online.com/web/help/en/deygout.htm) adds at most one positive obstruction on each side of the principal edge, with no recursive search beyond that. The [Bullington comparison](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=31) intersects the two terminal horizons for a blocked ray, uses the dominant normalized obstruction otherwise, then applies the §4.5.1 correction. It assumes a planar path and omits the delta-Bullington smooth-earth calculation. Both are bounded comparisons.

**Controlled tests.** Enforce in embedded Play, 2 km at 46 MHz, both antennas 1.5 m above level ground, 128 intervals. The isolated test fixture supplied a flat profile, a triangular crest 30 m above the ray at 500 m, two such crests at 500 and 1,500 m, or a plateau joining them. These are extra terrain losses in dB.

| Profile | Single edge | Hybrid | Deygout | Bullington |
| --- | ---: | ---: | ---: | ---: |
| Flat | 5.71 | 0.00 | 5.71 | 11.88 |
| Single ridge | 12.98 | 12.98 | 12.98 | 21.86 |
| Two ridges | 12.98 | 18.54 | 24.11 | 26.14 |
| Plateau | 12.98 | 12.98 | 24.00 | 26.01 |

Hybrid distinguishes the separated crests from a broad plateau by 5.57 dB before rounding. Single edge misses the second ridge. The two new alternatives differ by less than 0.15 dB between those cases and both penalize the flat low-antenna link. That makes them useful stress tests. Keep Hybrid as the current gameplay candidate.

**Everon sampling experiment.** The same five-model evaluator ran at 46 MHz on four lines running east from the indicated X and Z. Each terminal uses terrain plus 1.5 m. All four terrain columns are extra losses in dB at 128 intervals. Timings cover 250 full evaluations per batch including native terrain reads, sorting, geometry, tuning and the receiver calculation.

| Start X, Z | Length | Single | Hybrid | Deygout | Bullington | Batch ms, 64 / 128 / 256 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1600, 5400 | 5 km | 20.18 | 26.00 | 31.81 | 36.02 | 10 / 19 / 39 |
| 4000, 8400 | 5 km | 19.05 | 24.01 | 50.19 | 38.63 | 10 / 18 / 42 |
| 4500, 6000 | 2 km | 11.20 | 11.20 | 24.20 | 19.83 | 8 / 15 / 22 |
| 5900, 4600 | 3.5 km | 22.70 | 29.90 | 45.44 | 34.44 | 8 / 16 / 33 |

Keep 128 as the starting cap. Hybrid changed by at most 0.46 dB when moving from 128 to 256 on these paths. Deygout changed by almost 10 dB going from 64 to 128 on the last route. More samples do not guarantee truth. The 2 km path stops at 200 intervals even with a cap of 256.

On the first 5 km route, 20,000 cached retunes with receiver evaluation took 25 ms, 100 complete 181-channel sweeps took 26 ms and one 1 km half-width coverage grid took 34 ms in a tight test loop. The live grid splits that work over frames. The test batches are warm repeats measured with a millisecond clock on one Workbench machine. They do not measure rendering, export I/O, microphone processing or multiplayer fan-out.

### Receiver and frequency checks

* Held 5 km Everon ridge, 1.5 m offsets, 82 dB, 1 W, Hybrid. Margin at 32, 46, 46.2 and 68 MHz was −18.51, −23.23, −23.28 and −28.32 dB. Adjacent channels differed by 0.056 dB. The band spanned 9.81 dB. In a 1 km half-width grid centered on the same TX, the percentage at or above +3 dB was 100% for Free space, 91.0% for Single edge, 85.3% for Hybrid, 62.5% for Deygout and 53.5% for Bullington. This is a sensitivity comparison at one site, independent of native range and delivery.
* Same path, 102 dB, 25 W out and 1 W back, 54 MHz antenna match. Peak margin moved to 48.8 MHz. At 54 MHz the forward margin was +8.67 dB, the return −5.31 dB. Introducing a −55 dBm rival at RX took the forward margin to −14.33 dB. Removing it and keying the receiver preserved +8.67 dB potential but closed the gate.
* Flat 250 m fixture at 46 MHz. Strong reflection produced −10.45 dB at 1.5 m and −5.08 dB at 30 m. Raising TX from 1 to 25 W added 13.98 dB with zero return change. Raising the noise floor from −110 to −90 dBm cost 20 dB. A margin sequence of 2.9, 3, 0, −0.1, 1 and 4 dB returned closed, open, open, closed, closed and open. After 150 samples, the history retained the newest 120 in chronological order.

**Live controls.** On the 3.5 km pin path with a 102 dB budget, the 46 MHz margin was −4.4 dB with handheld offsets. Holding the link and raising both offsets to 30 m changed it to −0.4 dB. Retuning to 32 MHz gave +4.5 dB and simulated open squelch. The scan counter stayed at two. These readings used the actual body origins at the pin and destination, so the endpoint heights differed slightly from the synthetic offsets in the table. The fixture drove native menu values in Play. The rendered plot, compact, hidden, waiting and Off states were checked. Live two-peer microphone reception and manual menu navigation remain unverified.

## Limits and next tests

Only the selected listener link is tracked at up to 4 Hz. Coverage is a separate panel-only scan. Horizontal motion of at least 1 m or a segment limit change resamples the profile. Height changes over 0.1 m rebuild geometry from cached terrain. Retuning reuses both. At 5 km the default interval is 39 m and narrow ridges can be missed. No automatic building, forest, vehicle, diffraction around objects, ground material, weather, curvature or relay classification is included.

1. Compare two-peer callback history with isolated direct links, including weak speech, overlap, missing bodies, and a real relay. Record actual audibility separately. A missing callback cannot distinguish silence from failed delivery.
2. Test path motion and frame-time tails with many distinct senders before enabling continuous listener evaluation. The warm isolated timings cannot establish a server capacity. Keep the grid and band sweep out of that loop.
3. Trial measured cover and antenna state one variable at a time, beginning with cabin versus open ground and a stationary ridge crossing. Keep manual overrides for comparison. Leave reflection opt-in until transitions are convincing.
4. Verify per-stream control upstream of the shared radio bus with simultaneous weak and clear speakers. Preserve native reach and avoid double attenuation. Leave the predictions observational until that experiment succeeds.
