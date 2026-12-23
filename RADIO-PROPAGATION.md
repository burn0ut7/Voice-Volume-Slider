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
* **Active model** selects the row controlling simulated squelch. Hybrid attenuates one or two ridges. Single edge is the original dominant-edge model. Free space ignores terrain. The profile always shows the same underlying geography.
* **Link budget** sets the assumed maximum tolerable path loss. The 82, 92 and 102 dB examples are uncalibrated. Margin equals budget minus total loss. Squelch opens at +3 dB and closes below 0 dB. Open clarity is margin divided by 18 dB, clamped to 0–1. Changing budget, band or model resets squelch.
* **Terrain segments** limits the number of intervals to 64, 128 or 256. The point count includes both endpoints. The default is 128. The panel reports the last terrain refresh time in whole milliseconds including analysis and tuning, excluding UI and rendering.
* **Panel** selects Compare, Compact or Hidden. **World trace** independently shows the direct line, dominant edges or both horizons. Green means open and red means closed. The gold polyline connects sampled points for inspection. **Source → Off** clears the display and stops measurements.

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

All three rows start with [ITU-R P.525](https://www.itu.int/rec/R-REC-P.525/en) free-space loss. Single edge adds the dominant [P.526](https://www.itu.int/rec/R-REC-P.526/en) knife edge selected by normalized obstruction. Hybrid borrows the idea of [independent terminal horizons](https://github.com/NTIA/itm/blob/master/src/FindHorizons.cpp) and [terrain spread](https://github.com/NTIA/itm/blob/master/src/ComputeDeltaH.cpp) from NTIA. It is a game approximation with no ITM dependency or claim of physical calibration.

* To avoid charging flat ground as a ridge, the first edge ramps from zero to full weight over 0–3 m of height above the line joining the ground endpoints.
* If the direct ray is blocked, each distinct horizon is tested on its own antenna-to-primary subpath. The strongest additional contribution wins. Each candidate is half its knife-edge loss capped at 8 dB, weighted from zero to full over a 1–5 m valley below the chord joining the peaks. A single plateau contributes only once.
* Comparing candidates after weighting matters. An earlier version picked the higher normalized obstruction before weighting and lost 4.4 dB of predicted attenuation on the second 5 km path below.

**Controlled tests.** Enforce in embedded Play, 2 km at 46 MHz, both antennas 1.5 m above level ground, 128 intervals. The isolated test fixture supplied a flat profile, a triangular crest 30 m above the ray at 500 m, two such crests at 500 and 1,500 m, or a plateau joining them. These are extra terrain losses in dB.

| Profile | Single edge | Hybrid |
| --- | ---: | ---: |
| Flat | 5.71 | 0.00 |
| Single ridge | 12.98 | 12.98 |
| Two ridges | 12.98 | 18.54 |
| Plateau | 12.98 | 12.98 |

**Everon sampling experiment.** Each row starts at the indicated X and Z and runs east along increasing X. Endpoints use terrain plus 1.5 m. Values are hybrid terrain loss at 46 MHz, followed by elapsed milliseconds for 250 full evaluations at each limit. Each evaluation includes terrain queries, sorting, geometry and tuning. The cap of 256 permits 200 intervals on the 2 km path.

| Start X, Z | Length | 64 | 128 | 256 | Batch ms, 64 / 128 / 256 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1600, 5400 | 5 km | 25.58 | 26.00 | 26.00 | 8 / 14 / 28 |
| 4000, 8400 | 5 km | 23.96 | 24.01 | 24.01 | 8 / 14 / 29 |
| 4500, 6000 | 2 km | 11.19 | 11.20 | 11.20 | 6 / 13 / 23 |
| 5900, 4600 | 3.5 km | 29.08 | 29.90 | 30.35 | 7 / 13 / 27 |

Keep 128 as the prototype default. Across these four paths the largest difference from 256 was 0.46 dB after rounding, for roughly half the work. Higher sample counts are a comparison point, not ground truth. The 5 km path at 1600, 5400 took 16 ms for 500 cached geometry rebuilds including retuning, and 8 ms for 20,000 retunes alone. These are warm, repeated-path measurements with a millisecond clock in one local Workbench session. They exclude rendering, voice processing and multiplayer fan-out.

**Live controls.** On the 3.5 km pin path with a 102 dB budget, the 46 MHz margin was −4.4 dB with handheld offsets. Holding the link and raising both offsets to 30 m changed it to −0.4 dB. Retuning to 32 MHz gave +4.5 dB and simulated open squelch. The scan counter stayed at two. These readings used the actual body origins at the pin and destination, so the endpoint heights differed slightly from the synthetic offsets in the table. The fixture drove native menu values in Play. The rendered plot, compact, hidden, waiting and Off states were checked. Live two-peer microphone reception and manual menu navigation remain unverified.

## Limits

Only the selected listener link is sampled, at most four times per second. Horizontal motion of at least 1 m or a segment limit change resamples the profile. Height changes above 0.1 m rebuild geometry from cached terrain. Retuning reuses both. There is no building, vegetation, polarization, reflection, curvature or atmospheric model. Endpoint averaging is a local height proxy. At 5 km the default interval is 39 m and narrow ridges can be missed. Fixed antenna gains and receiver sensitivity are folded into the budget.

Before changing audio, compare actual OnReceive quality with the scripted results on two peers, verify per-stream control before the shared bus, and check simultaneous clear and weak talkers beyond body replication. Do not apply a second distance fade to already attenuated speech. If only shared output is writable, keep predictions observational until independent stream control is established.
