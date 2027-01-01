# Radio propagation reference

Start with [Radio architecture](RADIO-ARCHITECTURE.md) for decisions, status and priorities. This page describes current gameplay behavior and the Workbench diagnostics. Measurements and superseded trials are in [Radio experiments](RADIO-EXPERIMENTS.md).

The gameplay receiver runs independently of the `ENABLE_DIAG` tools. The diagnostic suite is available in Workbench. It predicts direct-path loss independently of native reception. Local previews use AI speech. **Receiver lab** can compare live EQ. **Signal lab** can also vary speech level, hiss and clipping on this listener's normal radio FX bus. Diagnostic overrides start off. Tuning stays native. [Delivery range](#delivery-coverage-check) covers the map by default and can be capped by the host. Only delivered calls reach the model. A bounded equipment message adds network traffic during capture.

### Gameplay receiver experiment

[Gameplay voice](RADIO-VOICE.md#select-a-voice-path) follows the receiver kit. Stock gear uses analog FM and the Hardware chain. The listener file no longer chooses bypass, decoding, voice treatment or terrain detail. In Workbench, **Gameplay → Equipment** and **Gameplay terrain → Server** follow the mission. Diagnostic alternatives apply to the local experiment. A spectator monitor and a wired line have their own routes.

**Save gameplay CSV** appends numeric snapshots to `RadioHardwareV16.csv`. Check age and ready flags first. Compare `native_q`, estimated `fm_dbm`, `fm_squelch_dbm`, per-link `link_q` and shared receiver `q`. An unresolved path has a blank dBm field. Inspect `tx_cover` and `rx_cover` (2 room, 3 vehicle roof, 6 large building), `total_cover_db`, update counts and probe counts. Terrain reads count new profiles across all links. The live panel and `tx_agl_m`, `rx_agl_m`, `height_gain_db` report local antenna elevation and the signed height correction. On an estimated link, `predicted_tx` is 1 and `tx_sample_age_ms` gives the age at the last path calculation. Geometry is estimated from the same sample. No coordinates are written. `tx_antenna` and `rx_antenna` are [antenna codes](../scripts/game/Radio/GRAY_Antenna.c). The current catalogue uses 0–13, 21–22 and 24–26. Leave gaps reserved when comparing older exports. Subtract 4096 first for a whip laid flat. For 256–1255 subtract 255 for cm. For 1300–1800 subtract 1700 and divide by 10 for dBi. A negative loss represents positive gain. `tx_loss_db` and `rx_loss_db` are the individual terminal losses. In builds with [pair polarization](RADIO-EXPERIMENTS.md#polarization-of-two-whips), these exclude both the elevation pattern and the polarization mismatch. The applied pair effect is included in received power. All four are blank on unresolved paths.

**Path and interference columns.** Use `signal_dbm` for the instantaneous wanted carrier, `floor_dbm` for noise and `open_margin_db` for headroom over the receiver opening threshold. On the selected row, `c_to_i_db` compares wanted power with **summed** interference and stays blank without a rival. [Lead and C/I](RADIO-PHYSICS.md#multiple-transmitters) answer different questions. `direct_us` is geometric flight time. `doppler_hz` is positive when closing. A first sample, retune, gap over a second or excessive speed leaves it blank. `dips_per_s` is a smoothed crossing-rate scale from both endpoint speeds. `terrain_rms_us` is the predicted delay spread when the optional terrain reflection search is current. These quantities describe channel geometry, with no extra voice delay or pitch shift. With flutter enabled, compare `raw_fade_db` with applied `fade_db` and `rician_k_db` with the local scattering conditions.

**Duplex and capture (Source off)** shows the keyed set, gate, contender count, strongest rival, total C/I, speech gains and any retained transmitter EQ. Open it before keying. **Save gameplay CSV** appends up to 128 control samples to [RadioDuplexV2.csv](RADIO-PHYSICS.md#duplex-and-capture) without names, IDs or tuning. Saving with this panel closed takes one snapshot. Read callback counts as listener totals. Full duplex changes receive eligibility on the transmitting set. The other interference rules still apply.

**Voice and overlap.** `drives_bus` identifies the link controlling the shared radio sound. `chain`, `bursts`, `gaps`, `lost_ms`, `soft_ms` and the current mixes (`mic_mix`, `emphasis`, `grain`, `noise_tilt`) describe the current or last receiver treatment. Hardware FM preserves the treatment across same-receiver handoffs. Other owner changes restart it. On Balanced and Hardware digital, `soft_ms` counts reduced speech separately from full dropouts.

Use differences between snapshots for cumulative counters. `radio_callbacks` counts valid receive observations, `overdue_callbacks` counts repeat callbacks still waiting for their first scheduled path at 750 ms, `overlap_controls` counts successful updates with multiple active links and `handoffs` counts direct changes of owner while processing continues. `controls`, `skipped` and `work_ms` describe control work. Read these shared values once per snapshot. Summing across link rows overcounts them. Mixer CPU and network latency require separate measurements.

**Hardware voice data.** The [receiver](RADIO-VOICE.md#hardware-voice-prototype) reports `hold_active` and cumulative `held_ticks`. The hold applies only to the transmitter EQ. `lead_db` measures separation from the next eligible caller. `rival_lead_db` can be negative when a stronger external carrier interferes. `output` is the resolved Radio, Handset, Headset or Panel speaker index (0–3). `tx_family` and `profile` are sender and receiver families. Inspect `mic_hz`, `low_cut`, `rise_db`, `limiter`, `speech_hz`, `post_lp`, `deemphasis` and `mismatch` to compare sets. With `parts_valid`, the three `*_share` fields are fractions of modeled noise power. `motion`, `impulse`, `spikes`, `collision_mix`, `roughness` and `below_gate` describe the current treatment. `beat_hz` controls audio modulation. `voice_seed` selects the call's pattern. Digital reports `damaged_slots`, `loss_run` capped at three, `smear` and `dip_gain` for the current digital block. A missed synchronization opportunity or a strong pulse can force the latter to zero.

**Live hardware trace.** While **Live hardware (Source off)** is visible, the receiver retains up to 128 control updates across calls. **Save gameplay CSV** also appends `RadioVoiceTraceV2.csv` oldest first. Join `snapshot_ms` to the hardware snapshot's `world_ms` within this session. Use the trace's own `world_ms` for timing. State 1 means newly applied controls. State 0 means bypass, 2 means hushed, 3 means waiting with existing settings and 4 means a control error. Treat envelope values in those four states as historical. A 200 dB lead is the no-rival sentinel. `foreign_rival` means a competing carrier without decoded audio supplied the strongest interference. The trace retains numeric control data only, writes on request and clears when the panel closes. Use an off-panel run for timing. `work_ms` excludes trace capture and export.

For release timing, compare `packet_age_ms` since the last valid radio callback to `owner_age_ms` for the selected caller. An absent owner has age −1. `challenge_ms` records how long an EQ change has been pending. The strongest measured voice takes priority immediately. It reads −1 while idle, including ties inside the 2 dB deadband. `intercom` marks the plain intercom window. `sent_voice` and `sent_noise` are the latest successful mixer variable writes including the input pad and any skipped ramps. An unwritten control is −1. These values can identify when the script requested silence. They cannot measure when the listener heard silence.

Gameplay FM uses [the radio’s published figures](#radio-hardware) to set its opening threshold and estimate speech clarity. A squelched set can [keep an acquired signal](RADIO-PHYSICS.md#when-a-weak-signal-disappears) up to 3 dB below that threshold by default, or 6 dB with `RadioSquelchAssist`. It still computes voice and noise from the actual link. This applies only to hardware FM. Release after a packet gap stays at 70 ms. Native quality is recorded for comparison. The isolated graph keeps language processing and removes the stock quality-driven gain, crusher and noise controls. The simpler power-based FM comparison still uses [ACRE2’s inverse quality term](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterRadio.cpp), 1.25 minus smoothed quality. The hardware receiver models hiss, clicks and competing signals separately.

**Live hardware (Source off)** shows the most recent call, its age, TX and RX model, power, each antenna and its loss, estimated level, terrain, controls and fallback counts. The panel refreshes at 5 Hz when enabled. TX Proxy means the receiver lacks a recognized model. **Predicted TX** marks a missing remote body. Compare sample age with the terrain and signal panels, and watch for an unavailable path when the sample expires. A missing equipment hint uses a 1 W estimate only when the body is present.

### Site propagation model

**Gameplay model → Three ridges** is the default for both replicated and predicted transmitters. It blends Site's single equivalent ridge with up to three edges as the main obstruction grows. **Site** and **Original Hybrid** remain available for comparison. The [Everon replay](RADIO-EXPERIMENTS.md#radio-realism-review) found the biggest differences behind hills. Its extra loss shrinks on short links and where [steep ground](RADIO-EXPERIMENTS.md#steep-ground) surrounds a player. Low ridges still need a listening test.

Use **Panel → Models** or **Coverage** to inspect the base path and **Panel → Realism** for weather, receiver noise and optional effects. The gameplay CSV uses model 0 for Hybrid, 1 for Site and 2 for Three ridges. Use `open_margin_db` for the gate. In particular, noise can rise while wanted power stays constant.

| Term | Method | Limits |
|---|---|---|
| Hills and high ground | Adapted delta-Bullington from [ITU-R P.1812-8 §5.6](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1812-8-202509-I!!PDF-E.pdf). Limit effective height by the terrain slope near each antenna. | A [portable ground model](RADIO-EXPERIMENTS.md#terrain-measurements-and-wave-checks) replaces spherical-Earth loss. Add [curvature](RADIO-EXPERIMENTS.md#weather-and-lightning) to the sampled path. |
| Woods | Saturating loss per end from [ITU-R P.833-10](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.833-10-202109-I!!PDF-E.pdf), using depth of forest along the path. | The measurements start at 105.9 MHz. Values at 30–76 MHz are extrapolated. |
| Towns | Rooftop loss from buildings within 100 m of each end, scaled by town density. | [Checked against real roofs](RADIO-EXPERIMENTS.md#towns-and-rooms) on Everon. An average, not a trace of single walls. |
| Rooms and vehicles | Loss calculated from the real [walls](RADIO-EXPERIMENTS.md#walls) and [vehicle body](RADIO-EXPERIMENTS.md#vehicles). | Both read the game's surface materials, so modded maps and vehicles need no setup. [ITU-R P.2109](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.2109-2-202308-I!!PDF-E.pdf) starts at 80 MHz. |

Forest and town density come from the engine: `ChimeraWorld.GetSoundWorld()`, then `SoundWorld.GetMapValuesAtPos`. It costs about 0.1 µs per read and works on a dedicated server. Maps that lack this data use counted trees and buildings, described under Modded maps. The map is static. [GRAY_RadioRubble](../scripts/game/Radio/GRAY_RadioRubble.c) scales town density down where buildings have fallen, on any map. Felled trees are not covered.

**Terrain** can be negative. That is the credit for standing above the surroundings, set against the flat-ground fit. The gameplay CSV includes model, woods, town, both heights above site, water gain, submerged loss, the four [prototype effects](RADIO-EXPERIMENTS.md#realism-prototypes) and [weather, lightning and curvature](RADIO-EXPERIMENTS.md#weather-and-lightning).

**Where the loss occurs.** Read `site_gap_m` and `site_f1` as signed clearance in metres and first Fresnel radii at the dominant obstruction. Positive clearance can still cause diffraction. `crest_m` is the distance from TX. On an open site path it can lie between samples where [fractional clearance](RADIO-EXPERIMENTS.md#installed-antennas-and-clearance) is tightest. An obstructing ridge retains its sample position. For multiple edges, `split_m` locates the estimated horizon intersection. `split_a_m`, `split_b_m` and `split_b_weight` describe the neighboring samples used to smooth the split. `tx_credited_m` and `rx_credited_m` show credited antenna heights after the [local exposure check](RADIO-EXPERIMENTS.md#terminal-exposure). Missing quantities stay blank. The density calculation interpolates terrain at the clutter sample, includes curvature and tapers the forest contribution from 5 to 35 m above the surface. For nearby roofs it tapers from 5 to 15 m. These are [height proxies](RADIO-EXPERIMENTS.md#canopy-height).

#### Modded maps

Clients begin checking the engine map two seconds after startup or on first use. The survey samples 900 fixed points across multiple frames, skipping open sea. Until it finishes, listeners use native density. If the map shows under 60% of counted woods or 25% of counted town density, the client fills only the missing layer. A dedicated host skips both survey and fallback.

On those maps, only requested 50 m cells enter a queue. One worker handles at most 12 points per callback and yields when the millisecond clock advances. One expensive query can exceed that budget. The client keeps 8,192 completed cells and admits up to 1,024 entries per batch. A full queue defers a missed cell until the next cover refresh. Uncounted fallback cells read clear. When a link's queued cells finish, it refreshes cover against its existing terrain profile. The log line `GRAY radio cover:` reports the decision and sample totals. See the [performance audit](RADIO-EXPERIMENTS.md#radio-performance-audit).

Terrain, water, transmitter room checks and fallen buildings need no map data. Fallen buildings work up to 32 km either side of the origin.

#### Water

Ground height is the still water surface where there is sea, a lake or a river. `GetSurfaceY` alone returns the seabed. Water comes from the engine (`IsOcean`, `GetOceanBaseHeight`, `ChimeraWorldUtils.TryGetWaterSurface`), so there is no map list.

Low vertical antennas reach further over water. Each antenna gains an effective height from the surface wave: at 46 MHz about 4 m over average ground, 9 m over fresh water and 46 m over sea. The gain is weighted towards water close to each antenna and cannot take a link below 28 dB of set loss. Earth curvature adds about 1.4 dB on a 20 km sea link between handhelds. The [water correction](RADIO-EXPERIMENTS.md#moving-radios-and-water) reduces the smooth-surface excess in linear power. The available credit excludes extra ridge diffraction. This avoids a discontinuity when the surface contribution becomes small.

A swimmer's antenna is held at 0.6 m, because waves move it by about 0.35 m either way. More than 0.6 m below still water it is submerged: about 11 dB plus 257 dB per metre in sea at 46 MHz, and 4.4 dB plus 1.8 dB per metre in fresh water, capped at 100 dB. The original Hybrid model gets the water surface but not the gain or the submerged loss.

### Distant listeners

The server verifies the sender's radio, ownership, tuning, power and rack access. It samples the body or vehicle once on the first native delivery of each report. The sample contains position, velocity, server time, equipment, posture and transmitter cover. A surveyed rack reports the moving antenna point with the usual separate height field. Point velocity accounts for rotation. There is no new attitude message. The receiving controller must own a powered, unmuted dial with matching frequency and key. Native radio routing determines recipients. Spectator radios and intercom are excluded.

**Location disclosure** — Eligible receiving clients now get the sender's game position and velocity even if the character is outside normal replication. An altered client can read them. The stock listener uses the snapshot for radio simulation only. Local social mute and simulation preferences filter incoming data on the client. No snapshot contains audio or initiates playback.

With external speakers enabled, the first radio PTT can start the hardware report before capture. During capture the sender checks for changes at most every 250 ms on the same dial. It reports about every 2 s while still, 1 s while moving and 750 ms at 40 m/s or faster. A 3 m prediction error or 3 m/s velocity change can shorten that to 500 ms. Dial or frequency changes trigger an immediate attempt. A hardware change can trigger the next 250 ms check. The server rate limit is 250 ms. Delivery is unreliable.

**Per-listener budget.** `RadioHardwareReportsPerSecond` defaults to 48 on the host, including profiles missing this key. The supported range is 16–48. One listener shares this allowance across all authorized receiving dials. It pays for position and equipment updates. Slider does not limit how many distinct speakers may enter the voice receiver. Multiple transmitters on the same net still compete at each receiver. Half duplex still blocks reception on a transmitting set.

The server saves up to one second of unused credit. An initial PTT from a sender absent in the last second can use that credit during a burst. Ordinary reports stop at the rolling budget. When two updates per recently heard sender would exceed it, the server paces repeats before declining new reports. A missed sender gets priority on a subsequent valid offer. The server retains only the ID and expiry for this purpose, never the old packet. There is no retry timer. An isolated start can still be lost during sustained overload or network loss. [Measurements and limitations](RADIO-EXPERIMENTS.md#first-reports-and-crowded-receivers).

A listener uses the replicated body whenever available. Otherwise it projects from the last measured position and velocity for up to 1.25 s, accounting for packet age. After two consistent measurements at least 500 ms apart, it may extend the projection up to 2 s, limited to 40 m of additional travel. A change of 3 m or 3 m/s relative to the predicted motion restores the shorter horizon. Water heave retains its own bound. It blends errors up to 40 m away over 250 ms and accepts larger jumps immediately. Aerials near ground follow local terrain. The normal measurement cadence, cover, weather, effects and receiver apply. Samples expire at 2.5 s. A single call with missing geometry eventually uses the normal receiver processing without estimated loss or noise. Intelligibility cannot provide confidentiality. There is no power request or per-listener terrain queue on the server.

### Radio hardware

[GRAY_RadioHardware](../scripts/game/Radio/GRAY_RadioHardware.c) holds one row of figures per set. The sender supplies power, whip and deviation. The receiver supplies whip, sensitivity, bandwidth and squelch. An unspecified set uses PRC-68 electrical defaults. [Changing hardware](#changing-hardware) covers the operator controls and prefab settings. See [Radio equipment and crew stations](RADIO-HARDWARE.md) for preset choices and source data.

| Set | Power | Whip | Sensitivity | Bandwidth / test deviation | Squelch opens at |
| --- | ---: | ---: | --- | --- | --- |
| PRC-68 | 1 W | 0.71 m | 0.5 µV for 10 dB SINAD | 30 / *9* kHz | 0.5 µV |
| PRC-77 | 2 W | 0.91 m | 0.5 µV for 10 dB SINAD | 30 / *7.2* kHz | *10 dB SINAD* |
| R-148 | 1 W | 1.5 m | 0.8 µV for 10:1 voltage S/N | *18* / 5 kHz | *10 dB SINAD* |
| R-107M | 5 W | 1.5 m | 1.5 µV for 10:1 | *16* / 5 kHz | none |
| RF-10 | 1 W | 1.5 m | 0.5 µV for 12 dB SINAD | *22* / 5 kHz | *12 dB SINAD* |

*Italic* figures are estimates. Where no filter passband was available, bandwidth follows Carson's rule. Test deviation is generally 60% of the largest deviation. The R-148 uses the published 5 kHz condition and twice the minimum half-amplitude half-width as a bandwidth proxy. All sensitivity voltages use the common 50 Ω receiver scale.

- **PRC-68** — [TM 11-5820-882-23&P-1, equipment data](https://www.radionerds.com/images/2/2a/TM_11-5820-882-23%26P-1.pdf#page=15) gives 1 W, 0.5 µV for 10 dB SINAD and 0.5 µV squelch. The [range table](https://prc68.com/I/PRC68.shtml) lists 1.6 km with the long antenna. The simulation uses signal strength for the gate and omits the physical tone detector.
- **PRC-77** — [TM 11-5820-667-35, receiver tests](https://www.radiomanual.info/schemi/Surplus_NATO/AN-PRC-77_serv_TM11-5820-667-35_1968.pdf#page=206) verifies 0.5 µV for at least 10 dB SINAD. The [squelch test](https://www.radiomanual.info/schemi/Surplus_NATO/AN-PRC-77_serv_TM11-5820-667-35_1968.pdf#page=210) includes a 150 Hz tone and retention at 0.35 µV. The gameplay gate approximates opening only. The [operator manual](https://www.cryptomuseum.com/radio/prc77/files/prc77_opr.pdf#page=28) describes the tape and sectional whips.
- **R-148** — The [1982 technical manual, §§3.1–3.3 and test card 5](https://ru.djvu.online/file/iUT37RiZ0WeuM) specifies 1 W into the transmitter's 75 Ω test load, 5 kHz nominal deviation and 0.8 µV at 10:1 voltage S/N on ordinary channels. Four weaker channels are rated at 1.5 µV. The manual gives 1.5 µV as an upper bound for squelch opening. Use the ordinary rating and one representative 10 dB gate. Channel exceptions and the physical squelch switch are omitted. Receiver test voltage already accounts for the test fixture's attenuation.
- **R-107M** — [1977 technical manual, §§2.17–2.18](https://djvu.online/file/nLUz7nfjCupCO) gives 1.5 µV at 10:1 voltage S/N with 5 kHz deviation and 1 or 5 W. The high setting is issued.
- **RF-10** — [Manual](https://archive.org/details/rf10book1radiotechnicaldescription), items 1 to 15. It gives 5 km in moderately hilly, medium-forested country.

**From signal to clarity**

1. Rated sensitivity determines the receiver noise figure. The PRC-68 model adds about 12 dB above thermal, the R-148 about 14.5 dB and the R-107M about 20.4 dB.
2. Outside noise passes through the same whip as the call and adds to it.
3. Rice's click theory for FM gives voice over noise (SINAD) from signal over noise, bandwidth and deviation. It rises faster than the signal and collapses in clicks near the threshold.
4. Quality is SINAD divided by 30 dB, the cleanest audio the RF-10 manual specifies.
5. [EN 300 086](https://www.etsi.org/deliver/etsi_en/300001_300099/300086/02.01.02_60/en_300086v020102p.pdf) allows a rival 8 dB weaker to pull SINAD down to 14 dB. Equal strength leaves 0.23.

**Whips** — The common length model below applies to ordinary whips. [Named response curves and measured installed gain](RADIO-HARDWARE.md#model-and-sources) replace the length and channel terms. Elevation is a separate directional effect on a clear path.

Rate the length once at 46 MHz, the calibration point in the table below. The loss is `5.8 + max(0, 30 log10(162.93 / length_cm))` dB, for portables and racks alike. Past about 163 cm, adding length gives no further gain.

A [channel sweep](RADIO-EXPERIMENTS.md#antenna-channel-sweep) showed that using just those fixed values made low channels much stronger on flat ground. To keep ordinary calls consistent, add `15 log10(46 / f)` dB per portable whip and half that on rack whips. Here `f` is MHz limited to 30–76 for this correction alone. The whip estimate stops at 40 dB loss. A crossed pair incurs a [polarization mismatch](#laying-the-antenna-flat) once. Crouching and going prone only lower the antenna.

These are gameplay approximations. The path, terrain, noise and interference still use the tuned channel. The diagnostic **Antenna match** control remains an isolated experiment. Live hardware and the CSV show each terminal’s applied loss, including the correction. Compare margin over squelch when judging a retune.

The ordinary whip calculation uses the [Comrod VHF30512DB-HG](https://www.comrod.com/wp-content/uploads/VHF30512DB-HG.pdf#page=2) as a reference. Its 2.38 m installation shows roughly −5.8 dBi near 46 MHz. The length exponent approximates falling radiation resistance and increasing loading-coil losses on short whips. [Sectional vehicle antennas](RADIO-EXPERIMENTS.md#sectional-vehicle-antennas) use their own relative response. For other matched assemblies, use a named preset or a measured installed gain. See [the comparison](RADIO-EXPERIMENTS.md#short-whips-and-the-loading-coil).

| Set and whip, 46 MHz, flat ground | Power | Loss per end | Opens to | Published |
| --- | ---: | ---: | ---: | ---: |
| PRC-68, 0.71 m | 1 W | 16.6 dB | 2.4 km | 1.6 km |
| PRC-68, 0.15 m | 1 W | 36.9 dB | 0.24 km | 0.3 km |
| PRC-77, 0.91 m | 2 W | 13.4 dB | 3.9 km | 4.8 km |
| PRC-77, 2.88 m | 2 W | 5.8 dB | 7.3 km | 8 km |
| R-148, 1.5 m | 1 W | 6.9 dB | 5.9 km | at least 6 km, average relief and woods |
| RF-10, 1.5 m | 1 W | 6.9 dB | 5.7 km | 5 km, moderately hilly and wooded |
| RF-10, 0.5 m | 1 W | 17.2 dB | 2.2 km | about 1 km, moderately hilly and wooded |
| R-107M, 1.5 m | 5 W | 6.9 dB | 10.3 km | [Manual §2.4](https://www.radiomanual.info/schemi/Surplus_EstEurope/R-107M_serv_RU_1977.pdf#page=4) lists several installations. The 6 km figure is for a shielded vehicle. |

**Open** — Every set lands between 0.8 and 1.5 times its published range. The PRC-68 tape is the most generous and the PRC-77 tape and PRC-68 stub are short by about a fifth. None of this is a field measurement.

**Historical share of calls that opened on Everon** — Two standing players at 46 MHz, 300 random land pairs per distance in the Three ridges model, before the R-148 correction and elevation response.

| Distance | PRC-68 | PRC-77 | R-148 | R-107M | RF-10 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 500 m | 98% | 99% | 100% | 100% | 100% |
| 1 km | 69% | 83% | 97% | 99% | 94% |
| 2 km | 38% | 56% | 75% | 85% | 70% |
| 3 km | 30% | 42% | 59% | 69% | 52% |

**Readable range by place**, 25 December 2026, before all sets shared one whip rule. Every set now reaches further. Readable means 10 dB SINAD, or the set's own squelch level. The PRC-77, RF-10 and PRC-68 stop there anyway.

| Set | Flat | Everon hills, half of paths | Dense town, both outdoors | One in a house or office with windows | One in a heavy building with few windows |
| --- | ---: | ---: | ---: | ---: | ---: |
| PRC-68 | 2.2 km | 1.7 km | 1.4 km | 1.0 km | 0.4 km |
| PRC-77, 3 ft tape | 3.2 km | 2.6 km | 1.9 km | 1.4 km | 0.6 km |
| RF-10 | 4.1 km | 2.8 km | 2.2 km | 1.7 km | 0.7 km |
| R-148 | 3.2 km | 2.6 km | 2.2 km | 1.6 km | 0.7 km |
| R-107M | 4.8 km | 3.0 km | 3.2 km | 2.4 km | 1.0 km |

- Hills come from 3,897 random land pairs on Everon in the Three ridges model. Trees did not load in that run, so wooded paths are shorter.
- Town columns are calculated on flat ground: 2.3 dB of roof loss at each end, city noise from ITU-R P.372, and 5 dB for a house or windowed office or 20 dB for a heavy building with few windows. They were not measured in game.
- [ACRE2](https://acre2.idi-systems.com/wiki/user/basic-concepts) lists the PRC-77 (4 W) at 3 to 5 km perfect and 1 to 3 km city, and the 1 W SEM 52 SL at 2 to 4 km and 1 to 2 km. The ground wave below does not use that guide.
- No manual read so far gives a city distance. [FM 90-10](https://archive.org/stream/milmanual-fm-90-10-military-operations-on-urban-terrain-mout/fm_90-10_military_operations_on_urban_terrain_mout_djvu.txt) only says tactical radios are "extremely range-limited" in built-up areas. The US Army tested the PRC-68 and PRC-77 in towns in [ADA104540](https://apps.dtic.mil/sti/tr/pdf/ADA104540.pdf), but the site refused automated reading, so its tables are unread.
- The [US Army Armor School reference, §7-11](https://www.radiomanual.info/schemi/Surplus_Handbooks/Armor_communications-electronics_data_ST24-18-1_1973.pdf#page=85) lists the PRC-25 and PRC-77 together for both whip ranges. The R-148 figure comes from its [technical manual](https://ru.djvu.online/file/iUT37RiZ0WeuM).

Wet whips and FM capture below an even match are estimates. Terrain, trees and towns are described separately.

#### Sets from other packs

**Moved prefabs.** Stock radios are recognized by resource ID first, then by path. Packs such as GC Units move them to other folders under the same ID. In a 23-radio check with GC Units, eleven sets went from the 1 W proxy to a stock model, five of them (PRC-119 and R-168 variants, PRC-351) through a PRC-77 parent. A set without a stock parent uses the proxy unless `GRAY_RadioKit.Match` lists its resource ID. A kit on the prefab always wins.

| Set | Now | Figures | Level-ground reach, same set both ends |
| --- | --- | --- | --- |
| R-187-P1 | FM 25, 4 W / 1 W, 133 cm whip | Power: [operating manual, p. 15](https://www.cryptomuseum.com/radio/azart/files/Azart_manual_RU.pdf). Whip: [one owner's tape measure](https://t.me/wehearfromyanina/1314), not a maker's figure. Receiver: generic FM 25. | 2,350 → 8,150 m. [Usage guide, p. 4](https://radiopirat.org/file/2fd82340e3ea370c2ef9205ae01252fd91862c09.pdf) specifies at least 4 km on medium-rough ground. |
| PRC-152A | Proxy | 5 W, 34 cm whip as on our PRC-152 | Would fall from 2,350 to 1,710 m |
| PRC-349 | Proxy | [1 W, 26 cm whip](https://g4nsj.co.uk/g4nsj-clansman-military-radio-equipment-rt320-rt349-rt351/), other pages say 0.25 W | Would fall from 2,350 to 550 m |

The real R-187 transmits 1 W unless the operator double-presses PTT. Slider issues full power, like its other sets. The PRC-152A and PRC-349 stay on the proxy because their figures expose the short-whip rule: it may charge whips under about 40 cm too much ([evidence for and against](RADIO-EXPERIMENTS.md#short-whips-and-the-loading-coil)). Settle that before adding them. No readable primary source for their range has been found.

#### Changing hardware

Open the voice wheel and highlight a powered radio. `-` steps transmitter power where supported. On a carried radio `=` cycles the compatible antennas. Rebind **Cycle transmitter power** and **Cycle radio antenna** under Voice Volume Slider. The small HUD shows the server's answer. A fixed control reports its current value. All dials on that physical radio share the setting. Select another set to change it independently. Swaps simulate the supplied kit, with no inventory items, model changes or battery drain.

| Set | Issued | Operator choices |
| --- | --- | --- |
| PRC-68 | 1 W, 0.71 m tape | Tape or rubber duck |
| PRC-77 | 2 W, AT-892 | AT-892 tape or AT-271 sectional whip |
| R-148 | 1 W, 1.5 m | Fixed |
| R-107M | 5 W, 1.5 m | 1 or 5 W |
| RF-10 | 1 W, 1.5 m | 1.5 or 0.5 m |
| Rack | [Vehicle installation](RADIO-HARDWARE.md#installed-radios) | Shared per set. Switchable racks have 5 and 35 W positions. An endpoint kit can override the installation. The antenna is fixed. |

**Authoring** — On a carried prefab expand **SCR_RadioComponent → Radio hardware → m_GRAYRadioKit**. Set **m_GRAYRackKit** on the rack prefab's **GRAY_VehicleEndpoint**. Empty settings use the table. Configure the [kit](../scripts/game/Radio/GRAY_RadioKit.c) once per prefab. A radio's selected equipment persists while the entity exists.

| Attribute | Meaning |
| --- | --- |
| Model | Auto follows prefab ancestry. Choosing a model sets sensitivity, bandwidth, deviation, squelch and the [voice family](#receiver-families-and-signal-lab) for both transmission and reception. |
| PowerMW / LowMW | Full power in integer milliwatts, 1–1,000,000. Zero inherits the preset. LowMW of zero uses the set’s normal power switch, −1 locks it, and a positive lower override gives two positions. |
| Socket | Auto uses the set's matching network or vehicle mount. Use a specific feed for a custom set. BNC offers 1 and 0.4 m, TNC offers 1 and 1.23 m. A family means the complete supported connection, including matching. |
| Antenna / FixedAntenna | Auto or an incompatible selection uses the first entry for that feed. FixedAntenna also blocks a mast cable. Unknown sets use the 1 W reference until configured. |
| SpareAntennas | Optional list of compatible catalog or numeric entries. A nonempty list replaces standard spares. The issued antenna stays in the cycle. |
| AntennaValue | For `WHIP_CM` enter 1–1000 cm, rounded to whole cm. For `INSTALLED_DBI` enter −40 to +10 dBi, rounded to 0.1 dB. For +2.5 dBi type `2.5`. A custom antenna is issued first and can cycle through the matching catalog and back unless fixed. Invalid values fall back to Auto. Other choices ignore this value. |

For example, a custom manpack can use PRC77 electronics, **PowerMW 3500**, **LowMW 100**, **Socket BNC** and **Antenna BNC_04M**. Its operator can select 0.1 or 3.5 W independently of the two BNC whips. The native frequency limits, tuning step, key and delivery cap still belong to Reforger.

**Vehicle feed** — On `GRAY_VehicleComms`, set `RackMountCm` to the local up coordinate of the feed in whole centimetres, 1–1000, with 260 as fallback. Set `RackRightCm` and `RackForwardCm` to signed local X and Z offsets from the hull origin. Supplying either offset rotates the whole point with the hull. Leaving both zero retains the original world-vertical height above the origin. All operators on the same set use that position. Enter whip length separately in its kit. For a 238 cm whip on a 320 cm mount, enter 238 and 320. Do not add the whip again to the feed. See [vehicle measurements and assumptions](ANTENNA-PATTERNS.md#stock-installation-audit). `RackRange` still controls native delivery.

**Replication** — [The controller](../scripts/game/Radio/GRAY_RadioOperator.c) accepts a step request for an owned, powered, tuned radio at most once per 250 ms. Clients send no proposed power or gain. The server chooses from the prefab or vehicle installation and acknowledges the requester. A portable uses one replicated integer on change. Each rack terminal has one packed integer for the set index, speaker selection, speaker level and changed power. The native endpoint carries tuning and the power switch. The server mirrors changes across the crew of that set. Intercom and spectators cannot step. The next active report check sees a changed selection even at rest. Normal hardware reports use the same eight RPC arguments. An external rack uses the ten cabin-loss bits for mount height and sends the vehicle position. The receiving dial shares an integer with the pose, leaving one integer for exact mW and the antenna code. Custom antennas use three previously unused bits. The two generic FM models use the last two model IDs. A ninth model ID would require a protocol change. Use matching builds on both ends. No extra per-listener lookup of the distant inventory is needed.

**Antenna model** — [ACRE2](https://acre2.idi-systems.com/wiki/user/basic-concepts) lists feed types and compatible devices, and describes frequency-dependent gain patterns. Its guide says the attached antennas are fixed. Here the catalog allows a compatible swap. Effective terminal loss includes the existing carried-radio calibration. Apply it once at each end. Incoming interference, town noise, atmospheric noise and lightning pass through the selected receiving antenna too. Transmit power has no effect on the receiver noise floor. The [directional term](ANTENNA-PATTERNS.md#applying-a-published-pattern) applies to a signal arriving on a specific path. A normalized cut can change direct or reflected strength independently of installed dBi. The same table serves received speech and co-channel interference. Diffuse noise retains scalar gain only.

- [PRC-68 reference](https://www.prc68.com/I/PRC68.shtml) gives 300 m short and 1.6 km long. On the 40 dB/decade ground wave, splitting the difference equally gives `20 × log10(1600 / 300) = 14.54 dB` more loss per short antenna. The shared rule gives 20.3 dB.
- The [PRC-77 guide](https://auscadet.wordpress.com/wp-content/uploads/2013/11/cadet-instructors-handbook-radio-set-an-prc-77-2007.pdf#page=7) lists both whips. The [AT-271](https://www.prc68.com/I/AT271.shtml) is 2.88 m without its base. The [PRC-25 planning distances](https://www.n6cc.com/prc-25-radio/) with these two whips are 3 and 5 miles. That ratio means `20 × log10(5 / 3) = 4.44 dB` between them. The shared rule gives 7.6 dB. Antenna length does not also raise the terrain sample.
- [RF-10 technical description, §§299–304, figs. 53–54](https://vu9967.cz/files/technika/rf-10/spoj_21-57-1_rf-10_technicky_popis_1_dil.pdf#page=54) gives gains relative to a reference dipole. The short whip loses 10.3 dB relative to the long one at 46 MHz. The [six-point curves](RADIO-EXPERIMENTS.md#rf-10-whips) replace the generic length and channel corrections on this pair. The [operating instructions](https://www.wd8das.net/RF-10/English-Operating-Instructions.pdf#page=4) give about 1 and 5 km in moderately wooded terrain. Field validation remains open.
- [R-107M power settings](https://excitapolonia.pl/en/museum-of-technics/technika-wojskowa/department_communications/r107m) and [manual §2.4](https://www.radiomanual.info/schemi/Surplus_EstEurope/R-107M_serv_RU_1977.pdf#page=4) distinguish the carried whip from a static installation. The game models the carried whip.

#### Choosing a radio and antenna

Pick the electronics first. Then choose the installation, power and antenna. A handheld or manpack inside an enclosed cabin receives through the vehicle body. Turned-out crew and riders on top count as outside. An external rack uses its own antenna and mount. Neither the backpack slot nor vehicle size implies a gain bonus. The [Army's ATP 6-02.53, §§3-2 and 3-20](https://rdl.train.army.mil/catalog-ws/view/100.ATSC/0C45D378-25E0-438E-8881-749EF51DE080-1452191121290/atp6_02x53.pdf#page=27) describes the same transceiver in different installations.

**Electronics.** Use a named model for the five historical sets. Two generic analog FM choices let an author approximate other sets. The number names channel spacing in kHz. It does not change native dial limits, steps or which frequencies can hear each other. With Auto socket a generic portable uses the reference antenna unless a custom value is selected. Choose a socket such as BNC for operator swaps. Auto on a rack retains the vehicle whip.

| Model | Channel spacing | Modeled bandwidth | Test deviation | Sensitivity at 12 dB SINAD |
| --- | ---: | ---: | ---: | ---: |
| `FM_25_KHZ` | 25 kHz | 16 kHz | 3 kHz | 0.25 µV |
| `FM_12_5_KHZ` | 12.5 kHz | 11 kHz | 1.5 kHz | 0.22 µV |

These use the [Icom IC-F5130D VHF specifications](https://www.icomjapan.com/lineup/products/IC-F5130D/?open=3) as a reference. The model uses occupied bandwidth as a filter-width estimate, 60% of peak deviation for speech and the rated 12 dB as squelch. Both start at 1 W and use Modern analog voice. Narrower filtering rejects nearby channels sooner in the simulation. Smaller deviation also changes speech clarity. These presets add no new waveform. AM, HF skywave, frequency hopping, satellite links and digital codecs would need separate work. Digital in the lab remains a demonstration.

**Antenna.** Prefer the named antenna when available. For an unlisted vertical whip use `WHIP_CM` and enter its deployed length from base to tip in centimeters. Exclude the mast, vehicle and feed cable. Use `INSTALLED_DBI` if you know the net gain toward the other radio at the operating frequency. Enter a signed value, subtracting known cable and installation losses once. dBi measures gain against an ideal isotropic radiator. A plain dB value is a relative change. Zero dBi is valid. This replaces the length estimate. A power rating in watts says how much power an antenna can handle.

| Example | Model | PowerMW | Antenna | AntennaValue |
| --- | --- | ---: | --- | ---: |
| Small portable with a 40 cm whip | FM_12_5_KHZ | 1000 | WHIP_CM | 40 |
| Carried set with a 1.5 m whip | FM_25_KHZ | 5000 | WHIP_CM | 150 |
| External vehicle rack with a 2.38 m whip | FM_25_KHZ | 50000 | WHIP_CM | 238 |
| Same rack with measured −2 dBi and 1 dB cable loss | FM_25_KHZ | 50000 | INSTALLED_DBI | −3 |

These examples illustrate inputs. The [Army manual, §§8-97 to 8-100](https://rdl.train.army.mil/catalog-ws/view/100.ATSC/0C45D378-25E0-438E-8881-749EF51DE080-1452191121290/atp6_02x53.pdf#page=85) distinguishes physical length, electrical loading and the ground plane. A [2.38 m Comrod vehicle antenna](https://www.comrod.com/wp-content/uploads/VHF30512DB-HG.pdf) acts as a monopole on one band and a dipole on another. [Shakespeare's 42-inch manpack antenna](https://shakespeare-ce.com/military/product/mp-3088t-30-88mhz-multi-band-antenna/) lists −27 to 0 dBi over 30–88 MHz. A single peak rating can substantially overstate performance.

**Length estimate.** The [short dipole approximation](https://eng.libretexts.org/Bookshelves/Electrical_Engineering/Electro-Optics/Book%3A_Electromagnetics_II_%28Ellingson%29/10%3A_Antennas/10.06%3A_Impedance_of_the_Electrically-Short_Dipole) motivates scaling with squared length relative to wavelength. It describes radiation resistance. At 46 MHz a quarter wavelength is about 163 cm. Loading can make a shorter whip electrically resonant. Actual gain also depends on losses, tuning and direction. A custom length follows the [shared whip rule](#radio-hardware), up to 40 dB of loss. A custom whip uses the same mount and loss as a catalog whip of equal length. Only the mount or stance raises the terrain sample. An installed gain uses its negative as loss and stays constant across frequencies. See the [current comparison](RADIO-EXPERIMENTS.md#antenna-channel-sweep).

#### Terrain loss setting

`RadioTerrainLoss` in `$profile:VoiceSliderServer.json` runs from 0 to 1 and defaults to 1, the full calculated loss. It scales what hills, woods and towns take. Distance, antenna height, water, rooms and vehicles are unchanged. The server shares it with every player. Restart the mission after changing it. A client joining a headless server received both this and the vehicle setting, 26 December 2026.

Share of calls that open between two PRC-68s on the same 300 Everon pairs per distance:

| Distance | 1 | 0.5 | 0 |
| ---: | ---: | ---: | ---: |
| 500 m | 98% | 100% | 100% |
| 1 km | 69% | 94% | 100% |
| 2 km | 38% | 73% | 100% |
| 3 km | 30% | 57% | at least 93% |

#### Vehicle loss setting

`RealisticVehicleLoss` defaults to `true` in the host's `$profile:VoiceSliderServer.json`. Restart the mission after changing it. An older file with explicit `false` keeps the gentler behavior. See [server settings](RADIO-PHYSICS.md#server-defaults-and-assists).

- **True** uses the full calculated loss. A closed armored hull reached 67 dB in the test. This is a geometry estimate and can overstate shielding because rays miss seams and wiring.
- **False** reduces loss `L` to `30 * (1 - e^(-L/30))` dB. The 30 dB ceiling is a gameplay choice. A weak call can still disappear.

The policy applies once per enclosed handheld. A rack antenna outside the hull, turned-out crew and a wired intercom avoid this loss. Two handhelds known to be inside the same cabin do not cross the hull.

| Seat | Reduced (false) | Full (true, default) |
|---|---:|---:|
| Jeep, or turned out, or on top | 0 dB | 0 dB |
| Armored Humvee | 6–14 dB | 6–19 dB |
| Closed BTR-70 or BRDM-2 | 22–27 dB | 40–67 dB |
| Closed LAV-25 | 27 dB | 67 dB |

Calls that stay readable (quality 0.3 or better) between two standing PRC-68s at 46 MHz, over 300 random Everon paths per distance:

| Distance | Outside | 27 dB | 67 dB |
|---:|---:|---:|---:|
| 100 m | 100% | 99% | 0% |
| 250 m | 100% | 86% | 0% |
| 500 m | 98% | 33% | 0% |
| 1,000 m | 70% | 11% | 0% |

Rack antennas stay outside the cabin. Their own antenna gain, transmitter power and propagation losses still apply.

#### Laying the antenna flat

A carried whip stays upright by default, including when prone. A mission or another addon can set it on the server using the carried radio's `SCR_RadioComponent`.

```c
gadget.GRAY_LayFlat(dial, true);   // false stands it up again
gadget.GRAY_IsFlat(dial);          // works on clients too
```

All channels of one set share this state. An upright and a horizontal whip lose 16.54 dB together at 46 MHz. The readout shows **Crossed polarization**. Two horizontal whips assume parallel broadside alignment with no mismatch. The vertical pattern applies only to two upright antennas. Vehicle racks stay upright. The state uses the existing equipment value and adds no traffic. See [pair measurements](RADIO-EXPERIMENTS.md#polarization-of-two-whips).

#### Ground antenna

A [paired radio station](RADIO-RETRANSMISSION.md#place-a-station) can take either end of a standalone antenna cable from its operator. Station wiring requires one antenna per port. The stock RC-292 is limited to 20–76 MHz for this use. A passive mast cannot originate a call.

The stock RC-292 accepts **Connect radio to antenna**. The powered compatible radio with the highest selected output sends and receives through the mast. The antenna key cannot swap the disconnected whip. Power changes remain available. One radio fits per mast. Walking past cable reach, boarding, death, dropping the set or destroying the mast disconnects it.

| Setting on `GRAY_GroundAntenna` | RC-292 | Source |
| --- | ---: | --- |
| `m_iHeightCm` | 900 | [9 m mast](https://armyintelligence.tpub.com/is11325/Antenna-System-Rc-292-30.htm) |
| `m_fCable` | 20 | 20 m coaxial cable, same page. The run down the mast leaves 11 m. |
| `Socket` | Auto | Accept any removable antenna feed or specify one family. |
| `m_fGainDbi` | -1.8 | [-3 dBd for the OE-254](https://www.rami.com/product/oe-254grc/), which replaced the RC-292, is -0.85 dBi. About 1 dB is allowed for the cable, which is an estimate. |

[The code](../scripts/game/Radio/GRAY_GroundAntenna.c) reuses the vehicle rack path, so terrain, noise and interference all see the raised antenna. To make another mast, add the component, a `GRAY_GroundAntennaAction` and an `RplComponent` to any prop. The stock Soviet mast is not connected yet because no published gain has been found for it. See [the check against the manual](RADIO-EXPERIMENTS.md#ground-antenna-check).

### Distance

Loss along flat ground follows the ground wave between two low vertical antennas. The wave reflected off the ground nearly cancels the direct one, so loss grows by 40 dB for each tenfold distance. The surface wave makes a low antenna work as if it stood higher, about 4 m at 46 MHz over average ground (permittivity 15, conductivity 0.005 S/m).

`loss over free space = 10 log10(1 + (d λ / 4π)² / ((h1² + g²)(h2² + g²)))`

`h` is each antenna's height above the smoothed ground, `g` the surface wave height and `λ` the wavelength. Nothing in it is fitted. It replaced a curve set from ACRE2's range guide. See [the check](RADIO-EXPERIMENTS.md#ground-wave).

The loss of the whips themselves follows [one rule for every set](#radio-hardware).

These distances do not set or enlarge Reforger's transport limit. R-148 and AN/PRC-148 are distinct sets.

**Reference pair in the diagnostics.** The [live model](ANTENNA-PATTERNS.md#model-contract) computes surface loss independently of both radios. For comparison with earlier tests the distance and antenna steps in the receiver readout split their sum around a 28.3 dB reference pair. The laboratory's legacy ground-wave helper and `RadioHardwareV16.csv` retain that reference. Subtract 28.3 dB from `excess_db` to compare it with the live flat-ground term. Subtract the signed `tx_loss_db` and `rx_loss_db` once each when reconstructing dry power. Changing the historical reference cannot change live reception.

The receiver measures every new path with the configured terrain detail before using its power. A burst can span several frames. When a call is already open, its carrier gets a due refresh first. New measurements then fill the remaining slots, up to eight measurements in the batch. After the first elapsed millisecond no additional path starts. The last one may finish later. Between 25 ms controls, only unfinished starts can wake the path solver. They cannot advance the audio envelope or select a winner.

A rotating pass refreshes existing routes. It budgets one to three paths per control based on active count and elapsed time, aiming for two passes within the initial 1.25 s projection. Above ten active routes an extra slot, when time permits, favors the current carrier, close competitors in received power, unplaced or changed links and paths within 300 m. At that distance the 6 m movement trigger equals 2% of separation. Distance changes scheduling priority only. A powerful distant transmitter can still capture the channel.

[Consecutive reflection checks](RADIO-EXPERIMENTS.md#receiver-service-and-reflection-checks) keep their priority. When two in a row consume the normal measurement interval and ordinary turns remain, the receiver can use one additional millisecond tick for due links. It can start one due measurement even if the verification crossed both ticks. This allowance cannot advance an early movement refresh or add turns. A single ordinary turn cannot be taken by a verification twice in succession. Initial acquisition keeps its own budget.

The server sets `RadioPathDetail` for every listener, including radio returns. The Workbench terrain menu can override it for comparisons. Economy (0) caps samples at 64 intervals and refreshes after 500 ms, Balanced (1, default) uses 128 and 250 ms, High (2) uses 256 and 200 ms. After a 6 m move the respective minimum waits are 200, 125 and 100 ms. Refresh the terrain profile after horizontal movement of 2% of separation, clamped to 0.1–2 m. Within 3 dB of squelch the tolerance is at most 1 m. Each measurement updates the ground under moving antennas. Changing between land, sea and fresh water triggers a new profile. Height changes can update clearance against cached ground. Standing, crouching and prone antenna heights are 1.50, 1.05 and 0.38 m. The whip stays upright in every stance, so only its height changes.

Both endpoints probe for rooms or occupied vehicle roofs at most once per 400 ms. A room costs what its [real walls](RADIO-EXPERIMENTS.md#walls) let through. A seat inside a vehicle costs what [its real body](RADIO-EXPERIMENTS.md#vehicles) lets through, limited by the [vehicle loss setting](#vehicle-loss-setting). Turning out costs nothing. Single walls between outdoor players are not traced. The Site model estimates towns and woods by density. An identified external rack uses the [vehicle’s configured height](#changing-hardware) and skips the loss of its own vehicle, because the antenna is outside. Two handhelds in one vehicle hear each other directly.

The radio rests closed between calls. The engine can play a packet before the first script tick sees it, so an open resting state let the start and tail of a dead call through. A new call stays silent for up to 750 ms while its sender's position arrives, then uses clear quality with the selected receiver filters for a single call. Several simultaneous calls with unresolved positions bypass the envelope. A position lost during a call keeps the last treatment for the same time. The game's talker row uses the same decision, with a 400 ms hold so a fading call does not blink. With calls on two dials at once the shared output stays open if either has a signal, so a dead call on the other dial can still be heard.

Movement changes path power on the tuned frequency. Reforger still controls delivery. Paths with less than 2 m of horizontal separation use slant distance, a 1 m loss floor and zero terrain diffraction. Missing geometry without a fresh motion sample and unresolved overlaps bypass the envelope, preserving speech with the carrier off. Check ready and bypass counts before interpreting link quality. A 70 ms packet gap releases the controls at the next control tick. The idle graph defaults to zero carrier. New traffic can reclaim the bus within the 150 ms overlap window. Hardware also ages each caller separately at 70 ms for same-channel competition, even while another caller keeps the shared bus active. A separate 150 ms guard covers overlapping dials and intercom. An active intercom bypasses radio filtering for the shared output.

### Delivery coverage check

Delivery must include every supported open link. A single counterexample fails that check.

Reforger drops everything beyond the transmit range, so [GRAY_RadioReach](../scripts/game/Radio/GRAY_RadioReach.c) sets carried radios, deployable radios and all stock or automatic racks to cover the whole map. On Everon that is 18,828 m. In the model, 1 W hilltop pairs stayed open to 12.6 km, the farthest pair tested, so the map is the limit and not the set. Squelch still decides what a listener hears. Base stations and wired intercom keep their own values. A positive rack override can shorten a custom installation’s delivery below the host limit.

`RadioDeliveryMetres` in `$profile:VoiceSliderServer.json` caps this. Zero (default) covers the map. A lower cap saves traffic but cuts calls off hard at that distance.

See [delivery cost](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery).

### Live server benchmark

**Recording starts automatically every mission.** New host profiles use `"RadioBenchmarkSeconds": 10` in `$profile:VoiceSliderServer.json`. An omitted key also means 10 seconds. An existing explicit `0` or negative value disables the recorder and its sampler. Positive intervals are clamped to 5–300 seconds. Restart the mission after editing. No client setting, diagnostic overlay or debug executable is required. Logging never starts a test call or records speech.

At startup the host prints `[VoiceSlider] server direct_acoustics=1 benchmark_seconds=10 vehicle_intercom=1 vehicle_racks=1 radio_speakers=1` with the effective policy. First-write messages give the session ID for the server and direct files. Each confirms that at least one destination accepted that batch. Check for path warnings if either copy is missing. The interval health checks below run with the recorder.

Collect the CSVs beside each process's `console.log`. The [server](../scripts/game/Radio/GRAY_RadioBenchmark.c) writes `RadioServerV8.csv`, `RadioClientsV4.csv` and `DirectVoiceV1.csv` to both `$logs:` and `$profile:`. The profile is the cumulative archive. Use one copy per interval. Each [listener](../scripts/game/Radio/GRAY_ClientWindow.c) sends one report with the original 38 integers plus 11 for direct voice. The host adds session, receipt time, player number, RTT and loss. There are no names, account IDs, positions, frequencies, audio samples or periodic console messages. An older 38-value report still produces a radio row only.

**Direct voice.** Join the two host listener files on `session_utc`, `end_utc` and `player`. Check that `elapsed_ms` agrees. These are local workload counters from a listener, independent of who used push to talk.

| DirectVoiceV1 columns | Interpretation |
| --- | --- |
| `passes`, `acoustic_passes`, `peak_bodies` | Roster refreshes, refreshes using the acoustic model and maximum remote bodies sampled on one refresh. A spectator or the distance-only control has zero acoustic passes. |
| `direct_ms`, `peak_direct_ms` | Total and longest direct roster refresh, including distance, language, marker selection and stale entry cleanup. This time is already in `mix_ms`. Divide the total by passes for cost per update or by listener frames for amortized cost. Individual sub-millisecond updates can round to zero. |
| `evaluated`, `muffled`, `blocked` | In-range acoustic evaluations and their positive filtered or zero-gain results before gain-slot rounding. The remaining evaluations are unfiltered. Excludes out-of-range and individually muted sources. |
| `surveys`, `traces`, `peak_traces` | Seat surveys, all direct collision queries and the maximum such queries in a single pass. Includes the fan, gun ring, low doors and section checks. Radio rays are independent. |

### Checking a live host

Start with [the session report](Measure-SliderSession.ps1). Point it at one server session folder or the profile archive. It selects the latest recorded mission unless you pass `-SessionUtc`. Supply the actual interval for full-window checks. Log rotation, a truncated final row or a server crash can leave the end of a session unrecorded. Compare the last timestamp with the server console and process history.

```powershell
.\external\Measure-SliderSession.ps1 -Directory 'D:\SliderTest\session' -IntervalSeconds 10 | Format-List
```

| Console warning | What to compare |
| --- | --- |
| `health.frames` | A frame reached 250 ms or a full window averaged under 15 FPS. Compare the measured work on that frame, the first window and later play. |
| `health.radio` | The measured paths used at least 25 ms in one frame or 10% of a full interval. Inspect the five costs on the peak frame and correlate them with actual activity. |
| `health.capacity` | The interference queue dropped or expired work, first hardware reports hit a limit, or an in-range panel found the public pool full. Check recovery and first words. Repeated panel checks can refer to one waiting source. |
| `health.listeners` | A report was rejected or two full occupied intervals had no reporting slots. Check spawn state, client versions and log destinations. |
| `radio.log-slow` | A completed log flush took at least 50 ms. Check disk latency, antivirus and the log destinations. This timer is separate from radio work. |

Each key warns at most once per minute. A later recurrence can include a suppressed count. The CSV retains the interval counters. These warnings are investigative thresholds. They do not alter routing or restart the mission.

V8 adds station work, server allocation samples and coverage to the V7 columns. `station_checks` counts the outer seat or exterior maintenance pass. `endpoints_issued` and `endpoints_revoked` count attached and explicitly released station radios. Counts can differ during occupancy, across windows and on engine teardown. After dismount check the actual endpoints. `peak_sources` and `peak_standby` are maxima at speaker passes and may occur at different times. The server checks up to four waiting panels each pass. `panel_checks_limited` counts in-range checks refused by the source cap.

`client_slots` counts unique accepted reporting slots within an interval and `client_rows` counts admitted reports before writing. Compare the latter with the client file. `allocation_kb` samples the engine allocation counter at flush time. Check its trend after cleanup alongside OS memory usage. `previous_flush_ms` is the previous flush's elapsed time. A slow final write can appear only in the console.

The [paired station](RADIO-RETRANSMISSION.md) adds five columns. `site_steps` counts active station passes, `site_links` counts input measurements, `site_probes` counts output discoveries and `site_returns` counts listener assignments. `site_ms` is part of `dispatch_ms`. Keep the existing `relay_ms` for replicated background sounds.

The listener also writes `$logs:RadioLocalV1.csv` with the local end time in Unix seconds, the same 38 values and four local counters. `spectator_callbacks` counts identified spectator receive callbacks. `spectator_gaps` counts intervals of 250–900 ms between consecutive callbacks from the same speaker on the same dial and tuning. `peak_gap_ms` is the longest such interval and `gaps_past_mix` counts those reaching the previous mix expiry. These fields add no network traffic. A gap can include silence or a natural pause. Compare with continuous speech and listener audio before diagnosing packet loss. Account for clock offset and report delivery when matching local rows to the host.

Files close after each flush. A normal game end includes the final partial server window. Empty server intervals without players or work are skipped. A respawn starts a fresh listener window. A failed destination is skipped on later writes and produces a rate-limited warning. If both copies fail for the server file, recording stops for that mission. Losing both copies of the host's client file stops client reporting. Losing both direct copies stops only the direct output. A local write failure alone leaves reporting to the host intact.

The host buffers up to 128 listener reports per flush. A full buffer, an incorrect field count or another row from the same player inside half an interval increments `client_reports_rejected`. Check this alongside the roster and actual coverage. A missing report does not imply an idle listener. This buffer is separate from the rate limit on sharing transmitter equipment.

**Compare matching policies.** The server file includes `vehicle_loss_full`, `fading_full`, `squelch_assist`, `ground_reflection`, `crowding`, `full_duplex`, `terrain_share`, `path_detail` and `hardware_cap`. These are mission defaults. The listener’s `detail` records the effective setting including diagnostics. Archive each set of files with the build, test phases and server configuration. Server V6 and client V4 include the breakdown of the busiest radio frame. Keep older V5/V4 and V4/V3 pairs separate. Numeric player IDs only have meaning within one session. These files append across missions. Rotate the files together between sessions and limit access to the match team.

To inspect the last six intervals in PowerShell, run this from one server log directory or the profile archive after the first row appears. Read a copy if your spreadsheet locks files for editing.

```powershell
Import-Csv -LiteralPath .\RadioServerV8.csv |
    Select-Object -Last 6 |
    Format-Table end_utc, players, fps, min_sample_fps, senders, peak_work_ms, worst_frame_ms, slow_radio_frames, waiting, expired, dropped
```

For the latest mission, rank matching listener windows by slow frames involving Slider, then by peak direct time. The two maxima for direct time and collision count can occur on different updates. A missing join needs a coverage check before drawing conclusions.

```powershell
$session = (Import-Csv -LiteralPath .\RadioServerV8.csv | Select-Object -Last 1).session_utc
$listener = @{}
Import-Csv -LiteralPath .\RadioClientsV4.csv | Where-Object session_utc -EQ $session | ForEach-Object {
    $listener["$($_.end_utc)/$($_.player)/$($_.elapsed_ms)"] = $_
}
Import-Csv -LiteralPath .\DirectVoiceV1.csv | Where-Object session_utc -EQ $session | ForEach-Object {
    $row = $listener["$($_.end_utc)/$($_.player)/$($_.elapsed_ms)"]
    if ($row -and [int]$row.frames -gt 0) {
        [pscustomobject]@{
            End = $_.end_utc
            Player = $_.player
            Bodies = $_.peak_bodies
            Passes = $_.acoustic_passes
            PeakMs = [int]$_.peak_direct_ms
            MsPerFrame = [math]::Round([double]$_.direct_ms / $row.frames, 3)
            MaxTraces = $_.peak_traces
            SlowMod = [int]$row.slow_mod_frames
        }
    }
} | Sort-Object SlowMod, PeakMs, MsPerFrame -Descending | Select-Object -First 10 | Format-Table
```

Use the server file to rank the total cost of radio operations.

```powershell
$s = Import-Csv .\RadioServerV8.csv; $t = ($s | Measure-Object elapsed_ms -Sum).Sum / 1000
'dispatch_ms','drain_ms','relay_ms','speaker_ms','station_ms' | ForEach-Object { [pscustomobject]@{ Cost = $_; MsPerSecond = [math]::Round(($s | Measure-Object $_ -Sum).Sum / $t, 2) } } | Sort-Object MsPerSecond -Descending
```

To list players by how much of their frame time the mod took:

```powershell
Import-Csv .\RadioClientsV4.csv | Group-Object session_utc, player | ForEach-Object { $g = $_.Group; $ms = ($g | Measure-Object elapsed_ms -Sum).Sum
    [pscustomobject]@{ Player = $_.Name; Fps = [math]::Round(1000 * ($g | Measure-Object frames -Sum).Sum / $ms); ModPercent = [math]::Round(100 * ($g | Measure-Object mod_ms -Sum).Sum / $ms, 2); SlowFrames = ($g | Measure-Object slow_frames -Sum).Sum; SlowFromMod = ($g | Measure-Object slow_mod_frames -Sum).Sum } } | Sort-Object ModPercent -Descending
```

**Run a comparison.** Record at least a minute each of idle players, one stationary group call, several overlapping calls on different faction keys at the same frequency, then moving transmitters. Repeat at similar player counts with `RadioInterference` disabled. Note the UTC times of phase changes and keep delivery range fixed. Compare server frame rate, the busiest radio frame, queue age and lost updates. Repeat with recording disabled to check observer cost.

| Question | CSV fields and interpretation |
| --- | --- |
| When and how busy? | `session_utc` and `end_utc` are Unix seconds. `players` is the connected count at row end. `elapsed_ms` is actual wall time. Divide counts by this duration in seconds to compare rates. `delivery_m` and `interference` record host policy. |
| Did the server slow down? | `frames` and `fps` use the world frame counter and elapsed time. `min_sample_fps` is the slowest roughly one-second sample, or −1 before any sample. It cannot isolate a single hitch. |
| Where did radio time go? | `dispatch_ms` includes native hardware routing, cache hits and immediate interference. `drain_ms` covers deferred batches. `relay_ms` covers background sound routing. `speaker_ms` covers the periodic public speaker pass. `station_ms` covers outer vehicle station maintenance. Sum the five columns for measured time across `work_frames`. Speaker delivery counts can overlap the other totals. `peak_work_ms` is their largest summed time in one frame in the interval. Millisecond rounding can hide short calls. |
| Which hitches were radio? | `worst_frame_ms` is the longest server frame and `worst_frame_radio_ms` the radio work inside it. `slow_frames` lasted 50 ms or more. `slow_radio_frames` are those where radio took at least a quarter. |
| Which operation peaked? | For the **same** frame as `peak_work_ms`, read `peak_dispatch_ms`, `peak_drain_ms`, `peak_relay_ms`, `peak_speaker_ms` and `peak_station_ms`. Their sum must match. On a listener, `peak_frame_ms` is the whole-frame interval for `peak_mod_ms`. Check `peak_callback_ms`, `peak_receiver_ms`, `peak_mix_ms` and `peak_readout_ms`. The remainder includes controls and body markers. The first maximum wins ties. This frame can differ from the slowest whole frame. |
| Is the server slower while people talk? | Compare `talk_ms / talk_frames` with `quiet_ms / quiet_frames`. A frame counts as talk within a second of a hardware report. A frame-rate cap hides small differences. |
| What did players see? | The client file has the same frame, hitch and call or quiet split for each player. `mod_ms` includes mixer updates and incoming events. `receiver_ms`, `mix_ms` and `readout_ms` break down the update loop. `callback_ms` counts incoming radio packet, equipment and interference processing outside that loop. Do not add the parts to `mod_ms` again. `terrain_paths` counts path scans. `width`, `height` and `detail` give screen size and the effective terrain setting. A player's first row includes loading hitches. |
| How much did the server forward? | `senders` counts distinct reporting controllers. `reports` counts accepted hardware reports. `hardware_forwards`, `rival_updates`, `rival_clears` and `relay_forwards` count attempted recipient deliveries. `relay_batches` counts sound batches. `hardware_limited` counts recipient rate limits and `relay_limited` counts batches refused before dispatch. |
| Did new callers get equipment data? | Compare `hardware_starts` and `hardware_start_limited` across eligible listener destinations at key-down. A first report can be refused when credit is exhausted. Correlate with late paths, fallback and the first spoken word. |
| Is pacing working? | `hardware_cap` is the sustained per-listener rate. `hardware_peak` is the highest number admitted to one listener in a trailing second, including burst credit. `hardware_paced` is the recent repeat subset of `hardware_limited`. Subtract it to find other contention. These counts do not measure lost speech. |
| Is propagation keeping up? | `cache_hits` bypassed new interference jobs. `solved` counts completed jobs. `deferred` entered the queue, `merged` replaced pending work. `peak_depth` and `waiting` show maximum and ending backlog. A rising backlog across rows is more concerning than an isolated burst that clears. |
| Were updates late or skipped? | `peak_age_ms` and `age_100ms` track the maximum age and count aged at least 100 ms among delayed jobs with a surviving report, in simulation time. `expired` counts jobs aged at least 500 ms and is included in `cancelled`. Other cancellations include release and retune. `dropped` means the queue was full. Investigate recurring expiry or drops first. |
| Did the receiver keep up? | `radio_callbacks` counts delivered field callbacks. `overdue_callbacks` counts callbacks waiting at least 750 ms for a first geometry sample. Several can belong to one sender. Legacy `overflow_callbacks` measured fixed-capacity rejections. `fallback_ticks` counts controls that used shared or unresolved routing. Separate intended wired or mixed-dial overlap from an overloaded single channel. Check these before crediting a speedup. `client_reports_rejected` counts invalid lengths, frequency limits and full reporting buffers on the server. |
| How was the connection? | The host samples each reporting peer’s engine round-trip time in microseconds (`rtt_us`) and loss ratio in parts per million (`loss_ppm`). A negative value means there is no measured connection, including the local host. These are point samples. They do not measure bytes, codec delay or audio CPU. |
| What did speakers add? | The last nine server fields count ticks, peak listeners, starts, scheduling milliseconds, hardware deliveries, relays, rival messages, seeds and candidate checks. The message counters are subsets of the main totals. Avoid double counting. |

**Duplex counters.** In `RadioClientsV4.csv`, `full_duplex` is the policy at report time. `keyed_frames` counts local TX, `blocked_callbacks` records rejected receptions and `concurrent_callbacks` records admitted same-set receptions during local or shared PTT. `contested_frames`, `anonymous_frames` and `held_frames` count frames with competitors, an unidentified interferer and a retained transmitter EQ. `shared_unmarked_frames` flags conflicting player levels or concurrent blocked and open voices on the shared return. The listener's `voice.shared-level` warning identifies gain conflicts. `peak_interferers` is a maximum. Frame counts can overlap. A callback is neither a distinct person nor proof of audible output.

Timers cover the named routing operations. They exclude client DSP, native voice encoding, packet bytes and unrelated server work. Compare with engine network and frame measurements before attributing a slowdown to radio. See [recorder verification](RADIO-EXPERIMENTS.md#server-benchmark-verification).

### Other transmitters

With **RadioInterference** on, [decoded voices and anonymous carriers](RADIO-PHYSICS.md#multiple-transmitters) on the same receiver and channel compete by received power. Another faction's carrier can degrade a call even though the listener cannot decode its voice. Without a wanted call there is no voice to process.

- [GRAY_RadioRival](../scripts/game/Radio/GRAY_RadioRival.c) sends one native radio message per foreign faction key with each position report. The engine finds the receiving radios.
- The server sends an anonymous tag and signal strength in dBm. Coordinates stay on the server. The receiver applies its own antenna and cover to matching rival powers before combining them.
- The server checks the −130 dBm traffic cutoff after accounting for the receiving antenna, before local cover. It skips a radio lookup if the short PRC-68 whip would hear the signal or even the vehicle antenna would miss it. It sends reference power so the client applies gain once.
- Each sender reuses unchanged power for up to five seconds, including signals too faint to send. Any movement, change of frequency, set, power, antenna, mount, antenna height, tilt, transmitter cover, terrain model, curvature or rubble invalidates the result. Unfinished density samples cannot enter the cache. A sender keeps 128 listener entries plus one shared overflow entry. Release clears them.
- [Server queue](../scripts/game/Radio/GRAY_RivalQueue.c) — Cached readings and ordinary voice bypass this queue. For new interference work the ordinary allowance ends after 24 fresh starts or 2 elapsed milliseconds, whichever comes first. Each exact, successful reuse can fund one extra ordinary attempt up to 48 total. A rejection earns nothing. The server finishes the current operation before checking the clock again.
- Up to 768 entries can wait. A newer report for the same sender, listener and dial keeps its place and the original slot deadline. Once that deadline passes, a live replacement uses its own deadline. Delayed work checks both radios, the listener body, the current report and its actual age. Work aged 500 ms or more expires. If the queue fills, a new request can be refused and interference briefly understated.
- Backlog service uses the time left at the front of the queue and the observed simulation step. Only work needed to keep pace may use the 6 ms start cutoff. The usual ceiling of 48 rises to at most 96 after two consecutive pressure readings. Normally both frames predict fewer than one spare frame at 48. When exactly 744 slots are waiting on the submitting frame and the step is longer than about 48.39 ms, even 72 attempts per step fall short over a full 500 ms. This can serve as the first reading. The next frame still has to confirm pressure. A blocked queue may retire up to 384 total entries within the original 2 ms interval when the extra entries are missing or expired. It stops at live work. See [deadlines and cancellation](RADIO-EXPERIMENTS.md#anonymous-interference-deadlines) and [burst limits](RADIO-EXPERIMENTS.md#simultaneous-transmissions-and-reception). Native routing, radio discovery and packet costs are additional.
- A controller release or switch ends the previous report immediately. A 200 ms watchdog also checks key and power. Routes without an accepted controller key use the 300 ms capture gap as a fallback. The server cancels queued work on release. A missed clear expires after the 2.5 s report lifetime and the next check.
- On the Workbench host, **Save gameplay CSV** also logs `GRAY radio interference` with current and peak queue depth, deferred, merged, cancelled and dropped counts, and the largest elapsed span in a frame. See [sustained load and frame time](RADIO-EXPERIMENTS.md#sustained-load-and-frame-time).
- Radios on a key that belongs to no faction are not covered. Flutter is not applied to the unknown transmitter.
- Nearby transmitters on other frequencies can [desensitize carried radios](RADIO-EXPERIMENTS.md#radios-side-by-side). `RadioCrowding` defaults to true. Set it to false to skip only that search. It checks inventory radios on other players within 120 m, excluding installed sets and the sender's own radios.
- Set `RadioInterference` to false to disable both nearby reports and co-channel competition. The separate [duplex policy](RADIO-PHYSICS.md#duplex-and-capture) still applies.

Tested on 25 December 2026 with a second client, a simulated friend and the host 250 m away on the other faction's key. All used PRC-68s at 46 MHz.

| Unknown transmitter | Friend's quality |
| --- | ---: |
| Silent | 1.00 |
| Equally strong | 0.23 |
| 16 dB weaker | 0.73 |

An earlier run beside the listener, 106 dB stronger, gave 0.00. Releasing the key cleared the interference within about a second.

The table records the earlier triggered-release test. The [live duplex and combined-power checks](RADIO-EXPERIMENTS.md#duplex-and-capture-checks) cover the newer receiver. Repeat the foreign-carrier test under load.

### Shared receiver limits

Each receiver keeps one active record per delivered sender, dial and frequency. Reuse expired records and trim a cold pool on later traffic. Geometry still has a bounded budget. A call that has yet to get a geometry slot cannot open an unfiltered fallback. The [17-caller replay](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load) checks this change. When dials, frequencies or overlapping unresolved links cannot share a filter, the receiver can bypass the gameplay envelope. During bypass, the isolated graph stays installed with stock EQ, unity speech and zero carrier. Native quality processing stays disconnected. On a common channel, follow the strongest eligible signal, sum competing powers and share voice gain according to their relative strengths. A small reversal can retain the previous transmitter EQ. The [per-speaker gate](RADIO-PHYSICS.md#multiple-transmitters) reduces weaker marked transmissions while preserving direct speech, other authorized routes, intercom and spectators. A shared filter cannot cleanly demodulate two overlapping voices. The same physical radio may have multiple dials. Half duplex blocks all of them while it transmits.

[Receiver shortcuts](RADIO-EXPERIMENTS.md#radio-optimization-follow-up) skip terrain and effects when a mixed-route overflow or intercom already forces the bypassed mix open. Mixed dials still need measurements to keep inaudible calls silent. A missing sender still gets a chance to resolve. Reuse the local noise floor until the receiver, mount or frequency changes, the listener moves over 10 m or outstanding map data arrives. Lightning detection continues in dry weather.

Flutter reuses its fixed wave directions and the last result for identical positions, frequency and scattering strength. Mountain reflections still scan all 360 bearings per search. A bearing stops when the other antenna owns the remaining ground. Only slopes above both antennas can contribute power in this model. Lower slopes can still block the horizon. The slope count and mean woods now describe contributing candidates. These shortcuts leave the search cadence and radio delivery range unchanged.

Keep weak paths in the contest. A signal below squelch can still narrow the lead of an audible caller. Bypassing processing also leaves routed speech audible, whereas a calculated closed gate silences it. A future shortcut based on received power must preserve both behaviors, account for the best possible antenna and environmental gains, and expire as either endpoint moves.

### Signal flutter

[Multipath](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1406-2-201507-I%21%21PDF-E.pdf#page=6) creates localized peaks and dips. At 46 MHz half a wavelength is 3.26 m. Crossing a dip while walking takes longer than driving through it. The model uses the same wave pattern for the same positions, frequency and scattering. It adds no per-tick random roll. Nearby moving reflectors are outside this model.

The host selects the depth with `RealisticRadioFading`. In **GameCode → Radio propagation → Realism → Signal flutter**, compare these choices on the same path. The Workbench selector starts on **Server** and only overrides your local preview and receiver.

| Setting | Sound and signal |
| --- | --- |
| Server | Follows the host. True selects Full by default. False selects Reduced. |
| Off | No flutter. Distance, terrain, antenna, noise and interference still apply. |
| Full | Uses the simulated variation, including gains and deep nulls capped at −30 dB. A weak call can drop and recover as you walk. |
| Reduced | Keeps the peaks and dips in place. Compresses ±3 dB to ±0.25 dB and ±10 dB to ±0.38 dB. Approaches ±0.5 dB at most. Within 1 dB of squelch the limit shrinks to half the distance to the threshold. Flutter alone cannot move the carrier through that threshold. |

In **Panel → Realism**, the first amount is the applied change. **Raw** precedes compression and **K** is the steady-to-scattered power ratio in dB. Red marks the opening threshold. The grey line below marks the FM hold limit. **ACQUIRE** means sufficient carrier power to open squelch. **HOLD BAND** requires a previously open call. **BELOW** means the signal is out of that band. This PRC-68 probe shows thresholds, so inspect **Live hardware** to confirm what an actual listener decoded. The footer shows hull policy, FM holding band and effective off-channel crowding.

**Ground reflection** starts on **Server**. With `RadioGroundReflection` on, a clear elevated path can have [one coherent ground return](RADIO-PHYSICS.md#ground-reflection-in-motion). Low links retain the ordinary ground model. The return changes with motion even between terrain samples. Workbench can force the contribution off or on. Mountain bounces remain a separate [experimental search](RADIO-EXPERIMENTS.md#cost-of-optional-reflections).

To listen, choose **Panel → Signal lab** and **Preview input → Driving behind a hill**. Select **Play signal** once per mode. It uses a PRC-68 at 46 MHz, 3 dB above squelch before flutter. See [comparisons and limits](RADIO-EXPERIMENTS.md#flutter-depth-and-speech-quality).

### Inspect a reflection

Open **GameCode → Radio propagation** in a diagnostic build. Start with **Panel → Reflections**.

| Question | Controls and readings |
| --- | --- |
| What reached my receiver? | Use **Source → Last receive**, **Test MHz → Auto** and **Hold path** off. **LIVE** follows the selected carrier while it has a usable path. Watch **Predicted**, **Applied**, **Open margin** and **Lead** as either endpoint moves. The panel waits when there is no measured carrier. |
| Can I reproduce a dip alone? | Use **Source → Look ahead**, **Look ahead → 500 m**, **Test MHz → 46**, and both antenna heights at 80 m over open terrain. Stop turning, enable **Hold path**, then vary either height. Look for a sign change in the cross term. **PROBE** uses PRC-68s. **Realism → Ray probe whips** changes their orientation on the two ray panels only. |
| Where did the ray go? | Set **World trace → Reflected rays**. Blue connects the terminals. The bent path meets the surface at the reflection marker. The gold line is the surface normal. The grey line spans the fit. The RX height plot covers one wavelength either side of the current height. Red squares and world markers identify opposing phases. A nearby cancellation can still leave plenty of signal. Gaps indicate unsupported heights. |
| How much comes from other directions? | **Panel → Scatter** shows twelve simulated waves relative to their steady component. Bars show the in-phase component. There are no terrain coordinates for those waves. Enable **Realism → Mountain bounces** only for a deliberate search. Hold still and match R1–R3 to the coloured paths. Each percentage is a share of total hillside power. Travel lag omits unknown surface phase. |

**Save a sample** with **CSV contents → Reflections** and **Save CSV now** on either ray panel. **Save gameplay CSV** also appends recent measured links to `$profile:RadioReflectionsV2.csv`. Each row contains the surface, footprint, field components, phase, nearest 180° crossing, applied level and reason. Blank geometry means no usable fit. A blank phase means no coherent contribution. Receiver counters repeat across rows in one save. Compare changes between snapshots instead of summing across senders.

**Checks** counts fresh priority measurements. **Deferred** counts control ticks with a request still waiting. **Reused** counts fitted links updated without a new endpoint measurement. In the CSV, `requests` counts individual candidates, including ones resolved on that tick. The subset `crossings` counts predicted squelch and capture boundary changes. A prediction can repeat across ticks. `expired` counts pending turns that lost eligibility or priority. `reads` counts full terrain profiles on the link. `receiver_ms` includes the entire receiver. Turn **Mountain bounces** off, set **Ground reflection → Server**, **World trace → Hidden** and **Source → Off** when finished.

### Signal readout

In a diagnostic build, enable **GameCode → Radio propagation → Signal quality** to open this panel. It starts off, even if an older listener profile saved `signalReadout` as true. While enabled, a box at the top right shows the incoming call on this player’s receiver. Its large number is the final input quality from 0 to 1. Without an incoming call, the operator transmitting sees TX, the tuned frequency and the duplex rule. To see the remote margin, inspect the listening client. A transmit indicator alone cannot prove remote reception.

| Quality | Word | Voice over noise |
| --- | --- | --- |
| 0.70 and up | Clear | 21 dB or more |
| 0.45 to 0.69 | Good | 13.5 to 21 dB |
| 0.20 to 0.44 | Noisy | 6 to 13.5 dB |
| Under 0.20 | Barely | under 6 dB |
| 0.00 | No signal | squelch closed, or the voice is buried |

- Most good FM links remain close to 1.00. Near the threshold the PRC-68 can lose much of its clarity in about 5 dB. **Holding weak carrier** shows how many dB are left before the lower closing threshold. A call starting at the same level can stay silent. Unsquelched sets fade into the noise.
- **dBm** is the received strength. It is negative, and closer to zero is stronger. The level needed depends on the receiver and on local noise.
- When two people talk over each other on one channel, the number includes the loss from the clash. The other caller is listed below with their own quality.
- Lightning crackle is added after this number, so a strike can be heard while quality stays high. The list shows each strike's strength for 1.5 seconds.
- **Measuring** means the sender's position is not known yet, or was lost during the call. **Simulation off** shows the game's own quality. **Listening test is on** means a **Source** is active with the Listening test, Receiver lab or Signal lab panel, which process the sound themselves. Set **Source** to **Off** to return to live calls. With any other panel, Source only draws a path and the simulation stays on.
- The words are our judgment of the sound, not a standard.

#### What the model reports

Quality is a summary for people. The radio model also reports these values for every measured call in [GRAY_LinkReport](../scripts/game/Radio/GRAY_LinkReport.c), for later receiver and voice work to use. The first three appear in the box.

| Value | Meaning |
| --- | --- |
| Signal over noise | Received strength over the noise floor of this set at this place. The floor is thermal noise in the set's bandwidth, the set's own noise, man-made and sky noise, and rain. |
| Fading | Spread between recent peaks and dips, and how many dips a second the two players cross. Standing still reads steady, even inside a dip. |
| Interference | Lead over the strongest other caller on the channel, or over an [unknown transmitter](#other-transmitters). |
| Lightning | Strength of the current strike in dBm. |

Quality still drives the sound. None of these values changes the voice by itself.

**What changes the quality** — Under the number is a live list of everything helping or hurting the call, redrawn five times a second. Each line shows its size in dB. Red hurts and green helps. The dB lines run from the weakest signal this radio hears perfectly to the one received. The readout divides steady losses among the red lines by size, then accounts for interference. **Signal flutter** shows the actual FM quality change compared with the same call and interference without flutter. A change of −0.04 means four points on a 100-point scale.

- **Distance** assumes flat open ground, two standing players and a 1 W set. The lines below it cover everything that differs from that. Very close calls show **Close range** with strength to spare.
- **Antennas on both radios** compares the two whips with the reference pair.
- **Hills in the way**, **Antenna height and ground**, **Trees**, **Town buildings**, **Open water**, **Vertical antenna pattern**, **Crossed polarization**, **Indoors or under cover**, **Wet ground and leaves**, **Rain static** and radio noise appear only when they matter. **Quiet countryside** is a small gain because there is less man-made noise.
- The readout groups steps smaller than 0.35 dB into **Small effects together**. It shows flutter separately from 0.05 dB.
- **Too weak for this radio** gives the dB missing to open it.
- **Someone talking over it** is the loss from a second caller on the channel. **Unknown transmitter over it** is the loss from one this radio cannot decode. **DROWNED OUT** means it silenced the call.
- The digital demo shows dB only, because its quality does not follow dB in a straight line.

Closing the diagnostic readout releases its canvas. Its switch is local to the current listener session. Retail builds omit it. The normal speaking indicators and volume HUD remain independent.

## Try it

With a controlled character, open **GameCode → Radio propagation** in the engine diagnostic menu. Set **Source → Look ahead** and face a ridge. Enable **Hold path**, then raise **TX antenna** from 1.5 to 30 m. Watch the clearance and margin change without increasing the scan counter.

* **Look ahead** projects a virtual ground transmitter along the horizontal camera bearing at 250, 500, 1,000, 2,000 or 5,000 m. The header shows 3D antenna separation. Auto uses 46 MHz.
* **Source → Pin here** fixes a virtual transmitter at the current position. Walk away at least 2 m. Switch Off and back to place another pin. Auto uses 46 MHz.
* **Source → Last receive** follows the latest eligible Slider radio callback for 1.5 seconds. Auto uses its frequency. Native Q is the callback value. Without a replicated sender body the panel can show Q but cannot plot the path. Intercom and Slider spectator chat are excluded. Overlapping voices can switch the selected sender.
* **Hold path** freezes the endpoints and last observation. The other controls still recalculate the prediction. Release Hold to track movement or new traffic. Changing source clears an active hold.
* **TX antenna / RX antenna** set offsets above the transmitter and receiver origins. AGL shows actual height above the sampled ground. On vehicles this is an approximation.
* **Test MHz** changes only the prediction. Compare 38, 46, 46.2 and 54 MHz without moving. The 32 and 68 MHz extremes also fit the stock AN/PRC-68. The R-148 covers 38–54 MHz. Both have 200 kHz steps.
* **Active model** controls simulated squelch. **Models** shows the five predictions side by side. The header describes the terrain even if the active model ignores it. **Profile** shows Hybrid, Free space and either Single edge or the active alternative.
* **Signal scale** defaults to **Gameplay**, which uses the same distance and height fit as the live receiver and the squelch and quality of a PRC-68. It does not swap in the live sets' whips. Squelch opens at 0 dB of margin. Noise floor and sensitivity presets do not apply in this mode. The panel's antenna, reflection, cover and rival conditions are still added on top. Leave them at their defaults to compare base path power. The Realism panel shows the extra effects. **Lab 82, 92 or 102 dB** restores the earlier fixed budgets of tolerable path loss for comparison with old recordings. Those open at +3 dB, close below 0 dB and set clarity to margin divided by 18 dB. Listening test, Receiver lab and Signal lab always use the lab scale. Changes to the band, scale, model or radio conditions start a fresh gate decision.
* **Terrain segments** caps the number of intervals at 64, 128 (default) or 256. Sampling aims for 10 m until the cap. The point count includes both endpoints. Last scan time includes analysis and tuning, excludes rendering, and uses an integer millisecond clock.
* **World trace** starts **Hidden**. Select **Path and edges**, **Path only** or **Horizons** to draw path geometry. Green means open and red means closed. The gold polyline connects sampled points for inspection. Use **Compact** or **Hidden** for less overlay. **Source → Off** stops measurements and clears history.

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
| Coverage | Stop moving and compare models at one TX | Automatic hold, north up, TX at the white center. Each cell predicts a receiver above local terrain. Radius is half the width along each axis. Four cells per frame, 157 frames to finish. Percentage counts the 624 off-center cells that open squelch, at 0 dB in Gameplay or +3 dB on a lab scale. Header and world trace still describe the original link. |

Coverage and sweep report potential margin, including any selected rival. A keyed receiver stays closed even with positive margin. Coverage is a sampled square, independent of native delivery range. It omits the time between frame slices from its accumulated calculation time. Leave Coverage to resume tracking unless Hold is enabled.

### Radio conditions

Only Auto RX samples the local environment. The remaining presets are controlled experiments. They do not inspect radio hardware or other talkers.

* **TX power / Return power** independently select 1, 0.1, 5 or 25 W. The return prediction uses the same path and noise floor without the rival. Compare 25 W outbound and 1 W return to expose a one-way link.
* **Antenna match** applies a single link penalty of 10 log₁₀(1 + ((MHz − center) / 12)²) dB or zero for Flat. **Polarization** applies 0, 3.01, 6.02 or 18 dB of loss. With gameplay and handsets both enabled, the crossed setting uses [frequency-dependent pair loss](#laying-the-antenna-flat) instead of the fixed 18 dB.
* **Obstruction** assigns 0, 4, 8, 14 or 24 dB of extra loss. Brush, cabin, building and hull losses are placeholders for sensitivity testing. Select **Auto RX** to follow the listener through an occupied vehicle or building. See the receiver test below.
* **Ground reflection** adds one phase-inverted ray over a flat plane using local endpoint heights. Moderate and Strong use amplitudes 0.45 and 0.7 before distance, clearance and terrain-spread damping. A blocked direct ray disables it. No surface materials, ray casts or multiple reflections are inferred.
* **Antenna pair (%)** represents combined TX and RX efficiency. The 100, 80, 50 and 25% presets cost 0, 0.97, 3.01 and 6.02 dB once per link, in either direction. Detuning and polarization apply separately. **Sensitivity (dBm)** selects −100, −94, −106 or −112. A more sensitive receiver helps only when the channel is quiet enough. Try −106 with a −122 dBm noise floor, then switch to −110 dBm and watch the benefit disappear.
* On a lab scale, **Noise floor** sets a receiver threshold of max(sensitivity, floor + 10 dB) plus a gameplay reserve of 130 − budget dB. At default settings this reduces to budget minus path loss for the margin. A **Rival at RX** also requires a 6 dB carrier advantage. The tighter constraint wins. **Receiver PTT** tests half-duplex blocking without keying a microphone.

### Testing automatic receiver cover

Use **Source → Look ahead**, **Panel → Receiver** and **Radio conditions → Obstruction → Auto RX**. Walk indoors, leave the building and enter a vehicle. Watch the Auto RX row change. Enable Hold after reaching a point of interest, then compare with None to isolate the penalty. Releasing Hold resumes sampling. On a lab scale squelch has memory. At +1.4 dB an already open link remains open, but a fresh decision stays closed until +3 dB.

* On foot, the game’s `SoundWorld.CalculateInterirorAt` samples the receiver antenna. An interior value of 0.5 or above selects 14 dB. This is a room classification, not a wall count. The native function name has that spelling.
* In a vehicle, the occupied compartment takes precedence. A 2 m upward projectile trace starts 0.7 m above the seat point and excludes the character. A hit belonging to the vehicle or its child selects 8 dB. A turned-out occupant or exposed seat gets zero. This does not distinguish fabric, glass or armor.
* Auto RX samples only the physical receiver, normally up to twice per second. Pending or unavailable results show no assumed loss. Snapshot and band export reject an unresolved sample. A completed reading freezes with Hold. A new held reading away from the original listener reports unavailable. For virtual coverage receivers, the local penalty is omitted. A manual preset still applies to every grid cell.
* In the CSV, `cover=5` means Auto RX. Read `cover_db` for the applied loss. The same local obstruction is included for the return transmission. Existing native Q and voice playback stay unchanged.

### Reading live reception

Select **Source → Last receive**, **Panel → Reception** and **CSV contents → Reception**. Leave **Test MHz → Auto** and **Hold path** off for a matched comparison. The table keeps growing while viewing another panel on the same source. Switching source or replacing the listener resets it. Off disables collection. Hold pauses new observations once latched.

Each row groups one sender on one frequency between diagnostic ticks. The blue line flags multiple links in the same interval, including a retune. Age is time since the last callback in the row. N counts eligible callbacks. Native is their mean quality. Only the latest sender and frequency get the one terrain calculation. **Other link** preserves the other native readings. **No body** means the latest speaker could not be resolved locally. **Test MHz**, **Under 2 m**, **Held**, **Expired** and **No cover** explain other unpaired rows. A closed prediction has a measured path and a simulated zero. A missing prediction has no numeric value.

The three totals count callbacks since source selection, including older rows that have rolled out of view. Paired counts callbacks in rows with a prediction, including closed links. No body covers only the selected link at measurement time. There is no body lookup for other links. This optional Workbench table shows up to 16 distinct sender and frequency pairs per tick. The display buffer has no effect on voice reception, equipment forwarding or live recorder totals. Extra callbacks on further pairs are counted as skipped. The receiver does no extra terrain work for this table. It cannot infer lost packets from silence or identify a relay hop from the sender ID alone.

### Listening test

1. Select **Source → Look ahead** and **Panel → Listening test**. Face a ridge, then enable **Hold path**. A and B always use 82 and 92 dB, regardless of the profile signal scale. The held panel shows the cover loss, TX power and noise floor. For an easy contrast, look for a path near 73 dB and add **Cabin 8 dB** under Radio conditions.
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

### Receiver families and signal lab

**Gameplay** uses the [radio model](../scripts/game/Radio/GRAY_RadioHardware.c) for reception and voice. Classic covers R-148 and R-107M. Patrol covers PRC-68, PRC-77, RF-10 and unresolved models. Modern covers the generic 25 and 12.5 kHz FM receivers, including equipment mapped to those sets. A power or antenna change affects the path without changing the radio’s electronics.

The [Hardware response table](RADIO-VOICE.md#hardware-voice-prototype) gives microphone cutoffs, the transmitter speech filter and receiver EQ for each model. An R-148 calling a PRC-68 gets Classic microphone compression, peak limiting and transmitter emphasis with PRC-68 receiver filtering. A late transmitter report can update the voice treatment without reopening squelch. The shared bus follows one eligible caller at a time. Its electronics can briefly hold the current FM caller near a tie.

The game archive under `Prefabs/Items/Equipment/Radios` gives the AN/PRC-68 and R-148 two 1,300 m transceivers each, with 32–68 and 38–54 MHz bands respectively. The AN/PRC-77, R-107M and RF-10 inherit the 2,000 m deployable channel and define another 2,000 m channel. Use native per-dial data, including inherited values. Do not assign more watts or better audio simply because an item is larger.

Use **GameCode → Radio propagation → Voice processing** to compare [treatments](RADIO-VOICE.md#workbench-voice-trial). Start a fresh call after changing it. With **Source → Off**, this changes gameplay radio reception. **Live hardware (Source off)** shows the current or most recent settings and burst or loss totals. The choice returns to the local preference on a new Play session.

**Signal lab** starts with matched models. **From radio** uses the last resolved dial and falls back to Patrol. For a single Hardware preview, **Preview transmitter** varies the sender alone. **Match** follows the receiver. Classic, Patrol and Modern comparisons use the R-148, PRC-68 and generic FM 12.5 presets. **Mode → Digital** is a separate preview choice. **Mic compression → Auto** follows the transmitter on Balanced and Hardware and uses zero elsewhere. Half, Full and Off override only the compressor. Sender and texture probes never select a gameplay caller.

* **Field weak** holds Q at 0.33334. Select **FM texture probe** to isolate Hiss, Clicks, Co-channel or Motion. The probe index is 1–4 in that order. Auto (0) uses the Q fallback on synthetic inputs.
* **FM detector** uses the same FM solve as gameplay. Set **Detector above open (dB)** and **Detector lead (dB)**. Margin is relative to the receiver's carrier opening threshold. This input ignores synthetic texture probes. The preview event's own quality stays fixed at 0.40 for audible takes.
* **Digital damage** requires **Mode → Digital**. It injects one, two and three consecutive damaged slots on clear speech (probe 5). The live receiver never uses this pattern.

Use **GameCode → Radio propagation → Source → Look ahead** and **Panel → Signal lab**. In the **Signal lab** submenu, choose **Preview input → Two dips**, then **Compare radios**. Listen to Classic, Patrol and Modern in that order. Repeat with **Mode → Digital**. Choose one **Receiver** and **Play signal** for a single take. Change **Receiver lab → Swap phrases** to check a second voice. The older four-way comparison remains separate.

* **Path** takes the graded prediction for the selected measurement. **Clear**, **Weak** and **Fringe** fix input Q at 1, 0.30 and 0.10. A call starting on Fringe stays closed. **Two dips** drives a shallow fade then a long, deep one. Comparisons latch the same input, mode and phrase for all three takes. The upper readout shows selected conditions. The lower readout and rolling 2.4 s chart show the active or last run. The lines track Q and speech gain, not audio waveforms.
* **Field clear**, **Field weak** and **Field tie FM** feed the field FM envelope with Q 1, 0.33334 and 0.2325. Tie sends a 0 dB rival lead to the noise control. It only plays one authorized voice. Use analog FM for this test. The preview still uses the lab event and its own noise source. Use gameplay for final tuning. On Hardware, a fresh Play changes the burst spacing, length and strength. Compare radios preserves one seed across the three sets. The storm preview cues close to a simulated flash and leaves world weather untouched. The earlier chains retain the fixed pulse exercise.
* **Radio conditions** supplies the hardware experiment. Start at 46 MHz, 1 W, 100% combined efficiency, −100 dBm sensitivity and −110 dBm noise. Use Hybrid and **Receiver lab → Fade budget → 86**. Change one setting at a time with a held virtual path. Test a receiver change with the same hardware and mode. The receiver family changes the sound independently of link budget.
* For a caller on a private channel, use **Source → Last receive**, **Panel → Signal lab**, release **Hold path**, then enable **Live FX (Last receive)**. An ordinary radio callback is required. Preview inputs never drive a caller. The first active family and mode stay fixed through the call. A changing path reuses the ordinary 4 Hz scan when the sender and actual frequency match. The receiver applies incremental terrain loss under the native quality ceiling. The path readout describes the selected observation, while the graph follows current quality. Missing paths and overlapping voices use unity modulation on the single shared radio FX bus. The initial EQ stays in place. The remaining voice can resume after 150 ms of silence from its competitor. Leaving the panel, holding, changing source or switching to spectator disarms live processing.
* The receiver uses nominal 25 ms control steps, 65 ms quality smoothing and a 100 ms squelch hold. Gameplay FM first applies the physical receiver threshold. The field envelope opens at Q ≥ 0.045 and closes below 0.018. The earlier unadapted lab envelope uses 0.11 and 0.055. Hardware keeps speech level stable on open FM and uses the recovered SINAD for noise. A deep shadow stops voice immediately and allows a short noise tail. Key release has a separate 70 ms callback guard.
* Digital opens at 0.26 and holds down to 0.14. Hardware can miss initial sync near the opening threshold. After a full loss of lock it can rejoin every 360 ms. The [digital receiver](RADIO-VOICE.md#hardware-voice-prototype) uses nominal 60 ms blocks after 120 ms, with partial, deeper and then full losses. The earlier Original, Dynamic and Balanced comparisons use 80, 75 and 50 ms respectively. No digital mode adds analog hiss. `lost_ms` tracks open-gate loss including missed synchronization. Time with the gate closed is separate. The preview launches a clean digital carrier and uses fixed Q 0.40 for changing FM because the event quality is fixed at launch. Live VoN retains its per-stream processing. See the [USFA voice communications guide, PDF page 30](https://www.usfa.fema.gov/downloads/pdf/publications/voice_radio_communications_guide_for_the_fire_service.pdf#page=30).

In an earlier EQ test, four calls from a Peer Tool client reached Workbench on Everon at 46 MHz and 252.6 m with native Q 0.962. The panel returned to original EQ after four. A local process-tree recording also picked up transmitter feedback. The release matched the bundled Slider click. Evaluate a 15 dB reduction on that cue independently and isolate client output in the next test. Do not treat that click as receiver squelch. Those four captures predate Signal lab. The mod contains no recording code.

### Saving data

Select **CSV contents**, then toggle **Save CSV now**. The selection persists. The action resets after the next measurement and a short header message reports the export. Use a valid path for Snapshot or Band sweep. History can also be saved while waiting for the next packet. The files append under the active Workbench profile. No audio, player identity, encryption key or map coordinates are exported.

* `RadioPathV2.csv` contains one selected row or 181 rows for the band. Group a sweep by session time within a run. Terrain columns contain losses above free space. `gameplay` marks the signal scale, and `excess_db` is the distance and height fit, zero on a lab scale. Add the signed reflection term and subtract the positive excess, antenna, efficiency, tilt and cover losses. `prc68_pair` marks the reference pair. `site_db` and the clearance, cover, water and immersion fields describe the solved path. The receiver preset, antenna, tilt, cover and reflection indices follow the menu order from zero. −200 dBm means no rival. Only a live, matching snapshot can have native Q.
* **Signal lab** writes `RadioTreatmentV5.csv` with selected and active profiles, setup, gate, counters and frame statistics. Unavailable hardware fields are empty. Native Q is −1 when absent. `RadioSignalTraceV4.csv` appends up to 96 timed control samples from the current or most recent envelope, excluding bypass and empty histories. Join on `session_s` within the run. Save after each take to preserve separate traces. The treatment row records `chain` (0 Original, 1 Speaker EQ, 2 Light, 3 Dynamic, 4 Balanced, 5 Hardware), `bursts`, `emphasis`, `grain` and `soft_ms`. In the trace, `dip` marks reduced digital speech, `noise_tilt` gives the static filter mix and `burst_gain` is the additive FM component already included in `noise`. `voice` and `noise` precede the live input pad. Hardware adds the same circuit fields as gameplay and the two detector input settings for detector takes. The trace includes per-step impulse and rival weights, grain, post-filter mix and digital loss run. These values describe controls before audio rendering.
* `RadioHistoryV3.csv` contains the preceding 120 valid readings at most, oldest first. Age is relative to export time. Includes held status, selected model, frequency, distance, budget, limiting factor, predicted margin, simulated gate and clarity, callback quality if available, cache use and calculation time. Gaps can extend the exported interval past 30 s. The last columns mark the signal scale and PRC-68 reference pair. Save a snapshot alongside history for detailed settings.
* `RadioCoverageV1.csv` stores offsets in metres east and north of the transmitter. Group by session and settings. Check `cover_pending` before counting cells that meet `opens_at_db`.
* `RadioReception.csv` stores the last 120 sender and channel rows, oldest first, even after the path expires. Window numbers join rows from the same nonempty tick within an export. First and last delays measure world time from the respective callbacks to that tick, excluding network latency. The export includes native minimum, mean and maximum, pairing status, optional model, margin, gate and clarity, and the cumulative skipped count. Player IDs appear only on screen. An empty table writes nothing.
* `RadioTrials.csv` stores start timing, first native Q, callback count, queue depth at arrival, path loss, model, both margins, raw and capped qualities, plays and preference. First wait and tick wait run from the same callback to dequeue and to the next ordinary tick respectively. A pending time is −1. Work is measured separately in whole milliseconds. Unavailable predictions leave the numeric model columns empty. `played_mask` uses A = 1, B = 2, Native = 4 and Clear = 8. A deliberate closure counts as trying A or B. `setup` is the condition preset code from `GRAY_RadioExperiment.Configure`. Save a matching snapshot for the detailed settings. `dropped` counts overflow callbacks in the source session.
* Repeated exports can overlap. Session time resets on restart. Use a fresh file per formal run or keep the run boundaries separately. Native Q and predicted clarity have different meanings. Do not treat their numerical difference as calibration error.

## Reading the profile

TX is always on the left. Elevation is exaggerated to fit. The blue envelope represents the first Fresnel zone. At the most restrictive sample, ray clearance is the signed vertical gap and Fresnel clearance divides that gap by the local zone radius. **Negative** means the ridge crosses the direct ray. **0–60%** indicates partial intrusion even with geometric line of sight. **100%** means the lower envelope just clears terrain. A gold marker shows the dominant edge and a blue marker shows the additional contributing edge.

Each horizon is the distance from its own endpoint to the steepest obstruction, or the full horizontal span on a clear link. Effective height is the antenna elevation minus the average ground over the nearest 10% of the path, capped at ten interior samples. It may be negative in a hollow. Terrain spread is the 90th minus 10th percentile after removing a fitted linear slope. These two descriptive measurements do not add another penalty.

The live estimate assumes a direct link, even for mounted radios or traffic delivered by a relay. It cannot recover a missing transmission. Pin and Look ahead work beyond native delivery range.

## What Reforger supplies

Reforger 1.9.0.42, installed catalogue `a4f826b06e224e898e558bc89603208a`. The stock equipment resources under `Prefabs/Items/Equipment/Radios` give both handhelds a 1,300 m transmit range. The mod now sets map-wide delivery at runtime. See [delivery coverage](#delivery-coverage-check). Native `RadioManagerEntity.GetTransceiversInRange` is declared to return powered transceivers, but it [crashed the server](RADIO-EXPERIMENTS.md#site-model-and-map-wide-delivery) when called from script. No listener scan is needed here. Use the existing receive callback, native delivery, tuning and radio management.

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

