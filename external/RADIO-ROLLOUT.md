# Stock radio rollout

Use this checklist to take Slider from the research branch into a match. [Architecture](RADIO-ARCHITECTURE.md) owns the design and the separate performance and realism grades. [Routing](VOICE-ROUTING.md#base-game-equipment) lists the exact vehicle installations. [Experiments](RADIO-EXPERIMENTS.md) records what was measured.

## RT-1523F prototype

The HMMWV, M151A2 ASIP and standalone handset rack carry the same [removable ASIP](RT1523.md) inventory item. Removing it disconnects the rack. Keep the game independent of the editor tests and artwork repository.

- [x] Check native cargo movement, dedicated carrier transfer and a fixed endpoint with two players. See [device results](RADIO-EXPERIMENTS.md#rt-1523f-device-prototype).
- [x] Verify the mounted screen inside, outside and on return from Lean in, including a passive observer and a distant observer.
- [x] Check model 8 and code 15 on the integrated Dev checkout. [Release checks](RADIO-EXPERIMENTS.md#release-checks) cover all 16 wire codes, receiver gates and both clients on a removable ASIP. Live microphone checks remain below.
- [ ] Verify actual transmission, reception, monitoring and squelch on the merged build. Measure a busy vehicle pool and confirm the camera feel with human mouse and controller input before release.

**Release status, 1 January 2027.** Use the [player and server checklist](RELEASE-PLAYTEST.md) for a controlled match. Hold public release until live voice, access and populated-server checks pass on the packaged build. Use the same build on the host and every client. Slider requires only Reforger.

## Implemented features

| Area | What is in this build |
| --- | --- |
| [Stock radios](RADIO-HARDWARE.md) | PRC-68, PRC-77, R-148, R-107M and RF-10 families, carried and deployed sets, and existing vehicle installations. Equipment supplies power, sensitivity, squelch, antenna, mounting and voice characteristics. No new player inventory. |
| [Signal propagation](RADIO-PHYSICS.md) | Frequency, distance, antenna height and orientation, posture, terrain diffraction over up to three ridges, ground and reflected paths, Earth curvature, water, vegetation, towns, buildings and hulls. Movement updates the path during transmission. Weather, lightning, noise and fading affect reception. Native delivery defaults to map coverage and stays separate from calculated quality. |
| [Interference and duplex](RADIO-PHYSICS.md#multiple-transmitters) | Half duplex per physical set, a single transmit owner on a shared rack, independent second set and wired intercom. Competing signals use relative power, FM capture, close ties, anonymous interference and nearby off-channel crowding. Full duplex is optional and requires native packets. |
| [Voice processing](RADIO-VOICE.md) | Radio-specific microphone filtering, compression, modulation and receiver response, distortion, breakup, hiss, interference and squelch. Stock sets use analog FM. Digital voice is available for experiments. |
| [Vehicle installations](VEHICLE-INTERCOM.md) | Automatic crew hookup, manual passenger access, station selectors, shared amplifier, LS-671, exterior Humvee handset and vehicle-specific rack profiles. |
| [Public speakers](VOICE-ROUTING.md#radio-loudspeakers) | A listener without a radio can hear a nearby portable, dropped radio, panel or supported intercom speaker. Portable speakers start private. A physical panel follows its switch. Position, distance, occlusion, tuning and public level matter. |
| [Background sounds](VOICE-ROUTING.md#radio-and-nearby-events) | Bounded radio event relay while keyed, including speech pauses. Vehicle engines and movement, shots, explosions, impacts and destruction pass through the receiving mix. |
| [Player controls](VOICE-ROUTING.md#player-controls) | Seven direct speech levels, numeric tuning, faction and squad frequency cycling, per-dial level and ear, key bindings, gamepad controls, voice indicators, level HUD and selectable PTT and ear cues. |
| [Listener mix](VOICE-ROUTING.md#listener-volume) | Direct, radio and spectator masters, voice boost, per-player levels with typed overrides, saved preferences and native mute. Spectator 100% uses the former 60% playback level. Babel and mode-provided spectator channels are opt-in. |
| [Server policy](VOICE-ROUTING.md#server-feature-switches) | Replicated reception policy, permissions, delivery cap, terrain detail, relay budget and optional assists. Full terrain and cabin loss, fading, reflection, interference and crowding are on. Full duplex, squelch assist, Babel and optional third-party vehicle matching start off. |
| [Live performance](RADIO-PROPAGATION.md#live-server-benchmark) | The host saves server and listener performance windows automatically. Frame spikes, receiver, callbacks, dispatch, queue, hardware limits, speakers, relays, listener coverage and connection samples can be compared after the match. |
| [Developer diagnostics](RADIO-PROPAGATION.md#signal-readout) | Manual signal display, path lines, capture and hardware panels, prediction and coverage comparisons, audio previews, histories and detailed exports. They start inactive. Normal player indicators stay available. |

## Before the first match

- [x] [Verify startup](RADIO-EXPERIMENTS.md#release-defaults) with an older profile, including a previously enabled readout. Confirm silent diagnostics and both recorder formats. Keep test scripts and recordings outside the addon.
- [ ] Inspect the deployment host’s `$profile:VoiceSliderServer.json`. New profiles and older files that omit `RadioBenchmarkSeconds` use 10 seconds. A saved `0` still opts out. If needed, set the value to `10` and restart the mission. Leave personal profiles alone.
- [ ] Confirm the announced host policy and first writes in the server console. After two occupied intervals check `RadioServerV8.csv`, `RadioClientsV4.csv` and `DirectVoiceV1.csv` in both host destinations. Check acoustic passes for living listeners when enabled. Compare `session_utc`, player coverage and rejected reports with the [session report](Measure-SliderSession.ps1). Rotate all three files together. Limit access to session-local player numbers.
- [ ] On a clean installation check a stock M1025 for its station and mounted set. A loose source checkout needs the matching resource database. [The comparison](RADIO-EXPERIMENTS.md#release-checks) found no radio station when that file was omitted.
- [ ] Start with two speaking players and an independent listener. Check a clean call, then interrupt and reverse the leader. Include a listener outside body replication. Test native mute, different keys, one half-duplex set and an independent second set before opening the exercise to everyone.

**Highest risks.** Overlapping distant voices share a return. Individual attenuation can fail or a locally blocked voice can come through. Use native mute to block a player. The [new scheduler](RADIO-EXPERIMENTS.md#first-reports-and-crowded-receivers) prioritizes first reports. Check the live bandwidth and first words when several nets key up together. The earlier 15 ms peer outlier at 32 senders remains open.

A checked item covers only the scope written on that line. A template can be a parent or a livery. A scripted radio message can verify delivery without exercising voice encoding.

## 1. Fit the game’s equipment

- [x] Keep the dependency on Reforger alone. Use the existing PRC-68, PRC-77, R-148, R-107M and RF-10 families, including the FIA and COK paths. Reuse the existing hidden rack and wired endpoints. Crew endpoints stay out of ordinary loadouts.
- [x] Trace the stock vehicle parents, variants and exclusions. Match the override GUIDs and paths. Check that the covered military vehicles inherit a station, ordinary cargo trucks and civilian variants stay excluded and command variants retain both sets.
- [x] Use one US or eastern dial in ordinary light vehicles, BTR and BRDM. Keep armed M1025, LAV and military helicopters on dual-watch controls. Preserve two independent transmitters on each command truck.
- [x] Apply the host delivery ceiling consistently to carried, deployable and installed sets. Default to map coverage. Keep campaign base stations and short wired circuits separate. Honor a shorter positive custom rack ceiling.
- [x] Check 85 resolved cases in Play with 68 equipped vehicle variants, nine intentionally excluded vehicles and eight portable paths. [Equipment evidence](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load) lists three additional paths with static checks only.
- [x] Verify automatic crew connection, manual passenger entry, BTR driver and gunner routing, commander permissions and speaker state. See [crew station checks](RADIO-EXPERIMENTS.md#vehicle-crew-stations-and-door-pickup) for revision boundaries.
- [ ] Check the remaining variant-specific seats, actual access points and antenna heights. Confirm transfers, cargo isolation, commander, gunner, permitted passenger, exterior user, unauthorized user and late joiner.
- [ ] Exercise each physical Humvee opening, the LAV station handset and confirmed rack handsets with two players after the last art and physics revision. Attempt a second grab, shut a door, walk past the limit, die, disconnect, respawn and rejoin. Check for duplicate receivers, orphan leads and held keys. Reject a generic armor-door telephone.
- [ ] Power off, deplete batteries, repair, destroy and replace a vehicle. Recheck the shared switch, tuning, output, panel and transmit lock. A crew member’s handheld remains independent.

## 2. Follow a call end to end

- [ ] Check carried versus rack antenna, handheld position inside each hull, open hatch, standing, crouching and prone, building entry, trees, ridges, a plank edge, low coastal paths, water and aircraft altitude. Repeat while walking, driving and flying through the same threshold during one press. Keep the operators above water.
- [ ] Confirm that movement updates path quality without retuning. Check first syllable, full and weak signals, gate opening and closing, release during static and immediate re-key. Compare native packet quality, modeled power and audible output at a fixed path while changing only the delivery limit.
- [ ] Exercise half duplex and the server’s full-duplex option. Compete on the same physical transmitter, then the other set and the intercom. One owner may transmit per set. A second independent set can receive. Full duplex cannot recover packets the engine never delivered.
- [ ] Overlap two distinct authorized voices at equal power and then swap the leader. Test offset channels, a different key, mixed dials, absent remote bodies, stale reports and a late retune. A competing foreign transmission can affect reception without giving the listener its speech.
- [ ] Listen to the hardware voice chain on each stock family. Check voice level, distortion, FM noise, breakup and fading, lightning, tone and release timing. Verify the digital test option separately. No new digital stock set.
- [ ] Check a dropped radio and a vehicle panel with a listener carrying no radio. Include private headset level, public volume, ear assignment, self-return, occlusion, retunes, two nearby speakers and a full pool. Check background engine and combat returns while keyed, including voice silence.
- [ ] Regression-test direct speech, native mute, personal gain, ear routing, language restrictions, speaking levels, indicators, spectator isolation and wired crew in the standalone build and the deployment stack. Keep unrelated game modes independent of Lobby.

## 3. Decide who owns each setting

| Owner | Controls | Check |
| --- | --- | --- |
| Server | Transmission range ceiling, receiver path detail, terrain loss, cabin and fading realism, squelch assist, reflection, interference, crowding, duplex | Two peers with different old preferences must use the same policy, including after joining late. |
| Server | Rack, intercom, exterior cable, speaker availability, equipment and background event budgets, optional third-party matching, Babel and permitted controls | Reject an unauthorized request at the owner. UI visibility alone never grants access. |
| Physical set | Tuning, power, output steps, antenna, decoder and panel switch/level | Operators see the same state. Changing an ear or headset level leaves it unchanged. |
| Listener | Allowed local levels, ear, confirmation tones and display preferences | A personal setting cannot open a closed link, change the sampled terrain, select a clearer decoder or cancel another user’s transmission. |
| Workbench | A/B models, path lines, signal diagnostics and bypass | Laboratory overrides stay out of ordinary retail reception. Run performance comparisons with no listening preview active. |

Use [server controls](VOICE-ROUTING.md#server-feature-switches) and [the recorder](RADIO-PROPAGATION.md#live-server-benchmark). Start with the realistic defaults. Change one setting at a time only when a measured bottleneck warrants it. No local performance preset changes which calls get through.

## 4. Prove cost and delivery together

- [x] Compare [shared antenna and distinct path bursts](RADIO-EXPERIMENTS.md#31-december-script-cost-and-delivery) on Everon, then verify ownership and release on a separate two-client server. Compare listener and terminal decisions while changing controls in Workbench.
- [x] Verify [receiver service](RADIO-EXPERIMENTS.md#receiver-service-and-reflection-checks) during consecutive reflection checks, including policy changes and movement. Compare [same-antenna and distinct-path bursts](RADIO-EXPERIMENTS.md#simultaneous-transmissions-and-reception) and [expired and replaced reports](RADIO-EXPERIMENTS.md#anonymous-interference-deadlines) against frozen calculations.
- [ ] Repeat on the deployment server with real owners. Count fresh solves and recipient attempts separately, including grouped and interleaved crews. Record bytes, expiry, cancellations, drops and time to first usable result at 20, 30 and 60 Hz. Compare with the [two-owner packet measurements](RADIO-EXPERIMENTS.md#two-owner-bandwidth). Check for stale receiver paths and audible changes. Slow servers, simultaneous keying and sustained script cost still need performance sign-off.

- [x] Compare [silent transport](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load) with and without Slider. Match executable, helper, world, three listeners, radios, dry positions, screen sizes and profiler mode. Warm up for 60 seconds and reverse the load order. Test scripted receiver work and real speech separately.
- [x] Replay 0, 1, 4, 8 and 16 same-channel senders at three listeners. Check offered and processed counts, callback and mixer time, fallback, time to acquire all paths, and frame tails. Also replay a single voice with anonymous interference.
- [x] Recheck the [previously failing 17-caller block](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load) with independent offer and receiver counts on all three listeners. Confirm every route reaches capture and the idle block clears.
- [x] Profile 0–48 synthetic callers with synchronized and staggered inputs in both orders. See [timings and limits](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load).
- [ ] Investigate the 15 ms update at 32 senders, slow acquisition of a new collision and overdue refreshes. Validate the first word and the previously active links together.
- [x] Reproduce the old per-listener limit with 48 powered stock sets. Separate silent radio delivery, hardware admission and simulated receiver callbacks.
- [ ] Run the final start-credit and refresh policy with Peer Tool and on the deployment server. Leave `RadioHardwareReportsPerSecond` at 48 first. Compare first reports attempted and refused, repeat pacing, actual bytes, and time to first intelligible word. Include multiple dials, a 16-to-48 late burst, a missing position and a moving sender. Test routine one- and two-caller exchanges first.
- [x] Decode the host and two-peer CSV windows and check delivery of all three host path-detail settings.
- [x] Compare the same receiver workload with the [recorder off and on](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load). Validate the final partial server window, per-player coverage, remote connection samples, same-frame peak breakdowns and no rejected reports.
- [ ] Repeat with two real transmitters and a third listener, then a representative full server. Include idle, normal traffic, a busy command net, many enemy listeners, a convoy with panels, a helicopter, late joins, low frame rate and packet loss. Capture server and client frame distributions, audio thread, bandwidth, delivery delay, speech dropouts and first-word loss. Measure native costs outside the script recorder.
- [ ] Use the [existing working budget](RADIO-EXPERIMENTS.md#whole-frame-cost-against-no-mod) of 0.25 ms average and 2 ms peak radio script work per frame as a review threshold. Investigate recurring misses, hitches, stale or dropped work, or a changed hearing result even if average time looks good. Never count dropped or bypassed calls as an optimization.

## 5. Release and rollback

- [ ] Compare the same build with and without the deployment stack. Verify join, late join, reconnect and mission change, stock channels, bindings and accessibility on representative machines. Never load Workshop and Dev Slider together.
- [ ] Check the built package for the correct addon ID, dependency list and stock prefab references. Keep the [tone sources and notices](../sounds/VON/RadioTones/NOTICE.txt) with the audio. Exclude audit projects, temporary worlds and player data. Confirm a clean install and rollback on both sides.
- [ ] Archive test results with build, map, hardware, settings and client count. Restore test-only settings and remove private fixtures. Exclude logs, recordings and generated databases from the change. Verify clean script and resource diagnostics relative to the control.
- [ ] Review explicit overrides in existing host profiles. A missing key receives the new default. Back up the previous addon revision and settings before a limited playtest. Stop on unauthorized audio, missing routine calls, unbounded jobs, repeated hitches or unacceptable traffic. Restore the previous matching client/server build and policy if needed. Re-test before a wider deployment.
