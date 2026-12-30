# Antenna gain, aircraft attitude and Longley–Rice

28 December 2026 · [Current Workbench validation](RADIO-EXPERIMENTS.md#installed-gains-and-the-live-power-budget) · Original comparison at `d132910` below

**One reciprocal path model serves every installation.** A prefab chooses the radio, feed position and antenna. Hardware supplies transmitter power, two net gains and the available directional data. Propagation computes what reaches the receiver. Electronics and channel occupancy decide what can be heard. The engine's delivery radius remains a separate ceiling. This follows ACRE2's separation of [antenna data](https://acre2.idi-systems.com/wiki/frameworks/adding-new-antenna) from [signal calculation](https://acre2.idi-systems.com/wiki/frameworks/custom-signal-processing). There is no table of range by radio, altitude or map in the propagation solver.

## Model contract

| Owner | Inputs and output | What belongs elsewhere |
| --- | --- | --- |
| [Mount](../scripts/game/Radio/GRAY_VehicleComms.c) | Body or hull transform, local feed in cm and point velocity → world point and motion hint | A vehicle's public speaker stays at its acoustic source. |
| [Radio and antenna](../scripts/game/Radio/GRAY_Antenna.c) | Set power in mW, matching unit, fitted antenna, channel in MHz → reference dBi per end and optional [vertical pattern](../scripts/game/Radio/GRAY_VerticalCut.c) | A net gain already includes the mount and feed. A generic length estimate is a fallback. |
| [Terrain](../scripts/game/Radio/GRAY_RadioPath.c) | Endpoints, carrier, sampled relief and surface → spreading, ground loss, diffraction, clutter and signed clearance | One calculation for all devices. A ridge does not know which radio made the call. |
| [Directional field](../scripts/game/Radio/GRAY_GroundRay.c) | Rays, surface, signed angles and normalized field → pair correction and coherent change in dB | A reflection is another path from the same transmitter. A different transmitter competes through [receiver power](../scripts/game/Radio/GRAY_RadioRival.c). |
| [Receiver](../scripts/game/Radio/GRAY_RadioField.c) | Received dBm, external noise, own sensitivity, squelch, competing power and duplex → speech quality and capture | The audio chain cannot grant reception or change the propagation model. |

The dry received level in dBm is `10 log10(P_mW) + G_t + G_r − L_free − L_ground − L_terrain − L_cover − L_pair`. `GRAY_RadioPath.FlatGround` returns excess ground loss relative to free space. It needs only the carrier, distance and antenna heights. `GRAY_FieldLink.Evaluate` adds the installed gains once, one per end. The 28.3 dB `PAIR_LOSS` reference survives only for older experiments, readout comparisons and [V16 export compatibility](RADIO-PROPAGATION.md#distance). It has no effect on live received power. `L_pair` covers either direct elevation or the crossed-axis mismatch. The ground return reuses the same normalization and adds only its relative change. The receiver gain also applies to external noise. A directional null on the desired path does not suppress diffuse noise.

### Where the numbers come from

- **Physics and conventions.** Wavelength is `299.792458 / f_MHz` in metres. Geometry determines spreading, first-zone radius and phase. [ITU-R P.526](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=22) gives the single-edge approximation. Its `v = −0.78` boundary is about 0.552 first-zone radii. [Smooth-Earth clearance](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=18) uses the published 0.552 factor directly. The 0.60 full-clearance convention is the separate threshold for full angular response.
- **Nominal environments.** Ground wave and reflection use the same relative permittivity and conductivity in S/m. Dry soil 15 / 0.005, sea 70 / 5, fresh water 80 / 0.01. Fully wet soil 20 / 0.01 is an endpoint of the weather approximation. The complex loss factor is approximately free-space impedance divided by 2π. These are representative material classes, subject to [frequency, moisture and salinity](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.527-6-202109-I%21%21PDF-E.pdf#page=9).
- **Hardware evidence.** Record the reference, band, orientation and whether a value is net gain, gain relative to another antenna or angular shape. Use an assembly curve or a scalar dBi rating in place of the length model. Carrying an antenna of a similar length alone does not establish its absolute gain.
- **Explicit gameplay approximations.** The existing generic whip uses a 46 MHz reference, 5.8 dB reference loss, a cubic shortfall below a quarter wave and a softened frequency slope. The 2–10 m angle taper and 12 dB direct-to-diffuse split limit extreme close-range and axial effects. These are shared assumptions. Neither the field measurements below nor a preferred distance have been used to set new gain offsets. The inherited [canopy and rooftop heights](RADIO-EXPERIMENTS.md#canopy-height) also approximate what the density map cannot report. Their Everon survey may transfer poorly to taller cities or different forests. The same rules apply on every map.

- **Earlier empirical terrain rules.** The [steep-ground correction](RADIO-EXPERIMENTS.md#steep-ground) estimates extra diffraction across several ridges. Its 4.5 dB/km slope, 3.5 km limit, −10.5 dB offset and one-fifth weight on the two launch gains came from earlier comparisons with a wave solver on blocked paths. They are shared across maps. Their transfer to other terrain remains a separate question. The [low-antenna comparison](RADIO-EXPERIMENTS.md#terminal-exposure) also remains unresolved.

### Changing the model

1. **Name the mechanism first.** Record its owner, units, sign, reference direction and expected limits. A feed point belongs to the mount, an angular response to the antenna and a noisy opening to the receiver. A desired range does not identify any of these quantities.
2. **Change one input.** At fixed geometry, 10 W with −10 dBi transmit gain must give the same dry received power as 1 W with 0 dBi. Either end contributes once. Swapping endpoints must preserve reciprocal path loss. Different electronics or external noise can still change what is heard.
3. **Check every way the signal is used.** Exercise both ends, the reflected leg, the interfering receiver, cold and warm caches and motion across a boundary. Keep the server's early rejection bound conservative. Compare the usual and worst update costs in the same session.
4. **Use separate evidence to decide.** Label reused observations and reserve comparisons before trying a correction. A failed check becomes part of the development set. [Two elevated-path alternatives](RADIO-EXPERIMENTS.md#installed-antennas-and-clearance) failed to transfer. Both stayed out of gameplay.

### Stock installation audit

Coordinates are local **right, up, forward** in whole centimetres from the vehicle origin. Both horizontal fields zero preserve the upright height-only fallback. A surveyed point rotates with the hull. Point velocity includes `ω × r` about the mass centre. Remote reports retain the original wire format. The antenna axis stays vertical for pattern calculations. The point is a feed proxy and can differ from the electrical phase centre.

| Equipped variants in the stock check | Count | Feed in cm | Evidence | Nominal gain per end at 46 MHz |
| --- | ---: | --- | --- | ---: |
| M998 | 3 | −101, 109, −257 | Visible assembly bounds | −6.12 dBi |
| BRDM-2 | 2 | 105, 153, 99 | `v_antenna1` | 0 dBi |
| BTR-70 | 2 | 67, 212, −112 | `v_antenna_01` | 0 dBi |
| LAV-25 | 1 | −18, 252, −172 | Midpoint of the two turret whips at rest, fixed to hull | −5.80 dBi |
| M923A1 command | 1 | −102, 396, 45 | `v_antenna_com` | −5.80 dBi |
| Ural command | 2 | −114, 332, 88 | `v_antenna_01`, first whip shared by the two fitted sets | 0 dBi |
| UH-1H | 2 | 1, 354, −861 | `v_reel_antene_01` | −7.14 dBi |
| M1025, M997, M151A2 | 6 | Upright 260 | Unresolved | −5.80 dBi |
| UAZ | 7 | Upright 260 | Unresolved | −5.80 dBi |
| Mi-8 | 2 | Upright 260 | Unresolved | −14.60 dBi |

Stock portables at the same channel gave PRC-68 −16.62 dBi, PRC-77 −13.39 dBi and R-148, R-107M and RF-10 long whip −6.88 dBi each. These are reproducible in-game gains. The RF-10 shape uses relative measurements. Rack 4 m is a 0 dBi reference. The other fitted gains include representative curves and generic whip estimates. A matched numerical readback establishes the calculation and correct prefab assignment. It cannot establish the absolute gain of the historical vehicle.

### Applying a published pattern

Only the existing **3.2 m centre-fed rack** selects the new signed elevation data. The [AS-1729 brochure](https://www.radiomanual.info/schemi/Surplus_Accessories/AS-1729_antenna_broch.pdf#page=1) supports the antenna family. The [Comrod VHF3088VM/CEF plots, p. 3](https://www.comrod.com/wp-content/uploads/VHF3088VM-CEF.pdf#page=3) supply representative 30, 60 and 88 MHz curves for a similar vehicle dipole. They do not certify a specific in-game installation. No Comrod device has been added. All other upright antennas retain the inexpensive short-dipole model.

1. Average the two azimuth sides of each vertical plot **in power**, retaining above and below separately. Normalize to horizontal, bound at unity and take the square root for field amplitude. This keeps the gain ceiling safe for early rejection. Preserve actual extra lobes above horizon gain only after raising the ceiling and reviewing the server bound.
2. Store one static table per antenna family. Each row has 33 samples at equal steps of `u = rise / (run + abs(rise))`, from straight down through horizontal to straight up. `Create` rejects incomplete rows, non-increasing frequencies, out-of-range fields or non-unit centres. Missing data use the analytic path. Resolve the frequency interval on a fit or retune, hold the endpoints and interpolate **amplitude** in angle and frequency. Motion costs at most four cell reads per evaluated end.
3. For a straight path use `A_tx(+e) × A_rx(−e)`. With `s = 1 / (1 + 10^(12/10))`, the normalized direct power is `s + (1−s) × (A_tx × A_rx)²` before the near-field and clearance tapers. For the reflected path each end looks toward the bounce point. Combine complex fields before returning to power. For the fallback, `A(e) = cos(e)`. Flat whips and crossed pairs retain the existing polarization rules. Invalidate fitted returns on pattern changes and key the interfering-path cache by receiving pattern as well as the transmitting fit. On a carried receiver the interfering path also resolves the current fit on the receiving dial. A change of receiver or antenna cannot reuse a different pattern.
4. To add credible evidence, supply the new family curve in `GRAY_Antenna` and choose it by installed antenna code. Leave terrain, radios and voice unchanged. Recheck broadside gain, reversal, frequency interpolation, asymmetric lobes, fresh and cached rivals, direct and reflected legs, invalid inputs and moving-link cost.

See [validation](RADIO-EXPERIMENTS.md#installed-antennas-and-clearance), [equipment](RADIO-HARDWARE.md) and the [ACRE2 comparison](ACRE2-COMPARISON.md). The following offline comparisons describe the earlier build. No new RF option, client privilege, background timer or network field was added.

## What a pilot should hear

In good coverage, banking through a turn should usually sound uneventful. When already close to squelch or fighting a similar-strength carrier, a small change can affect which voice comes through. Passing overhead can reduce the response of vertical antennas even in level flight. Rolling a surveyed aircraft moves the feed with the hull. It does not tilt the electrical pattern or trigger a separate airframe loss. A problem heard today while banking needs a trace of the path, pose, packet arrival and receiver state before attributing it to an antenna.

**Three different effects matter.**

1. **Installed gain** in dBi describes an antenna, mount and feed relative to an isotropic radiator. The antenna at each end contributes once. Use a measured net value when available. A length in centimetres remains a fallback for the existing whip family.
2. **Radiation pattern** describes how the response changes with bearing, elevation and frequency. A vertical whip can cover every compass bearing yet have very little response straight up. A normalized pattern should preserve the installed reference gain at its reference direction.
3. **Polarization** depends on how the electric field lines up with the receiving antenna. Two aligned tilted antennas can still couple well. Do not apply a second orientation loss if the pair calculation already includes that mismatch.

### What is installed

Both [UH-1H](../prefabs/Vehicles/Helicopters/UH1H/UH1H.et) and the [armed](../prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_armed_base.et) and [transport](../prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_unarmed_transport.et) Mi-8 presets use the [10 W aircraft installation](../scripts/game/Radio/GRAY_VehicleComms.c). The UH-1H selects a 147 cm whip and a mount 354 cm above the vehicle origin. The Mi-8 presets inherit the blade. These are modeled equivalents.

| One terminal, before geometry | 32 MHz | 46 MHz | 68 MHz |
| --- | ---: | ---: | ---: |
| UH-1H whip, simulated gain | −8.32 dBi | −7.14 dBi | −5.87 dBi |
| Mi-8 blade, simulated gain | −17.14 dBi | −14.60 dBi | −10.62 dBi |
| Advantage of the whip | 8.82 dB | 7.46 dB | 4.75 dB |

10 W is 40 dBm. At 46 MHz, adding one terminal gain gives 32.86 or 25.40 dBm in the reference direction. Both gain calculations matched earlier Workbench readbacks to within 0.0001 dB, including the UH-1H before and after it changed from blade to whip. This comparison holds power and all other losses fixed. It does not specify range, an audible volume change or the total difference between two complete radios.

The [UH-1 maintenance manual, chapter 13](https://www.uh1ops.com/_files/ugd/9f78cd_f19d466a109e47a8850882c56b25cacd.pdf#page=188) describes an AS-1703/ARC installation for one FM configuration. The [Cooper 21-20-47](https://shop.rojone.com/vhf-fm-am-airborne) supplies a plausible replacement length and a typical **band average** of 0 dBi. Its average cannot establish installed gain at 46 MHz. The [Cooper 21-50-02](https://shop.rojone.com/broadband-vhf-uhf-airborne-blade-antenna) provides two low-band gain points for a representative blade. Neither sheet establishes the installed pattern on a particular Reforger aircraft. [Helicopter airframe research](https://doi.org/10.1109/APS.1998.699123) shows why placement and the surrounding structure matter. The 7.46 dB gap is an assumption to verify before adjusting either preset.

## Which pattern is worth simulating?

[ACRE2](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) defaults to LOS Multipath with antenna direction enabled. It supports [precomputed gain data](https://acre2.idi-systems.com/wiki/frameworks/adding-new-antenna). In v2.14.0.1064 the [attachment lookup](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/addons/sys_components/fnc_findAntenna.sqf#L46-L78) uses an up vector for antenna position. The [signal request](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/addons/sys_signal/fnc_getSignalCore.sqf#L39-L55) passes one direction per antenna. The extension [interpolates a gain table](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/extensions/src/ACRE2Arma/signal/antenna/antenna.cpp#L24-L113) and evaluates [both ends of a path](https://github.com/IDI-Systems/acre2/blob/v2.14.0.1064/extensions/src/ACRE2Arma/signal/models/los_simple.cpp#L160-L211). For a default forward axis, a pure roll can move the point while leaving that direction unchanged. Custom mounts may provide another axis. The inspected path gives no reason to impose a universal roll loss.

Slider already applies a [short-dipole approximation](../scripts/game/Radio/GRAY_Antenna.c) at both ends, accounts for blocked paths and leaves a diffuse floor under overhead nulls. [The specular return](../scripts/game/Radio/GRAY_GroundRay.c) has its own departure and arrival angles. Flat and crossed whips keep the existing pair treatment.

**Angular shape test.** Replay 34,632 earlier scripted Workbench poses with the same horizon gain. Compare the [short dipole](https://eng.libretexts.org/Bookshelves/Electrical_Engineering/Electro-Optics/Book%3A_Electromagnetics_II_%28Ellingson%29/09%3A_Radiation/9.04%3A_Radiation_from_a_Hertzian_Dipole) with the normalized [half-wave shape](https://eng.libretexts.org/Bookshelves/Electrical_Engineering/Electro-Optics/Book%3A_Electromagnetics_II_%28Ellingson%29/09%3A_Radiation/9.07%3A_Far-Field_Radiation_from_a_Half-Wave_Dipole) of an [ideal quarter-wave monopole above a ground plane](https://www.antenna-theory.com/antennas/monopole.php). Changing one end moved the direct term by at most 0.85 dB. The airborne 95th percentile was 0.17 dB. Even changing both ends moved no sample across its recorded opening threshold. These correlated poses test sensitivity to shape only. They cannot rule out airframe shadowing or marginal cases.

For this smooth reference, ten field-amplitude samples at 10° spacing from the horizon to overhead kept the two-end error below 0.10 dB over 9,001 angles. The later vehicle pattern uses signed elevation. Checking the residual on the published cuts matters because uniform angular spacing can miss narrow lobes.

## Aircraft tilt experiment

For unit antenna axes `t` and `r` and a unit ray `n`, the direct field is proportional to `t·r − (t·n)(r·n)`. Square its magnitude and add the same 12 dB direct-to-diffuse ratio as the [live angle model](RADIO-HARDWARE.md). This is reciprocal, reduces to cos⁴ of elevation for two upright antennas before the diffuse term, and handles a reversed axis. It is a diagnostic hypothesis for tilted whips. It does not replace the measured crossed-axis rule.

| Direct path to an upright receiver | Change from level flight |
| --- | ---: |
| Near horizon, 15° / 30° / 45° / 60° tilt | −0.28 / −1.16 / −2.76 / −5.31 dB |
| Receiver 30° below the aircraft, top of whip tilted 30° toward receiver | +1.14 dB |
| Same geometry, tilt perpendicular to that bearing | −1.11 dB |
| Same geometry, tilt away | −3.97 dB |

**A turn versus a stale report.** In a steady 30° coordinated turn at 55 m/s, the radius was 534 m. With the feed 150 m above smooth sea and a 4.5 m receiving antenna 2 km from the centre, the change ranged from −1.63 to −0.90 dB. The receiver at the centre saw +0.03 dB. Both cases used a separate projection of the reflected ray. With zero tilt the analytical sea return matched 481 Workbench reference poses within 0.002 dB.

A separate rapid ±30° tilt over the 12 s flyover tested delayed orientation data. Simply holding samples for 750 ms could introduce an extra 3.50 dB jump in 25 ms. Extrapolating from the last two reached 5.84 dB. Interpolating one report behind reduced the jump to 0.30 dB but increased the 95th percentile level error from 1.93 to 2.88 dB. This is a synthetic worst direction with fixed antenna roots. [Hardware reports](RADIO-PROPAGATION.md#distant-listeners) carry velocity and position today, with no bank data. Velocity alone cannot distinguish a roll from level flight or a hover.

**Mount position.** A previous Workbench check located the first UH-1H antenna joint 3.54 m above and 8.61 m aft of the vehicle origin. The earlier build used the origin plus height at both ends. The [current mount](#stock-installation-audit) follows this joint’s local offset. In a straight 70 m/s sea pass, moving the source 8.61 m aft delayed the reflected pattern by 123 ms. At the same time stamp the return differed by up to 1.64 dB, but shifting the clock by 123 ms reproduced the original curve and fade depth. Rolling the mount by 30° while holding the radiation pattern upright added at most 0.22 dB in that pass. A model joint locates the visible assembly. Its electrical phase centre and the precise feed wiring remain uncertain.

## Where Longley–Rice helps

Keep the [current NTIA point-to-point implementation](https://github.com/NTIA/itm) as an offline comparison. NTIA identifies the [older repository](https://github.com/NTIA/itm-longley-rice) as archival. ITM predicts terrestrial loss over paths longer than 1 km. Its [input checks](https://github.com/NTIA/itm/blob/master/src/ValidateInputs.cpp#L42-L66) flag frequencies below 40 MHz and heights below 1 m. Its [line-of-sight term](https://github.com/NTIA/itm/blob/master/src/LineOfSightLoss.cpp#L44-L60) already blends two-ray and diffraction behavior. Adding it to the complete existing path would count ground interaction twice. It supplies no packet delivery, instantaneous carrier phase, receiver capture or audio treatment. ACRE2 labels its ITM option experimental. [P.528](https://github.com/NTIA/p528) is intended for aviation but starts at 100 MHz, above these stock low-band examples.

**Matched excess loss against [NTIA field data](https://its.ntia.gov/data/legacy-radio-propagation-data).** Lower mean absolute error is better. The figures use observed loss above free space. Exclude missing and censored observations. Use the same height profiles, radio frequency and heights for both calculations, without gameplay pair calibration, device losses, voice, buildings or random fading.

| Conditions | Values / paths | Slider, dB | ITM, dB | ITM with denser profile, dB |
| --- | ---: | ---: | ---: | ---: |
| 49.70–49.72 MHz, vertical, >1–20 km | 249 / 125 | 8.24 | 16.14 | 16.03 |
| Same group with no ITM warning | 77 / 77 | 7.08 | 14.85 | 14.95 |
| 49.70–49.72 MHz, vertical, >20–50 km | 347 / 177 | 10.09 | 16.70 | 15.94 |
| 75.98 MHz, horizontal, Virginia, >1–20 km | 136 / 116 | 9.27 | 5.97 | 5.98 |
| Virginia subset with high open receivers | 111 / 110 | 9.93 | 5.27 | 5.28 |
| 101.5–101.8 MHz, vertical, >1–20 km | 378 / 127 | 6.85 | 13.59 | 13.65 |

**Interpretation.** These archives informed [earlier model decisions](RADIO-EXPERIMENTS.md#terminal-exposure). This is a comparison on reused data. Near 50 MHz, ITM underpredicted loss by 15.59 dB on average. The current model underpredicted it by 0.82 dB. A simple flat-ground calculation alone scored 8.00 dB. Much of the difference comes from baseline loss. In an exploratory check giving each model one median correction from the other two regions and testing the remaining region, the pooled errors were 10.77 and 10.78 dB. Do not add that offset to gameplay.

On the [Virginia measurements](https://its.ntia.gov/publications/download/91-282.pdf#page=11), Slider overpredicted by 8.15 dB. ITM overpredicted by 2.27 dB. Using 8, 10, 12 and 15 m as alternative transmitter heights did not reverse the ranking. The benefit concentrates in high, open installations. On the 13 low receivers, Slider scored 8.72 versus ITM's 13.74 dB. Geography, siting, aerial type and height all change together. Switching based only on horizontal polarization would also fail on the matched 101 MHz controls. On 376 such horizontal pairs Slider scored 7.10 versus 14.64 dB for ITM. None of these data measure aircraft bank.

**Method and cost.** All five published NTIA examples matched within 0.005 dB. Profiles used nominal 10 m spacing with at most 128 intervals. The dense column allows 4,096. ITM uses point-to-point TLS 50/50/50, variability mode 12, climate 5, refractivity 301, relative permittivity 15 and conductivity 0.005 S/m. On the near-50 MHz group, median native CPU cost was 0.86 µs for a translation of the dry terrain solver and 3.49 µs for ITM, rising to 10.65 µs with dense profiles. Fifteen shuffled batches per option used 40 passes each and already-sampled heights. Both ran as local compiled code. This excludes Enforce overhead, terrain sampling and reflection tracking. Use [the Workbench test](RADIO-EXPERIMENTS.md#moving-ground-reflection) for in-engine cost.

## What remains open

- **Installation evidence.** Prioritize the unresolved Mi-8 and M1025 mounts, the UH-1H feed and the blade/whip gain difference. Require a documented in-band installed curve, its reference plane and its orientation before replacing a proxy. Check a real turret transform before changing the hull-fixed LAV midpoint. Leave crew acoustics independent of the aerial.
- **Attitude.** Move the point with the hull. Leave RF tilt, heading and shadow off until measured azimuth and polarization data justify them. Test level flight and opposite turns on a weak link, a strong control and a close competitor. Include a remote aircraft and separate delivery gaps from changes in received power.
- **Elevated paths.** Keep the analytical [clearance correction](RADIO-EXPERIMENTS.md#installed-antennas-and-clearance). Seek independent vertical-polarization profiles at game frequencies with documented heights, ERP and ground. Test the same equations on low and elevated links. Keep the NTIA point-to-point calculation available for comparison. No in-game ITM dependency or altitude-triggered switch.
- **Acceptance.** A benchmark may expose a missing mechanism. It cannot supply a different rule for each data set. State the proposed mechanism, units, limits and symmetries first. Check it on untouched paths, include failures, and reject a change that needs a second correction to explain why it does not transfer.
