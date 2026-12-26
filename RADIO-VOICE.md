# Radio voice research

26 December 2026 · Voice-only prototype · [Architecture and status](RADIO-ARCHITECTURE.md#2b-voice-processing) · [Bench results](RADIO-EXPERIMENTS.md#voice-listening-study)

**Recommendation.** Keep Original as the default. Start with Speaker EQ for clear FM. Compare Light with Original as reception weakens. The two blind reviewers preferred the softer marginal sound but found Original's brighter hiss more convincing. Dynamic digital dropouts made “test” harder to understand. See the [Workbench results](RADIO-EXPERIMENTS.md#workbench-voice-trial).

## Listen first

The local bench lives beside the addon at `RadioAcousticsLab/VoiceBench/Listen.html`. Press Play, then use the number keys to switch takes. Hide the labels before judging. Compare what is easy to understand, what sounds plausible and what you would tolerate for a whole mission. Try another voice before choosing.

1. **Prior live call** lines up one phrase from an earlier Peer Tool microphone and Workbench recording. Listen to the consonants in “three.” The live call had modeled Q near 0.54. The offline versions are clear. This comparison cannot isolate EQ.
2. **References** includes the [Utah VHF Society IC-91AD experiments](https://utahvhfs.org/dstar_codec_behavior.html). The same recording went into one transceiver and out of another in analog FM and D-STAR. Use the separate channels. The author reports no bit errors. Digital texture is audible even with a good link. The two talkers in their mix test entered the same mic input. That is different from two transmitters occupying a channel.
3. The [NTIA listening demo](https://its.ntia.gov/research/qoe/audio-quality-research/public-safety-audio-quality/speech-intelligibility-demo-learn/speech-intelligibility-demo-listen) provides the same words at different bandwidths and coding rates. [NTIA identifies](https://its.ntia.gov/research/qoe/audio-quality-research/public-safety-audio-quality/speech-intelligibility-demo-learn/) the FM sample as a full-quieting simulation and the P25 clips as codec demonstrations. The full-band Opus example is the bench input for these words. It already contains coding artifacts.
4. The [25th Infantry Division field recording](https://www.25thida.org/audio/) gives useful context for microphone distance, changing speakers, urgent delivery, intermittent noise and the rhythm of handoffs. The example starts at 1:59 in recording 1. The recorder, transceivers and signal levels are uncontrolled. Copying all that rumble onto every radio would also copy the recorder.
5. **Weak FM**, **Digital** and **Two transmitters** isolate different failures. In the last test, both voices are known local recordings. In a game, foreign interference can drive an impairment using power alone. Never expose otherwise inaudible speech.

The page reads local WAVs. No recording, telemetry or streaming is required. Keep the microphone, third-party references and derivative listening files outside the addon and its releases.

## What a real radio does

| Stage | Radio term | Audible clue and prototype |
| --- | --- | --- |
| Microphone | Speech amplifier, low cut, automatic gain control (AGC) | Handling rumble falls away. Peak limiting and slow gain control are separate processes. Start with fixed headroom and limit loud peaks. Strong automatic leveling can bring up breathing and background noise between words. |
| FM transmitter | Pre-emphasis, deviation limiting, post-limiter or splatter filter | Boost upper speech before the limiter. Sharp consonants reach maximum deviation earlier. Filter the resulting harmonics. An [Icom service manual, §3-2-1](https://pe2bz.philpem.me.uk/hamradio-mods/Service%20Manuals-AmateurTranscievers/Icom/IC-H11_U11.pdf#page=9) describes a 6 dB/octave lead and filtering above 3 kHz. This is one example circuit. |
| FM receiver | IF selectivity, limiting, discriminator and de-emphasis | The intermediate-frequency filter limits what reaches the detector. The discriminator recovers frequency changes. [Complementary de-emphasis](https://www.repeater-builder.com/tech-info/flat-audio.html) reduces treble-weighted detector noise. Two complementary filters cancel for clean linear speech. The limiter and channel noise between them make the order matter. |
| Clear to weak | Quieting, FM threshold, impulse noise | A strong carrier suppresses much of the hiss. Near the [FM threshold](https://library.edvirtus.com/references/technology/html/fm-threshold-effect.html) brief phase excursions become audible as ticks or splats. [Threshold impulse research](https://ntrs.nasa.gov/api/citations/19740008772/downloads/19740008772.pdf#page=17) motivates bursts. Steady speech with a rising bed and sparse ticks is a cheap approximation. Do not attenuate the whole voice again with distance. |
| Competing transmissions | Co-channel interference and [FM capture](https://library.edvirtus.com/books/communications-fundamentals/chapter-06-modulation/6-4-6-fm-capture-effect.html) | The dominant signal can replace the other. Similar powers can sound raspy or beat against each other. Keep any roughness brief and tied to the power difference. Use the radio's existing adjacent-channel rejection for off-frequency callers. |
| Receiver mute | Carrier squelch, tone squelch, hang time, tail | Separate the gate for a fading carrier from actual key release. Tone squelch uses a low-frequency signaling tone. [PRC-68 specifications](https://www.prc68.com/I/PRC68.shtml) describe sending 150 Hz but squelching on signal. A continuous audible tone would be wrong. Close every audio branch together on release, including noise. |
| Output | Handset or loudspeaker response | Preserve the midrange that carries words. Use broad, stable EQ per receiver. Keep speaker response separate from channel bandwidth. The [PRC-77 service manual, §2-3](https://radionerds.com/images/2/2b/TM_11-5820-667-35.pdf#page=21) separates the speech amplifier and final audio stage. |
| Digital | Vocoder, frame erasure, packet loss concealment (PLC) | Low-rate coding changes vowels and consonants even before loss. On errors, briefly conceal or mute missing frames. [DMR framing](https://www.etsi.org/deliver/etsi_ts/102300_102399/10236101/02.03.01_60/ts_10236101v020301p.pdf#page=19) illustrates 60 ms groups. [ITU-T G.711 Appendix I](https://www.itu.int/rec/dologin_pub.asp?id=T-REC-G.711-199909-I%21AppI%21PDF-E&lang=e&type=items) describes pitch-based concealment. Our single 20 ms repeat is a crude comparison. |

[NTIA TR-13-495, executive summary](https://its.ntia.gov/publications/download/tr-13-495.pdf#page=20) found that the relative intelligibility of analog and updated P25 depended on the channel. A modern radio should retain intelligibility under appropriate conditions. A universal clarity bonus would miss the difference between a poor link and a noisy microphone.

### What to borrow from ACRE2

The pinned [ACRE2 filter](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterRadio.cpp) applies a recognizable voice band, optional noise, ring modulation and sample reduction. Its filters use 750 and 4,000 Hz. See the [existing source review](RADIO-EXPERIMENTS.md#why-these-voices-sound-different) and [ACRE2 signal guide](https://acre2.idi-systems.com/wiki/user/radio-signal-loss). Borrow the way changing reception affects texture. Reserve strong sample reduction for comparison. Sample reduction alone does not model a speech codec. No ACRE code or audio is bundled.

## One chain, several radios

Use **source → transmitter → channel → receiver → listener**. Leave room at the source for a future mixture of speech and environment. This experiment feeds voice alone. It adds no engine or gunshot audio, replication or ambient processing.

| Owner | Inputs | Responsibility |
| --- | --- | --- |
| Radio model | Existing model ID, deviation, bandwidth and voice family | Select one transmitter preset and one receiver preset by default. Allow several sets to share electronics. Keep the waveform explicit. Narrowband FM is still analog. |
| Transmitter | Speech high-pass, headroom, peak deviation or speech codec | Apply mic shaping once. A caller switching handsets should affect every listener. Avoid a second compressor on a previously compressed input. |
| Path | Received carrier relative to noise, strongest rival lead, valid carrier and PTT | Use the existing hardware model, terrain and interference. Never feed replication distance or native quality into the effect a second time. |
| Receiver | Selectivity, demodulation or supported decoder, speaker EQ, squelch | A listener swapping receivers changes the speaker and filtering. A digital decoder requires a compatible signal. Missing frames and failed acquisition have separate controls. |
| Listener | Existing gain, mute, ears, language and accessibility | Respect the existing route and player controls. Never normalize a muted stream back up. |

The offline `profiles.json` maps devices to shared presets. `study.py` imports the current [hardware table](scripts/game/Radio/GRAY_RadioHardware.c). Signal bandwidth comes from the receiver and deviation comes from the sender. It uses 60% test deviation as a working convention from [ETSI EN 300 086](https://www.etsi.org/deliver/etsi_en/300001_300099/300086/02.01.02_60/en_300086v020102p.pdf#page=16). That ratio is an assumption when an individual manual does not establish peak deviation. Two synthetic digital devices let us swap the speech codec and earpiece separately. Real [Codec 2](https://github.com/drowe67/codec2) at 2.4 kb/s and AMR-NB at 4.75 kb/s are audible proxies. Neither implements the P25 or D-STAR air interface. No new codec dependency is proposed for players.

### Workbench voice trial

Choose **GameCode → Radio propagation → Voice processing** in a diagnostic build. Keep **Source → Off** to listen on your own receiver. Start a new call to latch a change. **Live hardware (Source off)** and **Save gameplay CSV** report the active settings. For repeatable local samples use the [Signal lab](RADIO-PROPAGATION.md#receiver-families-and-signal-lab). Compare the same device, mode and phrase at every step. [Measurements and test boundaries](RADIO-EXPERIMENTS.md#workbench-voice-trial) apply to voice only.

| Setting | What changes |
| --- | --- |
| Original | Current release tuning. The choice resets at the start of Play. |
| Speaker EQ | Patrol FM high-pass 415 Hz / Q 1.11 and low-pass 2,515 Hz / Q 0.50. Digital uses 300–3,000 Hz / Q 0.707. Apply each family's existing ratios to Patrol. These are candidate sound signatures. |
| Light | Add a 9 dB input pad to the live 20 dB clipper. Pad both speech and carrier to preserve their ratio. Reduce clear FM hiss by 6 dB, returning to the original level by 6 dB recovered SINAD. |
| Dynamic | Add short, irregular increases in FM noise below 16 dB recovered SINAD or within 6 dB of a rival. On digital, group weak-link losses in three 25 ms slots. |
| [Balanced](#balanced-voice-prototype) | Use the sender's microphone tuning, brighten weak FM static in short bursts and soften damaged digital syllables. Listening and mixer measurements are pending. |
| [Hardware](#hardware-voice-prototype) | Separate the transmitter limiter from the carrier. Derive FM texture from the receiver calculation, stabilize capture and choose a listening device. Digital uses graded damage. |

All changes use the current shared receiver. Fixed output trims compensate for the different drive and passband. They sit after the clipper and before player gain, ear routing and the master. The signal lab has its own 11 dB clipper, pink noise and native quality processing. Its sample uses only the speaker trim. The live graph uses brown noise. These differences matter when listening for hiss or saturation.

The [receiver](scripts/game/Radio/GRAY_RadioResponse.c) never generates audio samples. FM bursts change the native noise control, leave the voice envelope alone and stop on closure. The 16 dB knee, burst density and 75 ms digital grouping are listening choices. Gameplay uses the existing modeled SINAD normalized by 30 dB. Diagnostic sweeps supply synthetic Q. Dynamic does not implement a discriminator, a vocoder or frame concealment. The receiver never mixes in an otherwise unavailable talker.

### Hardware voice prototype

Select **Voice processing → Hardware** in diagnostics. For gameplay select **Source → Off** and start a fresh call. The [experiment plan](RADIO-EXPERIMENTS.md#hardware-voice-prototype) separates real receiver inputs from synthetic probes. No listening or performance verdict is available.

**Signal path.** Both the [live](sounds/VON/GRAY_Slider.acp) and [preview](sounds/VON/GRAY_Receiver.acp) graphs use a 230 Hz microphone high-pass, pre-emphasis, microphone compressor, speech-only limiter, optional digital texture and a 3.2 kHz post-filter. The receiver adds independently shaped static and applies de-emphasis before the existing output EQ. The old shared clipper has zero wet mix in Hardware. This keeps carrier noise out of the transmitter limiter. The clipper and shelves approximate the response of an FM set without generating a modulated RF waveform.

| Family | Mic low-cut mix | FM shelf / receive de-emphasis mix | Compressor mix | FM limiter mix | Clear digital grain |
| --- | ---: | ---: | ---: | ---: | ---: |
| Classic | 95% | 70% | 16% | 96% | 12% |
| Patrol | 74% | 45% | 25% | 90% | 8% |
| Modern | 55% | 28% | 40% | 82% | 5% |

Read the shelf column once for the sender and separately for the receiver. The shelves use +5 and −5 dB at 1.5 kHz. Partial wet mixes need not cancel exactly. The 11 dB limiter is a prototype drive setting. The transmitter's test deviation and receiving bandwidth already affect the [FM calculation](scripts/game/Radio/GRAY_RadioHardware.c). The fraction of deviation outside the available passband moves the post-filter mix from 60% toward 100% without another signal penalty. Hardware inherits the previous level trims, which need new measurements. The figures in this table are listening choices, not measured specifications.

**Weak FM.** The hardware solve supplies the fractions of noise power attributable to continuous hiss, threshold clicks and interference. Recovered quality still controls the overall noise bed. The click fraction weights short peaks. Recent fade spread and estimated dips per second bias those peaks on moving links. Motion reaches full weight at 6 dB spread and four dips/s, adding at most 0.35 to the click weight before scaling by weakness. Stationary movement weight decays toward zero. Rival power adds roughness in nominal 50 ms slots. These effects never multiply speech by an extra random fade. Terrain and buildings influence the link through the existing RF model.

**Capture.** An open FM receiver favors its current eligible caller while a challenger leads by less than 2 dB. At 2–6 dB the challenger needs 75 ms of sustained advantage. At 6 dB or above the change is immediate. A caller stops contributing to Hardware capture and interference when its most recent callback is 70 ms old. A caller below its own carrier threshold cannot hold off a stronger one. Different dials and intercom retain a separate 150 ms safety window on the shared bus. The selected caller's signed lead drives quality, even during a hold. Same-dial capture preserves the gate, attack and cumulative treatment counters. This changes the electronics applied to the shared bus. It cannot isolate simultaneous decoded voices or recover an unavailable talker.

**Digital.** Reuse Balanced's risk curve, 120 ms acquisition protection and 50 ms slots. The first damaged slot retains 52% of speech amplitude, a second consecutive one retains 26%, and a third or longer run mutes. A good slot restores full gain. Grain increases and the speech low-pass mix rises with damage. A gap in the control timeline breaks the run. Actual loss of squelch still mutes immediately. The radio uses decoded speech locally without buffering, generating replacement speech or changing the network codec.

**Output.** The receiving set's [radio kit](scripts/game/Radio/GRAY_RadioKit.c) has an optional **Output** attribute. The **Hardware output** menu can override it for a call. Radio uses the normal family EQ. Handset emphasizes the midrange, Headset extends the passband and Panel speaker narrows the top end. All four reuse the existing high-pass and low-pass controls. Panel speaker affects the listener's own tone only. It creates no new world sound, replication or bystander route.

### Balanced voice prototype

The question is whether brief, brighter interference can convey a marginal FM link without a tiring bed of hiss. For digital the priority is to keep short words intelligible. These are candidate settings for the [next comparison](RADIO-EXPERIMENTS.md#balanced-voice-prototype). The similarly named offline FM render and terrain detail setting are separate experiments.

The listener models the sending set on the existing radio speech path. A late equipment report can change the transmitter controls during a call. The receiving set still selects the speaker EQ and hiss. Simultaneous voices share that processing, so the strongest eligible caller supplies the transmitter settings for the whole bus.

| Sender family | FM high shelf mix | Mic compressor mix | FM clipper mix |
| --- | ---: | ---: | ---: |
| Classic | 70% | 16% | 96% |
| Patrol | 45% | 25% | 90% |
| Modern | 28% | 40% | 82% |

**Transmitter.** A +5 dB shelf at 1.5 kHz approximates FM pre-emphasis. It precedes the existing compressor (−26 dB threshold, 2.5:1 ratio, 6 ms attack, 90 ms release). FM clip mix stays tied to the sender during fades. The shared clipper still processes speech and carrier together. Balanced inherits Light's input pad and output trims pending level matching. In Signal lab, **Mic compression → Auto** uses the table for Balanced and zero elsewhere. Half, Full and Off force 50%, 100% and 0% respectively. Off leaves the other effects active.

**FM receiver.** The noise branch mixes in a 1.1 kHz high-pass at up to 48%. Depth rises from zero to full as estimated recovered SINAD falls from 16 to 6 dB or a rival closes from 6 dB separation to a tie. The larger depth wins. A gain correction of up to 42% partially compensates for the filter. After 50 ms open, occasional single control slots add static peaks, with at least one intervening quiet slot. These controls leave the estimated signal, speech envelope and squelch thresholds alone.

**Digital receiver.** Replace the FM shelf with a 12% mix of the engine's bit crusher after compression. This approximates a grainy voice using decoded audio. There is no new codec, buffering or packet recovery. After 120 ms, a repeatable sequence selects nominal 50 ms slots with a target fraction of `0.45 × clamp((0.50 − Q) / 0.36, 0, 1)²` using smoothed Q. Selected slots retain 32% of speech amplitude (about −10 dB) while above the close threshold. Falling below threshold still silences speech immediately. The gate closes after the existing 100 ms hold. If a separate lightning pulse silences a slot, Balanced counts that interval as lost only.

**Cost boundary.** Scripts update controls every 25 ms at most, coalesce small mix changes and clear the added controls when leaving Balanced. The native graph contains the new filters even at zero mix. Measure that cost against the previous graph before drawing conclusions about Original or Balanced.

### Original trial design

- **Try the light shape.** In the existing [timbre comparison](scripts/game/Radio/GRAY_RadioTimbre.c) compare Patrol's 500 Hz / Q 0.95 high-pass and 3,350 Hz / Q 1.20 low-pass against **415 Hz / Q 1.11** and **2,515 Hz / Q 0.50**. These two biquads approximate a midpoint in decibels between Patrol and the recorded pair over 325–2,450 Hz. They do not establish response outside that band. The nominal 1,235 Hz low-pass of the darkest fit is an EQ parameter, not a measured speech cutoff.
- **Test drive separately.** The light render also pads the idealized 20 dB clipper input by 9 dB and targets 6 dB less noise. These are audition choices. Adjusting a wet/dry mix is not equivalent to a pad. Compensate level for listening comparisons only. Leave the [existing compressor experiment](RADIO-EXPERIMENTS.md#voice-processing-comparison) off until it improves speech without disturbing direct routing.
- **Keep texture conditional.** Compare steady hiss with a short irregular impulse component near the real receiver's opening threshold. Limit a collision effect to near-equal powers. Preserve the existing [short release](scripts/game/Radio/GRAY_RadioResponse.c). Do not substitute the offline C/N fade or demo frame patterns for the gameplay receiver.
- **Stay within the graph.** [Signal bus](scripts/game/Radio/GRAY_RadioSignalMeter.c) controls EQ, voice, noise, clip and mic mix. Reuse the existing 25 ms envelope and avoid unnecessary writes. The shared bus cannot independently demodulate each talker. Sample-accurate detector noise, vocoding and a frame buffer would need verified native DSP support. Keep those in the reference bench. Do not run sample loops in Enforce.
- **Verify before changing defaults.** Peer Tool on dry ground, one repeated input, fixed radio and level. Compare strong, marginal, retune, simultaneous calls, rapid release and re-key. Check native radius isolation, direct speech, Babel, muted peers, ear routing and spectator transitions. Capture callback-to-silence and audio-thread time with one and several callers. Test the same phrases on a second microphone. Keep real speech local.
