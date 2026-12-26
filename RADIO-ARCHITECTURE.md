# Radio simulation architecture

**Goal** — Make terrain, equipment and motion produce believable changes in intelligibility during a call. Use one propagation model, an equipment profile per radio and a few shared voice profiles.

This page tracks handheld and vehicle rack voice on `research/radio-propagation`. See [how a call reaches the listener](RADIO-PHYSICS.md) for the power budget, duplex policy and capture. See [radio propagation](RADIO-PROPAGATION.md) for current behavior and diagnostics, and [radio experiments](RADIO-EXPERIMENTS.md) for measurements. [Voice routing](VOICE-ROUTING.md) covers listener controls, direct speech, intercom, spectators and Babel.

## Follow one call

Reforger controls delivery. [Slider](scripts/game/GRAY_VoiceSlider.c) identifies each delivered link by sender, receiving transceiver and frequency. The gameplay model records native quality for comparison only. Delivery radius must never enter the signal calculation. [Hardware reports](RADIO-PROPAGATION.md#distant-listeners) include a server-sampled position and velocity. The listener prefers the replicated body, predicts only when it is missing and computes both paths locally.

| Stage | Responsibility |
| --- | --- |
| Transmitter | The server validates radio access and samples equipment, antenna pose, cover and motion once per report. Only eligible receiving controllers get the snapshot. |
| Propagation | Estimate loss in dB between antennas. Update during movement without retuning. |
| Receiver | Subtract losses from transmit power. Compare received dBm with sensitivity, squelch and competing signals. |
| Voice | Translate receiver state into speech, hiss, distortion and gate timing. Speaker EQ must leave reach unchanged. |

## Test status

**Performance** checks CPU, network and latency budgets. **Realism** compares behavior with physics, [ACRE2](https://acre2.idi-systems.com/wiki/user/basic-concepts) or listening tests. Grade them independently.

**Pass** means the named check met its target. **Fail** means a measured or calculated case missed it. **Open** means evidence or a target is missing. A pass applies only to the stated test. Full multiplayer performance and audible realism remain open.

### 1. Signal propagation

The [field calculation](scripts/game/Radio/GRAY_RadioField.c) combines frequency-dependent free-space loss, ground wave, height, posture, terrain, woods, towns and cover. **[Three ridges](RADIO-PROPAGATION.md#site-propagation-model)** is the default for replicated and predicted paths. Site and Original Hybrid remain selectable in Workbench. Cache terrain and charge each loss once.

| Feature | Performance | Realism |
| --- | --- | --- |
| [Terrain and antenna height](RADIO-EXPERIMENTS.md#terrain-measurements-and-wave-checks) | **Pass** — [Stationary reuse](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch) and the [paired timing replay](RADIO-EXPERIMENTS.md#moving-radios-and-water). **Open** — Retunes cost an extra 3.74 µs. | **Open** — Mean absolute error fell from 12.51 to 8.24 dB over 249 observations. **Fail** — The [low antenna comparison](RADIO-EXPERIMENTS.md#terminal-exposure) underestimates the measured height gain. |
| [Moving links and water](RADIO-EXPERIMENTS.md#moving-radios-and-water) | **Pass** — 1 cm antenna depth changes reused the profile. **Open** — Measure network load with many moving stations. | **Open** — The 95th percentile remote error was 0.269 dB across ordinary routes. **Fail** — Sharp cliffs, delayed low antennas at the waterline and a ship study still disagree. |
| [High ground, woods and towns](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) | **Pass** — [Single-pass Site](RADIO-EXPERIMENTS.md#single-pass-site-model) takes 53 µs against 46 µs for Hybrid, with no accuracy loss on 700 links. | **Open** — Terrain follows ITU-R P.1812 within about 3 dB on average. Woods are extrapolated below 105.9 MHz. Town loss matches [real roof heights](RADIO-EXPERIMENTS.md#towns-and-rooms) on Everon. |
| [Mountains and gullies](RADIO-EXPERIMENTS.md#three-ridges) | **Pass** — The earlier comparison measured about 18 µs extra per new Everon path with no extra terrain reads. | **Open** — Wrong gate decisions against the simulation fell from 19.8% to 8.4% on Everon and 6.3% to 3.7% on Kunar. [Short hills](RADIO-EXPERIMENTS.md#short-hills) were too harsh and are corrected: wrongly silent paths fell from 35 to 15 of 263. [Steep ground](RADIO-EXPERIMENTS.md#steep-ground) then cut them from 55 to 24 of 872, while wrongly heard ones rose from 23 to 50. Check by ear. |
| [Weather, lightning and curvature](RADIO-EXPERIMENTS.md#weather-and-lightning) | **Open** — On by default. Not timed yet. | **Open** — Curvature matches ITU-R P.526. Lightning strength follows a 48 MHz survey. Wet woods, night air and rain static are guesses. No listening test yet. |
| [Signal flutter](RADIO-PROPAGATION.md#signal-flutter) | **Pass** — [5,000 moving samples](RADIO-EXPERIMENTS.md#flutter-depth-and-speech-quality) took 12–13 ms in Gameplay and 11–13 ms at full depth. | **Open** — Gameplay limits the ripple to ±0.5 dB. Across 25 set pairs the largest measured drop was 0.069. Check moving speech by ear. |
| [Bounces and noise](RADIO-EXPERIMENTS.md#realism-prototypes) | **Pass** — [Sixty searches](RADIO-EXPERIMENTS.md#radio-optimization-follow-up) kept the same reflection results. Four moving links with mountain bounces averaged 0.75 ms per tick in the first replay. Keep this effect opt-in. | **Open** — Several strengths are estimates. No listening test yet. |
| [Modded maps](RADIO-EXPERIMENTS.md#modded-maps) | **Pass** — The [forced fallback replay](RADIO-EXPERIMENTS.md#radio-performance-audit) respected the 12-point slice and cache limits. Completed cover required no new terrain scan. | **Open** — Repeat on Chernarus and Arghandab with normal client streaming. The 14-map study predates the client-only survey. |
| [Buildings and vehicles](RADIO-EXPERIMENTS.md#canopy-height) | **Open** — Measure the cost of probes during transitions. | **Open** — Two doorway walks agreed within 1.83 dB of a denser ray set. [Six hulls](RADIO-EXPERIMENTS.md#moving-radios-and-water) confirmed the new seated height. Real wall and hull attenuation remains provisional. |

### 2A. Radio hardware and reception

[Radio hardware](RADIO-HARDWARE.md) belongs to the physical set. Both dials share a selection. The server applies the prefab’s power steps, matched antenna choices and optional spares. Reports carry exact milliwatts, the antenna and an existing receiver ID. Unrecognized sets keep the 1 W reference. [Racks](RADIO-HARDWARE.md#installed-radios) use one installation per vehicle and skip their own roof penalty. [Crew circuits](RADIO-HARDWARE.md#intercom) use the station key, seat and headset state. They bypass the RF calculation.

**Scope** — Keep sensitivity, deviation, bandwidth and squelch with the electronics. Use one gain curve or length estimate per terminal and a bounded elevation correction on clear vertical links. Reuse terrain and cabin samples. Keep audio equipment local to the receiver. An installed antenna or ground cable replaces the whip. Physical inventory, battery consumption, connector adapters, full radiation patterns and aircraft bank remain outside this model.

| Feature | Performance | Realism |
| --- | --- | --- |
| [Transmitter power](scripts/game/Radio/GRAY_RadioHardware.c) and [identity](scripts/game/Radio/GRAY_RadioIdentity.c) | **Open** — Measure report traffic per listener during retunes and equipment swaps. | **Pass** — At fixed geometry, 1 → 3.5 W and 1 → 5 W produced the expected [5.44 and 6.99 dB gains](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch). |
| [Power and antenna swaps](RADIO-EXPERIMENTS.md#installed-hardware-and-crew-circuits) | **Pass** — Three groups of 1,000 changes took 6–7 ms each with no extra terrain reads. | **Pass** — Two controllers agreed on power and antenna changes. The mast rejected incompatible feeds and preserved the carried whip. **Open** — Field calibration of the PRC-77 and RF-10 proxies. |
| [Custom whips and FM presets](RADIO-EXPERIMENTS.md#installed-hardware-and-crew-circuits) | **Pass** — 50,000 evaluations took a median of 12 ms at fixed tuning and 14 ms while retuning. | **Pass** — Saved two-dial kit, signed gain, tuning sweep and round trips. **Open** — A measured pattern for each installation. |
| [Channel gain and elevation](RADIO-EXPERIMENTS.md#installed-hardware-and-crew-circuits) | **Pass** — One terrain read across 500 stationary combinations. The interfering path reused geometry when receiver orientation changed. | **Pass** — Forward, reverse and interfering power agreed on the same sampling grid. No overhead dropout in the airborne replay. **Open** — Scattered energy and body shadowing. |
| [Racks and crew stations](RADIO-EXPERIMENTS.md#installed-hardware-and-crew-circuits) | **Open** — The checks used two players. Measure many active vehicles before estimating server capacity. | **Pass** — Crew eligibility, two-vehicle isolation, shared tuning, exterior cable, headset power and explicit endpoint overrides. **Open** — Other vehicle mounts and spoken traffic in motion. |
| [Portable range](RADIO-PROPAGATION.md#radio-hardware) | **Open** — Compare terrain cost across the full range of each set. | **Open** — The [R-148 estimate](RADIO-EXPERIMENTS.md#installed-hardware-and-crew-circuits) agrees within 3% of the manual's planning range on level ground. Real terrain, antenna gains and squelch settings limit that comparison. |
| [Native delivery](RADIO-PROPAGATION.md#delivery-coverage-check) | **Open** — Sending rose from about 6 to 30 µs with [128 radios](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) and no slower frames. Measure bandwidth with real players. | **Pass** — Five spawned radio types covered the whole of Everon at 18.8 km. |
| [Distant listeners](RADIO-PROPAGATION.md#distant-listeners) | **Pass** — [Peer Tool and motion replay](RADIO-EXPERIMENTS.md#radio-performance-audit) exercised client-side prediction. Listeners calculate decoded paths locally. The server handles foreign interference. Busy-channel network cost remains open. | **Open** — At 3.15 km the peer estimated power within 0.01 dB of the host. Check actual vehicles, packet loss and spoken calls over a crest. |
| [Duplex, capture and collisions](RADIO-EXPERIMENTS.md#duplex-and-capture-checks) | **Pass** — The largest measured contest added 1.37 µs per evaluation. **Open** — Live server load. | **Pass** — Half duplex blocked all 310 simultaneous callbacks. Two independent racks passed both policies. **Open** — Repeat the full-duplex boundary with real speech. **Fail** — [Weak FM](RADIO-EXPERIMENTS.md#fm-receiver-reference-checks) needs too much separation. |
| [Server interference bursts](RADIO-EXPERIMENTS.md#server-interference-bursts) | **Pass** — At most 24 fresh jobs per frame. All 512 powers matched in a synthetic burst. **Open** — Recheck [listener tracking and release](RADIO-EXPERIMENTS.md#speaker-performance-review), expiry and traffic under sustained player load. | **Open** — Release, retunes and mute cancelled queued work on a peer before the listener changes. Check late or missing interference by ear and validate the antenna-adjusted cutoff. |

### 2B. Voice processing

**Current trial.** Original remains the default. [Hardware](RADIO-VOICE.md#hardware-voice-prototype) is an opt-in diagnostic choice alongside Balanced and the earlier comparisons. It uses the FM model's separate noise contributions, sender electronics and local output hardware. Full FM modulation, a replacement codec, gunshots and engines are outside this trial.

The [radio model](scripts/game/Radio/GRAY_RadioHardware.c) selects the voice family. R-148 and R-107M use Classic and other sets use Patrol. For analog FM, the [sender sets the clipper mix](RADIO-EXPERIMENTS.md#model-voice-selection) and the listener's radio sets [EQ](scripts/game/Radio/GRAY_RadioTimbre.c) and hiss. One shared receiver follows the strongest eligible caller on a channel. Hardware FM briefly holds the previous caller near a tie. Speech level holds while open and hiss increases as quality falls. Digital dropouts are opt-in. Balanced and Hardware take microphone compression and FM pre-emphasis from the sender. Modern tone and manual compressor overrides remain [lab comparisons](RADIO-PROPAGATION.md#receiver-families-and-signal-lab).

| Feature | Performance | Realism |
| --- | --- | --- |
| [Live audio isolation](RADIO-EXPERIMENTS.md#paired-live-microphone-and-workbench-output) | **Open** — Compare mixer cost with the original graph. | **Open** — Eight calls held modeled quality at 0.542 as native quality varied from 0.056 to 0.962. Identical speech still needs testing. |
| [Voice listening study](RADIO-EXPERIMENTS.md#voice-listening-study) | **Open** — Timed offline renders only. Check native graph cost, release and overlapping speech in Peer Tool. | **Open** — Three blind AI reviews favored different choices for comfort and realism. Verify light FM, capture and digital texture with players. |
| [Workbench voice trial](RADIO-EXPERIMENTS.md#workbench-voice-trial) | **Open** — Dynamic FM took 8–10 ms per 16,384 updates with one peer. Mixer and crowded-server cost remain open. | **Open** — Both blind reviewers favored Speaker EQ or Light on clear FM. Test player comprehension on weak links and repeat with a second microphone. |
| [Balanced voice prototype](RADIO-EXPERIMENTS.md#balanced-voice-prototype) | **Open** — Measure native filter cost at zero and active mix, then compare one and two live senders. | **Open** — Compare FM fatigue, model differences, digital word recognition and release against Original on the same voices. |
| [Hardware voice prototype](RADIO-EXPERIMENTS.md#hardware-voice-prototype) | **Open** — One FM quality solve per field update. Measure native filters, overlapping voices and optional trace cost. | **Open** — Compare matched-Q noise causes, capture stability, transmitter and output choices, digital damage and speech intelligibility. |
| [FM speech and noise](scripts/game/Radio/GRAY_RadioResponse.c) | **Open** — Measure audio thread cost with overlapping calls. | **Open** — [The FM controls](RADIO-EXPERIMENTS.md#radio-realism-review) held speech level as hiss rose and went silent after 100 ms below squelch. Compare intelligibility and tone with level-matched real radio speech. |
| [Push-to-talk release](RADIO-EXPERIMENTS.md#paired-live-microphone-and-workbench-output) | **Open** — Measure release under load and packet loss. | **Open** — The earlier graph passed eight calls on one path, with no sustained hiss 350–650 ms after release. Repeat near squelch on both current chains. |

### 2C. External radio speakers

[G-menu speaker](VOICE-ROUTING.md#radio-loudspeakers) is opt-in per set. [Server selection](scripts/game/Radio/GRAY_RadioSpeaker.c) limits the native audience before delivery. Each affected client uses the box's receiver hardware and antenna, then applies [position and volume](scripts/game/Radio/GRAY_SpeakerReceiver.c) to the shared output. Keep the one-dial limit until a test can isolate simultaneous calls on different outputs.

| Feature | Performance | Realism |
| --- | --- | --- |
| [External radio speakers](RADIO-EXPERIMENTS.md#external-radio-speakers) | **Open** — [Event replay](RADIO-EXPERIMENTS.md#speaker-performance-review) eliminated repeat list copies for stationary listeners. [Wider coverage](RADIO-EXPERIMENTS.md#speaker-volume-and-call-starts) can fill the 24 private receivers sooner. Check visibility during insertion and after power-up, entry spikes, live traffic, frames and first-word delay. | **Partial** — A player heard voice from the dropped set after the [ownership repair](RADIO-EXPERIMENTS.md#receiver-ownership-after-insertion). [Offline checks](RADIO-EXPERIMENTS.md#speaker-volume-and-call-starts) cover gain and processing. Listen at 15 m and isolate nearby speech, self-return, rack and intercom. |

## Next checks in order

1. **Isolate live audio.** Repeat identical input through the live codec. Vary only delivery radius and check [output](sounds/VON/GRAY_Slider.acp) for residual gain or filtering. Compare Original, Balanced and Hardware against the earlier graphs. Follow the [Hardware protocol](RADIO-EXPERIMENTS.md#hardware-voice-prototype).
2. **Validate hardware in motion.** Verify vehicle mounts and retest antenna and power changes during motion. Cross modeled squelch during speech, then release and re-key. Check direct speech, mute, ear routing and Babel.
3. **Load-test delivery.** The [whole-frame comparison](RADIO-EXPERIMENTS.md#whole-frame-cost-against-no-mod) found no measurable client cost, but had no real players. Enable the [server benchmark](RADIO-PROPAGATION.md#live-server-benchmark) and compare traffic and frame times against stock on a busy channel. Include local and distant recipients, a fast transmitter and a burst of building collapses. Check interference queue depth, cancellations and drops at 30 frames per second.
4. **Check propagation against independent data.** Prioritize the [low antenna discrepancy](RADIO-EXPERIMENTS.md#terminal-exposure), steep paths, cabin and wall penetration, and near-threshold FM. Compare held-out sites before adopting any correction.

**Measure a live server** — Add `"RadioBenchmarkSeconds": 10` to the host policy for the test mission. [Recorder checks](RADIO-EXPERIMENTS.md#server-benchmark-verification) cover a local peer and synthetic bursts. Populated-server performance remains open.

**Inspect a call** — In Workbench choose **GameCode → Radio propagation → Source → Off**. Listening panels override gameplay while another source is active. Use **Live hardware (Source off)** and **Save gameplay CSV**. Check prediction status, sample age, readiness and bypass counts first. Compare Economy, Balanced (default) and High on the same path.
