# Antenna gain, aircraft attitude and Longley–Rice

28 December 2026 · Investigation against Slider `d132910` · Offline experiments only

**Keep the present terrain solver and upright aircraft mounts for now. Verify the antenna gain assigned to each stock aircraft first.** At 46 MHz the whip and blade assigned to the two airframes differ by 7.46 dB at one end. A 30° tilt changes the modeled link by only 1.16 dB near the horizon. In a steep pass it can either help or hurt. A penalty based on the bank angle alone can give the wrong result.

See [current equipment](RADIO-HARDWARE.md), [moving ground returns](RADIO-EXPERIMENTS.md#moving-ground-reflection) and the [ACRE2 feature comparison](ACRE2-COMPARISON.md). No new hardware, traffic, client setting or receiver rule was introduced by this study.

## What a pilot should hear

In good coverage, banking through a turn should usually sound uneventful. When already close to squelch or fighting a similar-strength carrier, a small change can affect which voice comes through. Passing overhead can reduce the response of vertical antennas even in level flight. The current signal calculation has no aircraft roll input. A problem heard today while banking needs a trace of the path, pose, packet arrival and receiver state before attributing it to an antenna.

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

For this smooth reference, ten field-amplitude samples at 10° spacing from the horizon to overhead kept the two-end error below 0.10 dB over 9,001 angles. A small interpolated table is practical if we find real data. That spacing can miss narrow measured lobes. Verify the residual before choosing a grid.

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

**Mount position.** A previous Workbench check located the first UH-1H antenna joint 3.54 m above and 8.61 m aft of the vehicle origin. [Both rack endpoints](../scripts/game/Radio/GRAY_RadioField.c) use the origin plus height. In a straight 70 m/s sea pass, moving the source 8.61 m aft delayed the reflected pattern by 123 ms. At the same time stamp the return differed by up to 1.64 dB, but shifting the clock by 123 ms reproduced the original curve and fade depth. Rolling the mount by 30° while holding the radiation pattern upright added at most 0.22 dB in that pass. A model joint is evidence for placement, not a surveyed RF phase centre. Check which aerial serves the set before using the joint for live positions.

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

## Next decision

1. **Audit the airframes.** Match both ends at 46 MHz and 10 W, force identical antenna response in a private control, then vary just the installed profile. Compare outgoing and return links. Check feed position, equipment loss, directional term, ground return, opening margin, capture lead and delivery gaps separately.
2. **Only add a pattern supported by evidence.** Prefer measured installed cuts. Start with elevation. Require azimuth data before adding hull shadows. Normalize once, use the correct incoming and departing directions on each leg, apply equally to rivals and verify overhead, reciprocal paths, blocked links and cached updates. Leave diffuse noise and the existing cross-polarization floor separate.
3. **Test attitude only if it explains a repeatable problem.** Compare level and opposite turns on a weak link against a strong control and a close competitor. Include a remote aircraft outside body replication. A change tied to a packet interval is a failure. Require identical decisions across listeners with equivalent inputs. No extra world searches, user-selectable RF advantage or always-running timer.
4. **Investigate elevated ground paths independently.** Look for held-out, vertically polarized, open high sites in the game band. Test the low-antenna ground term there before replacing a model or introducing a mode switch that can jump as a pilot climbs.
