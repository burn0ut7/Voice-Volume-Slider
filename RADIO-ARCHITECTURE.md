# Radio simulation architecture

**Goal** — Make terrain, equipment and motion produce believable changes in intelligibility during a call. Use one propagation model, an equipment profile per radio and a few shared voice profiles.

This page tracks handheld and vehicle rack voice on `research/radio-propagation`. See [radio propagation](RADIO-PROPAGATION.md) for current behavior and diagnostics, and [radio experiments](RADIO-EXPERIMENTS.md) for measurements. [Voice routing](VOICE-ROUTING.md) covers listener controls, direct speech, intercom, spectators and Babel.

## Follow one call

Reforger controls delivery. [Slider](scripts/game/GRAY_VoiceSlider.c) identifies each delivered link by sender, receiving transceiver and frequency. The gameplay model records native quality for comparison only. Delivery radius must never enter the signal calculation.

| Stage | Responsibility |
| --- | --- |
| Transmitter | Resolve the set, power in mW, frequency and antenna installation. Convert power to dBm. |
| Propagation | Estimate loss in dB between antennas. Update during movement without retuning. |
| Receiver | Subtract losses from transmit power. Compare received dBm with sensitivity, squelch and competing signals. |
| Voice | Translate receiver state into speech, hiss, distortion and gate timing. Speaker EQ must leave reach unchanged. |

## Test status

**Performance** checks CPU, network and latency budgets. **Realism** compares behavior with physics, [ACRE2](https://acre2.idi-systems.com/wiki/user/basic-concepts) or listening tests. Grade them independently.

**Pass** means the named check met its target. **Fail** means a measured or calculated case missed it. **Open** means evidence or a target is missing. A pass applies only to the stated test. Full multiplayer performance and audible realism remain open.

### 1. Signal propagation

The [field calculation](scripts/game/Radio/GRAY_RadioField.c) combines frequency-dependent free-space loss, portable calibration, height, posture, terrain, woods, towns and cover. The [Site model](RADIO-PROPAGATION.md#site-propagation-model) is the default and the original Hybrid stays selectable. Cache terrain and charge each loss once.

| Feature | Performance | Realism |
| --- | --- | --- |
| [Terrain and antenna height](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch) | **Pass** — Zero extra terrain scans in nine stationary runs of 1,000 repeats. | **Pass** — Reversing 108 synthetic paths changed loss by less than 0.0001 dB. |
| [Moving links](scripts/game/Radio/GRAY_RadioPath.c) | **Open** — A new path takes [about 53 µs](RADIO-EXPERIMENTS.md#single-pass-site-model) at Balanced. Four moving links at four updates per second need under 1 ms per second. Check frame times under load. | **Open** — [Driving and flying replays](RADIO-EXPERIMENTS.md#fast-vehicles-and-helicopters) stay within 0.9 dB for 95% of samples. Cross narrow ridges in real vehicles. Compare detail settings. |
| [High ground, woods and towns](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) | **Pass** — [Single-pass Site](RADIO-EXPERIMENTS.md#single-pass-site-model) takes 53 µs against 46 µs for Hybrid, with no accuracy loss on 700 links. | **Open** — Terrain follows ITU-R P.1812 within about 3 dB on average. Woods are extrapolated below 105.9 MHz and town density is barely tested. |
| [Mountains and gullies](RADIO-EXPERIMENTS.md#mountains-gullies-and-bounces) | **Pass** — The optional [three-ridge model](RADIO-EXPERIMENTS.md#three-ridges) adds about 18 µs to a new path and no terrain reads. | **Fail** — Signals behind more than 75 m of ground average 18 dB too strong on Everon with the default Site model. Three ridges is within about 2 dB on average and awaits a listening test. |
| [Weather, lightning and curvature](RADIO-EXPERIMENTS.md#weather-and-lightning) | **Open** — On by default. Not timed yet. | **Open** — Curvature matches ITU-R P.526. Lightning strength follows a 48 MHz survey. Wet woods, night air and rain static are guesses. No listening test yet. |
| [Flutter, bounces and noise](RADIO-EXPERIMENTS.md#realism-prototypes) | **Open** — Only background noise is on by default. Bounce searches cost about 0.4 ms per control tick while running. | **Open** — Four prototypes match theory or their reference where one exists. Several strengths are guesses. No listening test yet. |
| [Modded maps](RADIO-EXPERIMENTS.md#modded-maps) | **Pass** — One sample of 1 to 75 ms at start, then six ground cells per frame while counting. | **Open** — Fourteen Workshop maps run without setup. Missing woods and towns are counted. No listening test yet. |
| Buildings and vehicles | **Open** — Measure probe cost and stale results during transitions. | **Open** — Room and roof penalties are provisional. Compare indoor, street and rooftop routes. Single walls between players remain unmodeled. Fallen buildings reduce town loss; felled trees do not change woods loss. A dedicated server finds rooms with [its own traces](RADIO-EXPERIMENTS.md#caching-and-pre-baking), which differ from the engine at about one point in ten. |

### 2A. Radio hardware and reception

Five sets have assigned power values. Unknown transmitters use 1 W. External racks skip their own roof penalty. The two strongest signals on one dial determine collision masking.

| Feature | Performance | Realism |
| --- | --- | --- |
| [Transmitter power](scripts/game/Radio/GRAY_RadioHardware.c) and [identity](scripts/game/Radio/GRAY_RadioIdentity.c) | **Open** — Measure report traffic per listener during retunes and equipment swaps. | **Pass** — At fixed geometry, 1 → 3.5 W and 1 → 5 W produced the expected [5.44 and 6.99 dB gains](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch). |
| [Portable range](RADIO-PROPAGATION.md#portable-hardware-trial) | **Open** — Compare terrain cost across the full range of each set. | **Pass** — At 46 MHz, 1, 3.5 and 5 W reached 3.25, 4.64 and 5.14 km in the open-ground model, within the ACRE2 reference bands. |
| [Native delivery](RADIO-PROPAGATION.md#delivery-coverage-check) | **Open** — Sending rose from about 6 to 30 µs with [128 radios](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) and no slower frames. Measure bandwidth with real players. | **Pass** — Five spawned radio types covered the whole of Everon at 18.8 km. |
| [Distant listeners](RADIO-EXPERIMENTS.md#separation-results-on-the-research-branch) | **Pass** — Two queued replies took 66–68 ms within the [900 ms lifetime](RADIO-PROPAGATION.md#distant-listeners). Load testing remains open. | **Open** — Test a moving sender outside body replication. Missing geometry and stale estimates can let untreated speech through. |
| [Receiver and interference](RADIO-PROPAGATION.md#shared-receiver-limits) | **Open** — Measure four active links and overflow. | **Open** — All sets share PRC-77 squelch. Validate sensitivity, antenna patterns, noise floor and competing voices on the shared bus. |

### 2B. Voice processing

Keep transmitter microphone processing separate from receiver speaker or headset EQ. Default FM holds speech level while open and increases hiss as quality falls. [Receiver EQ](scripts/game/Radio/GRAY_RadioTimbre.c) uses Classic for R-148 and R-107M, Patrol otherwise. Digital dropouts are opt-in. Modern tone and microphone compression remain [lab comparisons](RADIO-PROPAGATION.md#receiver-families-and-signal-lab).

| Feature | Performance | Realism |
| --- | --- | --- |
| [Live audio isolation](RADIO-EXPERIMENTS.md#paired-live-microphone-and-workbench-output) | **Open** — Compare mixer cost with the original graph. | **Open** — Eight calls held modeled quality at 0.542 as native quality varied from 0.056 to 0.962. Identical speech still needs testing. |
| [FM speech and noise](scripts/game/Radio/GRAY_RadioResponse.c) | **Open** — Measure audio thread cost with overlapping calls. | **Open** — Run blind, level-matched comparisons against real radios. Score words understood, tone and distortion. |
| [Push-to-talk release](RADIO-EXPERIMENTS.md#paired-live-microphone-and-workbench-output) | **Open** — Measure release under load and packet loss. | **Pass** — No sustained hiss 350–650 ms after release in eight calls on one path. Repeat near modeled squelch. |

## Next checks in order

1. **Isolate live audio.** Repeat identical input through the live codec. Vary only delivery radius and check [output](sounds/VON/GRAY_Slider.acp) for residual gain or filtering.
2. **Validate hardware in motion.** Verify mounts and power settings. Cross modeled squelch during speech, then release and re-key. Check direct speech, mute, ear routing and Babel.
3. **Load-test delivery.** Range now covers the map. Compare traffic and server queues against stock with real players on a busy shared channel.
4. **Check towns.** Sample the engine town map inside real towns, then tune the rooftop loss.

**Inspect a call** — In Workbench choose **GameCode → Radio propagation → Source → Off**. Other sources override gameplay. Use **Live hardware (Source off)** and **Save gameplay CSV**. Check age, readiness and bypass counts first. Compare Economy, Balanced (default) and High on the same path.
