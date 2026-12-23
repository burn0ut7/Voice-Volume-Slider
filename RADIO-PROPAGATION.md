# Radio propagation experiment

This is a local diagnostic in builds with `ENABLE_DIAG`. It predicts direct-path loss independently of native reception. It changes no audio, channels, reach, recipient lists or network traffic.

## Try it

With a controlled character, open **GameCode → Radio propagation** in the engine diagnostic menu.

* **Source → Pin here** fixes a virtual transmitter at the current position. Walk away at least 2 m. Switch Off and back to place another pin. Auto uses 46 MHz.
* **Source → Last receive** follows the latest eligible Slider radio callback for 1.5 seconds. Auto uses its frequency. Native Q is the callback value. Without a replicated sender body the panel can show Q but cannot plot the path. Intercom and Slider spectator chat are excluded. Overlapping voices can switch the selected sender.
* **Test MHz** changes only the prediction. Compare 38, 46, 46.2 and 54 MHz without moving. The 32 and 68 MHz extremes also fit the stock AN/PRC-68. The R-148 covers 38–54 MHz. Both have 200 kHz steps.
* **Link budget** sets the assumed maximum tolerable path loss. The 82, 92 and 102 dB examples are uncalibrated. Margin equals budget minus total loss. Squelch opens at +3 dB and closes below 0 dB. Open clarity is margin divided by 18 dB, clamped to 0–1. Changing budget or band resets squelch.
* **Trace** shows the direct path in green when open or red when closed. Gold joins the endpoints to the dominant terrain sample. Negative clearance means terrain above the straight ray. The gold line identifies the sampled edge, not an actual reflected ray. Hide the edge or all lines independently. **Off** stops measurements and drawing.

Endpoints use character origins plus 1.5 m. The live estimate assumes a direct link, even for mounted radios or traffic delivered by a relay. It cannot recover a missing transmission. Pin mode is useful for studying paths beyond native delivery range.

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

## Model and limits

[ACRE2's C++ implementation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Arma/signal/models/los_simple.cpp) combines free-space attenuation, antenna gains, internal losses and terrain diffraction. Its [default multipath mode](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) also considers reflected paths and combines their amplitudes by phase. ACRE2's debug tools are described in [Radio Signal Debugging](https://acre2.idi-systems.com/wiki/frameworks/radio-signal-debugging).

This independent approximation uses [ITU-R P.525](https://www.itu.int/rec/R-REC-P.525/en) free-space loss and one dominant [P.526](https://www.itu.int/rec/R-REC-P.526/en) knife edge. Fixed antenna gains and receiver sensitivity are folded into the budget. Every 250 ms at most, a moved path samples terrain at roughly 10 m intervals with a cap of 127 interior points. Stationary endpoints reuse the geometry across retunes. There is no building, vegetation, polarization, reflection or multi-edge calculation. Smooth ground close to the ray can be misclassified as an edge. At 10 km the sample spacing reaches 78 m and narrow ridges can be missed. This is a single-link diagnostic, not a multiplayer performance benchmark.

Before changing audio, compare actual OnReceive quality with the scripted results on two peers, verify per-stream control before the shared bus, and check simultaneous clear and weak talkers beyond body replication. Do not apply a second distance fade to already attenuated speech. If only shared output is writable, keep predictions observational until independent stream control is established.
