# How a radio call reaches the listener

[Architecture and status](RADIO-ARCHITECTURE.md) · [Controls](VOICE-ROUTING.md) · [Measurements](RADIO-EXPERIMENTS.md#duplex-and-capture-checks) · [Path model](RADIO-PROPAGATION.md#site-propagation-model)

The receiver answers three questions in order.

1. **Can this set listen?** Check physical equipment, accepted push-to-talk (PTT) and the host's duplex policy.
2. **What reaches this antenna?** Predict the received power of each carrier at this listener. Reforger controls delivery. Its range and native quality stay out of the power calculation.
3. **What survives demodulation?** Compare the selected signal with noise and competing carriers. Give the voice processor separate measurements of motion, fading, hiss, threshold clicks, collisions and gate state.

The same two callers can trade places at listeners on opposite sides of a hill. Two crew members operating the same rack share one physical transmitter. Someone with two independent sets can talk on one while listening on the other.

## Server defaults and assists

Edit the host's `$profile:VoiceSliderServer.json` and restart the mission. Missing keys use the following defaults. Existing values take priority, including an older file that explicitly set `RealisticVehicleLoss` or `RadioCrowding` to `false`. Change those keys to `true` or remove them to adopt the new settings. Keep unrelated settings in the file.

```json
{
  "RealisticVehicleLoss": true,
  "RealisticRadioFading": true,
  "RadioSquelchAssist": false,
  "RadioGroundReflection": true,
  "RadioTerrainLoss": 1,
  "RadioFullDuplex": false,
  "RadioInterference": true,
  "RadioPathDetail": 1,
  "ModdedVehicleProfiles": false,
  "RadioCrowding": true,
  "RadioDeliveryMetres": 0
}
```

For more forgiving reception, change any of these three keys independently.

```json
{
  "RealisticVehicleLoss": false,
  "RealisticRadioFading": false,
  "RadioSquelchAssist": true
}
```

| Problem | What to change |
| --- | --- |
| A handheld struggles inside armor | `RealisticVehicleLoss: false` eases the [hull loss](RADIO-PROPAGATION.md#vehicle-loss-setting). Outside antennas and wired intercom stay independent. |
| A few steps can take out a weak signal | `RealisticRadioFading: false` compresses [multipath flutter](RADIO-PROPAGATION.md#signal-flutter) to less than ±0.5 dB. Height, cover and terrain still matter. |
| Weak FM keeps dropping after acquisition | `RadioSquelchAssist: true` widens the [holding band](#when-a-weak-signal-disappears) from 3 to 6 dB. Speech buried in noise still disappears. |
| Airborne reception varies over water | `RadioGroundReflection: false` skips the coherent reflected ray. The low-antenna ground model still runs. |
| Hills, woods and towns dominate | Lower [RadioTerrainLoss](RADIO-PROPAGATION.md#terrain-loss-setting) toward 0 in small steps. |
| Nearby transmitters desensitize other channels | `RadioCrowding: false` skips the nearby scan. Keep `RadioInterference` on for same-channel collisions. |

Use `RadioDeliveryMetres` only to budget native traffic. A positive cap can cause a hard cutoff. It cannot improve clarity. [Benchmark the mission](RADIO-PROPAGATION.md#live-server-benchmark) before reducing coverage.

The host selects `RadioPathDetail` for everyone. The default Balanced setting (1) samples up to 128 terrain intervals. Economy (0) uses 64 and High (2) uses 256. Changing the sample density or refresh rate can change a marginal link. Measure it on the server before reducing it. Listener options affect presentation and levels. The stock installations work with `ModdedVehicleProfiles` off.

## Duplex and capture

| Setting | What the listener experiences |
| --- | --- |
| Half duplex, default | Radio PTT inhibits reception on the physical set being used. Its second dial shares the lock. A separate radio, direct speech and a wired crew circuit keep their own routes. |
| Full duplex | The mod permits simultaneous transmit and receive. Native delivery, permissions, mute, power, reception and interference still apply. This option assumes adequate isolation between transmitter and receiver. It adds no sidetone, second frequency, repeater or second PTT. |
| Interference on | Multiple carriers on one channel compete, including signals the receiver cannot decode. |
| Interference off | The server stops sending anonymous reports. The listener also skips co-channel masking of authorized calls. The strongest measured call still supplies the shared filter. Duplex, path loss and receiver noise remain active. |
| Crowding on, default | Nearby off-channel transmitters can mask weak calls on inventory radios. The [two-player check](RADIO-EXPERIMENTS.md#two-player-check-of-vehicles-stance-and-nearby-radios) covers a limited case. Load with a full server is still open. Turning interference off also turns crowding off. |

The service is often called **simplex** when both stations take turns on one frequency. **Half duplex** here describes the set's inability to receive while transmitting, following [ACRE's guide](https://acre2.idi-systems.com/wiki/user/basic-concepts#half-duplex-radios) and its [server settings](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_core/initSettings.inc.sqf). The gameplay override does not imply that a PRC-68 has full-duplex hardware.

[The controller](../scripts/game/GRAY_VoiceTransmission.c) follows an accepted radio key through microphone silence. A selected dial can survive release. The controller also checks broadcast mode, power, pause, spectator status and incapacity. The [listener](../scripts/game/Radio/GRAY_RadioDuplex.c) retires the keyed set's active links on the key edge and checks the replicated policy again when a packet arrives. It leaves native mute and tuning alone.

**Shared transmitters.** The first validated crew key reserves a [physical rack](../scripts/game/Radio/GRAY_RackPTT.c) under either policy. The operator can change dials on that set. A second operator can key another installation or use the wired circuit. The server rejects a competing claim on the occupied unit. When the busy update reaches a [connected seat](../scripts/game/Radio/GRAY_VehicleRackPTT.c), the seat releases a conflicting local key. Normal release, leaving the station or switching sets frees the transmitter. A lost release clears on the next check after the 2.5 s report lifetime. Native audio can start before arbitration reaches the other seat.

**Inspect a call.** Use the receiving player for signal readings. Without an incoming call the transmitter sees TX, frequency and duplex mode. The sender cannot report the listener’s margin. In Workbench open **GameCode → Radio propagation**, set **Source → Off** and enable **Duplex and capture (Source off)**. Blue indicates a local or shared key, green an open gate, gold competing power and red a closed gate. Compare the selected caller, strongest rival, received power, noise floor and aggregate interference. Anonymous interference has no identity. A busy radio with zero callbacks cannot establish whether Slider blocked speech.

**Save gameplay CSV** writes `RadioDuplexV2.csv`. The 128-sample history covers about 3.2 s at 25 ms per sample. Open the panel before the crossing and save promptly. Saving with the panel closed takes one snapshot. Check `measured` and `interferers` first. The 200 dB no-rival value is a placeholder. `held` describes transmitter EQ. `selected_gain` and `rival_gain` are linear controls for the selected voice and strongest identified competitor before player volume, mute and routing. A missing or anonymous rival has zero voice gain. Callback counts are cumulative. The [server benchmark](RADIO-PROPAGATION.md#live-server-benchmark) reports intervals. **Receiver PTT (bench)** exercises a hypothetical set without changing live settings.

## Receiver noise and signal strength

**dBm** is a power level relative to 1 mW. **dB** is a ratio. A [link report](../scripts/game/Radio/GRAY_LinkReport.c) keeps the instantaneous wanted level separate from the receiver floor. Path gain and enabled fading alter the carrier. Local noise and rain static alter the floor. A brief impulse compares against the faded carrier directly. The readout uses the same values. Increasing receiver noise no longer makes an unchanged transmitter appear weaker in dBm.

**SINAD** compares total demodulated power with noise plus distortion. The generic wide and narrow FM presets use [TIA-603-E §1.3.3.6](https://fasma.org/wp-content/uploads/TIA-603-E-1.pdf#page=20) as a response target. The receiver attenuates voltage by 6 dB per octave from 300 to 3,000 Hz, normalized at the 1 kHz test tone. This describes a receiver class. It does not establish the circuit of each historic set.

The [receiver model](../scripts/game/Radio/GRAY_RadioHardware.c) integrates two spectra. Discriminator hiss power rises as frequency squared. Impulse noise is approximated as flat across the speech band. Multiplying both by the squared response (1 kHz divided by frequency)² makes the hiss integral 2.7 kHz³ and the impulse integral 3 kHz. Precompute both. Use the same response for the [rated sensitivity](https://www.icomjapan.com/lineup/products/IC-F5130D/?open=3), gate, clarity and output noise fractions. This changes the physical estimate sent to the voice layer without adding audio filters. See [bench results](RADIO-EXPERIMENTS.md#receiver-weighting-and-impulses).

### When a weak signal disappears

A receiver needs enough signal to open its squelch. A slightly weaker signal can keep it open. The [PRC-68 maintenance manual](https://www.radionerds.com/images/2/2a/TM_11-5820-882-23.pdf#page=10) gives 0.5 µV squelch sensitivity. It does not establish a closing offset. The normal 3 dB and assisted 6 dB holding bands use the endpoints of the range in [ETSI EN 300 698-1 §9.13](https://www.etsi.org/deliver/etsi_en/300600_300699/30069801/01.03.01_60/en_30069801v010301p.pdf#page=36) as a reference for squelched FM. That standard covers inland-waterway equipment.

- At **0 dB margin**, a fresh signal meets the hardware opening threshold. Demodulated speech must also clear the audio gate.
- From **0 down to −3 dB** (−6 dB with assistance), an acquired carrier on the same receiver and frequency can continue. Read **Holding weak carrier** for the remaining margin. Quality still uses actual power, noise and interference. A fresh call below 0 dB stays closed.
- Below the selected limit, or when the voice is buried, input quality falls to zero. The audio gate closes after 100 ms continuously below its closing threshold. The 65 ms smoothing step changes level while open. [TIA-603-E §3.1.13](https://fasma.org/wp-content/uploads/TIA-603-E-1.pdf#page=148) gives a 250 ms maximum on signal removal for its land-mobile test.

A packet gap of 70 ms ends hardware speech independently. The extra margin gives no RF gain, added release time or extension to native delivery. Digital and unsquelched receivers keep their own rules. See the [48 MHz height test](RADIO-EXPERIMENTS.md#walking-off-a-plank).

## Ground reflection in motion

Two copies of **one transmission** can reinforce or cancel each other. Propagation combines their electric fields before receiver noise, squelch and capture. Separate operators still compete by received power. The same phase law applies to the wanted transmission and an anonymous interfering carrier. Only power crosses the existing interference link.

1. **Find the reflection.** [GroundRay](../scripts/game/Radio/GRAY_GroundRay.c) starts from the slope between terrain endpoints. It refines a local straight fit up to three times with fractional edge samples. Reflect the source in that plane, then intersect the image-to-listener segment with it. Reject unsupported points, obstructed legs and endpoints below the plane. Use the land, sea or lake at that point. The fit uses a vertical section through the antennas. Side slopes are unknown.
2. **Calculate the return.** Let `D` be direct length, `L` the sum of both reflected legs, and `a,b` the perpendicular antenna heights above the fit. Use `L − D = 4ab / (L + D)` to retain precision. Multiply the complex Fresnel coefficient by `exp(−i 2π (L − D) / λ)`, the voltage ratio `D/L`, a roughness factor and the uncovered fraction. Roughness uses the residual height about the fit, which is a proxy for surface texture.
3. **Apply the antennas once.** Multiply the [field amplitudes](ANTENNA-PATTERNS.md#applying-a-published-pattern) along the two legs. Each terminal looks toward the reflection point. Without a cut, use the cosine of elevation at that terminal. On the direct path TX sees the opposite signed rise to RX. Normalize against the direct pattern, including its existing 12 dB direct-to-scattered power split. This limits cancellation near overhead. Two flat whips use horizontal reflection and assume broadside because azimuth is unknown. Crossed whips keep the installation mismatch and omit the coherent return. The optional hillside search also respects both antenna patterns.
4. **Add fields.** Relative to direct power, the ratio is `1 + |r|² + 2 d Re(r)`, where `d` is the directed fraction in voltage and `r` the complex return after antenna weighting. Negative cross terms can exceed 100% in magnitude. Include return power before interpreting the result. Opposition at 180° causes a deep null only for comparable coherent amplitudes.

For game stability, the reflected **voltage** ramps smoothly from zero at 20 m of horizontal separation to full at 50 m. Limit cancellation to 25 dB. Blend the resulting dB change from zero at one sixth of a wavelength of excess path to full at one third. This keeps the empirical low-antenna ground model effective. These are modelling choices. They do not impose a radio range.

**While moving**, the existing receiver control tick targets 25 ms. Reproject both antennas on the saved plane. Standing still reuses the result. A shoreline change, leaving the fitted patch or a discontinuous jump invalidates the projection. A pending gate or capture change can request one early measurement from the normal refresh budget. Compare both moving carriers at the same instant. While waiting, use each supported projection. Rolling either carrier back to its surveyed power can reverse the winner. Weather, motion fading and release continue. Cold starts retain priority and a busy receiver must still give ordinary refreshes a turn.

**What earns an early check.** A change in leader or an active FM capture boundary ranks first, followed by a gate crossing, a lost or departing surface and a close decision. Compare the last fitted and projected returns with the same current fading and noise. Estimate uncertainty from the surface height residual and travel since the fit. Limit that look ahead to half the FM capture hold width (1 dB), or the full width (2 dB) just before leaving the measured strip. The separate squelch hold remains 3 dB by default. For digital, test the side of that interval toward the decoder's opening or closing threshold. A change in wanted power also changes its lead over the strongest rival. The check can only change sampling order. Reception still uses the normal gate and combined interference.

Separate [diagnostic panels](RADIO-PROPAGATION.md#inspect-a-reflection) show the coherent ground return, statistical fading and optional hillside contributions. The latter combine as powers because arbitrary search cells lack a stable measured phase. See the [moving-path checks](RADIO-EXPERIMENTS.md#moving-ground-reflection).

## Multiple transmitters

[ACRE's PRC-77 receiver](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc77/radio/fnc_handleMultipleTransmissions.sqf) checks PTT, ranks calls and accounts for competitors. Its [start-speaking path](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_core/fnc_localStartSpeaking.sqf) handles reception already in progress. Slider separates the same decisions using received powers in dBm. See the [ITU spectrum management handbook, §5.4](https://www.itu.int/dms_pub/itu-r/opb/hdb/R-HDB-21-2015-PDF-E.pdf#page=142) and [NTIA's multi-carrier measurement procedure, p. 8](https://its.ntia.gov/publications/download/79-27_ocr.pdf#page=14).

For wanted level **C**, strongest rival **M** and individual rival levels **Iᵢ** in dBm, [the receiver](../scripts/game/Radio/GRAY_RadioCapture.c) computes three distinct quantities.

- **Lead** = C − M, the separation from the strongest individual rival. The voice processor uses this to describe a close contest.
- **C/I** = C − M − 10 log₁₀ Σ 10^((Iᵢ − M)/10), the carrier relative to **all** interfering power. A single rival needs no conversion.
- **C/N** = C − the receiver noise floor. The FM model uses this for hiss and threshold clicks. Count noise once.

A −80 dBm call against a single −86 dBm interferer has a lead and C/I of 6 dB. Adding a second −86 dBm interferer leaves the lead at 6 dB and reduces C/I to 2.99 dB. The selected power includes applied fading. An undecodable carrier adds power without supplying speech. Anonymous reports have coarser geometry and timing.

[ETSI EN 300 086 §8.3](https://www.etsi.org/deliver/etsi_EN/300001_300099/300086/02.01.02_60/en_300086v020102p.pdf#page=34) specifies a co-channel rejection test. The wide-channel limit allows 8 dB of separation for a 14 dB test result. Slider uses 14 − 8 = 6 dB as an initial intercept for the competing term. The losing side has twice the slope. Noise still matters. The [two NTIA checks](RADIO-EXPERIMENTS.md#fm-receiver-reference-checks) quantify how much real sets and modulation conditions differ from this fit.

| Control | Interpretation |
| --- | --- |
| Strongest available signal | Follow the strongest measured, eligible carrier immediately. Only a tie can retain the previous choice without a power advantage. Undecodable rivals affect the demodulator but never acquire a voice. |
| 2 dB reversal, 3 control intervals | Keep only the old transmitter EQ through small reversals while it remains usable. At 2 to under 6 dB, change EQ after 75 ms of sustained advantage. At 6 dB or loss of the previous carrier, change immediately. |
| Speech gain | FM shares one unit of gain among authorized voices. Equal powers split it evenly. The weaker share falls faster on a clean link. At 12 dB separation it is zero. A share below 0.005 rounds to silence at nominal volume. The digital prototype keeps its own curve. |
| 70 ms speech, 150 ms route, 250 ms mixer | The hardware speech window determines which packets contribute. The longer route window guards against applying one channel's filter to another. Ear and player-level history has a separate grace period. None sets PTT duration. |

**FM speech calculation.** Convert the strongest carrier-to-noise ratio to a voltage ratio V, capped at 24.14 dB C/N from the paired speech test. For a competitor Δ dB behind, its fractional voltage difference is g = 1 − 10^(−Δ/20). Approximate the probability of the weaker carrier winning with ½ erfc(Vg). A finite receiver bandwidth leaves some residual speech. Bound the probability from below by ½(1 − z/√(1 + z²)), where z = (2/√π) × 10^(24.14/20) × g. Give each rival weight p/(1 − p) relative to the winner’s 1, then normalize once. This is a [fit to two demodulated voices](RADIO-EXPERIMENTS.md#two-voices-on-one-frequency). Extending the weights to more callers is a gameplay approximation. The receiver still adds all interfering power independently.

**Engine limits.** Reforger can start rendering before `OnReceive`. One VON radio bus provides one shared filter. One replicated body can carry only one radio decision. Protect a second legitimate route and count unmarked overlaps that the graph cannot separate. Two near-equal authorized voices can still mix. Missing geometry, simultaneous receivers and wired traffic can require a shared fallback. Check the [receiver limits](RADIO-PROPAGATION.md#shared-receiver-limits) before interpreting timing data. Full duplex can pass only the packets the game delivers.
