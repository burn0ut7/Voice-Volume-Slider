# Radio propagation experiment

Start with [Radio architecture](RADIO-ARCHITECTURE.md) for current decisions, status and priorities. This notebook records [gameplay behavior](#gameplay-receiver-experiment), [separation tests](#separation-results-on-the-research-branch) and [Workbench diagnostics](#try-it). Lab settings and earlier measurements can differ from gameplay.

The gameplay receiver runs independently of the `ENABLE_DIAG` tools. The diagnostic suite is available in Workbench. It predicts direct-path loss independently of native reception. Local previews use AI speech. **Receiver lab** can compare live EQ. **Signal lab** can also vary speech level, hiss and clipping on this listener's normal radio FX bus. Diagnostic overrides start off. Stock reach and tuning stay unchanged. A bounded equipment message adds network traffic during capture.

### Gameplay receiver experiment

Analog FM is the default for normal radio traffic when the listener has no saved choice. In Radio propagation, use **Source → Off** and **Gameplay (Source off) → Profile**. The local `fieldRadio` preference in `$profile:VoiceSlider.json` accepts 0 for no gameplay envelope, 1 for FM and 2 for experimental digital. Zero leaves the isolated graph active. It does not restore the original native radio filters. Diagnostic sources take over while selected. Menu overrides never rewrite the file. Clean radio and spectator mode bypass gameplay processing.

**Save gameplay CSV** appends numeric snapshots to `RadioHardwareV3.csv`. Check age and ready flags first. Compare `native_q`, estimated `fm_dbm`, `fm_squelch_dbm`, per-link `link_q` and shared receiver `q`. An unresolved path has a blank dBm field. Inspect `tx_cover` and `rx_cover` (2 room, 3 vehicle roof), `total_cover_db`, update counts and probe counts. Terrain reads count new profiles across all links. The live panel and `tx_agl_m`, `rx_agl_m`, `height_gain_db` report local antenna elevation and the signed height correction. Remote power estimates omit these geometry fields.

Gameplay FM follows ACRE2's [power normalization](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_signal/fnc_handleSignalReturn.sqf) and [PRC-77 receiver window](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc77/CfgAcreRadios.hpp). Use clamp((received dBm + 118) / 68, 0, 1). The [default setting of 3](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc77/radio/fnc_initializeRadio.sqf) gives a [squelch threshold](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc77/radio/fnc_handleMultipleTransmissions.sqf) of −113 dBm. Below that, feed zero to the existing short gate. The slider holds speech gain while open and scales the existing noise source with [ACRE2's inverse quality term](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterRadio.cpp), 1.25 minus smoothed quality. Native quality is recorded for comparison only. The isolated graph keeps language processing and removes the stock quality-driven gain, crusher and noise controls. The separate Signal lab retains its selectable budget experiments.

**Live hardware (Source off)** shows the most recent call, its age, TX and RX model, power, estimated level, terrain, controls and fallback counts. The panel refreshes at 5 Hz when enabled. TX Proxy means the receiver lacks a recognized model. A remote VoN component did not expose its dial during 60 live samples. An equipment hint now uses native scripted radio delivery. The server resolves the owned dial, checks tuning, power and rack access, and derives a model from prefab ancestry. The observer matches sender, receiving dial and frequency for 2.5 seconds. The hint carries no coordinates or audio and cannot start playback. A missing hint uses a 1 W estimate. Capture reports refresh every two seconds and on dial or frequency change. Verify congestion, loss, late joins and retunes before release.

### Distant listeners

If the sender's body is absent, the listener can request a power estimate for that specific native delivery. The server retains eight outstanding single-use requests per receiver, each valid for 900 ms. It checks both bodies, radio ownership, power, tuning, matching key, receiver mute and vehicle access again at execution. A request carries only the delivery number. The reply contains that number, received dBm before endpoint cover and the TX cover state. No sender position is transmitted. Local terrain and range columns stay empty on these links and `server_power` is 1.

The server admits up to four requests per receiver per second. A mission-wide queue holds 64 requests and processes at most three per drain. Each recipient reuses one path cache. The receiver applies current cover and the normal squelch curve. It prefers local geometry and stops using server power after 2.4 seconds or hint expiry, checked on refresh. This is a prototype with a two-second reporting interval. A fast aircraft can move significantly between reports. A missing initial estimate still allows a brief period of untreated voice. The signal model is presentation only and cannot provide confidentiality.

### Portable hardware trial

Use the [ACRE2 range guide](https://acre2.idi-systems.com/wiki/user/basic-concepts) as a calibration envelope. Our low-band log-distance fit anchors two standing aerials at 46 MHz and 1 W to −113 dBm at 3.25 km. Each tenfold increase in distance costs 35 dB. Calculate power in dBm as 10 log10(mW). Subtract free-space loss, calibrated excess loss, Hybrid diffraction, posture and endpoint cover. The excess term includes the reference installation and ground interaction. Adding the old reflection, 10 dB offset and pair loss again would count those effects twice. For the height term, borrow the rural slope from [ITU-R P.1546-6 §9, equation 28b](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1546-6-201908-I%21%21PDF-E.pdf). Subtract (3.2 + 6.2 log10(max(30, MHz))) × log10(TX height × RX height / 2.25) from excess loss and floor excess at zero. Both aerials use metres above terrain with a 0.1 m guard. The 1.5 m reference, symmetric use on both endpoints, frequencies below 30 MHz and extension to aircraft are gameplay adaptations. This is a gameplay fit. Elevated links need additional validation.

| Model ID | Radio | TX mW | Reference | With 8 dB extra loss |
|---|---|---:|---:|---:|
| 0 | Unknown proxy | 1000 | 3250 m | 1920 m |
| 1, 3, 5 | PRC-68, R-148, RF-10 | 1000 | 3250 m | 1920 m |
| 2 | PRC-77 | 3500 | 4640 m | 2740 m |
| 4 | R-107M high | 5000 | 5140 m | 3040 m |

Workbench measured the last open sample in 10 m steps. The extra loss is a sensitivity test for the city target. Urban streets still need testing. R-148 and AN/PRC-148 are distinct sets. The PRC-77 uses [ACRE2’s initialized 3500 mW](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc77/radio/fnc_initializeRadio.sqf). All sets share the PRC-77 receive window pending per-device data. These distances do not set or enlarge Reforger's transport limit.

During reception, one link can refresh per 25 ms control tick. Gameplay terrain overrides the local `fieldDetail` setting. Economy (0) caps samples at 64 intervals and refreshes after 500 ms, Balanced (1, default) uses 128 and 250 ms, High (2) uses 256 and 200 ms. After a 6 m move the respective minimum waits are 200, 125 and 100 ms. Refresh the terrain profile after horizontal movement of 2% of separation, clamped to 0.1–2 m. Even within this tolerance, update the ground under a moving endpoint so walking up a slope does not increase antenna height. Height changes can update clearance against cached ground. Standing, crouching and prone antenna heights are 1.50, 1.05 and 0.38 m. One prone endpoint costs 5 dB. Two prone antennas use relative heading.

Both endpoints probe for rooms or occupied vehicle roofs at most once per 400 ms. A room costs 14 dB and a roof 8 dB, capped together at 20 dB. These are gameplay values. Walls between outdoor players are not traced. An identified external rack uses a provisional 2.6 m height and skips its own roof penalty.

Movement changes path power on the tuned frequency. Reforger still controls delivery. Paths with less than 2 m of horizontal separation use slant distance, a 1 m loss floor and zero terrain diffraction. Missing geometry without a fresh server estimate and unresolved overlaps bypass the envelope, preserving speech with the carrier off. Check ready and bypass counts before interpreting link quality. A 70 ms packet gap releases the controls at the next control tick. The idle graph defaults to zero carrier. New traffic can reclaim the bus within the 150 ms overlap window.

### Delivery coverage check

The open-ground reference uses the [ACRE2 guide](https://acre2.idi-systems.com/wiki/user/basic-concepts) for three comparisons. Use SEM 52 SL at 1 W (2–4 km), PRC-77 (3–5 km) and PRC-148/152 at 5 W (5–7 km). These are comparison sets. The guide rounds the PRC-77 to 4 W. The trial follows its 3.5 W initialization. All three modeled last-open samples above fall within the respective bands. This checks calibration only. Adding 8 dB of loss cannot establish an urban pass.

Delivery must include every supported open link. A single counterexample fails that check. At 46 MHz, 1 W, two 1.5 m antennas and no obstructions, the [portable model](#portable-hardware-trial) gives −113 − 35 × log10(1500 / 3250) = **−101.25 dBm**. That is 11.75 dB above squelch at 1,500 m, outside the [stock PRC-68 transmitter limit](#what-reforger-supplies) of 1,300 m. This is a calculated coverage failure. It does not establish the required maximum radius or the cost of extending it.

### Separation results on the research branch

In two-player Peer Tool checks using real inventory radios and silent scripted messages, the same path at 46 MHz produced +5.441 dB from PRC-68 to PRC-77 transmit power. A second matched pair using R-148 and R-107M transmitters produced +6.990 dB twice. At 3150 m the listener received a hardware report despite lacking the remote body. With a temporary 5 km TX limit the server supplied −136.543 dBm within 66–68 ms of that report in two queued trials. The field calculation closed squelch. These trials verify model inputs and the response to missing geometry. They do not test live voice at that distance.

At 3150 m three 100-path moving batches per detail setting cost a median 30, 60 and 110 µs per path for caps of 64, 128 and 256 respectively, excluding messaging and audio. Repeating the last pose 1,000 times after each batch produced zero additional terrain scans in all nine runs. At 32 MHz the idealized 1 W threshold to a 100 m antenna changed from 44.07 km to 17.99 km. Equal 1.5 m links are unchanged. A 108-case Workbench sweep over synthetic heights from 1.5 to 500 m including directly overhead paths had a maximum forward/reverse difference of 0.000027 dB. These are model checks. Actual moving aircraft, antenna patterns, radio horizon and transport still require validation.

A controlled 27-event Workbench test swept native Q from 0.070 to 0.960 with the same bank speech. Broadband variation without carrier was 11.002 dB in the original graph and 0.003 dB in the modeled graph. With carrier fixed at 0.48 it was 10.860 and 0.024 dB. The new graph was about 3.9 dB louder at high Q. Check peak headroom before release.

Exclude the original x=850 test site. Its ground was 32.4 m below sea level. On dry land at x=1850 and x=2850, z=5400, 1,001.97 m apart, the four 46 MHz calls used TX limits of 1300, 5000, 2000 and 1300 m. Native Q spanned 0.406–0.960. The pre-calibration receiver held Q at 0.777605 on all four fresh 0.8 s samples.

### Paired live microphone and Workbench output

On 24 December two PRC-68s on dry ground at x=1850 and x=1600, z=5400, 252.564 m apart, exchanged eight 46 MHz calls using Gameplay FM. Both dials were restored to 1300 m and checked after completion. The range readbacks below are from the host.

| TX limit (m) | RX limit (m) | Calls | Native Q | Modeled Q |
|---:|---:|---:|---:|---:|
| 260 | 1300 | 2 | 0.056382 | 0.541969 |
| 330 | 1300 | 2 | 0.414246 | 0.541969 |
| 1300 | 330 | 1 | 0.962255 | 0.541969 |
| 1300 | 1300 | 2 | 0.962255 | 0.541969 |
| 1300 | 5000 | 1 | 0.962255 | 0.541969 |

All 68 ready samples aged under 70 ms between 200 and 1200 ms after each key request had the same −81.1461 dBm, voice gain 1 and noise control 0.708031. Seven calls had matching microphone and received speech in the 1.2–3.3 kHz band, including both 260 m calls. The first call was too quiet for speech comparison. The input varied by call. The paired recordings establish live speech delivery near the cap and independent receiver controls. Identical codec input is still needed to bound residual native gain and filtering.

The strongest post-release sound fell in the 100–150 ms bin on all eight calls. The first sampled zero carrier after release occurred within 191 ms at roughly 100 ms sampling intervals. Received band level from 350–650 ms after release was below −72 dBFS on every call. Repeat with a weak **modeled** signal, moving endpoints and overlapping senders. A low native Q alone does not exercise those cases.

A scripted 46 MHz Workbench sweep used 1,301 distances on Everon. At 650 m the earlier curve gave 0.37 outdoors and 0.002 indoors. The new power model gave −56.6 dBm outdoors (0.90), 0.70 with one endpoint indoors and 0.61 with both indoors. At 1,299 m it still predicted 0.75 outdoors. Reforger's native delivery gain was already 0.00154 there. These are model outputs, not word recognition scores. The earlier motion test used one stationary terrain scan, six additional scans at 4 m/s and 27 additional scans at 65 m/s over 3.2 s of scripted movement.

Earlier release test with the previous quality curve. In a separate local Peer Tool test the client keyed an AN/PRC-68 for 1.2 seconds at 1,153 m. Workbench logged the release message and last native receive callback in the same frame at 53,720.7 ms. FM quality was 0.131. The first observed zero on the noise control was 110 ms later. The display fade and hardware output latency were not timed.

Four paired Workbench playbacks used a stock phrase and a deliberately lingering noise generator. Reopening noise after the phrase gave about −68 dBFS in the 1.5–3.2 kHz band from 2.47 to 2.80 seconds after onset. Keeping noise muted lowered that band by 8.2–10.7 dB, near ambient. This comparison isolates the drain period from microphone and network timing.

### Shared receiver limits

The cap is four measured links. Mixed receiving dials or frequencies, unresolved links and overflow bypass the gameplay envelope. The isolated graph stays installed with stock EQ, unity speech and zero carrier. Native quality processing stays disconnected. Coincident signals on one dial and frequency use a shared collision envelope based on the margin between the two strongest estimated levels. It masks the mix during close contests and releases the penalty at 12 dB lead. For a marked sender whose direct speech gain is zero, a per-speaker adjustment also attenuates weaker same-channel transmissions. A 6 dB lead halves the weaker speaker's gain. A 12 dB lead silences it. Nearby speech keeps its own gain. Mixed direct and radio speakers therefore retain the shared collision treatment only. Direct speech, intercom and spectator routes retain their existing ownership.

### Voice processing comparison

**Signal lab → Mic compression** offers Off, Half and Full wet mix on the voice branch before the radio masking stage. This approximates transmitter processing locally. It never accesses the sender's microphone. The existing hard clipper provides limiting and saturation. **Degradation → Adaptive** changes the speech and noise curves and switches the digital loss model to 50 ms blocks with partial concealment. **FM squelch noise** adds a brief attack and noise tail to the existing carrier while the event is alive. It cannot extend a terminated VON stream. **CSV contents → Signal lab** now saves the extended summary to `RadioTreatment.csv` to keep older exports readable.

A controlled stereo Workbench capture compared 21 substitutions of the same stock phrase inside copies of the full graph. Mild compression (−26 dB threshold, 2.5 ratio, 6 ms attack, 90 ms release) reduced normal speech by 1.91 dB. Heavy compression (−32 dB, 5 ratio, 3/65 ms) reduced it by 6.88 dB. Mixed direct and radio channel balance shifted by 1.05 and 4.17 dB respectively. Direct-only RMS differences stayed under 0.02 dB, and muted runs stayed near ambience. Keep compression off for now. Use Half for further live comparisons.

Three more Workbench runs compared 36 treatments using the same phrase. Each ran original and adaptive FM and digital at all three mic mixes. The fast FM trial improved weak RMS by 1.60 dB but made 233 writes per uncompressed take. Refreshing the fluctuation at 10 Hz reduced that to 80. The weak FM STOI change ranged from +.026 in the first run to −.025 in the slower run. Background levels varied. Treat clarity as unresolved. With compression off, weak digital lost 550 ms instead of 800 ms and improved STOI from .697 to .808 in the first run and .696 to .787 in the second. Two programmed fades held the FM gate closed for 350 ms and digital for 400 ms in both versions. Adaptive digital reduced additional impaired time from 300 to 175 ms. Partial concealment counts as impaired time. These are scripted input tests and do not measure codec performance or real word accuracy.

Six paired Workbench recordings isolated the FM squelch setting during the same two fades. Relative to edges off, median level rose by 2.11 dB over 1.225–1.325 s and 2.33 dB over 1.650–1.725 s. Five pairs out of six increased at each edge. In the 1.9–3.6 kHz band the median differences were +3.60 and +2.98 dB. This measures gate transitions within a continuing call. It does not test a PTT release.

### Field replay on Everon

A replay used 80 receiver locations across the same 1,106 m east-west transect, three frequencies and five conditions. Native Q was fixed at 0.96 to isolate the additional model. These are controlled inputs, including simulated posture and cover. A Q threshold of 0.30 is only a reporting threshold. It does not represent word recognition.

| Locations at or above Q 0.30 | Standing | Prone TX | Room | Vehicle roof | Extended RX |
|---|---:|---:|---:|---:|---:|
| 38 MHz | 58 | 43 | 31 | 39 | 75 |
| 46 MHz | 49 | 39 | 31 | 35 | 61 |
| 54 MHz | 44 | 36 | 31 | 33 | 53 |

The sweep took 17 ms including 1,200 CSV rows and 80 new terrain profiles. A thousand stationary evaluations took 1–2 ms with one terrain profile. Timings are whole milliseconds on the test machine. The first extended preset with a 6 dB quieter floor passed all 80 locations at 46 MHz. Reducing that advantage to 2 dB (−112 dBm floor, −106 dBm sensitivity) kept 61 above threshold. The table shows the revised run.

A local Peer Tool handheld at 46 MHz and 252.6 m provided the receiving dial and native delivery check. Scripted observations then drove the gameplay handler with the diagnostic panel off. For a Q 0.962 call, equal estimated levels produced Q 0.154 and a 15 dB lead retained Q 0.962. A missing body and overflow beyond four active links each restored original controls. Original HP 1200 Hz, speech, clip and noise at unity, and mic mix zero returned after ending. All recorded parameter writes succeeded. A second trial alternated which signal was stronger. Across 45 observations, the distant peer's stored mix fell from 100 to 50 with a 6 dB disadvantage and to zero at 15 dB, then recovered to 100. Direct-audible and muted control inputs remained at 137 and zero. The first uncalibrated synthetic competitor had no threshold and was excluded. The repeated trial initialized both paths before switching the lead. These are control checks. Additional senders and received strengths were injected. Live two-microphone listening, actual release sound after carrier loss, physical stance transitions, distant replication and full audio thread cost remain open.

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
| Reception | Use Last receive with Test MHz on Auto and Hold off | The latest eight rows remain visible after speech ends. Compare native quality with the prediction, even if only one is available. |
| Listening test | Hold a virtual path, or select Last receive before someone keys a radio | Compare a stock voice sample through two squelch settings. Check the first callback, the time to evaluate it and the actual quality used for playback. |
| Receiver lab | Hold a virtual path or review a received start | Compare gradual terrain loss, one competing signal and two AI voices. The panel shows the power lead, quality for each rule and the selected speech gains. |
| Coverage | Stop moving and compare models at one TX | Automatic hold, north up, TX at the white center. Each cell predicts a receiver above local terrain. Radius is half the width along each axis. Four cells per frame, 157 frames to finish. Percentage counts the 624 off-center cells at or above +3 dB. Header and world trace still describe the original link. |

Coverage and sweep report potential margin, including any selected rival. A keyed receiver stays closed even with positive margin. Coverage is a sampled square, independent of native delivery range. It omits the time between frame slices from its accumulated calculation time. Leave Coverage to resume tracking unless Hold is enabled.

### Radio conditions

Only Auto RX samples the local environment. The remaining presets are controlled experiments. They do not inspect radio hardware or other talkers.

* **TX power / Return power** independently select 1, 0.1, 5 or 25 W. The return prediction uses the same path and noise floor without the rival. Compare 25 W outbound and 1 W return to expose a one-way link.
* **Antenna match** applies a single link penalty of 10 log₁₀(1 + ((MHz − center) / 12)²) dB or zero for Flat. **Polarization** applies 0, 3.01, 6.02 or 18 dB of loss. The crossed setting is deliberately bounded.
* **Obstruction** assigns 0, 4, 8, 14 or 24 dB of extra loss. Brush, cabin, building and hull losses are placeholders for sensitivity testing. Select **Auto RX** to follow the listener through an occupied vehicle or building. See the receiver test below.
* **Ground reflection** adds one phase-inverted ray over a flat plane using local endpoint heights. Moderate and Strong use amplitudes 0.45 and 0.7 before distance, clearance and terrain-spread damping. A blocked direct ray disables it. No surface materials, ray casts or multiple reflections are inferred.
* **Antenna pair (%)** represents combined TX and RX efficiency. The 100, 80, 50 and 25% presets cost 0, 0.97, 3.01 and 6.02 dB once per link, in either direction. Detuning and polarization apply separately. **Sensitivity (dBm)** selects −100, −94, −106 or −112. A more sensitive receiver helps only when the channel is quiet enough. Try −106 with a −122 dBm noise floor, then switch to −110 dBm and watch the benefit disappear.
* **Noise floor** sets a receiver threshold of max(sensitivity, floor + 10 dB) plus a gameplay reserve of 130 − budget dB. At default settings this reduces to budget minus path loss for the margin. A **Rival at RX** also requires a 6 dB carrier advantage. The tighter constraint wins. **Receiver PTT** tests half-duplex blocking without keying a microphone.

### Testing automatic receiver cover

Use **Source → Look ahead**, **Panel → Receiver** and **Radio conditions → Obstruction → Auto RX**. Walk indoors, leave the building and enter a vehicle. Watch the Auto RX row change. Enable Hold after reaching a point of interest, then compare with None to isolate the penalty. Releasing Hold resumes sampling. Squelch has memory. At +1.4 dB an already open link remains open, but a fresh decision stays closed until +3 dB.

* On foot, the game’s `SoundWorld.CalculateInterirorAt` samples the receiver antenna. An interior value of 0.5 or above selects 14 dB. This is a room classification, not a wall count. The native function name has that spelling.
* In a vehicle, the occupied compartment takes precedence. A 2 m upward projectile trace starts 0.7 m above the seat point and excludes the character. A hit belonging to the vehicle or its child selects 8 dB. A turned-out occupant or exposed seat gets zero. This does not distinguish fabric, glass or armor.
* Auto RX samples only the physical receiver, normally up to twice per second. Pending or unavailable results show no assumed loss. Snapshot and band export reject an unresolved sample. A completed reading freezes with Hold. A new held reading away from the original listener reports unavailable. For virtual coverage receivers, the local penalty is omitted. A manual preset still applies to every grid cell.
* In the CSV, `cover=5` means Auto RX. Read `cover_db` for the applied loss. The same local obstruction is included for the return transmission. Existing native Q and voice playback stay unchanged.

### Reading live reception

Select **Source → Last receive**, **Panel → Reception** and **CSV contents → Reception**. Leave **Test MHz → Auto** and **Hold path** off for a matched comparison. The table keeps growing while viewing another panel on the same source. Switching source or replacing the listener resets it. Off disables collection. Hold pauses new observations once latched.

Each row groups one sender on one frequency between diagnostic ticks. The blue line flags multiple links in the same interval, including a retune. Age is time since the last callback in the row. N counts eligible callbacks. Native is their mean quality. Only the latest sender and frequency get the one terrain calculation. **Other link** preserves the other native readings. **No body** means the latest speaker could not be resolved locally. **Test MHz**, **Under 2 m**, **Held**, **Expired** and **No cover** explain other unpaired rows. A closed prediction has a measured path and a simulated zero. A missing prediction has no numeric value.

The three totals count callbacks since source selection, including older rows that have rolled out of view. Paired counts callbacks in rows with a prediction, including closed links. No body covers only the selected link at measurement time. There is no body lookup for other links. There are at most 16 distinct sender and frequency pairs per tick. Extra callbacks on further pairs are counted as skipped. The receiver does no extra terrain work for this table. It cannot infer lost packets from silence or identify a relay hop from the sender ID alone.

### Listening test

1. Select **Source → Look ahead** and **Panel → Listening test**. Face a ridge, then enable **Hold path**. A and B always use 82 and 92 dB, regardless of the profile budget. The held panel shows the cover loss, TX power and noise floor. For an easy contrast, look for a path near 73 dB and add **Cabin 8 dB** under Radio conditions.
2. Open the **Listening test** submenu. Choose **Sample → A 82 dB** and toggle **Play sample**. Repeat with **B 92 dB**. Both play the same English radio protocol phrase using a separate local event, stock VoN quality signal, speech filters and noise. A closed gate creates no sound. Clear uses Q 1 through the radio filters. Native uses an observed Q and is unavailable on virtual paths.
3. Choose **Preference** and toggle **Record choice**. Each budget must first have produced meter output or deliberately closed. The choice belongs to that reading. Changing a virtual path or its conditions can clear the choice. Export before moving. To remove a choice, select **Clear vote** and record it.
4. Select **CSV contents → Listening test** and toggle **Save CSV now** with this panel visible. A virtual export saves the current comparison. A live export includes up to 32 recent starts. **Record choice** by itself does not write a file.

For live traffic, select **Last receive** and this panel before the call, with Hold off. Review **Latest**, **Previous**, **2 back** or **3 back** after the speakers finish. New starts move those relative positions. Leaving both Listening test and Receiver lab pauses new start collection. Changing source or replacing the listener clears the trial records. Listening uses the observed frequency and the model and conditions at evaluation time. The normal profile and world trace still follow the latest link, even when reviewing an older start. Native playback reproduces the measured quality on a reference phrase. No received speech is recorded or replayed.

Both budgets make a fresh +3 dB gate decision. A larger budget can improve sensitivity but cannot overpower the configured rival. The preview uses the smaller of the first native reading and simulated clarity, avoiding a second multiplication by distance. This ceiling is experimental. When no body, cover sample or usable separation is available the A/B readings stay unavailable. Compare Native or Clear instead. A weak or noisy sample can have a larger peak than a clear sample.

### Receiver lab

Select **Source → Look ahead**, **Panel → Receiver lab** and **Hold path**. Start with the Hybrid model at 250 m. Open **Receiver lab** and toggle **Play preview**. Only explicit playback creates a sound. To compare a ridge with its control, switch between Hybrid and Free space without moving. Try **Fade budget** at 82, 86 and 92 dB. This panel uses its own budget. A virtual link has no native ceiling.

* Leave **Play rule** on **Solo** to isolate terrain. The response is a smoothstep from −6 to +18 dB of margin. Cap the unobstructed quality by the measured native quality if available, then multiply it by the ratio of obstructed to unobstructed response. This applies just the extra terrain fade to a native-limited link. A keyed receiver or a result below 0.035 closes the preview. These are listening hypotheses.
* Set **Rival / lead → +6 dB** for a target twice the amplitude of a competitor. Switch to **Tie**, then **+12 dB**. The four rows compare the selected signal. **9 dB open** subtracts 6 dB from the power lead and uses the existing +3 dB fresh gate. **Subtract** tests an ACRE-inspired quality difference for the stronger carrier. **Capture** fades the selected voice with a smoothstep from zero through a 12 dB lead. All three suppress the selected voice in a tie. **Both voices** mixes two AI calls in proportion to their relative amplitude. It is a listening control. Its output Q follows the stronger quality. Gains below the bars are the voice weights before phrase calibration.
* **Speech → Mask weak** attenuates words relative to the receiver noise below Q 0.65. **Full level** bypasses that extra fade. **Swap phrases** swaps the voices, keeping the same model. Use **Radio conditions** as the rival source to reuse its fixed carrier. Test lead, observed pair and fixed carrier are mutually exclusive.
* To compare real inputs, select **Last receive** with Hold off and **Rival / lead → RX overlap**. Choose a start in **Listening test → Received start**. The budget and play controls reevaluate the frozen observation. If several other speakers qualify, only the strongest received power is used. Pairing requires the same receiving transceiver, kHz, model, settings, antenna heights, cap and cover loss. Two callback spans must intersect. A 150 ms gap starts a new observation on either listening panel. The shorter gap rule is independent of the 1.5 s path display. Overlap is an estimate, vulnerable to jitter, very short pauses and dropped callbacks. A missing body, an unresolved start or a lost dial cannot supply an observed rival.
* **CSV contents → Receiver lab → Save CSV now** appends the selected prediction to `$profile:RadioReceiverEQ.csv`. Capture a row per setting. A blank lead means no pair, a positive lead favors the selected signal. A missing native Q or unavailable timing is −1. `first_ms` is the start's world time, zero for virtual paths. Queue and cost maxima span the current source session. Work is the elapsed whole milliseconds for one path measurement. The last three fields hold the selected preview setting, live status at export and EQ at receive start. An empty start EQ is unavailable. The earlier RadioReceiver.csv stays separate. They include no player identifiers.

### Four-way tone comparison

**Sound** selects the preset for **Play preview**. Toggle **Compare all** to hear Stock EQ, Lab, Field FM and Patrol, about 2.75 seconds apart. The sequence copies the chosen rule, gains, phrase and predicted quality once. **Last preview** names the take. **Selected** is the single-preview setting. Another preview, a panel change or switching source cancels the sequence.

To compare a real caller, choose **Last receive**, **Receiver lab** and release **Hold path**. Use a normal handheld on a private channel. **Live filter → Match sound** applies only the selected EQ on this listener's shared radio effects path. **Cycle calls** starts on Stock EQ. Transmit the same short sentence four times with two seconds between transmissions. The panel shows **On air** while receiving, then **Next**. A call needs at least 300 ms of eligible callbacks and a 1 s gap to count. Short taps repeat the preset. Longer interruptions can split a call. Overlapping callers share the filter and count together. After four calls, or when leaving the panel, holding or switching source, the original EQ returns. **Start** is the filter at the selected receive observation. The diagnostic writes numeric `ToneCall` markers during this cycle. Recording requires an external local recorder.

| Order | Preset | HP / LP in Hz | HP / LP Q | AI trim | Purpose |
|---|---|---|---|---|---|
| 1 | Stock EQ | 1200 / 3600 | 2 / 1.8 | 0.192 | Original live passband |
| 2 | Lab | 750 / 4000 | 0.97 / 2 | 0.224 | ACRE-inspired band |
| 3 | Field FM | 350 / 3200 | 0.75 / 0.8 | 0.213 | More low speech energy |
| 4 | Patrol | 500 / 3350 | 0.95 / 1.2 | 0.196 | Intermediate emphasis |

Only the existing high-pass and low-pass controls change on live speech. A live Stock EQ call and a Stock EQ preview still have different sources, noise, gain and clipping. Native per-stream quality, channel selection, eligibility and direct speech processing remain with the game and existing mixer. The lab's fade, rival, mask and terrain results drive the AI preview only. The scripts do not create per-speaker filter chains. The manual recording helper lives outside the addon.

### Tone measurements

A local Everon Play run captured 24 AI events through the Workbench output with the same gain, two stock phrases, four filters and three quality inputs. Clear levels spanned 0.59 dB per phrase. Mean short-time objective intelligibility (STOI) against the corresponding clean phrase is exploratory. The two phrases have different delivery and the weakest events are close to ambient noise.

| Tone | Clear Q 1 | Q 0.30 | Q 0.10 | Clear energy from 300 to 750 Hz, move / cover |
|---|---:|---:|---:|---:|
| Stock EQ | .817 | .708 | .508 | 6% / 2% |
| Lab | .876 | .762 | .508 | 39% / 15% |
| Field FM | .943 | .806 | .512 | 69% / 38% |
| Patrol | .919 | .758 | .567 | 65% / 33% |

The [Utah VHF Society analog FM comparison](https://utahvhfs.org/dstar_codec_behavior.html) has more low-frequency voice energy than Stock EQ. [25th Infantry Division recordings](https://www.25thida.org/audio/) also include field noise and recording artifacts. Different microphones, words and playback hardware preclude a single target curve. Start with Patrol for a balance of voice body and consonant detail. Try Field FM first when intelligibility is the priority. Keep the original live EQ until caller tests justify a change.

To reproduce the earlier lab comparison, use Auto frequency, Hybrid with 128 cached intervals, 1.5 m handhelds, 1 W, flat antenna response and the 86 dB graded fade under the native ceiling. Gameplay FM uses the [power model](#portable-hardware-trial) independently of that ceiling. Use Solo without a competitor. For a paired preview compare Capture over a 0–12 dB advantage against Both voices. Keep additional losses and ground reflection off for this control. Only change one setting at a time. In embedded Play 400 direct filter assignments took 1 ms total with no failed writes. This measures control updates at millisecond timer resolution. It excludes audio processing and network cost. The 4 Hz panel skips writes for unchanged settings.

### Receiver families and signal lab

Keep one propagation model. Treat the radio, its speaker or headset, and its mode as separate choices. Use the receiving transceiver to choose a local voice response. Use the actual channel for reach and tuning. A clearer speaker should never extend native range.

The game archive under `Prefabs/Items/Equipment/Radios` gives the AN/PRC-68 and R-148 two 1,300 m transceivers each, with 32–68 and 38–54 MHz bands respectively. The AN/PRC-77, R-107M and RF-10 inherit the 2,000 m deployable channel and define another 2,000 m channel. Use native per-dial data, including inherited values. Do not assign more watts or better audio simply because an item is larger.

| Candidate | High pass / Q | Low pass / Q | First trial |
|---|---|---|---|
| Patrol | 500 Hz / 0.95 | 3350 Hz / 1.2 | General handheld and unknown radio |
| Classic | 625 Hz / 1.0 | 2950 Hz / 1.10 | Narrow speaker option |
| Modern | 375 Hz / 0.79 | 3700 Hz / 0.85 | Clearer headset option |

The table describes three trial responses in the same engine graph. **From radio** uses the receiving prefab when available. R-148 and R-107M select Classic, other and unknown radios use Patrol. This is a listening hypothesis. Modern and Digital require explicit choices. A modern set can still use analog FM. The receiver does not identify the remote microphone.

Use **GameCode → Radio propagation → Source → Look ahead** and **Panel → Signal lab**. In the **Signal lab** submenu, choose **Preview input → Two dips**, then **Compare radios**. Listen to Classic, Patrol and Modern in that order. Repeat with **Mode → Digital**. Choose one **Receiver** and **Play signal** for a single take. Change **Receiver lab → Swap phrases** to check a second voice. The older four-way comparison remains separate.

* **Path** takes the graded prediction for the selected measurement. **Clear**, **Weak** and **Fringe** fix input Q at 1, 0.30 and 0.10. A call starting on Fringe stays closed. **Two dips** drives a shallow fade then a long, deep one. Comparisons latch the same input, mode and phrase for all three takes. The upper readout shows selected conditions. The lower readout and rolling 2.4 s chart show the active or last run. The lines track Q and speech gain, not audio waveforms.
* **Radio conditions** supplies the hardware experiment. Start at 46 MHz, 1 W, 100% combined efficiency, −100 dBm sensitivity and −110 dBm noise. Use Hybrid and **Receiver lab → Fade budget → 86**. Change one setting at a time with a held virtual path. Test a receiver change with the same hardware and mode. The receiver family changes the sound independently of link budget.
* For a caller on a private channel, use **Source → Last receive**, **Panel → Signal lab**, release **Hold path**, then enable **Live FX (Last receive)**. An ordinary radio callback is required. Preview inputs never drive a caller. The first active family and mode stay fixed through the call. A changing path reuses the ordinary 4 Hz scan when the sender and actual frequency match. The receiver applies incremental terrain loss under the native quality ceiling. The path readout describes the selected observation, while the graph follows current quality. Missing paths and overlapping voices use unity modulation on the single shared radio FX bus. The initial EQ stays in place. The remaining voice can resume after 150 ms of silence from its competitor. Leaving the panel, holding, changing source or switching to spectator disarms live processing.
* The receiver uses 25 ms control steps and a 65 ms smoothing target. Analog opens at Q ≥ 0.11 and closes below 0.055 after 100 ms. Digital uses 0.26 and 0.14. A short attack protects the beginning of speech. FM masks speech below 0.65 and raises noise with the square of lost quality. Classic, Patrol and Modern multiply the hiss curve by 1.35, 1 and 0.65 and begin with 96, 90 and 82% clip mix. During a deep fade the voice falls away under a short noise tail. The effect does not generate a release click.
* Digital uses a repeatable pattern of nominal 80 ms erasures after 120 ms. It avoids added hiss. The meter counts open-gate dropout time separately from time spent closed. The preview launches a clean digital carrier and uses Q 0.40 for the changing FM carrier because the event quality is fixed at launch. Live VON keeps its native per-stream processing. Digital is an approximation of threshold behavior. See the [USFA voice communications guide, PDF page 30](https://www.usfa.fema.gov/downloads/pdf/publications/voice_radio_communications_guide_for_the_fire_service.pdf#page=30).

In an earlier EQ test, four calls from a Peer Tool client reached Workbench on Everon at 46 MHz and 252.6 m with native Q 0.962. The panel returned to original EQ after four. A local process-tree recording also picked up transmitter feedback. The release matched the bundled Slider click. Evaluate a 15 dB reduction on that cue independently and isolate client output in the next test. Do not treat that click as receiver squelch. Those four captures predate Signal lab. The mod contains no recording code.

### Signal lab measurements on Everon

The diagnostic starts with **Patrol and Analog FM**, with live effects off. Keep this combination as a listening baseline. Compare Modern for clarity and Classic for a constrained speaker. The presets need more listeners and microphones before becoming equipment defaults.

A Workbench output capture used the same stock voice phrase across 24 cases, with one common listening gain. Every case logged 85 observations from 0 to 2,100 ms with 25 ms spacing. The audio recorder reported zero discontinuities. Scores below are STOI on one short utterance. They measure similarity to the input under these test conditions. They cannot establish realism.

| Input | Classic | Patrol | Modern | Observed behavior |
|---|---:|---:|---:|---|
| Clear FM | .878 | .896 | .922 | RMS spread 0.14 dB |
| Clear digital | .886 | .886 | .925 | No erased blocks |
| Weak FM | .746 | .774 | .791 | Mean level 13.0 dB below clear FM |
| Weak digital | .716 | .722 | .731 | 10 gaps totaling 800 ms |
| Two dips FM | .611 | .622 | .649 | One closure lasting 350 ms, then recovery |
| Two dips digital | .685 | .656 | .734 | 400 ms closed plus 300 ms across four gaps |
| Fringe, either mode | — | — | — | No sample launched, only ambience recorded |

The earlier ACRE-inspired Lab EQ scored .882 clear and .798 weak on the same phrase in another session. That reference approximates the ACRE2 band within Reforger. It is distinct from actual ACRE2 output. At full signal, Patrol had 64.3% of measured 90–8,000 Hz energy in the 300–750 Hz band against 39.0% for Lab. This moves voice body toward the analog listening references. Words, speakers and microphones matter. The earlier real caller retained more upper detail through Patrol than Field FM. Modern had the highest clear score here, which alone does not identify the most authentic handheld.

A separate set of 22 recordings substituted a fixed voice source at the input of copies of the original and revised VON graphs. With modulation at unity, changes in whole-phrase RMS were below 0.04 dB for clear, weak, direct, nearby combined, unmarked, spectator-marker and foreign-language cases. Muted runs stayed near −74 dBFS ambience. Changing hiss from zero to ×3 raised a deliberately quiet weak case by 12.81 dB. Full clip mix changed level by 0.17 dB. Closing the radio branch changed direct-only output by 0.013 dB. These are graph controls. Real voice transport beyond replication, transitions to spectator and simultaneous independent microphone streams still need a new end-to-end check.

With Workbench and one local Peer Tool client on the AN/PRC-68, the native delivery check measured Q 0.9623 at 46 MHz and 252.6 m. Timed synthetic observations used the real receiving dial without keying a microphone. The automatic profile selected Patrol. At Q 0.30, live controls read 0.462 speech, 1.394 hiss and 0.97 clip mix. During a 16-call stress test they returned to 1, 1 and 1. The original caller recovered after the other 15 stopped. Two digital callers also triggered bypass. Hold restored the original 1,200 Hz high pass and unity controls during the Modern test. The panel retains the last envelope after disarm.

* The 24-case run recorded 665 successful parameter writes, 4,123 skipped changes, zero failures and zero missed control ticks. EQ writes and restores count toward writes. Repeated values and small ramp changes are suppressed. Idle controls do not require new writes.
* The listener's observed frame interval averaged 2.98 ms with 4 ms p95 in the solo run. The peer session averaged 7.21 ms with 9 ms p95 at the second CSV save. These are different workloads. The p95 histogram saturates at 100 ms and maximum frame time is uncapped. Peak time in a single Signal lab update was 1 ms at whole-millisecond resolution. This excludes terrain, rendering, audio DSP and other engine work. No incremental FPS cost has been established.
* A separate script loop took 20 ms for 60,000 control steps. The gate sweep passed 96,960 checks. The hardware sweep passed all 320 combinations of four powers, four efficiencies, four sensitivities and five noise floors. Neither sweep predicts audio thread cost.

Next, compare lighter FM masking and a milder digital loss curve on the same words. Weak FM may be too quiet in combat. Dropping 800 ms from a 2.1 s digital example is deliberately severe. Test word recovery before adding more hardware profiles.

### Why these voices sound different

The [ACRE2 signal guide](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) distinguishes terrain, antenna response, collision and duplex settings. Its [debugging guide](https://acre2.idi-systems.com/wiki/frameworks/radio-signal-debugging) shows how to inspect incoming power and map coverage. [Speaker updates](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/updateSpeakingData.h) pass quality to a per-channel radio effect. The [filter](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterRadio.cpp) boosts speech, optionally mixes pink and white noise, adds [modulation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/AcreDsp.h), [repeats samples](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/AcreDsp.cpp) and limits the band to about 750–4,000 Hz. At 48 kHz the hold spans 5 samples at full quality, 7 at 0.25 and 20 at 0.10. Zero quality clears the samples. This explains the rough, progressively less detailed weak signal one would expect from that code.

Reforger's existing listening test keeps its original 1,200–3,600 Hz graph for comparison. Our new preview references two stock English calls. It uses the wider band, a gentler clipper, native quality-driven bit crushing, pink noise and separate speech gains before the noise mix. It approximates the effect without ACRE's sample hold or modulation. The event skips playback at closure. It never writes live voice quality, speaker markers, native mute or the shared stereo bus. This does not establish per-stream DSP access in live multiplayer.

### Saving data

Select **CSV contents**, then toggle **Save CSV now**. The selection persists. The action resets after the next measurement and a short header message reports the export. Use a valid path for Snapshot or Band sweep. History can also be saved while waiting for the next packet. The files append under the active Workbench profile. No audio, player identity, encryption key or map coordinates are exported.

* `RadioHardware.csv` contains one selected row or 181 rows for the band. Group a sweep by session time within a run. Terrain columns contain losses above free space. The new schema adds `efficiency_loss_db` and `sensitivity_dbm`. Add the signed reflection term and subtract the positive antenna, efficiency, tilt and cover losses. The receiver preset, antenna, tilt, cover and reflection indices follow the menu order from zero. −200 dBm means no rival. Only a live, matching snapshot can have native Q.
* **Signal lab** writes `RadioTreatment.csv` with selected and active profiles, setup, gate, counters and frame statistics. Unavailable hardware fields are empty. Native Q is −1 when absent. `RadioSignalTrace.csv` appends up to 96 timed control samples from the current or most recent envelope, excluding bypass and empty histories. Join on `session_s` within the run. Save after each take to preserve separate traces.
* `RadioHistory.csv` contains the preceding 120 valid readings at most, oldest first. Age is relative to export time. Includes held status, selected model, frequency, distance, budget, limiting factor, predicted margin, simulated gate and clarity, callback quality if available, cache use and calculation time. Gaps can extend the exported interval past 30 s. Save a snapshot alongside history for detailed settings.
* `RadioReception.csv` stores the last 120 sender and channel rows, oldest first, even after the path expires. Window numbers join rows from the same nonempty tick within an export. First and last delays measure world time from the respective callbacks to that tick, excluding network latency. The export includes native minimum, mean and maximum, pairing status, optional model, margin, gate and clarity, and the cumulative skipped count. Player IDs appear only on screen. An empty table writes nothing.
* `RadioTrials.csv` stores start timing, first native Q, callback count, queue depth at arrival, path loss, model, both margins, raw and capped qualities, plays and preference. First wait and tick wait run from the same callback to dequeue and to the next ordinary tick respectively. A pending time is −1. Work is measured separately in whole milliseconds. Unavailable predictions leave the numeric model columns empty. `played_mask` uses A = 1, B = 2, Native = 4 and Clear = 8. A deliberate closure counts as trying A or B. `setup` is the condition preset code from `GRAY_RadioExperiment.Configure`. Save a matching snapshot for the detailed settings. `dropped` counts overflow callbacks in the source session.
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
| Client `1407edb10` | Resolves TransmissionQuality alongside VoN resources. The earlier Slider graph used stock Sounds/VON/Von.sig for noise, bit crushing and gain. The [isolated graph](#gameplay-receiver-experiment) removes those quality inputs. |

The 1.9.0.42 client (SHA-256 prefix `3a157961087761b1`) appears to cache a stream per speaker in `1402a1e90`. The stream constructor resolves TransmissionQuality at offset 0x50. In `1402a2ad0`, packet processing reaches `1407ee060` and `1407ee780`, which write the incoming quality to that audio source and cache it at 0x68. A later dispatch through `1402a42a0` receives the same value. This suggests the receive notification is late for changing that packet. The generated VoNComponent interface exposes no corresponding stream-quality setter. The existing per-body marker in GRAY_SpeakerGain has other owners and lacks a body outside replication. Leave native routing, the marker and the shared bus intact while testing independent controls.

### What can exercise native voice

In this build the generated VoNComponent exposes capture, communication method, transmitter selection, editor connection and callbacks. The generated VoNSystem and VonRadioMessage declarations supply no script input for recorded samples. `SoundEventPriority` is specifically documented for AI communication events. Installed `SCR_AISoundHandling` uses it to send event names and signal values.

Ghidra on the same game binary maps that binding through `14029ffb0` and `1402a4b20` to `1402a4810`. The implementation serializes the event name, priority, queue flag and pairs of signal identifiers and values. It provides no evidence that an arbitrary audio clip can be fed through the microphone decoder that way. Use a known event to test local processing or AI delivery separately. Require real peer voice before drawing conclusions about per-speaker quality, missing bodies, overlapping speech and actual audibility.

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

* The first knife-edge loss ramps from zero to full weight as the maximum relief above the line connecting ground endpoints grows from 0 to 3 m. Taking profile-wide relief avoids a jump when two almost equal obstructions trade places.
* For each sample, consider the highest obstruction above the ray on each side. Separation is the smaller of those two heights minus the trough height, with negative heights clipped to zero. Use the largest separation along the link. This distinguishes separated hills from a continuous plateau. A single pass tracks the highest crest and the lowest point after it. Once a higher crest has been reached, none of the earlier troughs can produce a greater separation.
* The second contribution approximates two equal crests at one-quarter and three-quarters of the span. For separation H, horizontal span D and wavelength λ in metres, the equivalent knife parameter is H × √(16 / (3 D λ)). Half the knife loss is capped at 8 dB and ramped from zero to full over 1–5 m of separation. The marker shows a sampled crest on the other side of the selected valley. The terminal horizons remain available for inspection and the Bullington comparison.

**Alternative terrain calculations.** The [Deygout comparison](https://www.xirio-online.com/web/help/en/deygout.htm) adds at most one positive obstruction on each side of the principal edge, with no recursive search beyond that. The [Bullington comparison](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=31) intersects the two terminal horizons for a blocked ray, uses the dominant normalized obstruction otherwise, then applies the §4.5.1 correction. It assumes a planar path and omits the delta-Bullington smooth-earth calculation. Both are bounded comparisons.

**Controlled tests.** Enforce in embedded Play, 2 km at 46 MHz, both antennas 1.5 m above level ground, 128 intervals. The isolated test fixture supplied a flat profile, a triangular crest 30 m above the ray at 500 m, two such crests at 500 and 1,500 m, or a plateau joining them. These are extra terrain losses in dB.

| Profile | Single edge | Hybrid | Deygout | Bullington |
| --- | ---: | ---: | ---: | ---: |
| Flat | 5.71 | 0.00 | 5.71 | 11.88 |
| Single ridge | 12.98 | 12.98 | 12.98 | 21.86 |
| Two ridges | 12.98 | 18.54 | 24.11 | 26.14 |
| Plateau | 12.98 | 12.98 | 24.00 | 26.01 |

Hybrid distinguishes the separated crests from a broad plateau by 5.57 dB before rounding. Single edge misses the second ridge. The two new alternatives differ by less than 0.15 dB between those cases and both penalize the flat low-antenna link. That makes them useful stress tests. Keep Hybrid as the current gameplay candidate.

**Earlier Everon sampling experiment (commit `bd1a201`).** The same five-model evaluator ran at 46 MHz on four lines running east from the indicated X and Z. Each terminal uses terrain plus 1.5 m. All four terrain columns are extra losses in dB at 128 intervals. Timings cover 250 full evaluations per batch including native terrain reads, sorting, geometry, tuning and the receiver calculation.

| Start X, Z | Length | Single | Hybrid | Deygout | Bullington | Batch ms, 64 / 128 / 256 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1600, 5400 | 5 km | 20.18 | 26.00 | 31.81 | 36.02 | 10 / 19 / 39 |
| 4000, 8400 | 5 km | 19.05 | 24.01 | 50.19 | 38.63 | 10 / 18 / 42 |
| 4500, 6000 | 2 km | 11.20 | 11.20 | 24.20 | 19.83 | 8 / 15 / 22 |
| 5900, 4600 | 3.5 km | 22.70 | 29.90 | 45.44 | 34.44 | 8 / 16 / 33 |

Keep 128 as the starting cap. Hybrid changed by at most 0.46 dB when moving from 128 to 256 on these paths. Deygout changed by almost 10 dB going from 64 to 128 on the last route. More samples do not guarantee truth. The 2 km path stops at 200 intervals even with a cap of 256.

On the first 5 km route, 20,000 cached retunes with receiver evaluation took 25 ms, 100 complete 181-channel sweeps took 26 ms and one 1 km half-width coverage grid took 34 ms in a tight test loop. The live grid splits that work over frames. The test batches are warm repeats measured with a millisecond clock on one Workbench machine. They do not measure rendering, export I/O, microphone processing or multiplayer fan-out.

### Earlier receiver and frequency checks (commit `bd1a201`)

* Held 5 km Everon ridge, 1.5 m offsets, 82 dB, 1 W, Hybrid. Margin at 32, 46, 46.2 and 68 MHz was −18.51, −23.23, −23.28 and −28.32 dB. Adjacent channels differed by 0.056 dB. The band spanned 9.81 dB. In a 1 km half-width grid centered on the same TX, the percentage at or above +3 dB was 100% for Free space, 91.0% for Single edge, 85.3% for Hybrid, 62.5% for Deygout and 53.5% for Bullington. This is a sensitivity comparison at one site, independent of native range and delivery.
* Same path, 102 dB, 25 W out and 1 W back, 54 MHz antenna match. Peak margin moved to 48.8 MHz. At 54 MHz the forward margin was +8.67 dB, the return −5.31 dB. Introducing a −55 dBm rival at RX took the forward margin to −14.33 dB. Removing it and keying the receiver preserved +8.67 dB potential but closed the gate.
* Flat 250 m fixture at 46 MHz. Strong reflection produced −10.45 dB at 1.5 m and −5.08 dB at 30 m. Raising TX from 1 to 25 W added 13.98 dB with zero return change. Raising the noise floor from −110 to −90 dBm cost 20 dB. A margin sequence of 2.9, 3, 0, −0.1, 1 and 4 dB returned closed, open, open, closed, closed and open. After 150 samples, the history retained the newest 120 in chronological order.

**Live controls.** On the 3.5 km pin path with a 102 dB budget, the 46 MHz margin was −4.4 dB with handheld offsets. Holding the link and raising both offsets to 30 m changed it to −0.4 dB. Retuning to 32 MHz gave +4.5 dB and simulated open squelch. The scan counter stayed at two. These readings used the actual body origins at the pin and destination, so the endpoint heights differed slightly from the synthetic offsets in the table. The fixture drove native menu values in Play. The rendered plot, compact, hidden, waiting and Off states were checked. See the live radio check below for the later peer measurements. Manual menu navigation remains unverified.

## Motion and load trials

These results supersede the earlier Hybrid estimates above. The baseline was `bd1a201`. The temporary test addon used the real path and receiver classes in embedded Play on Everon. Each route has 481 receiver positions one metre apart, with both antennas at sampled ground + 1.5 m, 46 MHz, 1 W, no additional conditions. Every route ran with 64, 128 and 256 interval caps for 11,544 evaluations per implementation. The physical receiver positions were calculated, without driving a character across the island.

For A–E, start with the stated eastward offset and vary receiver Z from −240 to +240 m relative to TX. For F–H, vary the eastward offset itself by −240 to +240 m. The first four routes use a 92 dB budget and the others 82 dB. Table values use the 128 cap. Start each route with fresh squelch.

| Route | TX X, Z | East offset | Earlier max step | Revised max step |
| --- | --- | ---: | ---: | ---: |
| A | 1600, 5400 | 5000 m | 1.47 | 0.01 |
| B | 4000, 8400 | 5000 m | 3.51 | 0.02 |
| C | 4500, 6000 | 2000 m | 3.20 | 0.29 |
| D | 5900, 4600 | 3500 m | 3.06 | 0.58 |
| E | 2200, 5400 | 1000 m | 1.53 | 1.05 |
| F | 3680, 7350 | 1200 m | 1.19 | 0.33 |
| G | 5890, 7100 | 1000 m | 3.83 | 0.21 |
| H | 6260, 4100 | 850 m | 1.51 | 1.15 |

At 128 intervals the earlier second-edge calculation produced seven steps above 3 dB and 23 above 1 dB in 3,840 adjacent pairs. The revised calculation produced zero above 3 dB and three above 1 dB. The 99th percentile fell from 0.588 to 0.346 dB. The largest 128 versus 256 discrepancy fell from 3.80 to 1.45 dB. The one-pass calculation matched a two-pass implementation on all exported Hybrid losses and gate decisions. It preserves the 5.57 dB twin-crest distinction without time filtering or movement lag.

The price is a change to some individual paths. Mean absolute difference was 0.82 dB, with 30 different gate states in 3,848 readings. On F the gate closed 20 m later, on G 10 m earlier. Both had one closure in each version. The earlier model’s discontinuities did not produce extra gate chatter in these particular runs. Deygout exceeded 3 dB on 122 steps. Single edge and Bullington had no steps above 1 dB but still miss the twin-crest distinction.

### Multiple senders

One virtual listener and up to 128 distinct transmitters. A golden-angle pattern distributed paths of roughly 0.5–4.7 km. Each moving batch shifted the listener 2 m and retuned all senders. The cached blocks held the listener fixed. Each run used 1,200 consecutive frame callbacks, two 100-frame blocks per condition in opposite orders. Excluded the first five and last frame per block to compare steady-state cost and the following interval. Times are measured with the millisecond system clock, so individual sub-millisecond results are quantized. Means below cover 188 frames per row.

| Paths updated that frame | Full profile mean | Full p95 | Full max | Without spread mean |
| --- | ---: | ---: | ---: | ---: |
| 4 | 0.23 ms | 1 ms | 1 ms | 0.20 ms |
| 16 | 1.03 ms | 1 ms | 2 ms | 0.81 ms |
| 64 | 4.14 ms | 5 ms | 5 ms | 3.17 ms |
| 128 | 8.22 ms | 9 ms | 10 ms | 6.43 ms |
| 128 cached | 0.22 ms | 1 ms | 1 ms | 0.22 ms |

Coverage now skips sorting terrain residuals when reflection is off. The profile retains the measurement. The active listener still tracks just one selected link. These tests isolate geometry and receiver cost and exclude audio routing, replication and UI. They are not a multiplayer capacity claim.

**Burst versus distributed refresh.** A separate 1,800-frame run used 20 cycles per strategy and link count. Each cycle refreshed every link once, either on one frame or as evenly as possible across 15 frames. The script recorded and the analysis checked each actual frame’s scan count. Both strategies skipped the optional terrain spread calculation. These are simulated update schedules. Fifteen frames is 250 ms only at 60 fps.

| Links | Scans per strategy | Peak jobs, burst / split | Peak ms, burst / split | Total ms, burst / split |
| ---: | ---: | ---: | ---: | ---: |
| 16 | 320 | 16 / 2 | 1 / 1 | 19 / 14 |
| 64 | 1,280 | 64 / 5 | 5 / 1 | 74 / 78 |
| 128 | 2,560 | 128 / 9 | 13 / 1 | 156 / 157 |

Favor a time-based refresh queue for any future multi-link listener. Prioritize a newly audible sender, distribute subsequent refreshes, and measure the age of the oldest queued geometry. Splitting work reduces peaks at the cost of stale samples. Current diagnostics do not add a per-player queue or scan all players.

### Receiver cover evidence

The stock FarmHouse_E_1L01, LAV-25 and open M151A2 were temporarily spawned in the isolated test world. The farmhouse was elevated to separate interior geometry from terrain. Three passes compared the native audio callback with a 14 m upward trace. The two perpendicular 25-point lines were sampled at 1.6 m above the house origin. The upper control line was at 10 m. Positions include repeated points and boundaries.

| Sample | Readings | Overhead hits | Nonzero native interior |
| --- | ---: | ---: | ---: |
| Two farmhouse lines | 150 | 87 | 75 |
| Above roof | 75 | 0 | 0 |
| LAV seats | 27 | 27 | 0 |
| 8 m beside seats | 27 | 0 | 0 |

All 279 callbacks returned. A roof and an acoustic room describe different things. Neither measures radio absorption. In Play the same held farmhouse path showed +1.40 dB with Auto RX and +15.40 dB with obstruction disabled. The M151A2 passenger seat received no cabin penalty, the LAV seat received 8 dB and dismount cleared it. An unavailable held receiver produced no snapshot row. Comparing the full grid with Auto RX and None changed zero cells, with 344 out of 624 virtual receivers reaching +3 dB in both cases. The local link's header did change, as intended.

### Live radio check on Everon

In an isolated local test, two clients carried matched radios. The receiver stayed at X 1600, Z 5400. The transmitter moved east. A silent control sent scripted messages. Then seven 850 ms microphone pulses used the same route and tuning. The transmitter reported successful release after every pulse. The server logged the stock offline backend identity error at join. Both local players spawned and completed the route. No audio was saved.

| Measured m | MHz | Radio range m | Scripted and live Q | Radio callbacks | Hybrid Q | Margin dB |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 101 | 46 | 1300 | 0.994 | 47 | 1.000 | +29.56 |
| 658 | 38 | 1300 | 0.744 | 49 | 0.480 | +8.64 |
| 658 | 54 | 1300 | 0.744 | 48 | 0.250 | +4.49 |
| 1003 | 46 | 1300 | 0.405 | 48 | 0.000 | −2.77 |
| 1254 | 46 | 1300 | 0.070 | 49 | No body | — |
| 1354 | 46 | 1300 | No delivery | 0 | — | — |
| 3100 | 46 | 5000 | 0.616 | 48 | No body | — |

The last row used an explicit test range override. All six delivered links matched scripted Q at the precision logged. The two frequencies on the same path differed by 4.15 dB in Hybrid but had identical native Q. These are default 82 dB predictions on one route. The closed prediction at 1 km is a reason to listen before enabling any additional gate. The lack of a sender body on this route is not a fixed distance cutoff.

The independent callback counter matched all 289 radio callbacks in the 24 exported rows. It also counted one direct callback, excluded from the table. The recorder paired 192 radio callbacks and kept 97 without geometry. For the four paired transmissions, first callback to first diagnostic tick took 18, 133, 184 and 51 ms respectively. These counts depend on frame cadence and disclose neither packet loss nor speech intelligibility. No extra terrain scans were needed in the interleaved synthetic test. That test also exercised a 120-row wrap and 18 links in one tick, of which 16 were retained.

### Repeat the check in Workbench

Use **World Editor → Game → Play Game Options → Server localhost**. Start Play, then launch one client with **Peer Tool** and leave the listener in Workbench. The diagnostic client here already defined `ENABLE_DIAG`. An explicitly added script define produced a source mismatch during the first connection attempt. The client joined with its default script settings. Keep validation on and match both addon lists. Check the actual player count before tuning radios.

With the same route at 54 MHz and 657.63 m, the Peer Tool sender keyed for 0.85 s. Workbench showed 54 eligible callbacks in four rows (16, 18, 17, 3). All four exported the same native Q of 0.744094 and Hybrid clarity of 0.249649 at +4.49 dB. The first row took 234 ms to reach the panel. Keep this delay separate from audio latency. The 4 Hz display is too slow to gate the start of a syllable. For a future listening test, measure a new speaker immediately and queue refreshes after that.

### Independent sound events

In a separate Workbench test two simultaneous local events used the same stock breath sample, the base VoN quality signal and independent output meters. Ten pairs ran with both markers at 100% except the last two mute controls. Each mean covers 42 meter samples. With both channels clear, both averaged 0.0375. At Q 0.25 one averaged 0.0596 and the other 0.0382. Swapping the weak input gave 0.0384 and 0.0594. Q 0 still averaged 0.0774. Setting either player gain to zero silenced just that output.

Quality changes the noise and filtering as well as level. Never use Q 0 as a mute, infer clarity from meter strength or multiply two distance fades blindly. This calibration graph establishes separate local event inputs only. It does not demonstrate a supported per-stream quality setter for live VoN. Keep native reception unchanged where the body is unavailable.

### Workbench listener with two simultaneous peers

Two local Peer Tool clients keyed at 54 MHz for 850 ms, with the listener in Workbench at X 1600, Z 5400 on Everon. Both reported release. Each contributed 48 eligible callbacks, with both present in four consecutive Reception windows. The ordinary profile followed the most recent caller and paired only 48 of the 96 callbacks. The Listening test captured both starts, with no queue drops. Neither the new panel nor the test samples affect remote listeners.

| Link | Path loss | Native Q | Raw A / B | Preview A / B | First wait | Ordinary tick |
| --- | ---: | ---: | --- | --- | ---: | ---: |
| 657.63 m | 77.51 dB | 0.744 | 0.250 / 0.805 | 0.250 / 0.744 | 4.08 ms | 213.02 ms |
| 101.09 m | 53.92 dB | 0.994 | 1 / 1 | 0.994 / 0.994 | 7.06 ms | 213.02 ms |

This earlier run grouped starts by sender and frequency with a 1.5 s gap. The receiver lab revision also checks the dial and splits starts after 150 ms. It does no terrain work in the voice callback. Processing is FIFO with one additional path per listener frame and at most 16 pending starts. Ticks still refresh the normal link independently. This bounds new work but a long queue can be slower than the next tick. A synthetic same-frame burst of 18 unresolved senders retained 16, reported two skipped and took about 60 ms to reach the last one. The next tick took only 10 ms in that burst. A separate 48-start sequence retained the last 32. These are single-machine script timings. The elapsed scan cost rounded below 1 ms for both real links. The first wait excludes network latency, sound startup and the frame on which the table repaints.

The local reference event produced peak readings of 0.0955, 0.1338, 0.1338 and 0.1509 for A, B, Native and Clear on the longer link. The meter remained active while `IsSoundPlayed` returned false, including after two seconds. Both sources are finite and the preview releases its handle at 2.5 s at the latest during normal updates. A separate held path with 8 dB cover gave +0.61 dB and silence for A, +10.61 dB and Q 0.589 for B. Early preference entry was rejected. Scripted preferences tested data flow only. There are no human listening scores yet.

### Budget replay and interference

On 16 eastward paths with 181 channels each, comparing both margins from one profile matched independent receiver evaluations in all 17,376 cases across six rival and duplex settings. In the 2,896 quiet cases, raising the budget opened 154 additional links. This checks consistency of the implementation. It does not calibrate receivers against physical radios.

Replay of the revised routes E–H used 1,924 measured Hybrid losses at 46 MHz with 128 as the interval cap. Distance was recovered from the free-space term. The direct handheld approximation excluded 150 positions beyond 1,300 m. Each remaining position made a fresh gate decision with the native quality ceiling.

| Budget | Closed | Open with lower quality | Unchanged at native ceiling |
| ---: | ---: | ---: | ---: |
| 82 | 382 | 340 | 1,052 |
| 84 | 280 | 85 | 1,409 |
| 86 | 168 | 70 | 1,536 |
| 92 | 0 | 0 | 1,774 |

These results depend on terrain and native range. At 92 dB this set loses all added terrain response. At 82 dB the response is concentrated near the range boundary. Keep both as listening controls. Next compare a gradual terrain penalty on otherwise usable links with an intermediate budget before selecting a default.

[ACRE2's signal interface](https://github.com/IDI-Systems/acre2/blob/master/docs/wiki/frameworks/custom-signal-processing.md) separates signal percentage from received power. Its [PRC-152 receiver](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc152/radio/fnc_handleMultipleTransmissions.sqf) ranks transmissions, reduces the strongest by competing signals and applies radio-specific squelch. A sensitivity experiment on the simultaneous pair illustrates why the choice of scale matters. With our normalized clarity as input, subtracting the weak signal leaves 0.750 at 82 dB and only 0.195 at 92 dB. Applying the existing 6 dB carrier advantage rule to the same 23.59 dB power gap leaves 0.977 in both cases. These are simplified offline comparisons, before the native ceiling. Neither rule takes control of live speech.

### Receiver lab measurements

The aim is useful terrain feedback before the native range limit, an understandable collision rule and weak speech that loses words. All results below are local experiments.

| Fresh setting | Closed | Open more than 0.05 below native Q | Largest adjacent change |
| --- | ---: | ---: | ---: |
| Previous 82 dB | 382 | 165 | 0.1685 |
| Gradual 82 dB | 252 | 950 | 0.0354 |
| Gradual 86 dB | 131 | 848 | 0.0355 |
| Gradual 92 dB | 48 | 196 | 0.0359 |

Same 1,774 in-range positions on E–H, with 1,770 adjacent one-metre steps. The middle column is a subset of open positions. The gradual 86 dB curve is a useful first listening test. It spreads the fade over more of the route, which can also make edge traffic harder to hear for longer. At 92 dB the earlier fresh gate changed no in-range samples. This replay uses a range approximation. It cannot measure how often players would miss calls.

Replaying the earlier 54 MHz near/far observations with a synthetic 90 ms overlap gave a 23.59 dB lead. The 86 dB near preview was 0.994 solo, 0.977 with the strict gate, 0.508 with quality subtraction and 0.994 with capture. Compare this to the held 46 MHz test link at 251 m. With a +6 dB synthetic lead the solo result was 1.000, the strict and subtraction rules closed and capture gave 0.500. Try capture first. Subtraction can punish a strong voice even at a very large power advantage. Compare both voices to assess how much information is lost when neither wins.

In Workbench, 48,960 receiver checks covered idle and keyed operation, all five rules, both speech settings, rival inputs and margin sweeps. The previous 17,376 A/B comparisons also passed. A controlled fixture used two real local dials and synthetic callbacks. It excluded mismatched frequency, other dial, missing body, settings, cover, terrain cap and a transmission inside a 1.17 s pause. No microphone was used for these tests.

| Measured start workload | Mean per link | Range of batch means |
| --- | ---: | ---: |
| 660 m, 66 segments | 32 µs | 28–33 µs |
| 2,600 m, 64 segments | 33 µs | 28–39 µs |
| 2,600 m, 128 segments | 57 µs | 50–61 µs |
| 2,600 m, 256 segments | 104 µs | 100–111 µs |

Seven batches of 180 uncached paths per row in embedded Play. Each iteration included ground positions, path sampling, analysis, tuning, trial comparison and one receiver decision. The timer resolves whole milliseconds per batch. No rendering, network, player lookup or audio cost is included. Retain 128 as the general cap pending a larger test. At one start per frame, a simultaneous batch of 16 needs roughly 250–267 ms for the last start at 60 Hz, or 500–533 ms at 30 Hz. This is a queue estimate. A single diagnostic start per frame is unsuitable for deciding whether to play the first syllable of a busy live channel.

### Speech measurements

Workbench rendered stock English AI phrases at Q 1.00, 0.75, 0.50, 0.25, 0.10, 0.02 and zero. Repeated 0.25, 0.75 and 1.00 served as controls. Windows [process loopback](https://learn.microsoft.com/en-us/windows/win32/api/audioclientactivationparams/ne-audioclientactivationparams-process_loopback_mode) captured Workbench output only. In-world ambience remains in the measurement. The 44.1 kHz stereo recordings reported no discontinuities. Aligning the mono mix against each stock PCM file with band-limited cross-correlation gave the following first-pass results.

| Quality | Previous phrase 1 | Lab phrase 1 | Lab phrase 2 |
| --- | ---: | ---: | ---: |
| 1.00 | 0.799 | 0.874 | 0.841 |
| 0.50 | 0.776 | 0.779 | 0.780 |
| 0.25 | 0.747 | 0.745 | 0.724 |
| 0.10 | 0.699 | 0.545 | 0.544 |
| 0 | 0.659 | Closed | Closed |

These are [STOI](https://github.com/mpariente/pystoi) scores against the unprocessed phrase. Short utterances, varying ambience and different talker levels limit them to exploratory comparisons. They do not report the percentage of words understood. Closed or poorly aligned events have no score. The earlier control used the raw native-quality preview, which remains audible at Q zero. Its A/B gates already skip playback on closure. The receiver lab closed both 0.02 and zero.

At full quality, the old and new first phrases measured −55.80 and −55.62 dBFS RMS. A second phrase initially measured −49.65 dBFS. A 0.47 input trim ahead of the clipper brought it to −55.38 dBFS. At Q 0.10 the first phrase went from −66.36 to −74.25 dBFS. The lower speech level and ambient noise both contribute to the drop in readability. Compare with Full level before deciding how much low-quality masking to keep.

For a human check, use unfamiliar short calls and have listeners write down call sign, grid and action before seeing the text. Randomize condition order. Compare intelligibility with preference. Capture the same link and swap the two speakers in a collision. Use the Peer Tool with Workbench as the receiver for live inputs. Playback is always a local reference phrase, so a human sender tests native delivery and the predictions only.

### Limits and next tests

The local link is tracked at up to 4 Hz. A one-metre horizontal movement or a segment limit change triggers a terrain scan. Height changes over 0.1 m rebuild geometry from cached terrain. Retuning reuses both. With a 39 m step at 5 km, narrow ridges can be missed. Conversely, a small dip in a broad slope can count as a second crest. On the earlier 5 km look-ahead example the revised model found an extra 3.3 dB shoulder. Profile markers are sampled locations, not a reconstructed wave path.

1. Collect listener choices on held clear, ridge and covered paths. Alternate which sample plays first. Separate clarity, willingness to accept a closure and ease of understanding the words.
2. Repeat with more closely matched senders and a real relay. Test power-based capture against both voices remaining audible. Verify separate live speaker control upstream of the shared bus before enabling effects. Preserve native reach and leave missing-body traffic alone.
3. Test material-specific differences, moving vehicles, windows and doors before changing any default. Auto RX ignores individual walls, vehicle materials, foliage and transmitter cover. It does not attempt to detect a rack’s external antenna. Keep reflection optional. No curvature or weather model is active.
4. Repeat start latency and frame-time measurements at lower frame rates with more speakers. Check the age of the oldest queued link before setting a general work budget.
