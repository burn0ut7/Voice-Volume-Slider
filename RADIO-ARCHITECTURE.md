# Radio simulation architecture

**Goal** — Make terrain, equipment and motion produce believable changes in intelligibility during a call. Use one propagation model, an equipment profile per radio and a few shared voice profiles.

This page tracks handheld and vehicle rack voice on `research/radio-propagation`. See [radio propagation](RADIO-PROPAGATION.md) for current behavior and diagnostics, and [radio experiments](RADIO-EXPERIMENTS.md) for measurements. [Voice routing](VOICE-ROUTING.md) covers listener controls, direct speech, intercom, spectators and Babel.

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
| [Terrain and antenna height](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch) | **Pass** — Zero extra terrain scans in nine stationary runs of 1,000 repeats. | **Pass** — [All 108 height checks passed](RADIO-EXPERIMENTS.md#radio-realism-review). Reversal error stayed below 0.00011 dB. |
| [Moving links](scripts/game/Radio/GRAY_RadioPath.c) | **Open** — Recheck cost near squelch with the tighter 1 m movement threshold. | **Open** — [326 one-metre steps](RADIO-EXPERIMENTS.md#radio-realism-review) agreed with fresh squelch decisions. Cached terrain differed by up to 2.80 dB. Repeat the [vehicle tests](RADIO-EXPERIMENTS.md#fast-vehicles-and-helicopters) with Three ridges. |
| [High ground, woods and towns](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) | **Pass** — [Single-pass Site](RADIO-EXPERIMENTS.md#single-pass-site-model) takes 53 µs against 46 µs for Hybrid, with no accuracy loss on 700 links. | **Open** — Terrain follows ITU-R P.1812 within about 3 dB on average. Woods are extrapolated below 105.9 MHz. Town loss matches [real roof heights](RADIO-EXPERIMENTS.md#towns-and-rooms) on Everon. |
| [Mountains and gullies](RADIO-EXPERIMENTS.md#three-ridges) | **Pass** — The earlier comparison measured about 18 µs extra per new Everon path with no extra terrain reads. | **Open** — Wrong gate decisions against the simulation fell from 19.8% to 8.4% on Everon and 6.3% to 3.7% on Kunar. [Short hills](RADIO-EXPERIMENTS.md#short-hills) were too harsh and are corrected: wrongly silent paths fell from 35 to 15 of 263. [Steep ground](RADIO-EXPERIMENTS.md#steep-ground) then cut them from 55 to 24 of 872, while wrongly heard ones rose from 23 to 50. Check by ear. |
| [Weather, lightning and curvature](RADIO-EXPERIMENTS.md#weather-and-lightning) | **Open** — On by default. Not timed yet. | **Open** — Curvature matches ITU-R P.526. Lightning strength follows a 48 MHz survey. Wet woods, night air and rain static are guesses. No listening test yet. |
| [Signal flutter](RADIO-PROPAGATION.md#signal-flutter) | **Pass** — [5,000 moving samples](RADIO-EXPERIMENTS.md#flutter-depth-and-speech-quality) took 12–13 ms in Gameplay and 11–13 ms at full depth. | **Open** — Gameplay limits the ripple to ±0.5 dB. Across 25 set pairs the largest measured drop was 0.069. Check moving speech by ear. |
| [Bounces and noise](RADIO-EXPERIMENTS.md#realism-prototypes) | **Pass** — [Sixty searches](RADIO-EXPERIMENTS.md#radio-optimization-follow-up) kept the same reflection results. Four moving links with mountain bounces averaged 0.75 ms per tick in the first replay. Keep this effect opt-in. | **Open** — Several strengths are estimates. No listening test yet. |
| [Modded maps](RADIO-EXPERIMENTS.md#modded-maps) | **Pass** — The [forced fallback replay](RADIO-EXPERIMENTS.md#radio-performance-audit) respected the 12-point slice and cache limits. Completed cover required no new terrain scan. | **Open** — Repeat on Chernarus and Arghandab with normal client streaming. The 14-map study predates the client-only survey. |
| Buildings and vehicles | **Open** — Measure probe cost and stale results during transitions. | **Open** — Room and roof penalties are provisional. Compare indoor, street and rooftop routes. Single walls between players remain unmodeled. Fallen buildings reduce town loss; felled trees do not change woods loss. A dedicated server finds rooms with [its own traces](RADIO-EXPERIMENTS.md#caching-and-pre-baking), which differ from the engine at about one point in ten. |

### 2A. Radio hardware and reception

[Hardware settings](RADIO-PROPAGATION.md#changing-hardware) belong to the radio. The operator can step through the power and antenna options supplied by the prefab. The server validates changes. Both dials share one setting. The link uses actual milliwatts and one effective loss per antenna. An unrecognized set defaults to the 1 W reference. External racks keep their fixed installation and skip their own roof penalty. Use [generic FM electronics and a numeric antenna](RADIO-PROPAGATION.md#choosing-a-radio-and-antenna) for unlisted equipment. The installation determines mount and shielding.

**Scope** — Keep power steps, compatible feeds, whip length or installed gain, mount height, sensitivity, deviation, filtering and squelch. Preserve the advantage of a better whip across channels. Keep narrow matching curves in the lab. Reuse the existing posture, height, noise and terrain model. Derive the voice family from the same model on each end of the call. Leave physical antenna inventory, deployable masts, battery drain, adapter chains and detailed directional patterns until they offer a measurable gameplay benefit.

| Feature | Performance | Realism |
| --- | --- | --- |
| [Transmitter power](scripts/game/Radio/GRAY_RadioHardware.c) and [identity](scripts/game/Radio/GRAY_RadioIdentity.c) | **Open** — Measure report traffic per listener during retunes and equipment swaps. | **Pass** — At fixed geometry, 1 → 3.5 W and 1 → 5 W produced the expected [5.44 and 6.99 dB gains](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch). |
| [Power and antenna swaps](RADIO-EXPERIMENTS.md#power-and-antenna-swaps) | **Open** — Recheck the [revised cache](RADIO-EXPERIMENTS.md#antenna-channel-sweep) under load. The old build reused one terrain scan per stationary link. | **Open** — Stock R-107M steps gave 6.99 dB. PRC-68 changes were reciprocal. Verify the PRC-77 proxy and RF-10 short-whip curve in the field. |
| [Custom whips and FM presets](RADIO-EXPERIMENTS.md#custom-whips-and-fm-presets) | **Open** — Repeat the 50,000 lookup timing in Workbench after [unifying the length cache](RADIO-EXPERIMENTS.md#antenna-channel-sweep). | **Open** — Paired clients previously agreed on length and installed gain. Check the new loss on a retune. |
| [Channel response and rack height](RADIO-EXPERIMENTS.md#antenna-channel-sweep) | **Open** — Same payload size. Check moving vehicles, seat changes and mixed interference on Peer Tool. | **Open** — All 11 flat-ground examples varied less across 30–76 MHz. Verify actual antenna offsets, tall mounts and calls over terrain. |
| [Portable range](RADIO-PROPAGATION.md#radio-hardware) | **Open** — Compare terrain cost across the full range of each set. | **Open** — On flat ground the [issued sets](RADIO-PROPAGATION.md#radio-hardware) follow one whip rule and are compared with their published ranges. Confirm the inferred figures from the original manuals. |
| [Native delivery](RADIO-PROPAGATION.md#delivery-coverage-check) | **Open** — Sending rose from about 6 to 30 µs with [128 radios](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) and no slower frames. Measure bandwidth with real players. | **Pass** — Five spawned radio types covered the whole of Everon at 18.8 km. |
| [Distant listeners](RADIO-PROPAGATION.md#distant-listeners) | **Pass** — [Peer Tool and motion replay](RADIO-EXPERIMENTS.md#radio-performance-audit) exercised client-side prediction. Listeners calculate decoded paths locally. The server handles foreign interference. Busy-channel network cost remains open. | **Open** — At 3.15 km the peer estimated power within 0.01 dB of the host. Check actual vehicles, packet loss and spoken calls over a crest. |
| [Receiver and interference](RADIO-PROPAGATION.md#shared-receiver-limits) | **Pass** — [Replays](RADIO-EXPERIMENTS.md#radio-optimization-follow-up) skipped all 640 terrain reads during overflow and two thirds of stationary server reads at the usual two-second interval. Check moving crowds under network load. | **Open** — Each set has [its own sensitivity, bandwidth, squelch and whip](RADIO-PROPAGATION.md#radio-hardware). Validate competing voices on the shared bus. |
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
| [External radio speakers](RADIO-EXPERIMENTS.md#external-radio-speakers) | **Open** — [Event replay](RADIO-EXPERIMENTS.md#speaker-performance-review) eliminated repeat list copies for stationary listeners. The [inventory completion change](RADIO-EXPERIMENTS.md#receiver-ownership-after-insertion) needs a privacy check during insertion and after power-up. Remeasure idle characters, entry spikes, busy-channel traffic, frames and first-word delay. | **Two listening failures, repair open** — [A nearby client heard no distant radio voice](RADIO-EXPERIMENTS.md#live-speaker-routing). The [second attempt](RADIO-EXPERIMENTS.md#receiver-ownership-after-insertion) failed the server ownership check. Repeat both directions with a handheld control, then isolate self-return, rack and intercom reception. |

## Next checks in order

1. **Isolate live audio.** Repeat identical input through the live codec. Vary only delivery radius and check [output](sounds/VON/GRAY_Slider.acp) for residual gain or filtering. Compare Original, Balanced and Hardware against the earlier graphs. Follow the [Hardware protocol](RADIO-EXPERIMENTS.md#hardware-voice-prototype).
2. **Validate hardware in motion.** Verify vehicle mounts and retest antenna and power changes during motion. Cross modeled squelch during speech, then release and re-key. Check direct speech, mute, ear routing and Babel.
3. **Load-test delivery.** The [whole-frame comparison](RADIO-EXPERIMENTS.md#whole-frame-cost-against-no-mod) found no measurable client cost, but had no real players. Enable the [server benchmark](RADIO-PROPAGATION.md#live-server-benchmark) and compare traffic and frame times against stock on a busy channel. Include local and distant recipients, a fast transmitter and a burst of building collapses. Check interference queue depth, cancellations and drops at 30 frames per second.
4. **Check walls on live calls.** [Wall loss](RADIO-EXPERIMENTS.md#walls) passed headless tests only. The whip reference is still a fixed value. [Stance](RADIO-EXPERIMENTS.md#antennas-and-stance) only changes antenna height.

**Measure a live server** — Add `"RadioBenchmarkSeconds": 10` to the host policy for the test mission. [Recorder checks](RADIO-EXPERIMENTS.md#server-benchmark-verification) cover a local peer and synthetic bursts. Populated-server performance remains open.

**Inspect a call** — In Workbench choose **GameCode → Radio propagation → Source → Off**. Listening panels override gameplay while another source is active. Use **Live hardware (Source off)** and **Save gameplay CSV**. Check prediction status, sample age, readiness and bypass counts first. Compare Economy, Balanced (default) and High on the same path.
