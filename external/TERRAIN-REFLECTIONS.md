# Terrain reflections and phase

**28 December 2026 · Investigation 04 · [Slider 50468c0](https://github.com/burn0ut7/Voice-Volume-Slider/tree/50468c0c90d145c147433e836dd4f0daa19d293c)**

**Follow-up** — The [moving ground return](RADIO-PHYSICS.md#ground-reflection-in-motion) has since been implemented. See the [Workbench results and limits](RADIO-EXPERIMENTS.md#moving-ground-reflection) and [ray panel guide](RADIO-PROPAGATION.md#inspect-a-reflection). “Current” below refers to the original comparison build.

**Recommendation — improve the first return.** Keep the existing ground reflection and movement-dependent fading enabled. Leave the wide mountain search in diagnostics. The strongest case for more work is a moving, elevated link over a smooth surface. On dry handheld paths the first priorities are still antenna height, diffraction and cover.

No production script, radio setting, network message or sound changed in this investigation. The numerical prototypes ran outside the addon. The results below separate archived Workbench samples, offline calculations, an independent antenna experiment and open questions.

| Decision | What changed the answer |
| --- | --- |
| Test a better direct-plus-ground calculation first | A recorded flyover crossed the current 50 m horizontal cutoff. Its isolated reflection term jumped 7.20 dB in one step. |
| Update phase cheaply between terrain solves | At 70 m/s, the receiver can move 17.5 m between default solves. Holding or interpolating the last gain misses real changes of phase. A cached plane can follow those changes. |
| Check consequential predictions before changing who hears a call | Even a model with low average error sometimes invented a second mute. Verifying a predicted gate change reduced that risk, with a cost and a risk of missing real short openings. |
| Keep a second resolved return experimental | It changed the result by at least 1 dB in 1 of 1,466 eligible cases in the bounded dry-terrain search. Refining the fitted surfaces changed many more cases. |
| Keep broad hillside scatter separate | It can help a few shadowed links. Giving each arbitrary search cell exact phase caused a 17.11 dB change just by changing grid resolution. |

## What the player should experience

Two copies of **the same transmission** can arrive in step and reinforce one another. They can also cancel. On the same link, moving a few metres, changing height or tuning to another frequency can change the result. A stationary player should get a repeatable result while the source and environment are fixed. A strong signal can change several dB while still sounding clean. A weak one can hiss, lose syllables, drop below squelch and recover.

At 46 MHz one wavelength is about 6.52 m. Changing the **difference in travel distance** by 3.26 m reverses a return's contribution if its reflection coefficient stays the same. Walking 3.26 m does not guarantee a reversal. Both paths can lengthen together. With a direct field of one unit and a reflected field of half a unit, perfect alignment gives +3.52 dB and opposition gives −6.02 dB. An extra 300 m of travel delays the RF by about one microsecond. Replaying a second copy of the spoken words would produce a different effect.

**Two people transmitting** are a different problem. Combine the paths from each transmitter first. Then feed each resulting power to [receiver capture](../scripts/game/Radio/GRAY_RadioCapture.c), interference and squelch. Preserve half duplex, channel access, native delivery, PTT release and wired intercom. Never give unrelated microphones a shared carrier phase or use a predicted reflection to create a stream the engine did not deliver.

## What already runs

| Mechanism | Current behavior | Implication |
| --- | --- | --- |
| Low antennas | [RadioField](../scripts/game/Radio/GRAY_RadioField.c) and [RadioPath](../scripts/game/Radio/GRAY_RadioPath.c) combine free-space loss, ground and height terms, ridge diffraction, clutter and cover. | Avoid charging the near-ground cancellation twice. A gap in the elevated-ray sample says nothing about all real low-level reflections. |
| Elevated direct and ground paths | [RadioRealism.LobeOf](../scripts/game/Radio/GRAY_RadioRealism.c) needs a clear profile and at least 50 m horizontal span. Three local line fits estimate one reflecting patch. It checks both legs and uses material, polarization, roughness, forest and relative phase. The effect blends in between λ/6 and λ/3 of extra travel and bottoms out at −25 dB. | This already permits constructive **and** destructive interference. [RadioGroundReflection](../scripts/game/GRAY_Features.c) defaults on. The fitted lobe is cached separately from faster fading. |
| Smaller unresolved paths | [FadeAt](../scripts/game/Radio/GRAY_RadioRealism.c) sums a steady component and six mirrored pairs of synthetic waves using real and imaginary components. Obstruction changes their strength. The seed is stable. | Motion already produces spatial fading. These waves are statistical. A debug drawing should distinguish them from located terrain hits. |
| Distant rough slopes | Diagnostic [RadioBounce](../scripts/game/Radio/GRAY_RadioRealism.c) samples 180 bearings from each end in 25 m rings, out to 4 km. It includes local ground effects on launch and combines hillside power. A sweep takes 45 updates at eight bearings each. | Its mean contribution can lift the link and change the balance of steady and scattered energy. It does not resolve a coherent mountain phase for each cell. |
| Scheduling | Default terrain detail allows 128 profile intervals and requests another measurement after 250 ms. Low and high detail use 64/500 ms and 256/200 ms. Active receiver controls can run at 25 ms. Actual timing depends on scheduling, cached paths and frames. | At 70 m/s the receiver moves 1.75 m per control interval. Reuse geometry when possible. Avoid turning every control interval into another world search. |

## What to take from ACRE2

[ACRE2's RF guide](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) and [release settings](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/addons/sys_signal/initSettings.inc.sqf#L1-L17) identify LOS Multipath as the normal model. Its [released C++ implementation](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/extensions/src/ACRE2Arma/signal/models/los_simple.cpp#L127-L249) searches peaks, checks local surface normals, accounts for both legs and stops after ten accepted returns. At [terrain scale](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/addons/sys_core/initSettings.inc.sqf#L138-L146) below one it takes the strongest signal. At full scale it combines amplitudes relative to the strongest path.

Borrow the bounded search and inspectable paths. For our reference use the sum of the two physical leg lengths. At [line 167](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/extensions/src/ACRE2Arma/signal/models/los_simple.cpp#L167) ACRE2 uses the square root of the sum of their squared lengths. Its [combiner](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/extensions/src/ACRE2Arma/signal/models/los_simple.cpp#L225-L245) updates the magnitude without rotating the running phase. For fields 1, +0.5i and −0.5i the two small terms cancel exactly. The iterative magnitude approximation gives +1.76 dB. This code comparison does not rank the accuracy of the two games on real terrain.

## Calculation used for the trials

For a direct distance D and a resolved return through a point P, let L be the distance from transmitter to P plus the distance from P to receiver. With the direct field normalized to one, the narrowband calculation is

~~~text
λ = c / f
Δ = L − D
return = Fresnel × (D / L) × roughness × confidence × exp(−i 2π Δ / λ)
net change in dB = 10 log10 ( |1 + sum(returns)|² )
~~~

Add the complex components of all resolved arrivals before converting to power. The phase of the complex Fresnel coefficient already includes the surface phase shift. For a fitted plane with perpendicular antenna heights a and b, use L² = D² + 4ab and Δ = 4ab / (L + D). This avoids subtracting two nearly equal large numbers. The plane image also locates the reflection point. A valid ray needs both terminals on the reflecting side, a supported footprint and visible legs. Reject duplicate footprints. Normalized roughness uses exp(−½(4πσ sin ψ / λ)²) for projected height spread σ and grazing angle ψ. This statistical approximation does not resolve sea state, vegetation structure or buildings.

The single-return prototype kept Slider's existing λ/6–λ/3 blend on the dB result and its −25 dB bound. The separate multiple-return experiment weighted each field during entry to avoid summing separate dB changes. It also compared a pure tone against power averaged over a 25 kHz rectangular band. The largest difference in those short-delay fits was under 0.00005 dB. That finding does not cover distant echoes, wide signals or actual FM demodulation.

- [Tse and Viswanath, chapter 2](https://web.stanford.edu/~dntse/Chapters_PDF/Fundamentals_Wireless_Communication_chapter2.pdf#page=5) develops direct and reflected fields, movement and relative delay.
- [ITU-R P.528-5, §8, equation 60](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.528-5-202109-I%21%21PDF-E.pdf#page=16) explicitly uses the direct-to-indirect length ratio for short links between elevated terminals. Its aeronautical prediction method starts at 100 MHz and limits gain in its median loss calculation. We use the spreading geometry only.
- [ITU-R P.1406-2, §4.3, equation 8](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1406-2-201507-I%21%21PDF-E.pdf#page=8) treats large distant scattering areas as received power and requires visibility and clutter accounting. Its reflectivity limits do not supply a measured phase for an arbitrary map cell.
- [ITU-R P.530-19, reflection area and roughness](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.530-19-202509-I%21%21PDF-E.pdf#page=47) motivates estimating the reflecting footprint and surface irregularity. Its fixed-link planning guidance cannot calibrate a handheld directly.

## The strongest evidence

### A real VHF height sweep

The [1997 Nordic VHF meeting setup](https://www.sm5bsz.com/oland/index.htm) used a network analyser and horizontally polarized directional antennas. [The authors' Figure 7](https://www.sm5bsz.com/oland/d17m2.htm) describes cancellation near 10 m and reinforcement near 5 m. We independently read the eight forward height traces from the [17M2 measurement archive](https://www.sm5bsz.com/oland/17m2.zip), 3–10 m in 1 m steps and 138–148 MHz in 0.2 MHz steps. These are 408 readings of one setup. The experimenters estimated the other antenna height at 7 m. They describe roughly 60 m separation and elsewhere give 70 m as an estimate. Both are shown below, without fitting distance.

At 144 MHz the measured signal at 5 m was **9.04 dB stronger** than at 10 m. Across the 51 frequency points the difference ranged from 8.37 to 9.10 dB. To compare shape, subtract each frequency's mean over the eight heights from both the measurement and the prediction. The table reports root mean square error across all 408 centered levels. A positive contrast favors 5 m.

| Model | 144 MHz contrast at 60 / 70 m | Shape error at 60 / 70 m |
| --- | ---: | ---: |
| Direct distance only | +0.006 / +0.004 dB | 3.20 / 3.20 dB |
| Current elevated calculation | +10.11 / +15.16 dB | 4.35 / 2.25 dB |
| With reflected path spreading | +10.06 / +14.96 dB | 3.99 / 2.16 dB |
| Sensitivity check using the authors' approximate −6 dB return | +7.02 / +8.68 dB | 1.30 / 0.89 dB |

**Interpretation.** Phase explains a real reversal. The default material model can exaggerate the dip enough to do worse than distance alone on the full curve. At 60 m the revised model peaks at 4 m at 144 MHz, while the measured peak is at 5 m. The last row uses site information and is not an independent prediction. It shows why the actual reflected amplitude matters. Never make −6 dB a universal game setting. Neither a Yagi pattern nor this ground surface represents a 46 MHz infantry whip.

The [NTIA Phase 1 archive](https://its.ntia.gov/data/legacy-radio-propagation-data) supplied 749 usable values over 127 paths after the [low-antenna screen](RADIO-EXPERIMENTS.md#terminal-exposure), including 249 around 50 MHz. None passed the elevated clear-path test. These observations can evaluate the general terrain model but cannot validate these elevated fades.

### Geometry and movement

Three changes were isolated. First, reflect the source across the actual slope in the vertical profile. Second, scale the returned field by the direct-to-reflected length ratio. Third, replace the sudden rejection below 50 m with a gradual change in **returned field** from zero at 20 m to full at 50 m. The trial uses a smoothstep across two to five nominal 10 m intervals. This is a confidence policy for short profiles, with no physical cutoff implied. Keep it independently switchable in development. A flat water surface may remain well-defined closer than 20 m.

- **Inclined planes.** Across 560 analytic cases the current geometry's absolute error at the 95th percentile was 2.84 dB, maximum 7.18 dB. The image construction agreed within 0.000001 dB with independently minimizing the total length along the slope in double precision. This test isolates geometry before spreading. It covers 32, 46, 68, 150 and 300 MHz, 200 m to 3 km, grades from −25% to +25% and four height pairs. The precision describes an equation check only.
- **Ideal smooth sea.** At 80 m on both ends, moving 1.75 m per step through a close pass, the worst variation across 32, 46 and 68 MHz and both polarizations fell from 27.60 to 7.63 dB. Above 50 m the mean absolute discrepancy from a flat two-ray reference including spreading fell from 2.33 to 0.002 dB. Large physical dips can remain. The reference assumes isotropic angular response and still water.
- **Game terrain.** The screening set contained 640 dry profiles on five maps, four height pairs and three frequencies, giving 7,680 calculations. The combined change left all 3,840 handheld-to-handheld and rack-to-handheld results unchanged. Air-to-handheld changed by at most 0.39 dB. Air-to-air changed by at least 1 dB in 56 of 1,920 cases and by at least 3 dB in four, with a largest change of 5.12 dB. Reversing the same profiles agreed within 0.000052 dB.

**Recorded flyover.** The earlier Workbench archive contains 34,632 scripted samples over 18 tracks, four receiving sites and 481 positions. The separate reflection column was nonzero 592 times, at least 1 dB in magnitude 180 times and at least 3 dB 73 times. Every nonzero sample had logged quality 1.0 and at least 40.76 dB margin. The column was recorded independently of the earlier active settings. These are calculated path changes. There was no demonstrated loss of speech.

On track 9, site 0, the transmitter crossed the Everon airfield at 70 m/s on 46 MHz. Between 5,275 and 5,300 ms the horizontal distance fell from 50.75 to 49.00 m and the logged ground term jumped from −7.203 dB to zero. The offline 8 m terrain replay reproduced the baseline to 0.116 dB absolute error at the 95th percentile and 0.28 dB maximum. With a fresh profile every 25 ms, the largest step anywhere along the pass was 7.21 dB for the baseline, 0.90 dB for taper alone and 0.99 dB with all three changes. The combined change at that particular boundary was under 0.001 dB.

### What happens at the real scheduling interval

We simulated a fresh terrain fit every 250 ms at each of ten possible offsets from a 25 ms control tick. For the same straight flyover, the table compares each strategy with its own fresh-every-tick reference. The signal change is the largest step across all offsets. Error is the 95th percentile absolute difference from that reference. This is an offline cadence comparison. Workbench can skip or defer measurements.

| Strategy | Largest step | Error |
| --- | ---: | ---: |
| Current calculation, hold the result | 7.21 dB | 0.59 dB |
| Revised calculation, hold the result | 5.58 dB | 0.87 dB |
| Recompute geometry against the last fitted plane | 2.77 dB | 0.12 dB |
| Also prepare the plane while the short-distance weight is zero | 1.48 dB | 0.10 dB |

Preparing a valid fit beneath the cutoff avoids switching a large term on during departure. Between solves this prototype uses the current positions with the last measured slope and roughness. It makes no new terrain calls in that interval. It is valid only on these collinear passes. Turning, bank, off-axis movement, changing water, buildings, stale remote positions and a newly blocked leg need explicit invalidation.

A separate sensitivity check gave the two ray directions different vertical dipole gains, retaining the existing [antenna model's](../scripts/game/Radio/GRAY_Antenna.c) overhead power floor as incoherent power. The deepest revised dip changed from −7.05 to −2.31 dB. This is a large uncertainty. Test the existing antenna response on each leg before tuning any new fade depth. Keep that power floor and the diffuse fading budget consistent.

**Time averaging.** For an ideal sea and two 80 m terminals, compare the mean power at 101 instants in each 25 ms interval against one instantaneous sample. At 70 m/s, across 50–500 m, 32/46/68 MHz and both polarizations, holding the last 250 ms gain gave a worst group 95th-percentile error of 15.18 dB. Even interpolating toward a known future gain left 10.53 dB. Updating path lengths at each tick reduced that to 0.78 dB. Averaging the cross term using its relative path-speed sinc factor reduced it below 0.004 dB. This last result assumes constant local delay rate and the same chosen rectangular interval. Real receiver response time remains unmeasured. Never smooth across PTT release.

### When a harmless-looking error mutes speech

We used a deliberately simple isolated FM gate. It opens at zero margin and holds until 3 dB below opening. All other terms are constant. The reference refits terrain every 25 ms. These are decisions in a stress test, without native packets, voice processing or the full capture algorithm.

At +1 dB on the airfield replay, using the plane without checking a predicted gate change produced an extra closure in nine of ten alignments. Near departure the fresh dip reached −3.89 dB, just short of the −4 dB needed to close. The stale plane could predict −5.36 dB. Once closed, the hold band made that small mistake last about 1.35 seconds. Asking for one verification on the next tick eliminated the extra closure in these ten cases. The wider sweep still missed short openings.

**Other terrain.** Twenty independently sampled 840 m flight lines crossed the midpoint at 70 m/s, 80 m above the highest point of each profile. Receivers were 1.5 or 80 m above the midpoint surface. We tested 46 and 68 MHz, five artificial starting margins (−1, 0, +1, +3, +6 dB) and ten schedule alignments. That gives 2,000 cases per receiver height per strategy. Each case covers 12 seconds. The left and right numbers in each cell are for the low and elevated receivers respectively.

| Decision rule | Mean time disagreeing with fresh gate | Cases with more / fewer closures, low RX | Cases with more / fewer closures, high RX | Extra solves, low / high RX |
| --- | ---: | ---: | ---: | ---: |
| Hold the revised gain | 157 / 706 ms | 0 / 75 | 0 / 629 | 0 / 0% |
| Use the cached plane unconditionally | 75 / 123 ms | 80 / 32 | 193 / 94 | 0 / 0% |
| Verify next tick, at most once per interval | 58 / 308 ms | 0 / 36 | 0 / 553 | 1.25 / 8.55% |
| Verify immediately, at most once | 73 / 223 ms | 0 / 45 | 0 / 443 | 1.42 / 9.29% |
| Verify immediately, at most twice | 41 / 90 ms | 0 / 37 | 0 / 312 | 1.61 / 13.15% |

The last row still disagreed for up to 1.98 / 6.15 seconds. Equal closure counts can conceal the wrong timing. A threshold check also cannot find a brief opening if the cached estimate never predicts it. The extra percentages count requests relative to 98,000 scheduled solves per receiver group. They are neither CPU percentages nor the expected rate in a real match. Many high-altitude trials deliberately sat near squelch even though the archived game links were very strong. This is why a low mean error alone is insufficient for release.

## Is another path worth finding?

### A second distinct mirror

On the five-map set, 1,466 of 7,680 cases passed the current clear-path test. Of these, 1,422 were elevated at both ends and 44 had one low end. The experimental three-dimensional fit took up to four local minima in path length on the existing profile. Each got up to three fits of 13 samples on a first-Fresnel footprint and up to 23 interior checks on each leg. After removing overlaps the prototype kept at most two patches. It replaced the elevated term for the comparison and never stacked that term twice.

| Test | Result |
| --- | --- |
| Patch count | 475 cases with no fit, 959 with one, 32 with two. Median 176 and maximum 340 additional height lookups per eligible profile. |
| Second return alone | One case changed by ≥1 dB. None reached 3 dB. Largest absolute effect 1.07 dB. A denser comparator found two cases ≥1 dB, maximum 1.47 dB. |
| Sensitivity of the entire fit | Refining seed count, footprint samples, fit iterations and leg checks changed 61 combined results by ≥3 dB. The denser comparator is another estimate. |
| Moving the endpoint | On 38 selected elevated links at 46 MHz the receiver moved vertically ±20 m in 0.25 m steps. Refitting every 4 m and reprojecting the cached plane lowered 95th-percentile error from 1.33 to 0.67 dB relative to refitting every step. Worst error was 5.12 dB. Even fresh fits could jump 5.11 dB in one step when a patch appeared or disappeared. |

The most instructive sampled link is Anizay, 3 km, route 025, 80 m above ground at each end, 46 MHz. The stronger return alone gave −2.20 dB. A second returned field brought the total to −1.13 dB. In this example a weaker reflection partly fills a dip.

**Side search.** We also looked away from the direct line on 1,920 of the 46 MHz cases, including blocked paths. We bracketed stationary path lengths on 16 and 32 m grids, out to half the span or about 512 m laterally, whichever was less. The search considered up to 24 new seeds and eight disjoint fits, with tighter leg checks. A distinct side return had to fall outside the central fits and more than a transverse Fresnel radius off-axis. Its largest extra effect on an eligible path was 0.33 dB. At 16 m spacing, the median added work was 5,649 terrain lookups for two low ends and 7,637 for two elevated ends. The 24-seed cap excluded candidates on 271 paths. We did not assign an exact phase to an already diffracted primary or infer blocked-path audibility. This test cannot rule out a rock face, structure, cliff or off-map reflector.

### Large rough hills

The existing diagnostic searches surfaces higher than both antennas. A locally upward-facing mirror above both endpoints cannot provide the specular bisector pointing down toward both. A rough hillside can still scatter energy back down. Integrate that energy as power or use it to inform the *existing* diffuse model. Avoid interpreting one search cell as one perfectly coherent mirror.

On 640 dry handheld routes at 46 MHz, 254 fell below an illustrative threshold. The stress model used 1 W, a fixed 16.62 dB terminal loss at each end, −112.2 dBm opening, terrain and launch terms, without changing weather, foliage, buildings, fading or other callers. Each row applies the same scattering coefficient everywhere to expose sensitivity. The larger values are approximate upper limits for wooded and bare areas from P.1406, not measured values for these maps.

| Uniform power reflectivity | ≥1 dB gain | ≥3 dB gain | Below to above threshold |
| --- | ---: | ---: | ---: |
| 0.001 | 0 | 0 | 0 |
| 0.05 | 9 | 4 | 0 |
| 0.20 | 17 | 9 | 3 |

Checking both legs at intervals up to 8 m on the 59 consequential routes reduced the high case to six gains ≥3 dB and two threshold crossings. A separate set of 1,280 pairs yielded 480 obstructed cases between −18 and +6 dB starting margin, of which 313 began below threshold. The 0.05 case opened two. At 0.20 the sparse, normal and dense searches opened two, three and four respectively. The largest unknown is how much of a real slope contributes.

**Why arbitrary cell phases fail.** With reflectivity fixed at 0.05, changing the grid from 180 bearings at 25 m to 360 at 12.5 m moved the power-only estimate by at most 0.71 dB. Combining one strongest cell coherently and keeping the rest as power moved it by up to 2.80 dB. Giving every cell its own deterministic phase moved seven routes by at least 3 dB. On Kolguyev route 1000-012 the coherent calculation went from −0.27 to −17.38 dB without either radio moving. The power result went from +0.84 to +0.85 dB. A player's reception must not change that way when a server chooses a different sampling detail.

## Performance and release status

The 27 December session review found 1,523 game-phase server reporting windows, median 120 FPS, 5th percentile 119.6 and up to 24 connected players. These were server window summaries. They do not isolate Slider cost, simultaneous transmitters or the listener's client frame time. Normal voice path calculations run primarily on the listening client. A healthy server does not establish spare client capacity.

| Evidence | What it supports |
| --- | --- |
| Earlier [four-caller Workbench replay](RADIO-EXPERIMENTS.md#receiver-work) | Two ordinary moving runs took 93 and 107 ms across 800 updates. With the optimized mountain search they took 531 and 602 ms. That is roughly 0.12–0.13 vs 0.66–0.75 ms of work per control tick. These are historical synthetic totals on an earlier build. |
| Archived 14 paths, both directions | Median 11 ms per complete hillside search over 45 updates, range 3–20 ms, largest single measured increment 2 ms on a coarse timer. The largest reported gain on those paths was 0.318 dB. |
| Five-map offline search | Median height lookups per handheld search were 631 at 12 bearings/100 m, 3,779 at 36/50 m, 37,391 at 180/25 m and 148,539 at 360/12.5 m. The usual search reached 61,329 lookups at the 95th percentile. No engine calls were timed here. |
| Translated arithmetic only | Ten alternating batches on prepared profiles gave median 253 → 269 ns for a flat elevated path. At 36 m the old early rejection took 2 ns vs 127 ns for the new fit. This excludes world lookups, Enforce overhead, scheduling, other callers, network and audio. It cannot establish an FPS change. |

**Performance — open.** The revised single-ray calculation reuses the sampled profile. Preparing a short fit, updating phase, looking up surface type and requesting verification still cost work. Count those in Workbench before releasing anything. The broad search has no demonstrated benefit that justifies its measured cost as a default.

**Realism — partial.** The length and slope geometry pass the isolated analytic checks. External VHF data confirm a height-dependent reversal and expose uncertainty in its depth. Phase-assigned hillside cells fail resolution stability. Moving, marginal gate decisions remain open. No new live speech, peer, server or blinded listening result is claimed.

## Next experiment in Workbench

1. **Start with a silent comparison.** Keep the production answer authoritative. Behind the existing diagnostic controls, compute alternate terms for one selected link only. Toggle spreading, slope, short-distance support, antenna angles and cached reprojection independently. Compare matched positions, frequencies and both directions. No new per-frame listener loop, audio controls, RPCs or logging by default.
2. **Keep the original exits.** Require a delivered, permitted, active RF path. Skip wired and unrelated channels. Stop on PTT release and loss of eligibility. Invalidate on channel, equipment, polarization, material, obstruction or large direction changes. Preserve the first-call path and do not reuse a plane outside its footprint. Validate desired, competing, predicted and speaker paths consistently before enabling any change.
3. **Budget the expensive step.** On a valid steady surface, move only the ray endpoints on the active control clock. At fixed poses, reuse the answer. Ask the existing priority scheduler to verify potential changes to squelch or capture when there is capacity. Record delayed and refused checks. Do not create a per-link entitlement to two new solves or let user-selectable detail change who wins a collision. Compare against a simpler spreading-only variant first.
4. **Make each discrepancy inspectable.** Draw direct, accepted and rejected paths, surface normals and the fitted footprint. Show leg lengths, excess distance, wavelength, material, reflection magnitude and phase, separate power terms, gate margin, actual and predicted owner, age of the fit and rejection reason. Keep sampled terrain separate from statistical scatter. Aggregate cache hits, extra height lookups, deferred work and elapsed microseconds to the existing test export.
5. **Stress the actual failure modes.** Repeat the 50 m crossing in both directions. Add hover, cross-track turns, hill crests, a shore crossing, waves, a moving truck and an observer behind a ridge. Use dry matched handsets as controls. Compare stationary, 1, 4, 16 and 48 scheduled links separately from actual microphones. Record client and server percentiles with the profiler off for the timed pass. Use the profiler separately for attribution.
6. **Decide from matched evidence.** Require unchanged low-terminal controls, reciprocity with identical equipment, no stationary drift, no extra silent intervals from stale fits, correct retunes and no regression in call onset, interference or release. Inspect worst events alongside percentiles. Only then compare marked strong and marginal speech with listeners unaware of the variant. Keep mountain scatter experimental until measured terrain links justify its strength and cost.

## Reproduction notes

The companion lab is **Multipath28**, outside the addon. The primary sweep used existing 8 m elevation exports for Everon, Arland, Kolguyev, Anizay and Zarichne, in that order. For each map NumPy PCG64 used seed 28011 + 101 × map index, starting at zero. It accepted 32 dry routes each at 0.5, 1, 2 and 3 km. Terrain was bilinearly sampled at about 10 m with at most 128 intervals. End heights were 1.5/1.5, 3.5/1.5, 80/1.5 and 80/80 m. Frequencies were 32/46/68 MHz. These are geometry controls, with equipment kept separate. Material, terrain resolution and site choice limit transfer to other maps.

The held-out hillside seeds were 771386 + 139 × map index. Radial flight seeds were 238028 + 223 × map index. The full airfield margin sweep used −3 through +6 dB in 0.25 dB steps at three frequencies, each offset of 200, 250 and 500 ms scheduling, compared against 25 ms positions. The archive inputs were RF26Mobile3 and RF26Bounces4. Keep future measurements separate from this baseline and report the exact addon revision, map, inputs, active assists, sampler settings, timings and whether a result was heard, measured in-engine or calculated offline.
