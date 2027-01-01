# Radio experiments

Dated measurements and comparisons for the radio simulation. Settings and results here can describe superseded behavior. See [Radio propagation](RADIO-PROPAGATION.md) for current behavior and [Radio architecture](RADIO-ARCHITECTURE.md) for status.

### Release checks

1 January 2027 on Reforger 1.9.0.42. Base `a32eb3b` with the release edits. Unless specified, these used a private copy of the integrated Dev folder, including the existing uncommitted manpack and phone work. The only other addon was an out-of-tree test fixture. No live microphone, public backend or GC stack was involved. Use [the player checklist](RELEASE-PLAYTEST.md) for the remaining gates.

**Resources.** The game loaded the metal and fabric game materials the static catalogue could not confirm. Corrected the local paths for EarRouting and VON resource metadata, retaining their GUIDs. In a clean copy with only the focused changes, omitting the tracked resource database let scripts compile but yielded zero stations on 27 M1025 vehicles. The private recovery assertion also dereferenced a missing station. Guarded that assertion and restored the tracked database in the private copy. Two dedicated waves of 27 then passed with 54 mounts, admission of the last nearby panel and full cleanup. Verify the resource index and an actual mounted vehicle in the packaged build.

The final loose Dev snapshot used the saved working folder and its existing resource database, with Git files, authoring instructions and `external` excluded. A dedicated run (`1798836482`) passed three waves of 45 vehicles with 123 removable sets, 65,536 hardware checks and full speaker cleanup. The 1,334 files totaled 251,856,576 bytes. A verified local source ZIP was 218,036,339 bytes. This snapshot includes the existing uncommitted content. The focused Git change does not incorporate that work. Neither figure estimates Workshop transfer size.

**Equipment and access.** The integrated build preserved all 16 equipment codes across 4,096 dial indexes each and 128 profile combinations, including the high bit for model 8 and code 15. With a strong synthetic signal on a real receiver component, 16 sender codes × 16 receiver codes × five squelch levels gave 955 allowed and 325 denied results. All 1,280 matched the AM/FM, tone and threshold expectations. These cases establish code transport and scripted receiver decisions.

Two local diagnostic owners on a dedicated server rejected a foreign dial and stale tuning, boarded the LAV, changed monitoring, received an auxiliary equipment report and dismounted. Four endpoints issued and four revoked. A second session (`1798834162`) parked 21 M1025s and brought two occupants to a later vehicle, then tested the VRC-64, VRC-103 and MX-12275 in turn. All 52 server checks passed. Both peers lost their terminals after native inventory removal and saw the original item return. Both observed ASIP 8 → 15, RT-841 2 → 10, Falcon 9 and the tray's 8 → 15. The peer test did not validate a Falcon mode change. The host recorded 16 endpoints issued, 16 revoked, 200 station passes, 10 listener rows and 10 direct rows with zero report rejections. In 60 recorded seconds the server averaged 29.68 FPS at a 30 cap. The worst frame was 559 ms with zero measured radio work. The worst after the first interval was 36 ms. The highest instrumented radio frame was 6 ms in station work. These peer tests preceded the final simultaneous panel admission change. Repeat live ownership, power and handoff checks on the packaged build.

In local Play the four installations took a level change from 5 to 6, rejected an unresolved operator and retained that level over battery loss and repair. All four and the LAV dropped power and publication on loss of the native battery hit zones and recovered after repair. The Humvee denied a key request without a headset or handset, allowed it with the receiver in hand and released the key on loss of supply. Wrecking the keyed Humvee also removed the held phone, panel speaker and endpoint. After a US to USSR respawn, the wrong-network ASIP denied access and the matching UAZ issued and released a working transmitter. These are hardware reports with scripted input. A live press and audible output remain open.

After the faction change a BTR-70 with no compatible headset issued the seat devices but denied a radio key. With a CT3 in inventory the A-4 driver connected to intercom and could not select the radio. The A-1 commander and A-2 gunner connected to intercom, selected WORK 1 and each submitted an accepted hardware report. The ordinary passenger remained unplugged with no radio key.

**Speaker capacity.** Initially 28 powered panels could occupy all 16 slots while parked. The first fix freed one slot per pass, but a 90-vehicle test missed the target in wave three when neighboring panels qualified together. The revised pass scans each existing source at most once and lets multiple eligible requests use idle capacity. No portable or occupied-in-range emitter is intentionally preempted. Four waiting entries can be considered per 200 ms pass. The cap still applies when every active source has nearby players.

The final dedicated repeat (`1798835449`) ran 12 waves of 90 vehicles, 1,080 deletions and 1,032 removable mounts. Each wave had 82 powered speaker switches and 15 active sources before the synthetic listener approached the last vehicle. That panel recovered in all 12 waves within the 5.45 s observation period. Zero active or waiting panels survived cleanup. Engine allocation samples after cleanup went from 719,456 KB to 722,372 KB. The 22 written intervals covered 220.1 s of the 228 s run, averaging 29.92 FPS with a 30 cap. The worst frame was 568 ms at startup with zero measured radio work, then at most 72 ms after the first interval. Measured radio work peaked at 1 ms. The peak waiting count was 67 and no in-range panel check hit the limit. This test used a synthetic location for proximity. It did not simulate 90 listeners or measure native vehicle costs separately.

**Server pressure and recording.** On Everon (`1798834681`) the private queue fixture alternated 64, 128, 320 and 512 offers across 420 waves. All 151,168 jobs matched the expected paths within the deadline. The fixture checked the results inside its own solve callback. The longest wave completion was 371.1 ms or less. Engine allocation increased 23 KB between the fixture samples. Queue work reached 5 ms and exceeded 2 ms on 1,193 of 4,138 busy frames. This deliberately crowded run exceeds the older 2 ms review budget. Across 42 server windows the server averaged 29.96 FPS under a 30 cap, with a 592 ms startup frame containing zero measured radio work and a 36 ms worst after the first window. Peak depth was 500, with zero waiting on the last row, no drops and no expirations.

An isolated fault test emitted all four health warning keys. A burst of 100 repeated checks did not repeat their messages. The buffer accepted 128 distinct reports, rejected duplicate, over-cap and malformed attempts, and released expired slot records. A normal early stop flushed a partial server window. Across five sessions the log and profile copies matched on 102 rows, and every server peak equaled its five parts. The offline report selected separate missions and handled missing client data, a partial window, malformed tail, thresholds, an unknown session, an empty run and mismatched headers.

**Listener levels.** In local Play the actual unmarked variable matched all 12 cases twice, including 0%, 50%, 500%, equal levels, conflicting levels, blocked calls and expiry. The ordinary master stayed independent. The previous routing reference matched all 16,384 ordinary matrix cases and 756 marker samples. A local synthetic 48-caller mix took 20 ms for 500 iterations. Conflicting levels on the same unmarked stream still cannot be isolated. Native mute, live gain, language, overlapping blocked calls and first-word behavior require people listening.

**Scope.** A separate script-check command timed out. Workbench reloads and dedicated initialization compiled the saved game scripts. Each two-client diagnostic host logged 11 identity lookup exceptions because its BI backend was unconfigured. These occurred in the stock player audit and in Slider's identity lookup. The hosts completed the tests. Verify joining, identity persistence and reconnects on the authenticated server. The private editor also reported base resource diagnostics and, after restoring its original plugin settings, a scenario outside the mounted addons. Keep the harness and recordings outside the addon. Test the matching deployment package at the expected population before approving a public release.

### 1 January 2027 performance review

Runs on Reforger 1.9.0.42 used the Dev addon and a separate private test addon. The reference is `a993fff`. The first full radio suite used `9f8b1f6`. Later sections cover pressure confirmation in `4a69d7b`, radio key reuse in `6d0a161`, hardware lookup in `56911f1`, the single-route mixer in `32e3b54`, FR-50 contacts in `99ef01d` and the reflection plane fit in `2e51b68`. The script snapshots match the respective commits after line ending normalization. The local manpack and phone work in progress was outside those builds. Earlier trials below identify intermediate implementations and intentionally overloaded controls. No change to a setting, receiver threshold, sampling resolution, packet format or effect was needed.

Use the [review](PERFORMANCE-REVIEW.md#1-january-2027-performance-review) for the main results and the [rollout checks](RADIO-ROLLOUT.md) for the remaining field tests. A timely solve, a delivered RPC and an audible result are different observations. The private tests verify them separately where evidence is available.

#### Anonymous interference deadlines

A queue miss affects undecodable co-channel or nearby adjacent-channel power. The recipient can hear less interference than intended. A dropped power can change which signal wins a close contest. Ordinary voice, local intercom, hardware reports and same-key decoding do not wait for this queue. The server still returns just a tagged strength or clear.

The [server queue](../scripts/game/Radio/GRAY_RivalQueue.c) arms one drain when the first task waits and stops when empty. The ordinary allowance remains 24 fresh attempts or 2 elapsed milliseconds. Only successful reuse of an identical completed path earns another ordinary attempt, up to 48 total. A pending slot has its own deadline for scheduling. Replacing a report retains the original place and deadline. Removing a weak reference cannot erase the schedule for the work behind it. Once the original deadline passes, a live replacement uses its own remaining time. Its sender, body, tuning, key and age are still checked when executed.

While busy, each new frame uses the actual world-time step and time left at the head. Reserve four frames for jitter, then divide the remaining count by the remaining frames and round up, capped at 48. The queue can start up to this target under a 6 ms elapsed limit. Wider service requires **two consecutive** estimates that 48 starts per frame cannot clear the backlog with one frame to spare. In that case only the calculated demand can run, capped at 96 with the same time limit. Both limits govern **starting** work. The interval includes gaps between submissions, and an in-progress job can finish later.

In a frame without a positive pacing target, a queue blocked by expired work can retire up to 384 total slots within the original 2 ms limit. Beyond the ordinary allowance the actual report must be gone or at least 500 ms old. Stop at the first live report. A replacement can be younger than its slot. Expired slots still receive the ordinary rejection and accounting checks. No failed job earns reuse credit, and no stale power is sent. Storage is bounded to 768 waiting references. This adds room for 256 active tasks under extreme load without creating a pool of idle tasks.

The first release test removed the strong report references after submission, including runs with an invalid prefix, alternating cancellations, all released or no release. In 32 bursts the earlier candidate that relied on a live head (`returnsP6`) correctly rejected 7,641 cancellations but lost 1,295 of 8,743 valid answers. The first 32 revised bursts served 8,815 valid answers and rejected 7,569 cancellations with no expiry. The number already solved varies with the clock phase.

A harder recovery test placed a batch aged 490 ms in front of 256 fresh reports, sometimes replacing up to 160 queued entries and releasing others. The first 20 Hz test (`recoverBase`) lost 4,562 of 4,768 still-valid requests. Fast cleanup alone (`recover16`) lost 861, all in waves with replacements. When pacing switched to the replacement's deadline after the original expired, the final trials passed. This is an induced stall. It does not measure how often a real match sees such a stall.

| Dedicated Everon recovery | Fresh served | Replacements included | Released | First service at worst, ms | Oldest fresh, ms | Peak cleanup interval, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 20 Hz, `recover17` | 9,536 / 9,536 | 1,344 | 4,310 | 151 | 404 | 1 |
| 30 Hz, `recover17h30` | 7,152 / 7,152 | 1,008 | 3,233 | 101 | 370 | 1 |
| 60 Hz, `recover17h60` | 7,152 / 7,152 | 1,008 | 3,240 | 51 | 351 | 1 |

A second check ran 768 modeled pairs of bursts with arrival order, spacing, releases, stalls, cost and frame rate varied. Compared with the 512-slot paced prototype, service improved by 70,931 answers in the first set and 10,344 in the next set. Neither set lost service in any matched case. Cases with up to 384 expired attempts per frame served the same number as 512. A maximum of 192 still left one regression. The final model still refused 1,195 second-burst submissions in the overload cases. These tests cover scheduling, not real link costs or owner delivery.

#### Sustained load and frame time

The private Everon fixture alternates groups of 64, 320, 512, 512, 128, 512, 320 and 512 offers at 650 ms spacing. It rotates 16 transmit locations against 32 reception positions. The two 320 groups and two of the 512 groups use distinct sites. The third 512 group puts four adjacent operators on one antenna. The fourth interleaves them. Each delivered power must match the frozen terrain and reflection result with that listener's own filter loss. Extra work means another complete path evaluation for each fresh solve. These are stand-in endpoints in a dedicated game world, without owners or codec traffic.

The 30 Hz starting point lost 29 answers in the 320 groups and 3,012 in the distinct 512 groups. The two shared layouts passed at that load. The 20 Hz comparison starts with the initial paced prototype capped at 48 total attempts. The final rows use `9f8b1f6` with 768 waiting slots. The 20 Hz run needed up to 85 starts under sustained pressure. The other five final runs used at most 48.

| Schedule and test | Hz | Expired / offered | Oldest attempt, ms | Queue interval, ms/s | Active frames over 2 ms | Peak, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First pacing rule, `lowBase20` | 20 | 1,487 / 23,040 | 600 | 25.7 | 232 / 608 | 5 |
| Final, `fresh17h20` | 20 | 0 / 23,040 | 452 | 26.5 | 220 / 498 | 5 |
| Previous, `prior30` | 30 | 3,041 / 23,040 | 767 | 22.8 | 0 / 876 | 2 |
| Final, `fresh17h30` | 30 | 0 / 23,040 | 370 | 28.1 | 160 / 632 | 4 |
| Final, `fresh17h45` | 45 | 0 / 23,040 | 402 | 30.4 | 11 / 830 | 3 |
| Previous, `prior60` | 60 | 0 / 23,040 | 418 | 33.0 | 0 / 920 | 2 |
| Final, `fresh17h60` | 60 | 0 / 23,040 | 402 | 30.8 | 0 / 892 | 2 |
| Previous with extra work, `priorExtra30` | 30 | 6,439 / 17,280 | 1,000 | 33.9 | 0 / 924 | 2 |
| Final with extra work, `fresh17x30` | 30 | 0 / 17,280 | 405 | 51.7 | 257 / 516 | 6 |
| Final with extra work, `fresh17x45` | 45 | 0 / 17,280 | 404 | 55.9 | 257 / 743 | 5 |

An expired job records its age and does no terrain work. That makes a timing comparison misleading unless it includes completed service. In the 30 Hz fixture the paced server spent 1,191 ms across 42.334 s versus 1,004 ms across 44.102 s before. It completed 3,041 additional paths. That is approximately 0.94 ms per simulation frame under repeated pressure, above the 0.25 ms average and 2 ms peak warning thresholds. Keep comparing actual service and frame cost together.

#### Dedicated memory and stability

Two consecutive 30 Hz Everon processes used the same map, test addon, precomputed positions, logging and 1,800 one-second rounds. The first performed the mixed 64–512 work described above. The second left those positions idle. These were separate server processes without clients. The script probes use the engine's physical memory allocation count and kB reading. The external statistics use 20-second windows. These counters cannot isolate a particular script or count all temporary allocations.

| Run | Seconds | On time | Windows | Longest frame after first window, ms | Change, kB | Change, allocations | kB/min | Allocations/min |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| netLong | 1,828.832 | 648,000 | 91 | 36.2 | +66 | +331 | 2.535 | 10.906 |
| idleLong | 1,808.697 | 0 | 90 | 34.4 | +63 | +323 | 2.512 | 10.871 |

The loaded queue did 487,864 fresh path reads in 17,763 busy frames. It used 33.840 seconds of cumulative queue intervals, or 18.5 ms/s. Of the active frames, 4,630 took over 2 ms, seven took over 4 ms, one reached 6 ms and none went over. The oldest service was 371.406 ms. The fixture counted every offer once, on time and at its expected power. It replaced actual network routing. The idle queue had no busy frame or terrain read.

The first loaded and idle statistics windows peaked at 63 and 64.4 ms, respectively. The minimum reported window rates were 30 and 30 FPS. The table compares the first and last memory samples after excluding 30 seconds of warm-up. The rates are fitted across all remaining samples. Against idle the added change was +3 kB and +8 allocations. This pair can flag runaway growth. It cannot exclude a slower leak, client-side retention or allocator churn. Keep monitoring after a situation with real join, leave, retune and role changes.

#### Simultaneous transmissions and reception

The next native series changes the instantaneous load. Up to 28 simulated transmitters are keyed together into 32 receiver paths each, including a separate case for crews listening at the same physical antenna. Offers run through the production queue and power solver over Everon. Expected power is frozen before testing. The fixture substitutes ownership, the final RPC and physical speech. The 896-offer burst is always included as overload and reported separately.

Widening just the storage limit from 512 to 768 removed 4,443 refusals out of 19,456 offers up to 768 in the first 30 Hz pair (`baseWaves30` and `waves30`). With 64 starts the 20 Hz fixture still expired 4,124 accepted entries including overload. A 96-start candidate cleared the first repeat up to 768 but expired 11 on the next run. The margin at 20 Hz is small. It can pass a short run and still fail the next one.

| Test | Hz | On time through 768 | Oldest attempt, ms | Busiest interval, ms | 896 refused / expired |
| --- | ---: | ---: | ---: | ---: | ---: |
| `batch17h20` | 20 | 38,831 / 38,912 | 506 | 6 | 874 / 215 |
| `batch17h30` | 30 | 38,912 / 38,912 | 468 | 5 | 849 / 0 |
| `batch17h45` | 45 | 19,456 / 19,456 | 403 | 5 | 431 / 0 |
| `batch17h60` | 60 | 19,456 / 19,456 | 435 | 3 | 438 / 0 |

The 20 Hz losses through 768 all occurred in the distinct 768-path case. All 14,336 offers through 640 and all 12,288 grouped or interleaved offers at 768 were served at that rate. At 30, 45 and 60 Hz the combined result was 77,824 of 77,824 through 768. The fixture rejects duplicate delivery, stale pending references, power differences and extra starts above the independently calculated limit. The first two tests run twice as many bursts as the last two. The refused counts in the final column are totals across all overload bursts.

In 48 ordinary release bursts (`returns17`) the final server delivered 13,158 answers and rejected 11,418 cancellations. No valid request expired. Maximum valid age was 370.637 ms. The separate script replay covered 720 release layouts, 1,024 frame-rate transitions at the release target and 144 steady schedules with 400,896 offers. All passed. The 18 mixed schedules included 8,353 cancellations and 12,096 replacements without losses. The 52 injected faults included 32 server queue violations, six receiver changes and 14 alterations to the delivery evidence. All were detected.

The replay also checks 320 and 512 links with world clocks up to 24 simulated hours. At 30 Hz, every modeled price through 110 µs per path passed the 100 ms stall. At 125 µs, 264 of 20,480 expired with 512 paths. The stricter fixed sweep still fails on 640 links at 30 Hz and 140 µs each, with 53 of 640 late. Even ideal packing into an initial 2 ms and fourteen further 6 ms intervals gives about 86 ms for 89.6 ms of work. Keep the time bound and the failed test visible.

#### Pressure confirmation at the 20 Hz boundary

Follow-up `4a69d7b` keeps the same 768 slots, 500 ms age check, 24 ordinary starts, 48 paced starts, maximum 96 starts, 2 and 6 ms limits and rejection rules. Once a burst queues 744 tasks on the active frame, there is one ordinary batch of space left. If even 72 attempts per frame at that frame's duration would exceed a full report lifetime, count that as the first pressure sample. This requires a frame longer than about 48.39 ms. The next world frame must independently confirm the need for more than 48 starts. An ordinary burst, a single slow frame followed by recovery or a fresh queue without that demand gets no new allowance.

| Everon trial | Hz | On time through 768 | Oldest, ms | Peak interval, ms | 896 refused / expired |
| --- | ---: | ---: | ---: | ---: | ---: |
| `paired17A20` | 20 | 38,912 / 38,912 | 456 | 6 | 842 / 4 |
| `paired17B20` | 20 | 38,833 / 38,912 | 506 | 6 | 854 / 145 |
| `trial18A20` | 20 | 38,889 / 38,912 | 506 | 6 | 836 / 0 |
| `trial18B20` | 20 | 38,912 / 38,912 | 457 | 6 | 865 / 0 |
| `trial18C20` | 20 | 38,912 / 38,912 | 456 | 6 | 843 / 0 |
| `trial18D20` | 20 | 38,912 / 38,912 | 456 | 6 | 857 / 0 |
| `trial18E30` | 30 | 38,912 / 38,912 | 470 | 6 | 854 / 0 |
| `trial18F45` | 45 | 19,456 / 19,456 | 404 | 4 | 438 / 0 |
| `trial18G60` | 60 | 19,456 / 19,456 | 435 | 3 | 447 / 0 |

The first two rows repeat the prior code. The other seven use the new test. Every target miss involved 768 distinct paths. All four new 20 Hz runs together served 155,625 of 155,648 target requests. The 23 misses in the first run remain a failure of this stress target. At 30, 45 and 60 Hz the new code served all 77,824. The 896 bursts deliberately exceed the storage limit. A refusal and a measured expiry are different failures.

The four 20 Hz runs included 57,344 offers through 640, 49,152 at 768 with shared antennas and 49,152 at 768 with distinct antennas. All 23 misses were in round 29 of `trial18A20`. The live work occupied nine intervals longer than 4 ms. The queue recorded 53 ms total and reached 96 starts on one frame. A larger slot count would not have helped that round. Longer intervals would take time from other scripts on a slow server. Extending the 500 ms lifetime would let old interference survive a change on the dial. Keep both limits and measure the number of distinct paths per frame alongside expiries.

Comparing `paired17A20` and `paired17B20` against `trial18C20` and `trial18D20`, the distinct 768 case alone served 24,497 then 24,576 of 24,576 offers. It took 1,545 then 1,605 ms of summed queue intervals. Intervals over 4 ms rose from 238 to 258. Both peaked at 6 ms. Total engine time includes other work. This is a service improvement under pressure and can cost more frame time.

The saved-method forecast replay used 852 paired traces with 616,384 offers. Late service fell from 13,075 to 10,967, with 87 improvements and no case getting worse. Intervals above 4 ms rose from 2,948 to 3,063. In 768 paired sequences of two bursts, first-burst service rose from 435,989 to 437,671 of 516,096 offers. The second burst rose from 253,781 to 253,825 of 254,976. No individual pair lost service on either burst. Of the new first bursts, 54,318 requests still expired, 23,952 were cancelled and 155 replaced in the deliberately saturated, stalled and delayed sequences. The second bursts had zero expiries and 1,151 refusals. These are simulated schedules with prescribed costs and timings. Eight extra fault injections exercise early pressure, the count and time thresholds and the submitting frame.

#### Why a cancelled slot can still matter

An invalid report costs little to check. Removing it earlier can give a pending update a different place in line. A second report can replace a first one while its slot still exists. If the slot has gone, the second report joins the tail. A faster first burst can therefore delay a later change of state.

We replayed the saved queue methods using the same arrival order and simulated costs on each side. Each two-burst trial covered 6,048 schedules and 6,193,152 offers at 20–60 Hz. The replay tracks deliveries by burst and recipient, including replacements, drops and expiration. A loss is a report delivered by the reference but missing under the candidate.

| Candidate | Newly delivered | Lost | Schedules with a loss |
| --- | ---: | ---: | ---: |
| Clear extra expired or released slots after paced work | 111,762 | 1,733 | 32 |
| As above, extra releases only | 111,743 | 1,733 | 32 |
| Only when both report and path have gone | 153,360 | 703 | 19 |
| Only replace an abandoned head when the queue is full | 21,361 | 0 | 0 |

The first two scenarios preserve a path after the report disappears. A full radio release clears the sender's paths too. The latter two model that by removing both. Counts are relative to the matching control for each scenario. All keep the 500 ms expiry and the limits on starting live solves.

The last alternative looked promising until a third wave was added. Another 3,456 schedules had 5,308,416 offers. Allowing up to 24 exchanges gained 59,896 deliveries but lost 1,912, all from the third wave. At most four exchanges gained 12,216 and lost 437. Both increased intervals over 4 ms. This test assumes no extra cost for replacing the abandoned head. Reject both even under that favorable assumption. Keep the current retirement and admission policy.

#### Propagation cost by operation

We replayed each operation twice over 2,048 links in each of two Everon runs (`ship30` and `ship60`). These ranges are milliseconds per batch. Rows overlap. A forced fresh link includes parts of the sampling, analysis and tuning rows. Differences of a tick are within clock resolution.

| Operation | ms | What the result supports |
| --- | ---: | --- |
| Terrain and water heights | 19 | Keep the exact heights and water mask. |
| Map cover | 16–17 | Includes site-dependent work. Keep provisional cover and invalidation on change. |
| Full sampling | 36–38 | Keep the service resolution and endpoints. |
| Survey | 20 | Use the same sampled profile. |
| Obstruction | 12 | Keep both ends and height checks. |
| Profile analysis | 32–36 | Includes survey and obstruction. |
| Ridge search | 17–21 | Restrict later scans to eligible indices. Preserve scan direction and equal-height choices. |
| Tuning with and without a prior split | 7 and 26–27 | Reuse a valid split. Keep fresh geometry for a real path change. |
| Realism at rest and after motion | 4–6 and 3–4 | A repeated pose is a weak moving-reflection test. Use the separate clear-path and listener trials. |
| Full fresh evaluation and eligible cache hit | 109–112 and 3–4 | Cache exact, completed matches. The local receiver still applies its own rejection and polarization. |

The mixed-map reflection branch cost 0–1 ms per batch because few paths were eligible. In the dedicated clear-profile test, 36 paired passes and 90,480 solves per side took 1,410 ms before and 1,104 ms after (21.7% less). All 36 pairs improved. The measured plane count remained 3,738 in each reference and candidate trace. A separate shortcut that skipped some fits gave 716 versus 717 ms and was rejected.

In the final paired trials with the revised ridge search, 18,432 fresh evaluations per side fell from 1,535 to 1,475 ms (3.9% less). The new code won 30 of 36 pairs. Two copies of the reference measured 806 and 809 ms in the control. The two final geometry runs each checked 6,144 map links, 7,200 constructed profiles including ties, 36,864 real-path reflection comparisons and 9,120 edge cases with 63,840 motion steps. Each run passed 233,142 assertions. Tests cover frequency, curvature, posture, signed antenna effects, water boundaries, tapers and obstacles. This is agreement with the previous implementation. Physical accuracy still needs independent reference data and listening.

A later test (`trees30`, `trees60`) compared separately accumulating tree and building depths in locals and bypassing interpolation where the cover and ground grids coincide. Both alternatives matched all four depths at both ends on 9,600 constructed profiles per run and matched 1,536 real paths per run. The strongest variant took the isolated loop from 3,066 to 2,995 ms. Full path time changed from 2,949 to 2,939 ms with only 26 of 72 pairs faster. Neither change shipped.

#### Additional propagation trials

Two further Everon trials (`layers30` and `layers60`) checked the terrain grid, map cover, water, obstructions, final power and reflected return for four alternatives. All 49,152 path comparisons matched at limits of 64, 128 and 256 segments. A sample grid aligned with the cover grid for 960 of 2,048 links at 64 segments, 36 at 128 and none at 256. The combined sampler required an exact match on a dedicated server with no rubble. Different positions still need separate samples.

| Full evaluations | Reference, ms | Candidate, ms | Faster trials out of 60 |
| --- | ---: | ---: | ---: |
| Combine matching cover and terrain positions | 2,517 | 2,511 | 23 |
| Reuse the ground term | 2,517 | 2,502 | 23 |
| Compare signed ridge scores | 2,517 | 2,485 | 31 |
| All three | 2,517 | 2,488 | 31 |

Each total covers 30,720 evaluations. The best total fell by 1.3% and won only 31 of 60 comparisons. On the server's 64-segment path, all three together won eight of 20. None of these alternatives justified extra conditions in the live solver.

#### Terrain coordinates and obstruction totals

Two follow-ups on `99ef01d` compared different ways of reading each terrain and cover position, bypassing interpolation when the two grids align, and keeping the obstruction totals in local variables. The map and water probes still used the original coordinates. The `line30` and `line60` dedicated runs each passed 144,990 assertions. The 49,152 matched comparisons include ground and water samples, shoreline transitions, cover, power and reflection.

| Full evaluation | 64 segments, ms | 128 segments, ms | 256 segments, ms | Faster trials of 120 |
| --- | ---: | ---: | ---: | ---: |
| Reference | 1,092 | 1,637 | 2,181 | — |
| Terrain coordinates | 1,094 | 1,622 | 2,165 | 44 |
| Map coordinates | 1,111 | 1,657 | 2,180 | 22 |
| Aligned grid and local totals | 1,082 | 1,643 | 2,194 | 36 |
| All three | 1,097 | 1,641 | 2,193 | 29 |

Each column covers 20,480 fresh evaluations per version. The best combined total for any one change was 4,881 ms against 4,910 ms. That change took slightly longer at the server's 64-segment setting. All three together took 4,931 ms. Leave the current sampling code in place.

#### Earlier rejection of terrain clearance work

On a path with a ridge above the direct ray the final loss no longer uses the clearance of unobstructed cells. We compared checking the midpoint first, checking up to three points first, measuring clearance on a second pass only when necessary, and combining the midpoint check with local horizon indices. On the same dedicated map at 30 and 60 Hz the reference took 4,886 ms for 61,440 fresh evaluations. The alternatives took 4,882, 4,876, 4,873 and 4,856 ms respectively. They won 34, 37, 33 and 46 of 120 paired rounds. The `prefix30` and `prefix60` runs passed 144,990 assertions each including 49,152 comparisons across the two runs. The best total difference was 0.6%. Keep the original single pass.

#### Repeating the capacity and geometry runs

With the measured scripts at `99ef01d`, we repeated the synchronized mixed-terrain test. `cert20` and `cert30` each ran 64 rounds. `cert45` and `cert60` each ran 32. This set of 192 rounds produced zero expired or refused reports in 116,736 offers through 768. At 20, 30, 45 and 60 Hz respectively, the oldest reports were 456, 473, 403 and 435 ms, rounded to the nearest millisecond. The 896-offer rounds refused 860, 868, 447 and 425 at capacity. None expired. A successful repeat does not erase the earlier 23 deadline misses at 20 Hz.

The same build passed another 233,142 checks per run in `certGold30` and `certGold60`. The full evaluations took 1,524 ms on the reference and 1,465 ms on this build, faster in 27 of 36 pairs. Clear-profile reflection took 1,423 and 1,117 ms, faster in all 36 pairs. Both versions fitted 3,738 planes per correctness run. The two experiments measure different operations. Do not add the savings.

#### Reflection under synchronized load

The 46 MHz ground test on Everon reaches relatively few unobstructed paths. We repeated it on four layouts with many clear paths. This exercise used real sampled terrain, cover and water, plus artificial station positions, heights and frequencies. A reference evaluation before the timed runs counted which of the 28 × 32 possible links could fit a reflected ray and how many returned a nonzero change in power. A clear path can still fail the plane fit, be partly screened, or have negligible excess distance. The two over-water grids kept every reflection enabled.

| Layout | MHz | Distance range, m | Clear / fitted / nonzero out of 896 | Reference |
| --- | ---: | ---: | ---: | --- |
| Both ends elevated over mixed terrain | 46 | 120–7,140 | 896 / 511 / 480 | `skyA` |
| Elevated transmitter, low receiver | 405.275 | 259–7,141 | 557 / 494 / 363 | `skyB` |
| Sea, antennas 8 and 7 m above water | 405.275 | 248–454 | 896 / 896 / 896 | `seaC` |
| Sea, elevated antennas | 129.025 | 620–3,299 | 896 / 896 / 896 | `seaD` |

The following measurements used `99ef01d`. Append the rate to the reference to find the private log. Each run included 19,456 offers through 768 and another 3,584 at 896. For the distinct 768-path case, each row covers eight synchronized bursts. The interval total includes the time spent serving those bursts, so a missing answer can reduce the measured cost.

| Layout | Hz | On time through 768 | 768 distinct, ms total | Intervals over 4 ms at 768 distinct | 896 refused / expired |
| --- | ---: | ---: | ---: | ---: | ---: |
| skyA | 20 | 19,408 | 438 | 69 | 430 / 159 |
| skyB | 20 | 19,456 | 415 | 64 | 431 / 3 |
| seaC | 20 | 19,456 | 257 | 3 | 421 / 0 |
| seaD | 20 | 19,456 | 351 | 64 | 432 / 0 |
| skyA | 30 | 19,456 | 420 | 11 | 455 / 0 |
| skyB | 30 | 19,456 | 401 | 2 | 435 / 0 |
| seaC | 30 | 19,456 | 277 | 0 | 416 / 0 |
| seaD | 30 | 19,456 | 371 | 1 | 437 / 0 |

All 77,824 offers in the 30 Hz target range were on time. At 20 Hz, 48 of the 6,144 requests in the elevated-to-elevated distinct 768 case expired. The other layouts had no target misses. No run produced a wrong power or an invalid start. The quantity of nonzero reflections alone does not predict server cost. Short paths can need fewer points, and long paths over open water avoid some cover and terrain work. Treat this as a stress comparison, not a test of how many simultaneous aircraft or boat crews a real server can support.

#### Reflection plane weights

The previous plane fit selected a weight and multiplied by it for every terrain point. Only the first and last weights can differ from one. Keep their weights explicitly, sum all the same interior samples in order and use the same endpoints for the squared residuals. The plane, roughness, reflected legs, obstruction test and frequency-dependent return still use the full profile. This uses locals and creates no new per-path storage.

The isolated test compared the current method in `99ef01d` against four alternatives. Each total covers 301,600 calls to the reflection solver in `flight30` and `flight60`. The solver was timed separately on already clear paths.

| Alternative | 64 segments, ms | 128 segments, ms | 256 segments, ms | Total, ms | Faster pairs out of 120 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Reference | 988 | 1,232 | 1,548 | 3,768 | — |
| Separate endpoint weights | 851 | 1,039 | 1,290 | 3,180 | 120 |
| Reuse the length of the second leg in the obstacle test | 990 | 1,223 | 1,540 | 3,753 | 33 |
| Split the obstacle loop at the reflection point | 989 | 1,215 | 1,535 | 3,739 | 46 |
| Separate endpoints and split the loop | 835 | 1,031 | 1,272 | 3,138 | 120 |

The selected endpoint change accounts for 588 of the combined 630 ms improvement. The additional split was inconsistent in isolation. Keep the existing leg test. Each run made 528,998 checks, including exact plane state, motion after a fit, horizontal and vertical orientations, crossed antennas, obstacles, shoreline changes and both sides of the short-path taper.

A second pair (`plane30` and `plane60`) used the selected implementation. The direct comparison covered all segment counts from 2 to 256, including 14,400 integer centres and many fractional centres at or near the endpoints. All 73,440 windows in each run agreed on the origin, normal, bounds and roughness. Separate comparisons from the source covered 12,240 windows and detected 11 intentional changes to the fit.

| Terrain and reflection together | Clear links out of 512 | Nonzero returns | Time on reference, ms | Time after change, ms | Faster pairs out of 48 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ground | 0 | 0 | 1,328 | 1,323 | 16 |
| Both ends elevated | 512 | 234 | 1,330 | 1,274 | 37 |
| High over water | 512 | 512 | 1,263 | 1,206 | 43 |

Each row has 24,576 fresh field evaluations per version at 64 segments or fewer. This includes the terrain, hardware, power, fit and reflection work when eligible. Elevated and over-water cases took 4.2% and 4.5% less time respectively. The ground row is a control with no opportunity to save a fit. The 15.6% isolated saving does not apply to blocked links or total frame time.

The last Workbench Play check on `2e51b68` ran a single receiver with 16 moving signals, 48 moving signals, 48 under forced verification and 48 over terrain, with the profiler off. Every path received at least ten measurements. The four runs totaled 2,158 measurements and 193 reflection checks. The oldest ready sample was 759 ms old. No control failure, fallback or ready sample past 1,250 ms was recorded. These inputs used a powered dial and synthetic transmitters.

#### Full-capacity follow-up with the revised fit

The initial 20 Hz repeat used twice as many rounds for the elevated-to-elevated test (`fittedA20`) and the original 32 rounds for each other layout (`fittedB20`, `fittedC20` and `fittedD20`). A further 32 rounds repeated the elevated case at 30 Hz (`fittedA30`). Those five runs served all 116,736 target offers. In the 896-offer rounds another 2,553 could not enter the queue. All admitted requests in those rounds finished on time.

We then alternated builds at 20 Hz on the elevated-to-elevated grid. Each run lasted 64 rounds with 16 distinct 768-path bursts. The following timing columns apply only to those 16 bursts. Refusals at 896 are separate.

| Run | Complete distinct bursts | On time out of 12,288 | Expired | Sum of intervals, ms | Intervals over 4 ms | 896 refused / expired |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `abSkyOld1` | 9 | 12,172 | 116 | 868 | 137 | 891 / 152 |
| `abSkyNew1` | 16 | 12,288 | 0 | 742 | 128 | 832 / 0 |
| `abSkyNew2` | 15 | 12,185 | 103 | 829 | 132 | 858 / 132 |
| `abSkyOld2` | 11 | 12,248 | 40 | 876 | 139 | 888 / 121 |

No smaller case or shared layout missed a target. Across the two runs with each method, the number of complete full-capacity bursts increased from 20 to 31 out of 32. The 156 expired requests in 12 bursts fell to 103 in a single burst. That burst ran the first 12 requests immediately and delivered 665 in total. The next 896-offer overload also missed 101 deadlines after admission. The server recorded 20 frames per second in the surrounding statistics intervals. A mean frame rate can hide a burst that receives too little work within the 6 ms allowance. Timing varies between runs. The original and candidate still have limited headroom when hundreds of distinct clear paths need service at once.

Retain the same 500 ms age check, queue order, time and count caps, owner checks and reflection detail. A server that encounters this condition can understate interference. Check simultaneous distinct paths, frame interval, admission, expired slots and solve costs together. Do not infer a voice packet drop from a missed interference report.

#### Three arrivals on a running server

On `99ef01d`, four private dedicated runs on Everon used the production queue, real terrain and the full configured reflection calculation. The server requested a second wave after 100 ms and the third 120 ms later. Their actual starts were 101–114 and 233–256 ms after the first wave, rounded to the nearest millisecond. Each case ran four times per server rate, at 20, 30, 45 and 60 Hz. A wave of 128 requests represents four transmissions to 32 destinations. A request is one antenna path to check, not a player or a voice packet.

| Requests per wave | Offered | On time | Replaced | Released | Refused | Oldest delivery, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 128, 128, 128 | 6,144 | 6,144 | 0 | 0 | 0 | 300 |
| 256, 128, 128 | 8,192 | 8,192 | 0 | 0 | 0 | 332 |
| 256, 256, 128 | 10,240 | 10,240 | 0 | 0 | 0 | 365 |
| 384, 128, 256 | 12,288 | 12,288 | 0 | 0 | 0 | 400 |
| 384, 256, 128 with changes | 12,288 | 8,287 | 2,048 | 1,953 | 0 | 351 |
| 512, 256, 256 with changes and shared mounts | 16,384 | 11,370 | 3,256 | 1,758 | 0 | 351 |
| 512, 256, 256 | 16,384 | 16,384 | 0 | 0 | 0 | 448 |
| 512, 512, 256 | 20,480 | 18,828 | 0 | 0 | 1,652 | 453 |

No accepted report expired. All 1,652 refusals occurred with 768 slots occupied. Each version of the test offered 25,600 jobs. The refusal counts were 488, 355, 381 and 428 in order of increasing server rate. At higher rates more work can finish before a release or replacement. Do not compare those runs solely by the number of completed calculations.

In the two cases with changes, four transmitters let go before the second wave, four others changed position while keyed and the first four keyed again in the third wave. The shared case used eight physical antenna positions for the 32 receivers. The listener filter varied individually. The server delivered 91,733 results from 84,465 fresh path reads and 7,268 shared results across all cases. The longest observed work interval was 6 ms.

The test replaced client ownership and the outbound RPC with an independent record of offers and receipts. It checked slot order, weak releases, merges, individual power against the reference solver, start limits and an empty queue after each round. This exercises the server bottleneck under overlapping traffic. It does not test packet delivery or prove that 1,024 paths can all start at the same instant. See `over20`, `over30`, `over45` and `over60` in the private checks.

#### Receiver service and reflection checks

Under continuous reflection verification a single operation crossing a millisecond tick could exhaust the whole turn. The reflection calculations continued while other paths missed their ordinary terrain refreshes. The listener can then project from old ground or obstruction data. That can move a squelch edge or change the winner of an overlap.

[Receiver scheduling](../scripts/game/Radio/GRAY_RadioField.c) keeps the pending verification first and preserves the original number of turns. If consecutive verifications use the ordinary clock interval, the ordinary cursor can use one more clock tick for due work only. It advances one due link even if the check already used both ticks. No early movement refresh can borrow that allowance. Cold starts and the existing single-turn rule are unchanged. This is a bound on starting work. A running measurement can finish later.

The saved-method replay ran 486 matched schedules. All 54 schedules that left some active links without repeat service were repaired. The other 432 were unchanged. There were 62,190 verification turns on each side, with no schedule performing fewer. The 16-link witness improved from 14 links missing repeat service to zero. Both versions executed 235 checks. Another 40 cases cover the extra tick and due-only restriction.

The Workbench test used a powered PRC-68 on MpTest. For five seconds, a stress fixture repeatedly requested an eligible check and deliberately spent the first clock tick whenever it ran. This tests what happens under time pressure. It does not estimate the frequency of that pressure in a game. The table compares `rfc2Trials` with `deltaRxB`. Round counts can differ with frame pacing.

| Moving paths | Ordinary refreshes before → after | Fewest measurements on one path | Worst delay past due, ms | Reflection checks before → after |
| --- | ---: | ---: | ---: | ---: |
| 16 | 0 → 185 | 2 → 14 | 2,777 → 337 | 191 → 193 |
| 48 | 0 → 445 | 2 → 10 | 3,481 → 485 | 192 → 191 |

Every timed verification in those four recordings completed. No receiver fell back or reported a failure. The exact comparison of equal-length schedules is the replay above. Delay remains a concern at high overlap. A receiver that gets regular turns can still be hundreds of milliseconds past its preferred measurement time. Motion, phase and reception continue between surveys. That does not prove the listener heard the right words.

#### Receiver calculations

The Workbench Statistics script profiler was sampled in average, frame and memory views for a 48-signal moving reception. The overlay itself materially reduced the frame rate. Use it to find repeated calls and allocations. Timings below were measured separately with the overlay off.

One receiver control now resolves its reflection and flutter choices once. Each eligible moving link computes its change from confirmed to projected power once for both the capture contest and the decision to verify a ray. Recompute next control, even when the position has not changed. The public single-link methods remain available for silent returns and diagnostic callers. The full-flutter path no longer computes an unused squelch margin. Reduced flutter still uses the original gate, including the dry signal for comparison.

The paired Workbench loop (`deltaSpeed`) alternated the original and revised method order eight times per combination. The totals include movement, effect updates, reports and comparison of the two carrier snapshots. They exclude setup, verification assertions, capture playback, rendering and codec work. Values are total milliseconds across eight trials. Compare within a cell.

| Overlapping signals | Default | Forced reflection with reduced flutter | Both disabled |
| ---: | ---: | ---: | ---: |
| 1 | 194 → 183 | 191 → 191 | 47 → 48 |
| 2 | 431 → 396 | 434 → 410 | 86 → 88 |
| 16 | 448 → 406 | 461 → 440 | 94 → 94 |
| 48 | 426 → 379 | 429 → 409 | 91 → 89 |

Default 48-signal time fell 11.0%. All eight default trials improved at 2, 16 and 48 signals. There is no reliable win with reflection and flutter disabled. No host or user settings changed.

`deltaMatrix` compared 160,800 link states across 12 existing switch combinations, including 55,744 projected states. The sequence matched 435 verification requests and 254 selections. `deltaSwitch` then changed policy within a live receiver. It overwrote the previous delta with an invalid value before each step. The 15,024 comparisons included 7,389 eligible changes, 1,040 resets, 488 retunes, 977 expiries and 23 missing-body controls, with no stale reads or mismatches. The comparisons cover analog and digital policy, echo, changing noise and weather, polarization, releases and relays. Twelve injected errors in the evidence all failed the replay.

A separate prototype retained the opening threshold and digital choice on each report. An average-view sample fell from 97 to 53 opening lookups and from 93 to 49 mode checks. In the isolated comparison (`offsetOnly`) the default 48-signal total moved from 760 to 758 ms and improved in 8 of 16 pairs. We discarded the extra state.

#### Two-owner bandwidth

We counted UDP payload bytes by direction on each private client's local connection. The meter retained counts and sizes only. The following figures are extra server-to-client bytes per second above that client's mean of three idle windows. Each stage delivered ten one-second batches over about 10–11 seconds. Baseline downlink was 6.42 kB/s on this specific scene. Idle windows varied by up to 54 B/s from their mean. Use these figures for the measured packet mix and cadence only.

| Silent test | 30 Hz, B/s | 60 Hz, B/s |
| --- | ---: | ---: |
| Ordinary hardware and nearby adjacent receiver, one reporting set | 85 | 81 |
| 4 hardware updates per batch | 180 | 191 |
| 16 hardware updates per batch | 692 | 724 |
| 48 hardware updates per batch | 2,041 | 2,059 |
| 48 anonymous powers per batch | 949 | 955 |
| 48 hardware updates both ways, per client | 2,103–2,128 | 2,120–2,126 |
| 48 anonymous powers both ways, per client | 942–944 | 980–981 |

In each run (`wireA`, `wireB`), the two receivers counted 3,420 expected hardware or power updates and a separate clear. The normal phase used the radio entry points. The volume phases repeated messages to two real owners to isolate delivery cost. They do not reproduce the fan-out, contention or hearing of a server full of people. UDP payload excludes IP and link headers. The scene includes no recorded or transmitted speech. Codec bandwidth, fleet-scale replication, packet loss on a real network and time to the first audible syllable remain open.

Do not lower the report rate from these data. A fresh position, key or fit can change the receiver on the first word. To assess a full match, count eligible recipients and their accepted, cancelled, late and received messages alongside server frame times, packet sizes and an authorized listening trial.

#### Replication scaling and fairness

In `fan30` and `fan60`, the production hardware admission method ran on a dedicated server for 111 constructed sequences each. Per run, an independent history model matched 616,720 accepted offers out of 1,290,432. Each sequence represents 12 seconds. It uses one budget per recipient and up to 128 transmitting stations. Cases include the host minimum of 16, the default of 48, synchronized and staggered reports, a rotating order and repeated new presses. These are calls to a native game session's script. No transport or audio is involved.

We divided the net payload measured in the two-owner volume phases by the number of updates received. The ranges were 45.0–47.1 bytes per hardware update and 20.9–21.5 per anonymous power for the tested mix. The following **estimates** multiply the hardware range by the admitted update count. The timing includes bookkeeping in the fixture. It excludes radio discovery, eligibility checks, packet encoding and sending. It is the time to run the whole sequence in a loop, not the length of a frame.

| Stations × recipients | Interval, ms | Accepted / offered | Admission loop, ms | Estimated extra server UDP payload, kB/s |
| --- | ---: | ---: | ---: | ---: |
| 16 × 32 | 500 | 12,288 / 12,288 | 8 | 46–48 |
| 16 × 64 | 500 | 24,576 / 24,576 | 16–17 | 92–97 |
| 16 × 128 | 500 | 49,152 / 49,152 | 32–33 | 184–193 |
| 48 × 128 | 1,000 | 73,728 / 73,728 | 47–50 | 277–290 |
| 96 × 128 | 500 | 73,728 / 294,912 | 139–140 | 277–290 |

**Delivery age matters.** In the last row, the first wave gave each receiver 48 of 96 updates. The others waited as long as one second. The payload stayed level while the admission loop did about three times as much work. A receiver can temporarily lack the transmitter's current antenna position or fit. This is separate from a missed anonymous interference deadline.

The available data ages out after 2.5 seconds. With 64 stations at 750 ms, synchronizing offers produced a maximum gap of 3 seconds. Distributing starts in 50 ms steps reduced that gap to 2.25 seconds. At 1,000 ms spacing the same change increased the gap from 2 to 3 seconds. With 128 stations at 750 ms a staggered schedule gave one station only one accepted report and the longest observed gap reached 10.1 seconds. This measurement includes the period from the final accepted offer to the end of the test. Jitter alone cannot guarantee service. The default limiter should remain on. It protects traffic per receiver and cannot bound total sending or guarantee the first report in an overloaded burst.

**Which changes were rejected.** A second admission model replayed the same 111 fixed sequences, then mixed station starts, pauses, movements and new presses in 768 seeded 12-second cases. Of these, 352 had no more stations than the configured rate and 416 exceeded that count. A station can make several offers within a second. The station count alone does not determine whether the bucket is full.

Five variations removed, halved or shortened the reservation for a station that had missed an update. All five increased the time without a current report for some stations in the larger cases. For example, granting an extra opportunity when an old entry would age out within 250 ms admitted 4,776 additional updates. Where first-report delivery got worse, 139 additional call starts missed their first report. Only 12 were recovered elsewhere. Even the most conservative change that found 79 extra updates lost five starts. These are simulated decisions. Keep the current reservation policy and the same host limits.

For a deployment with symptoms, count channel occupancy, new presses, distinct destinations, report age and duplicate destinations per sender alongside actual delivery. A potential next test is to eliminate repeat offers for an **identical** destination and report before admission. First prove the recipients currently see duplicates. Distinct dials, owners, speakers and monitors can each need their own state.

#### Owner checks and limitations

In the two-client Everon pilot (`liveDial`, 30 Hz), the fixture exercised radios belonging to two local clients. The test varied 64, 128, 320 and 512 simulated paths around those owners. Six cases put work on hold for a release, retune, key change, second dial or unchanged control. Five invalidated items were cancelled and the unchanged control was served. The server completed 5,376 eligible jobs, including 5,078 deferred jobs. All 1,402 posted power updates and 1,367 clears arrived across the two owners. Quiet paths can fall below the sending threshold. Each owner received only the intended anonymous data on the checked dial. The separate `nativeA` replay compared the receiver callbacks for ordinary radios, mute, retune, key changes and vehicle equipment against the earlier owner test.

The longer `joint30` attempt completed 21,504 server jobs before expiry, but both clients reported an unmuted spare dial when the setup required mute. **This run failed.** Keep it as a negative control. The private fixture now gives the owners time to obtain their replicated radios before the mute. The revised setup still needs a two-client rerun. The pilot predates the final queue, so its receipt counts cannot stand in for a multiplayer run of the final build. Twenty-four synthetic changes to the pilot records were detected, including wrong ownership, missing messages and failures to cancel.

Both owner trials used local diagnostics with the public backend unavailable. The guard isolates the startup errors for that condition and rejects script exceptions during the exercise. The server-only and single-player fixtures cannot replace an authenticated remote session with voice.

#### Powered radio fan-out and receiver work

In a separate Workbench Play test, one character carried a powered PRC-68 on 46 MHz. Up to 128 stationary ground sets sent control messages through native radio transmission in the same frame. Each transmission used a separate synthetic sender ID. The first return dial was active and the spare was muted. The fixture checked native delivery, destination, dial, frequency, report receipt and per-wave sender membership. A second input supplied one synthetic radio callback per sender every 25 ms or later, with normal Slider effects. All rows below used the default admission policy. Counts include work for the instrumented test. Neither speech nor a remote client was involved.

| Sets | Period, ms | Sends | Native deliveries to inspect | Accepted reports | Accepted at start | Longest repeat gap, ms | Repeat gaps over 2.5 s | Ready at end | Fallback counter | Peak send batch, ms | Peak packet batch, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 16 | 500 | 192 | 3072 | 192 | 16 | 502 | 0 | 16 | 0 | 2 | 1 |
| 24 | 500 | 288 | 6912 | 288 | 24 | 502 | 0 | 24 | 0 | 4 | 1 |
| 32 | 750 | 320 | 10240 | 160 | 32 | 1503 | 0 | 32 | 0 | 3 | 1 |
| 48 | 1000 | 480 | 23040 | 480 | 48 | 1002 | 0 | 48 | 0 | 5 | 2 |
| 48 | 500 | 768 | 36864 | 384 | 48 | 1003 | 0 | 48 | 0 | 4 | 2 |
| 64 | 1000 | 768 | 49152 | 576 | 48 | 2003 | 0 | 64 | 10 | 6 | 3 |
| 64 | 750 | 1024 | 65536 | 384 | 48 | 3005 | 96 | 48 | 29 | 6 | 3 |
| 64 rotating | 750 | 1024 | 65536 | 384 | 48 | 3004 | 96 | 48 | 29 | 6 | 3 |
| 96 | 1000 | 1152 | 110592 | 576 | 48 | 2003 | 0 | 96 | 10 | 10 | 5 |
| 128 | 1000 | 1536 | 196608 | 576 | 48 | 3012 | 336 | 96 | 48 | 15 | 8 |

Ground sets were also potential destinations. With N senders this fixture has N × N callbacks per wave, including the carried set. Only one destination per send qualified for a hardware report. This is a deliberate stress case. It does not establish the number of radios in range or sharing a frequency in an ordinary match. The elapsed counters cover different operations and can overlap with other engine work. Report gaps are between accepted updates for the same sender. The first wait and time since the final update are excluded. They differ from the anonymous interference queue's 500 ms deadline. The fallback counter counts processing events, not lost packets or inaudible words.

At 48 sets every second, all 48 paths were ready together after 30 ms. At 96, only 48 started with a report. All 96 were ready together after 1,067 ms. At 128, all paths were briefly ready together after 2,054 ms. By the end 32 again lacked a ready path. Rotating the first sender for the 64-set, 750 ms trial did not prevent repeat gaps over the 2.5 s lifetime. Absolute demand and the number of opportunities per station matter alongside request order.

Negative controls muted the receiver or changed frequency. Neither case delivered any of 40 reports. With eight synthetic voices and no reports there were no ready paths and 165 fallback events. With reports alone, the one character accepted all 176 updates from 16 sets, exactly 11 per sender. A cold 24-set run scanned 24 paths. With a warm pool it scanned 20. Both measured every link at least 22 more times. All completed runs released callers and busy receiver state. A first counter that omitted first arrivals failed the sender check. That run was discarded and the counter was checked against independently decoded per-wave membership before repeating it.

#### Activity and idle callbacks

A private counting addon instrumented 47 methods or state readings in 25 windows spanning 73,308 Workbench frames. It was removed for timing runs. The host was recording the default 10-second performance windows. A private test stopped that recording in memory for one mission. No profile or default changed.

| State | Frames | Slider callbacks | Control ticks | 75 ms samples | Field updates |
| --- | ---: | ---: | ---: | ---: | ---: |
| Idle with recording | 4152 | 4152 | 87 | 87 | 0 |
| Idle without recording | 4211 | 87 | 87 | 87 | 0 |
| Seated, three other crew | 2685 | 87 | 87 | 87 | 0 |
| After exit | 3152 | 87 | 87 | 87 | 0 |
| Holding PRC-152 | 2939 | 87 | 87 | 87 | 0 |
| Stowed | 3167 | 88 | 88 | 88 | 0 |
| 16 active sources | 2617 | 2617 | 284 | 74 | 284 |
| After radio release | 3156 | 87 | 87 | 87 | 0 |

Recording needs the frame clock for hitch attribution. Without it, sampling still checks the listener, vehicle entries, wire, speaker, head and route on the slow clock. Changing to a pure transmission event would miss listener or equipment changes. The inherited VoN update ran every frame. With no held or active input the added code only checks state and calls its parent. A seated window counted 27 station checks and 73 lead checks. Both stopped after exit. A nearby vehicle still polled its rear panel and cradle 26 and 8 times in 6.57 seconds, respectively. Changing those timers needs a reliable signal for mounted hardware, remote state and attachment changes.

In both runs the crew checks covered 250 iterations against six bodies, a route sequence of 126 steps with 756 markers, 3,500 jack trials across four fitted pairs, changing and restoring the monitor and volume, engine start and shutdown, and leaving the vehicle. The engine had started by the shutdown request. The early start poll still read off. A separate 48-link load used the receiver directly, so those updates did not require a slider wake-up.

With 23 controls in view, a stationary PRC-152 took 67,597 projections and as many depth checks in 2,939 frames. Forced navigation took 38,755 projections and 241,224 depth checks in 1,685 frames. A cursor sweep took 44,068 and 95,864 in 1,916 frames. None of those projection, hit, drawing, navigation or gadget update callbacks ran across the next 3,167 stowed frames. The stress tests deliberately moved the cursor or navigated continuously. A head, hand or camera can move while control values stay unchanged. A redraw or hit cache based only on switch values would be unsafe.

#### Hardware delivery cost

A second test compared two implementations on the same powered sets. The proposed method reused the first radio reference within a single delivery until a headset bridge might replace it. Both versions retained the mesh, ground station, ownership, channel, bridge, master and duplicate checks. They stopped at the final forward call to count destinations. The fixture tested 1, 16, 48, 96 and 128 sets with 12 paired trials each and alternating order. Muted, unpowered, null, self and ordinary unowned receivers were rejected. The carried set accepted just one copy.

| Test | Callbacks per version | Prior, ms | Prototype, ms | Faster pairs out of 60 |
| --- | ---: | ---: | ---: | ---: |
| Native send, mixed destinations | 1,765,920 | 996 | 958 | 32 |
| Carried receiver only | 960,000 | 1,485 | 1,484 | 17 |
| Ordinary ground sets only | 1,920,000 | 793 | 760 | 32 |
| Native send, return at entry | 1,765,920 | 236 | 243 | 18 |

Keep the existing dispatch code. The isolated carried path saved one millisecond in total. The native comparison saved about 0.02 microseconds per delivery and won barely half the pairs. Entry-only timing still includes the engine, fixture and callback. It is a reference for the measurement floor. No real receipt or speech was generated by this comparison.

#### Recurring work and allocations

The source inventory compared all 272 game scripts in `a993fff` and `9f8b1f6`. Both had 78 timer sites, including 30 explicit repeats targeting 28 methods. All 30 had a matching removal site on the same class. Twelve more single-shot schedules could rearm their caller. There were 15 action listener adds and 15 removes, 16 update or visibility overrides and 18 event-mask sites. Matching counts alone cannot prove cleanup.

Of the 28 repeating targets, 27 contained no direct `new`. The exception was the Milky Way chest check every 85 ms. It allocates spawn parameters only after entering the unfolded state with no tray. It reuses the tray until closed, and a failed spawn or bind closes the view. The guard compares the entire check with the reference and checks the absent-tray branch and failure cleanup. It rejects a test change that removes the branch. Do not pool a world-owned tray between owners. The inventory counted 666 explicit allocation sites inside methods across the addon. It cannot count native allocations, implicit strings or allocations in other methods at runtime.

The fastest recurring paths need different lifetimes. Movement, key travel, socket rotation and panel gestures use the active view or short gesture. The listener briefly needs a frame clock for native voice, gain markers, live diagnostics or recording. User input and new reports wake the relevant work. A queue drain rearms while it has work. A nearby vehicle can still require a slower attachment check even when the local player has left it. Verify these lifetimes with actual open, movement, key release, exit, stow and shutdown transitions.

#### Extra receiver turns under pressure

We tried spending a fourth ordinary turn on a due path when three would fall short of the 1.25-second prediction horizon and consecutive reflection checks had used the clock. The first 8,748 simulated schedules improved the largest refresh gap in 1,653 cases. In 12 cases, 26 fewer deferred verifications needed explanation. The count of opportunities with fresh measurements for all relevant paths rose by 12. Another 14 net opportunities moved to the spare-turn branch that the initial simulation omitted. We reran with immediate work included and forced identical requests in a separate stress test.

| Follow-up replay | Schedules | Requests serviced on the next turn | Better / worse maximum gap | Additional intervals over 2 ms, net |
| --- | ---: | ---: | ---: | ---: |
| Same forced verification after each control | 4,752 | 1,452,360 / 1,452,360 | 1,514 / 16 | 9,606 |
| Requests from unmeasured moving paths | 4,752 | 1,449,791 / 1,449,791 | 1,732 / 0 | 9,606 |
| Different cost by path and update | 4,752 | 1,455,293 / 1,455,293 | 1,818 / 94 | 4,667 |

The follow-ups used 32 to 128 paths. The forced replay covers cases beyond what the engine normally requests. All deferred requests reaching another update were served in the follow-ups, and immediate checks were charged separately. Still, in 164 forced scenarios the least-served link got fewer measurements. Some mobile and variable-cost schedules traded shorter gaps for higher frame cost. Reject the fourth turn and keep the original cap.

In the earlier sweep 81 extreme schedules with 96 or 128 paths had only one measurement on some paths in 12.5 seconds. They included 1.1 ms per solve. We extended the high-cost cases to 30 seconds. All 162 had repeat measurements on every path by the end. This distinguishes slow acquisition from permanent starvation. It does not guarantee useful freshness for a fast-moving receiver at those densities.

#### Measuring Workbench overhead

A private editor eventually stalled for more than three minutes at world preloading after leaving Play. It had about 31.0 GB in private process memory. A normal close reported blocked. After checking that this was the test instance and identifying no unsaved tabs, we ended that instance. System commit dropped by about 31 GB. This was an editor stability failure. These observations do not establish its cause.

Two fresh editors then ran stock MpTest, one with only a small measurement component and the other with Slider and the test companion. Both ran local Play. The component sampled engine memory and object counts once per second on the game queue. In the middle run only, the Workbench runtime bridge made 30 additional calls to read the same state. Each run starts the interval at its first scheduled sample. The separate final status read is excluded. KB are the values returned by the engine.

| Test | First quiet, 42 samples | 30 extra reads, 45 samples | Second quiet, 40 samples | Private memory before and after middle run |
| --- | ---: | ---: | ---: | ---: |
| Control, Slider absent | +717 KB | +338,941 KB | +213 KB | 3,851 to 4,198 MiB |
| Slider with companion | +2,120 KB | +339,106 KB | +183 KB | 3,893 to 4,241 MiB |

Each extra call increased the engine counter by roughly 11,270 KB even when several calls were submitted together. The changes were also visible in private process memory and persisted across Play restarts. Three further Play cycles with two reads apiece completed on each project. From the first stop to the fourth stop, private memory rose from 4,275 to 4,626 MiB in the control and 4,319 to 4,501 MiB with Slider. The control also emitted the same startup errors about Trench Assault and PacejkaPlotTool. None of these results measure memory on an ordinary player client. They show why thousands of runtime commands can exhaust a long-lived profiling instance.

For future runs, read the existing log, let a bounded game-side series perform paired work and read back the results together. Take allocation samples on the game timer. Do not read a value through the bridge twice and attribute the difference to a radio. Use separate editors for sustained memory runs and interactive diagnostics. Confirm editor health and available commit before moving to a new run.

#### Workbench receiver stability and recording cost

Two ten-minute MpTest runs on `32e3b54` used the same editor, default recording interval and engine-side timer. The first ran 120 receiver cycles (`lifeLoaded`). The control (`lifeIdle`) ran the same timer without receiver inputs. The test called the production receiver with synthetic traffic, including moving stations, static stations, staged arrivals, forced verification pressure and terrain paths. It did not send 48 voice streams over a network.

The loaded run handled 567,081 inputs, 19,199 control updates, 40,833 measurements and 2,354 reflection checks. All 120 cycles closed without a failed control, fallback, dirty state or retained link. Each active path was measured at least five times. Every measured update interval took at most two clock ticks on this host. Costs are quantized to milliseconds.

| Inputs per cycle | Minimum measurements on any path | Maximum overdue, ms | Oldest ready survey, ms |
| --- | ---: | ---: | ---: |
| 1 moving | 18 | 10 | 260 |
| 2 moving | 18 | 36 | 286 |
| 16 moving | 16 | 212 | 462 |
| 48 stationary | 10 | 418 | 668 |
| 16 rising to 48 after 2 s | 5 | 390 | 640 |
| 48 under verification pressure | 8 | 487 | 737 |
| 48 over terrain | 7 | 586 | 836 |
| 48 moving | 10 | 421 | 671 |

Each row covers 15 cycles. No ready path exceeded the 1,250 ms prediction horizon in 8,932,344 inspections over 296,787 frames. The same active link is counted on successive frames. A fast mover can still cross a ridge between surveys. In the staged test the last group arrived after two seconds. The slowest complete acquisition took 33 ms from that arrival. This remains a local test on a fast host.

The game timer also sampled whole-process engine counters. Use the last sample before polling for results, since reading through the editor adds its own allocations. After excluding the first 50 seconds the loaded run grew by 1,302 KB and 593 allocations over 550 seconds. Idle grew by 1,271 KB and 498 allocations. The fitted memory slopes were 96 and 107 KB/min respectively. The difference of 31 KB and 95 allocations between the endpoint changes is too small to assign to Slider from one pair. World startup and the editor remain in both samples.

| Recording work | Loaded | Idle |
| --- | ---: | ---: |
| Frame calls without sampling | 374,084 | 380,267 |
| Time in those calls, ms | 828 | 897 |
| Samples without a flush | 543 | 543 |
| Successful appends | 183 | 180 |
| Flushes, total ms, longest ms | 61, 80, 2 | 60, 84, 2 |
| Appending rows inside those flushes, ms | 68 | 72 |

The recording interval started just before the cycles and ended on the next command, after 604 and 603 seconds. One frame callback averaged about 2.2–2.4 µs, estimated across all calls with a millisecond clock. No writes failed. Appends and local reporting are nested, so do not add them to flush time. This host shows little benefit from disabling frame attribution or changing the recording policy. Slower disks and larger player tables still need representative measurements.

#### Packet identity and routing

The script overlay for the 48-set case showed 48 packet callbacks and 48 handset classifications in a profiled frame. The latter included another read of a key that the spectator check had just obtained. In `6d0a161`, one observation uses one radio reference and one key read for both decisions. The public handset predicate still accepts a dial and obtains its current key. No key persists across observations. The later classification at playout is still separate. There is no change to frequencies, key values, routing authority, phone lines, monitor behavior or speaker gain.

The script overlay can materially affect timing. The paired tests below ran without it. Each trial compared the frozen packet and classification functions with the changed functions on the same physical dial, alternating order. One side of the first two runs used a private copy of the proposed code. The last two called the installed method directly. Synthetic senders supplied complete voice callbacks without speech encoding. The test compared caller presence, receiver activity, levels, routes and engine gain variables. Every run also passed 1,056 same-frame identity and retune transitions across phones, spectators, ordinary radios and near matches. The original key and channel were restored.

| Comparison | Packets on each side | Reference, ms | Changed, ms | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| Prototype, changing groups | 390,048 | 9,618 | 9,147 | 67 / 72 |
| Prototype, quiet between groups | 331,776 | 6,227 | 5,796 | 70 / 72 |
| Production method, quiet between groups | 331,776 | 1,406 | 1,357 | 40 / 72 |
| Production method, longer batches | 2,359,296 | 10,869 | 10,472 | 90 / 96 |

A one-sender test immediately following a large group could still have 96 callers in their normal release window. The last three series waited for zero callers and an idle field. The production runs used a fresh editor and repeated groups of 1, 2, 4, 16, 48 and 96 callbacks. Compare only within each pair. The 3.65% reduction in the longer run is about 0.17 microseconds per packet in this fixture. It cannot predict an FPS gain.

Source replays of both observation branches compared 6,336 combinations with and without diagnostics. Eight deliberately changed conditions were detected. In the powered-set repeat, mute and wrong tuning accepted zero of 40 each. Sixteen sets at 500 ms and 48 at 1,000 ms delivered 192 and 480 updates respectively, with no fallback. At 96 sets the limiter admitted six of twelve offers per sender, all 96 were ready together by 1,037 ms, the longest repeat gap was 2,002 ms and the run counted nine fallback events. The counter is cumulative. All three ended with no callers or active field.

#### Absent hardware reports

An unreported voice used to search the receiver's entire list of hardware reports again on later controls. Now a live link remembers a complete search that found no sender and dial match. Each accepted report invalidates that answer for every matching active row, even when tuned to a different channel. Reassigning a row clears the answer. Repeater signals still take precedence. An event-only silent return is outside the live update list and must search again. A matching report remains a weak reference with a fresh frequency and expiry check at use.

In the first prototype a new report was also attached eagerly. Moving the absence check behind the existing fast lookup and only clearing the remembered miss on arrival kept the complete-report case flat. The final benchmark used 490 alternating pairs on 1, 4, 16, 48, 96 and 128 links across 49 configurations. Each timing batch repeated the same control operation. Checks covered level, power, Doppler, timestamps, active links, scans and timing of the next measurement.

| Work | Link operations per side | Original, ms | Changed, ms | Pairs faster |
| --- | ---: | ---: | ---: | ---: |
| Sample with all reports | 2,000,800 | 1,172 | 1,174 | 12 / 50 |
| Sample with half present and 48 unrelated | 2,000,800 | 3,992 | 964 | 50 / 50 |
| Sample and update effects, all present | 179,520 | 645 | 645 | 13 / 60 |
| Sample and update effects, half present and 48 unrelated | 149,520 | 531 | 299 | 50 / 50 |
| Sample and update effects, only 48 unrelated | 940,160 | 2,258 | 480 | 40 / 40 |
| Sample and update effects after expiry | 90,080 | 604 | 260 | 30 / 30 |
| Accept hardware, all present | 330,400 | 944 | 946 | 15 / 50 |

At 48 voices with only unrelated reports, the full control and effect comparison took 638 versus 111 ms across 5,830 controls per implementation. That saves about 0.09 ms per control in this deliberately adverse case. Most of the saving disappears with complete reports. A missing report is still missing. This change does not increase admission or make an expired antenna estimate valid.

The native identity sequence made 2,753 checks on two dials and 2,748 on a single intercom dial per implementation. A separate source replay compared 290,730 lookups across 2,414 updates, including weak expiry, silent links, delayed events, reuse and repeated signals. It visited 862,406 report entries instead of 2,665,571 and detected all six deliberate faults. The same replay passed on the in-progress local transmitter-code variant. These numbers apply to lookups. They do not measure codec cost.

Nine fresh runs with powered sets covered 468,784 native delivery callbacks. Muting or retuning the carried set admitted no hardware. At 24 sets every 500 ms and 48 sets every second, all 768 delivered reports qualified, with zero fallbacks. At 64 sets every 750 ms, fixed and rotated order still produced 96 expired intervals each. The 96-set, one-second case finished with all paths ready. At 128 sets every second, 336 intervals expired and 96 were ready at the end. The limit applies before the lookup. Sender identities and voice packet cadence were injected locally. All runs returned to quiet and leaving the vehicle removed the intercom, rack, monitor and panel state.

#### Single-route mixer costs

Repeated packets can still require a full local mix when different receivers alternate. On a single, already resolved route the mixer now checks the physical dial, live frequency and expiry directly. It reads the same capture share and applies the same suppression threshold. Only the unmarked clear route can finish its caller bookkeeping immediately. Body gains, headset routing, language, private volume and speaker decisions still run where applicable. Any inhibition, alternate route, mesh, retransmission, terminal, explicit rejection or missing or changed dial binding takes the full search.

Three rejected alternatives help explain the scope. A version that skipped mixer passes on alternating channels was fast on unmarked callers. It needed more proof about other inputs changing within the frame and added work to single-channel calls. A second version could read a dial twice after a retune. A third still took 5,296 versus 5,248 ms under sustained interference. The final branch handles a single interfering route directly, including the current per-link share. No mixer pass, reflection, policy check or message was removed.

The following paired trials used two powered PRC-68 sets, one carried, and up to six real character markers. Each pair ran in both orders across the series. Inputs were constructed in a local Workbench world. Direct calls time the mixer entry, with frame boundaries simulated between packet groups. The separate packet case includes the observation and policy path. Interference forces a known capture state. Totals include the test dispatch. These workloads overlap.

| Trial | Operations per side | Prior, ms | Single route, ms | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| All mixer entries | 1,180,800 | 8,256 | 6,919 | 156 / 160 |
| One caller on one dial | 64,000 | 260 | 247 | 7 / 10 |
| Six marked callers on two dials | 72,000 | 1,409 | 1,363 | 9 / 10 |
| 48 callers alternating two dials | 28,800 | 727 | 469 | 10 / 10 |
| 48 callers grouped by dial | 67,200 | 132 | 106 | 10 / 10 |
| Forced interference | 442,160 | 5,320 | 4,869 | 77 / 80 |
| Full incoming radio packet handler | 442,160 | 9,354 | 8,699 | 71 / 80 |

The complete packet comparison saved about 1.5 microseconds per call across that workload. For 48 alternating callers, the packet-handler subgroup fell from 1,093 to 814 ms over 29,760 operations. Benefits vary with callback order, simultaneous speakers and the number of powered dials. This measures local scripts. It cannot establish live codec cost or the sound of speech.

The actual mixer and the frozen previous method agreed at 11,220 transitions on the two sets, including levels, ears, rejections, restarts and marked callers. A separate 16,384-case trial rebuilt both caller lists independently, varying expiry at the exact threshold, stale bindings, a live alternate, inhibited crew sets, shared and individual outputs, mesh rejection, repeated signals and interference. It compared the route, marker state and graph variables. The number of full mixer invocations matched. An independent saved-method replay covered 65,536 cases and preserved dial read counts and share queries. Full route searches fell from 188,416 to 85,792. The checks rejected 19 deliberate faults.

Six private characters also passed 98,304 checks across 12,288 marker state transitions, including changes to vehicle and foreign markers. Test hooks, duplicate methods and measurement counters live outside the release addon.

#### Can synchronized senders avoid expiry?

A second admission experiment spread repeat reports across successive waves, without retaining a packet for later delivery. The control matched the existing owner model on 1,363 schedules with 1,040,589 offers including 139,782 starts. Nine alternatives tried different allocations between consecutive waves. They left 621 control and 336 mixed schedules unchanged.

At 64 stations synchronized every 750 ms, one policy accepted 48, then zero, then 24 in every following wave. The control alternated 48 and zero. Both accepted 384 reports in 12 seconds. The new split reduced expired intervals from 112 to 16, including the final wait to the end of the test. The native test above counts only gaps between two successful reports, so its control has 96. Both simulations still had a worst gap of 3 seconds.

In 270 sequences with abrupt changes, that split admitted 3,924 starts the control missed but missed 678 starts that the control accepted. Total time without a fresh fix rose in 81 of the 270 sequences. Every alternative lost some previously accepted starts, between 127 and 802. These are paired decisions at the original offer, before any network loss. Do not trade a player's first report for a better aggregate renewal count.

There is a capacity conflict even with perfect knowledge of the next synchronized burst. At a limit of 48, the reference has gained credit for 36 potential new starts after 750 ms. To preserve at least that much credit in the corresponding quiet wave, at most 12 of the 48 stored credits could be spent on repeats. The next two waves are only 750 ms apart, so together they can use at most 48 ordinary reports. Those three waves can therefore renew at most 60 stations, but every set of three waves needs to cover all 64 to avoid a 3 s gap. Enumerating all 40,425 integer triples under the two adjacent rolling limits confirms the bound. This applies to those synchronized repeat offers with that reserve. Staggered arrivals and a changed press pattern behave differently.

### 31 December panel and switch costs

**Scope.** Reforger 1.9.0.42 on MpTest. The [timing table](PERFORMANCE-REVIEW.md#31-december-2026-panel-review) compares `683a2a2` with `56438d1`. Socket tests also use `86ea445`. The private companion issued production devices, called their normal input handlers and recorded results outside the addon. Use the Dev identity ending in 7915 alone. Check the loaded addon list on each process, since the discovery list can include unused Workshop installations.

**Profiler.** Use DIAG Menu → Statistics → Script Profiler in Workbench Play. Capture Frame during highlight changes, Average while looking at a switch or navigating, and Memory during repeated work. Moving the view, hovering, using the controller and opening a menu exercise different paths. In the LAV commander view, the four-control sight test went from eight depth calls to four. Aim still checks obstruction and the nearest valid part. In the installed Humvee, three `array<vector>` allocations disappeared from an unchanged socket refresh. Turn the profiler off for elapsed times. Timings below are medians of alternating trials, in milliseconds for the entire stated workload, with 1 ms clock resolution. Small differences and values near zero are imprecise.

| Workload | Reference ms | Updated ms |
| --- | ---: | ---: |
| PRC-152, 40 directional navigation operations | 91.5 | 12.5 |
| PRC-148, 72 operations | 61 | 8.5 |
| ASIP, 48 operations | 87 | 9.5 |
| PRC-152, 10,000 settled animation steps | 44 | 0.5 |
| PRC-152, 10,000 steps with a held control | 49 | 8 |
| PRC-152, 6,400 stationary reticle draws | 61.5 | 8 |
| Three equipment choices, 7,000 draws | 27.5 | 16 |
| Three installed sockets, 11,500 steady refreshes | 24 | 8.5 |
| Same sockets, one swap every 20 refreshes | 28 | 12 |
| Same sockets, one swap every refresh | 26.5 | 30.5 |

**Tradeoffs.** The PRC-152 needed 2,592 bytes of triangle data for the sampled key, up to 60,192 bytes of raw arrays across that panel. A forced rebuild before each of 480 contacts took 48 ms versus 44 ms previously. Reusing the prepared shape took 32 ms. Rebuilding the shape invalidates the data. For the Humvee with one of three sockets occupied, 60 real refreshes still read all 180 fits and replaced zero ring arrays, down from 180. A separate prototype combined two LAV equipment lookups. It saved about 1 µs per empty pair and 0.3 µs per fitted pair but duplicated inventory rules. We left it out.

**Picking and motion.** Each check compared both methods on one pose so hand sway could not shift a key edge between them. Across 73 comparisons including the separate working-copy check, the harness checked 21,489 points, 376,611 depths, 434 overlaps, 6,328 navigation paths, 1,533 ray cases, 83,520 animation states and 1,440 reticle discs. The independent 48,000-case navigation replay kept the same winners and cut obstruction calls from 680,392 to 134,483. The [control contract](RADIO-CONTROLS.md#keeping-panel-updates-correct) covers ray lifetime, delayed projection, motion and display validation.

**Devices and permissions.** Tested PRC-148 and PRC-152 keys, rocker halves and dials, the PRC-343 pack removal, trim and refit, MPU5, FR50, V60 cover and rocker, and the Milky Way screen at multiple angles. On the LAV we saw the blocked pilot control stay inactive, the clear jack respond, commander volume return from 9 to 10, monitor return to its original position, and all four master switches return separately. Full storage prevented a headset swap. Making room allowed the change. The choice menu also exposed a font keyword warning. The corrected layout displayed the H-161 label. Leaving the vehicle cleared panel and intercom access.

The Humvee LS power and lamp changed together. Speaker and handset detents moved independently and returned to 10. With the private rack view at 1813 × 1131, the LS switch projected below the pointer viewport in both the reference and the update. It worked with snapped focus and in the installed view. Mouse access in every private pose remains open. The unmodified M923 command truck denied the ASIP controls from all three tested seats. A private two-rack fixture allowed the secondary selector to pull, turn and release without moving the primary. Dismount removed access.

**Display updates.** In six alternating trials, checking 840 identical full PRC-148 displays took 36 → 1 ms. Checking 1,600 PRC-152 displays took 18 → 1 ms. Changing every display cost 39.5 → 41.5 ms and 19.5 → 21.5 ms respectively. With a quarter repeated, costs were 40 → 29 ms and 21 → 15 ms. The link reuses a successful, stateless format check only on that radio's identical, nonempty saved image. Changed and malformed input still takes the validator. The tests compared 1,100 PRC-148 and 341 PRC-152 cases and checked rejection and restoration. Keep the regular updates, viewer restore, release and timeout behavior.

Two local PC clients with a dedicated server each inspected one radio and observed the other. Both received the other player's press and release and regained the display after stowing and raising the radios. In a second run the server saw 49 PRC-152 and 76 PRC-148 updates, including motion, changed and repeated data. Both sets stayed in hand during the 16 m separation. Moving the second player lowered that player's inspect pose. Neither client accepted a display update during the out-of-range samples. At 2 m both acquired new images. Each client opened and closed three views with no state left behind. These checks exercise scripted panel traffic. Live speech, listening quality, match-scale load and loss on a real network remain open.

**Release checks.** A separate compatibility run included 13 uncommitted script edits. Workbench reloaded and both PC clients ran. The standalone PC validator timed out at 45 seconds. The resource check reported the same two old ear-routing metadata paths and two unconfirmed material GUIDs. The private guard rejected 45 injected faults including a missing key release, failed cleanup, wrong map and altered server results. The offline checks still passed 96,414 assertions and reproduced the existing strict failures described below.

On Everon, the 60 Hz run and two 30 Hz runs each passed 71,022 assertions with no power mismatches. No 60 Hz burst reached the 500 ms deadline. At 30 Hz, 48 and 32 of 320 distinct jobs reached the deadline. The 512 distinct cases had 242 and 218 late. Both shared layouts and the 64 distinct jobs stayed on time. In the first 30 Hz run the test manager remained active after the game printed the final pass, so we saved the complete engine log and stopped that process. The repeat also returned a normal pass to the manager. A separate launch that reported only the small map's contracts was excluded. These bursts measure the scheduling and calculation work described below, with controlled inputs and continued calculation after expiry.

#### Directional navigation follow-up

In `3880c36`, the first search finds the best projected target, preserving registration order and the forward and wrap rules. If the target fails the sight test, the next search excludes just that half and checks obstructions on all remaining candidates that could win. A blocked first choice can cost an extra walk through the controls.

**Workbench.** The PRC-152 Average sample before the change showed 23 projections, 168 calls to `ControlRay` and 161 to `HitDepth`. The follow-up sample showed 23, 120 and 115. These are individual frames from a moving selection. For the [timing comparison](PERFORMANCE-REVIEW.md#directional-navigation-follow-up), run the old and new handlers on the same pose with the profiler off. Rotate the starting direction, run each pattern in both orders and check control, rocker half and exact cursor position after every action. Across the three larger panels, all 15,776 decisions matched. Of those, 5,696 included camera setup, projection, pointer selection and drawing. The selection step alone took 44 → 21.5 ms for 180 PRC-152 moves, 41 → 14.5 ms for 270 PRC-148 moves and 30 → 9 ms for 180 rack moves. On the four-switch LAV master, 540 moves took 3 ms in both versions across 48 trials.

**Regression checks.** In 480,000 deterministic cases the original, intermediate and updated searches agreed on control and rocker half. The obstruction checks went from 6,772,100 to 1,324,095 to 937,217. No case required more than the intermediate search. The physical replay included disabled and overlapping controls, PRC-343, MPU5, FR50, V60 cover and rocker, Milky Way glass, master detents and resets, monitor and volume, blocked pilot control, clear jack and lost access on dismount. The two network owners both moved left from index 1 to 0. The opposite client saw key 1 for PRC-152 and 0 for PRC-148, each pressed and released once. Neither client accepted a display update in the three separated samples. Both displays recovered at 2 m and each opened and closed three times. The server recorded 49 and 79 updates with no format errors.

**Rejected trial.** Reusing the projected bone transform for hit testing saved no consistent time in 12 alternating rounds. For example, the 720-frame focused PRC-152 loop went from 61 to 62 ms, PRC-148 from 36 to 37.5 ms and the 460-frame rack loop from 104 to 102.5 ms. Keep the live joint reads.

#### Wrist-turn checks

On `3880c36` a PRC-152 turn in DIAG Average still showed 23 `Project` calls, 39 projected points and 71.6 µs in `PostFrame` in the saved view. On `69f7e00` the focused key was the only projected control and the sample showed 13.2 µs in `PostFrame`. Treat these as two observations. Frame rate, load and wrist position varied.

For [matched timing](PERFORMANCE-REVIEW.md#turning-a-handheld) alternate the saved `PostFrame` from `3880c36` with the production method, with DIAG off. Freeze the model within each pair, start with the same focus, cursor and grip, and vary whether the wrist is turning. Include the current camera, projection, input handling and canvas. Compare focus index, projected point, button history, capture and canvas state on each frame. First run the reference against itself. A 12-pair trial then included a test wrapper on the updated method. To check small differences in ordinary pointing, the final 16-pair trials bypassed that wrapper. The focused turn took less time in every pair on both PRCs. Deliberately invalidating focus and overwriting every stored position left zero stale controls after the first release frame.

**Live gestures.** In Workbench the private fixture drove the normal wrist input path while the model moved. A held PRC key canceled, the pointer stayed hidden through the turn, and input resumed on release. The PRC-152 equipment menu stayed open until dismissed. Checks also covered the V60 flip cover and rocker, Milky Way touchscreen, FR50 rocker, MPU5 and PRC-343. The mounted ASIP masked the gesture. Its selector still pulled, turned and released in both directions. No wrist savings are attributed to that rack.

**Two owners.** Both remote viewers saw an ordinary directional press and release. After stowing and reopening the radios, each owner held the front key and turned for 15 frames. Each viewer saw the correct second key and one release of that key. Both owners had the pointer back with no capture left. Accepted updates held at 50 and 36 through the 16 m samples, then resumed at 2 m. Both clients closed all three views cleanly. The server saw 55 PRC-152 and 83 PRC-148 updates with no validator errors. This exercises display state and timing. Live speech and listening still require separate tests.

**Final verification.** Across the panel experiments through `69f7e00`, the replay checked 194 same-pose comparisons, 48,403 points, 832,015 per-part depths, 941 overlaps and 15,730 navigation paths. The isolated tests of the projection branch covered 2,560 flag and focus combinations and caught ten broken variants. The saved-evidence guard rejected 91 injected faults. These totals include repeated poses and multiple builds. The [control rules](RADIO-CONTROLS.md#keeping-panel-updates-correct) describe what must stay live.

The final standalone Workbench loaded only Core, Reforger and Slider Dev and reached the game state on MpTest. No script errors appeared in Play. The editor reported a `PacejkaPlotTool` instance on reload and missing TrenchAssault and Rally resources. Other reloads reported `BlockListApi`. The separate PC validator timed out after 45 seconds, and the four resource check findings above remained. The small dedicated run passed 6,409 checks.

The navigation and wrist builds each passed 71,022 assertions at 60 Hz and again at 30 Hz on Everon. No power mismatches occurred. All four shared-layout bursts per run and the 64 distinct paths were on time. The 60 Hz trials had no late estimates. At 30 Hz, 12 and 32 of 320 distinct paths and 187 and 207 of 512 reached 500 ms on the respective builds. The service check still fails. Both panel changes leave RF scheduling untouched. Treat differences between runs as observations under varying load.

**What the guard covers.** The private evidence replay checks the committed scripts and control layout, trial order for the paired comparisons, active addon lists on both clients and the server, display cleanup, crew access, and the actual map and frame interval of the Everon runs. Regenerate measurements after changing the relevant code. Replaying earlier evidence only verifies its consistency. The private companion stays outside the published addon. Run `node verify.cjs` from the companion’s `external` directory for the ordinary checks. Add `--strict` to require on-time service.

### 31 December script cost and delivery

**Scope.** Reforger 1.9.0.42 with VoiceVolumeSliderDev only, base `588c108`. A private sibling addon, `SliderPerfChecks`, supplies the tests. The [performance review](PERFORMANCE-REVIEW.md#31-december-2026-review) gives totals for matched work. The tests used real method calls, native traces and local processes. They did not inject or record speech. Keep the helpers, worlds, raw logs and images outside Slider.

**Measurement.** In isolated Workbench Play on MpTest, use DIAG Menu → Statistics → Script Profiler. Inspect Frame during a burst, Average during steady load, and Memory for allocation questions. Check the function and call count as well as the parent time. Stop the workload and set profiling back to Off before collecting elapsed times. The private controller requires the exact build, the expected current mode and four menu anchors. It refuses other builds. When running paired loops, alternate order, hold the inputs constant within each pair and check outputs before adding times. Do not treat the profiler overlay's FPS or an individual millisecond counter as a speedup.

**Build checks.** The dedicated server and the SliderLocal editor also ran with Slider as the only addon on top of Reforger. The separate PC and WORKBENCH validator processes timed out at 45 seconds. In a separate compatibility pass with 13 local script edits, Play passed 6,409 contracts and checked 2,268 character signals. The saved build used for the comparisons excludes those edits. The resource check found two existing metadata paths in VON and two unconfirmed material GUIDs for intercom metal and RT-1523 pouch fabric. The editor also logged missing Rally and TrenchAssault resources and a PacejkaPlotTool reload diagnostic. No resources were changed.

**Quiet periods.** Start SliderLocal four times in the same editor with the private helper absent. Use the updated version, the reference twice, then the updated version again. Restore the tested scripts and verify their hashes. Both versions used the same level, a single player, 1006 × 639 viewport, 10-second server recorder, full fading, ground reflection, terrain share 1 and path detail 1. Discard the first report on every launch to remove startup and the player offset. Compare the next six windows per launch.

| Scripts | Client frames | Client mod ms | Peak ms | Direct checks | Speaker ticks |
| --- | ---: | ---: | ---: | ---: | ---: |
| Updated, first | 32,205 | 63 | 1 | 791 | 300 |
| Reference, first | 31,696 | 85 | 1 | 791 | 300 |
| Reference, second | 31,767 | 83 | 1 | 791 | 300 |
| Updated, second | 30,936 | 87 | 1 | 790 | 300 |

No radio callbacks, direct traces, terrain paths, hardware reports or rejected client reports appeared in the measured windows. The recorder times script work in integer milliseconds. Its client total includes its own subcategories and excludes some framework work. Leave the idle timers alone on this evidence.

| Exercise | What passed | Scope of the comparison |
| --- | --- | --- |
| Synchronous enclosure | All 256 side-hit masks agreed at six of eight. The 729-position farm grid had 526 covered points and 454 rooms. All decisions matched the full count. | Only stop when the answer is certain. Full count and progressive wall work stay available. A roofless point cannot save side rays. |
| Moving fading | Fixed coefficients matched the original ordered calculation on 24,576 test inputs including reversed links. | Fixed seed and wave order. A local-table prototype was slower. No phase quantization, fewer waves or change to hop timing. |
| Transmitter site | On foot, handheld aboard an LAV and using its rack, compare the raw site, height, velocity, cover, fit and equipment packing with the two independent reads. Reject a different body, source or frequency. | The first eligible delivery still triggers the probe. A receiver only reuses inputs for this transmission. No geometry is added to the anonymous message. |
| Link hardware | In each Everon run, 3,888 state changes matched the frozen evaluator across terrain modes, equipment, fits, movement, invalid frequency, height and rebinds. Freshness, cuts, power and squelch matched. | Stable inputs saved work. Under churn the difference was close to timer noise. Terrain, angle, phase, cover and receiver timing still update. |
| Shared antennas | Three runs of 1,920 offers each per layout. For four receivers per mount the geometry reads fell from 1,920 to 480 per run, even with interleaving. Singles still required 1,920. Each receiver kept its own power, polarization, pending job and expiry. | Same report, physical mount and world tick only. Check coordinates, heights, hardware, frequency, cover, receive pattern, terrain, rubble, curvature and reflection. Reject pending penetration work. The probe uses real Everon terrain and stand-in mounts. |
| Cabin and panel | Six passengers and the seated or dismounted listener agreed on gain and filters. Repeat at engine start and stop. Compare both installed devices at each LAV seat and a missing seat. The shared passenger positions kept the rack without receiving intercom. | Per-head openings and time-dependent filters still run. Engine readings expire with the listener sample. The installed pair is resolved again on every sync. |
| Receiver mix | Hold incoming routes and alternate the old and new mixer, using one or two native dials. With six local character bodies compare return codes, speaker signals, ears, master level, rejection, alternate route, and spectator bypass at all 21 dial levels and three ear positions. | Ten sweeps × 126 steps × six signals, with three more sweeps on the final revision. The fixture sets caller gains from 0 through 500% and tags one language as unknown. The same records stay live through each sweep. These are synthetic caller records. |
| Terminal controls | Use the LAV pilot's physical panel. Volume 10 → 0 → 20 → 10 and monitor 0 → 4 → 2 → 0 matched the old result. With monitor 4 the alternate remained available. At 2 both test lines closed. | The primary master at zero blocked the return. No credit for an audible secondary return unless the second dial was allowed. Repeated lookup on the final code took 104 vs 110 ms for intercom and 112 vs 122 ms for the rack over 700,000 lookups each. Null and foreign devices were rejected. |
| Dial identification | Check 20 strings, including near matches and non-ASCII characters. Change the network eight times on one active test set. Exactly four keys matched. Restore the original key. | The phone prefix is constant. The actual network key is read every time. No classification survives a network change. |
| Mesh roster | Compare 4, 16, 32, 64 and 128 physical dials. Check duplicate delivery, invalid devices, the same dial with a changed controller, missed rounds, partial release, order and full release. Alternate membership over 64 rounds. | The native array search won over three indexed prototypes without a noticeable four-dial setup penalty. The warmed loop includes lookup and expiry bookkeeping. It excludes discovery, authorization, routing and RPCs. No claim about a 128-player mesh. |

**Interference queue.** Run `VVSPerf` on PerfEveron at 30 and 60 FPS caps. Offer up to 16 transmitters × 32 listeners on 46 MHz. Compare every power and per-listener holdoff with an independent solve. The probe uses the real queue and terrain, supplies synthetic listener jobs, and deliberately finishes late work so it can compare every answer. Production rejects delayed work at age 500 ms. The late counts estimate missed service. They do not measure dropped voice packets. Real ownership checks, network traffic and recipient RPC cost are outside this burst test.

At 30 Hz the reference cannot start more than 360 jobs in 15 frames, even if they take zero time. A private alternating-order experiment charged the full budget for each fresh path and allowed at most 24 additional attempts per frame for completed, identical paths. Both versions retain the 2 ms elapsed cutoff, verified before each job. A frame may cross that boundary in its last job. Both 30 Hz reference runs had 152 late grouped jobs and 153–186 late interleaved jobs at 512 offers. The prototype had none on either shared layout. Its 60 Hz shared bursts took 11 frames against 22. Unique work still took up to 24 fresh jobs per frame.

The implementation gives credit only on a successful, verified borrow. There is no refill for a denied request, a pending solve, an expired job or a standalone cache hit. It preserves FIFO position, replacement, individual checks and expiry. Listener dispatch can reach 48 attempts within the same elapsed budget, so verify burst bandwidth and owner RPC cost on the deployment server.

| Production probe | 30 Hz, late / offered | 60 Hz, late / offered | 30 Hz oldest | 60 Hz oldest |
| --- | ---: | ---: | ---: | ---: |
| Routine distinct | 0 / 64 | 0 / 64 | 102 ms | 51 ms |
| Distinct | 29 / 320 | 0 / 320 | 535 ms | 268 ms |
| Distinct | 185 / 512 | 0 / 512 | 735 ms | 401 ms |
| Four per mount, grouped | 0 / 512 | 0 / 512 | 368 ms | 168 ms |
| Four per mount, interleaved | 0 / 512 | 0 / 512 | 401 ms | 201 ms |

The two runs each passed 71,022 assertions on outputs, lifetimes, counts and scheduling limits. Timings vary with server load. An earlier production probe at 30 Hz had 79 late distinct jobs at 320 offers and 260 at 512, with none late in either shared layout. A separate 60 Hz reference run had 31 late distinct jobs. Neither a zero in this table nor a lower average guarantees service at that frame rate.

**Two-owner transport.** Run the same deterministic fixture twice on a local dedicated MpTest server, with two windowed diagnostic clients. Compare an unmodified export of `588c108` and the updated scripts. Use only the trace and pair helpers in the reference. For each peer compare all 11 checkpoints, per-dial reports, sender exclusion, mute, retune to 46.025 MHz, foreign key on 46 MHz, competing signal release, vehicle entry, pilot versus passenger, monitor change and dismount. A foreign owner and stale tuning were rejected. The mixed handheld and rack reports each needed one immediate enclosure probe instead of two. Across the five transmission reports the count fell from seven to five with the same terrain reads. The local server logged an unconfigured BI backend, so account persistence is outside this check. Absolute dBm depends on spawn position.

**Reproduction.** In the private companion, `external/review.cjs` checks the committed scripts against the tested revision and reports the paired timings. `external/pair.cjs` compares owner logs and `external/checks.cjs` replays saved methods against deterministic fixtures. All 17 in-memory faults in `external/selftest.cjs` triggered a failure, including an extra crew permission, lost release, stale geometry, changed ear, an expired job and excessive queue credit. See the companion's `external/README.md` for native steps. Strict checks flag missed service separately from a wrong answer. Keep the [deployment and listening tests](RADIO-ROLLOUT.md#4-prove-cost-and-delivery-together) open.

### MPU5 mesh

**29 December 2026 · RF33Net and Arland.** See [operator setup and model](MPU5-MESH.md). The physical item is the existing MPU5. No new radio asset or mission dependency was introduced. Tests were isolated from public play.

**Two hops.** Place three powered 250 mW, 10 MHz sets on dry flat ground, about 122 m apart in a straight line. Assign groups 1 and 2 to the ends and 3 and 4 to the center. Direct reserve was −5.33 dB. Both legs of the working path had +6.71 dB. Power loss, different bandwidth, different center, mismatched game key and moving a leg out of reach each split the network. Restoring the setting or position restored the path. Changing just the relay's listening groups preserved it. The native scripted message still reached the far radio during a split. This is why native delivery alone cannot define audibility.

**Algorithm checks.** The final address suite passed 11,837 checks on the 384 legal addresses, gaps, round trips, sensitivity and monotonic digital quality. On 36 seeded graphs, compare production routes against an independent all-pairs shortest-path calculation. Repeat cold and warm, remove a node, invalidate another, reconnect and repeat. The final run passed 201,930 checks. The comparison checks hop count and weakest margin on unique shortest paths. Equal-cost alternatives may differ.

**Arland.** Select the same deterministic dry positions on Arland for each configuration. Test all unordered pairs at 2,230 MHz with +1 dBi per endpoint. Supply the listed heights above bare ground and omit enclosure loss in this comparison. The reference samples every interior point in ascending order. The bounded pass visits the same lattice from coarse to fine and stops only when a terrain obstruction already makes reception impossible. All 16,300 pair comparisons in the nine configurations agreed on availability. Surviving margins differed by less than 0.00013 dB. This verifies the shortcut against the model. It does not establish real-world range.

| Sets | Power | Width | Height | Direct links | Reachable ordered pairs requiring a relay |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 24 | 1 W | 10 MHz | 1.5 m | 36 | 96 |
| 48 | 1 W | 10 MHz | 1.5 m | 167 | 1,098 |
| 48 | 1 W | 5 MHz | 1.5 m | 190 | 1,372 |
| 48 | 1 W | 20 MHz | 1.5 m | 146 | 1,140 |
| 48 | 0.25 W | 10 MHz | 1.5 m | 128 | 1,176 |
| 48 | 4 W | 10 MHz | 1.5 m | 210 | 1,332 |
| 48 | 1 W | 10 MHz | 0.3 m | 63 | 948 |
| 48 | 1 W | 10 MHz | 4 m | 315 | 1,626 |
| 128 | 1 W | 10 MHz | 1.5 m | 1,282 | 13,692 |

**Cost.** The 128-site terrain pass went from 484,367 to 80,664 surface reads and 488 to 84 frames. With the final sparse neighbor lookup, four surveys took 570–755 ms elapsed, including frame scheduling, and 52–79 ms summed work. Peak survey slices were 2, 12, 6 and 2 ms. A separate exhaustive all-source run queried 127 destinations from each of 128 sources, one source per frame. It took 152–195 ms summed, with 9–17 ms worst source batches. An earlier bounded-survey run had one 50 ms outlier. These millisecond wall timers can include thread preemption and competing workloads. Cause of that outlier is unresolved. The 48-site reference completed in 11 slices with a 1 ms peak. Lower server tick rates extend wall-clock discovery. The survey includes terrain and graph work. It excludes item spawning, live networking, full audio and endpoint enclosure probes.

**Call scheduling.** A separate compact test placed 128 actual radios with 7,782 links. Registration and warm-up examined all 8,128 pairs before the first demand. After settling there were no pending discovery, survey or call timers. Four stationary rounds for four sources produced 2,032 successful route lookups and no profile reads. Moving all radios 2 m twice processed 16,256 pairs in 180 slices. A synthetic burst submitted 16 independent senders through the production send queue with a mock delivery to all 127 other radios per sender. All 2,032 paths resolved in both trials. Cold bursts took 94 and 109 ms over 16 service frames, peaking at 3 ms for one frame. Cached bursts took 19 and 38 ms with a 1 ms peak. These timings exclude native recipient enumeration and do not measure 128 live clients. The queue yields between senders. A single search and a single native message remain indivisible.

**Multiplayer.** Two local game clients and a private server carried real radios and phones. An inline test-only endpoint gain of −14 dBi on a small flat map forced a two-hop case. The intervening set used its normal antenna. Direct reserve was −7.37 dB and the relay path had +5.69 dB. Client telemetry showed +5.75 dB at quarter-decibel resolution with digital quality 0.753 and zero client path reads. The clients exercised native radio entries, cable attach, ATAK, owner PTT metadata, current route grants and an injected receive callback. Tests covered group contention, a second group, independent islands, reunion, reverse direction, immediate release, retuning and power. The selected dial interrupted a second synthetic grant in either direction. Phone reprogramming invalidated the old network session and rejected a stale write. An initial test tried to insert an item into a player 243 m away and failed its ownership checks. A pickup from 1.08 m preserved the game key, name, width and group and transferred control to the new carrier.

**Test boundaries.** The last completed multiplayer pass had 37 server checks and 46 owner responses with no failing check. It preceded the bounded terrain pass, sparse route lookup, startup discovery, invalid-step mute guard and V2 telemetry. The final multiplayer repeat was blocked before launch. Rerun these changes together on a dedicated session before release.

**Final host checks.** A three-set network established two links before any call, then settled with no pending discovery or call timer. With the real two-hop path and a test grant, eight receiver checks covered the silent state before authorization, digital mode, wrong sender and dial, pending effects, route expiry and clearing the diagnostic explanation. The readout showed 10 MHz, two hops and 6.8 dB. Two host inventory checks keyed a real radio via the normal hardware reporting method, resolved a direct path at +9.15 dB and released the floor. The recorder wrote the expected PTT count and all five checked rows matched the 29-column `RadioMeshV2.csv` header. The private V1 file contained incompatible early schemas, so use V2 for performance analysis. No microphone or voice recording was involved.

**Still open.** Verify actual microphone speech with a third listener at the native transport boundary, including a fast re-key, late grants, monitoring, public speaker returns, the first and last words, and direct speech during a denied group. Check map-wide movement, packet loss, server bandwidth and frame-time tails with the server recorder. The private offline clients also emitted stock player identity errors without BI backend service. Script reloads sometimes reported a retained engine block-list instance. Neither message establishes a voice failure or a clean production run.

### Private services and remote reception

**29 December 2026 · V60, Arland and a private multiplayer world.** [Mission setup](RADIO-SERVICES.md) describes how to reproduce the service configuration. These checks use real native radios and silent scripted messages. No microphone, encoded voice transport, actual listening, bandwidth or networked 128-player load was measured.

**Population.** In a small world, place 128 V60s and exercise the actual routing method for rooms of 1, 2, 8, 32, 64 and 128 members, counting the sender. Compare distinct channels, same frequency with different session keys, common key with different frequencies, unrelated handsets off and immediate revocation. Three repetitions of each applicable case gave 78 configurations. Check each powered sender against the exact set of eligible receivers. Across 8,370 sender checks, 268,080 expected deliveries arrived without omissions, extra deliveries or repeats. The separate timing run sent 67,500 scripted messages with 1,426,500 callbacks.

| Active group including sender | Intended recipients | Median µs per message, other groups active | Median µs per message, other phones off |
| ---: | ---: | ---: | ---: |
| 2 | 1 | 7 | 1 |
| 8 | 7 | 9 | 1 |
| 32 | 31 | 9 | 3 |
| 64 | 63 | 10 | 6 |
| 128 | 127 | 18 | Same population |

These are medians of three batch averages. Each batch used 1,000 sends through 32 members or 500 above that, after a warm-up. The timed callback increments a counter. A powered radio has processing cost even if key or tuning excludes it from delivery. The small world applied a native 5,000 m range at runtime, overriding the prefab value.

**Terrain.** On Arland, 128 dry starting locations contributed eight points each at 6 m spacing. With 4, 8, 16 and 32 sites the optimized selection agreed with a full search, including handover preference, in all 4,096 cases. The full search evaluated 61,440 paths. Partial obstruction below the sight line now contributes to diffraction. The previous positive-height test introduced a step of about 6 dB where a ridge just grazed the path.

The network takes one snapshot of powered sites at each survey time. Each handset keeps its own link budget, terrain and handover state. The server checks the winning site again before attachment. In two runs of 240 moving batches per layout, each batch forced new surveys at 128 locations. The table combines both runs. Stationary means use 160 batches per layout at simulated 150 ms intervals. The timer measures elapsed time in whole milliseconds.

| Sites | Covered out of 1,024 | Moving mean ms | Moving peak ms | Stationary mean ms | Terrain profiles in 480 moving batches |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | 751 | 0.77 | 8 | 0.13 | 88,558 |
| 8 | 892 | 1.18 | 11 | 0.17 | 102,310 |
| 16 | 995 | 1.51 | 12 | 0.29 | 92,968 |
| 32 | 1,009 | 1.74 | 10 | 0.43 | 89,656 |

**Matched comparison.** Alternating the two implementations on the same positions and power changes gave 583,680 matching decisions. This compared the serving site, coverage and usable margin within 0.001 dB. At 32 sites and 128 moving positions, 800 matched batches averaged 2.62 ms before and 2.01 ms after. The 95th percentile fell from 5 to 4 ms. Cycling every tower on and off reduced the mean from 2.14 to 1.26 ms. A separate eight-site rotating outage test produced a 20 ms outlier on the new version. Other editor and game processes were active on this machine. The measurements include scheduling delays. They cannot establish the source of an individual spike.

**Deployment.** Place the service prefabs in a mission layer with a named power source for one tower. Nine checks covered preconfigured phone identity, startup registration, faction and SIM allow/deny, named receiver resolution and server overrides. The dispatch call survived the first supply loss. Losing the final site suspended the post's audio, then released the call. Restoring service allowed a new call. Stowing the phone closed it. Removing all sites left the network offline. A final launch with the test scripts removed resolved both services and both powered towers and verified the server power switch.

**Multiplayer.** Three successive two-client runs each passed 61 checks. The checks covered ringing, answer, stale hang-up, wrong-session exclusion, handover, loss and recovery, text, dispatch, two listeners on one post, individual access revocation, retune, power, owner isolation and half duplex. A sender with 10 m of native range reached the post 3 m away while its listener was 113 m from the receiver. On the receiving client a synthetic first packet placed the propagation endpoint at the post and, separately, at the watched radio 118 m from the viewer. Both position errors read zero. These packet checks did not carry speech.

**Exchange cost.** Replay the connected lines through the real server update in batches of 8, 32 and 128 line updates. The final test used 64, 32 and 16 batches respectively, with one or two real lines and the same world time within each replay. Repeated lines reuse warm state. Each cell gives mean and peak milliseconds. The empty loop completed below timer resolution. Production removes the exchange timer when idle.

| Line type | 8 updates | 32 updates | 128 updates |
| --- | ---: | ---: | ---: |
| Private pairs | 0.06 / 1 | 0.25 / 1 | 0.69 / 1 |
| Dispatch | 0.11 / 1 | 0.59 / 4 | 1.25 / 2 |
| One listener on a post | 0.22 / 1 | 0.97 / 2 | 4.25 / 10 |
| Two listeners sharing a post | 0.33 / 3 | 1.22 / 3 | 5.19 / 10 |

The first of the three runs also recorded a 13 ms peak for 32 post updates. At the default eight-member size all measured means stayed below 0.5 ms. A mission may have more than one service active. These are isolated batches, with no conversion to FPS or claims about 128 live voice streams.

**Spectators.** Two separate Arland Lobby runs passed 24 checks each through slotting, briefing, game, death, listening, deafening, retune and revocation. The full follow loop took 19 and 33 ms for 160 updates of a two-dial selection, with peaks of 2 and 5 ms per eight-update batch. The offline test server logged base-game backend identity errors during faction and kill logging. The last run also had a low-memory resource warning.

**Remaining test.** Keep the default capacity of eight until a live session measures actual speech and bandwidth. Check a nonmember, simultaneous groups, revocation during speech, first and last words after phone-to-ear transitions, same-channel interference and inventory changes beyond the spectator camera. Match service windows with normal radio server and client logs. Check peaks during simultaneous post use and tower loss before raising capacity.

### Direct voice and vehicle openings

**29 December 2026 · direct-voice-prototype · Reforger 1.9.0.42.** See [the playtest and measured settings](DIRECT-VOICE.md). A separate local addon exercised the production handlers. Only engine Core, ArmaReforger, Slider Dev and the test project were mounted. The tests used no microphone. The measurements below use MpTest unless noted.

#### Closed panels and quiet speech

**Listening target.** The old filter made intact glass sound like an open door at a lower volume. Retain the same Normal and Yell settings at the window. Add a second low-pass only to direct speech crossing a solid panel. A door, shot-out pane or overhead opening lets more consonants through. Keep explicit mutes, the speaker’s selected range and sealed armor. If the material is inconclusive, a quiet murmur is preferable to silence.

**Matched audio.** Two 96-event runs used private copies of the Slider audio project with controlled sources and native level meters. The cabin stage is 1,350 Hz at Q 0.707. The added panel stage is 650 Hz at Q 0.8. With the same 0.20 gain step and listener volume, the closed panel retained 98.4–99.6% of the cabin reading at 450 Hz and 15.9–16.1% at 4 kHz. The 12-frequency sweep gave 0.0780 versus 0.0504 at 1 kHz and 0.01985 versus 0.00316 at 4 kHz. These are event meter readings. The matched radio and left, right and center headset readings stayed unchanged. A nearby direct voice under PTT still lost treble. Player mute, the silent direct slot and radio mute remained at zero. The native farmhouse check retained 95% of the yard reading at 450 Hz and 21% at 4 kHz.

**Path selection.** The M1025 at 2.3 m used the panel code in both directions at 0.20. Opening its door selected the lighter filter at 0.60. Shutting it restored the panel. Destroying just the left front pane selected the lighter filter at 0.45. Opening and closing the door again gave 0.60 and 0.45. A window post reduced that to 0.30 without restoring the panel. The open gun ring used the lighter filter at 0.30. The M997 cab partition used the strong filter at 0.125. Two occupants in the same open cabin had neither filter. A test override of the sampled material gave 0.08 for unknown and zero for armor.

**Reach and volume.** At 16 distances from 0.9 to 16.5 m, all seven profiles in five conditions gave 560 settings. Moving closer or selecting a louder profile never reduced the step. A missing pane matched or exceeded intact glass, and an open door matched or exceeded the missing pane. At 7 m Normal still gave 0.01 through glass. At 13.5 m Yell gave 0.0056. Over 4,032 direction samples, only the sealed BTR, LAV and BRDM blocked all 72 bearings at 2, 3, 5 and 8 m. The real signal retained 22,464 native writes exactly. An offline check covered 9,692,346 combinations of routing, gain, sound path, vehicle state and player level against the saved tables, including spectator levels.

**Dedicated and client checks.** On EmptyArland the isolated listener calculation sampled 65 characters including 49 seated. Each phase had 260 warm updates. Parked mean 1.09 ms, p95 2 ms, maximum 2 ms. Moving mean 2.21 ms, p95 4 ms, p99 5 ms, maximum 6 ms. Ten vehicles moved, eleven doors changed 110 times in total and the BTR passed all five cycles. The dedicated log confirmed a 10-second recording interval. A separate client fixture started 8 and 16 concurrent voice events on both graph variants. Warm starts took 0–1 ms per batch. The minimum number of active handles was 4 and 12 respectively on both graphs. One first-use start with the panel took 10 ms versus 3 ms on the comparison graph. Handle counts cannot establish how many independent voices were rendered. This test measures dispatch and the dedicated test measures the listener calculation. Audio thread time, a populated match and final-device speech remain open. The earlier two-client checks below predate the second filter.

#### Earlier gameplay pass

**Gameplay pass.** At the driver’s side of the M1025, Normal previously dropped from a 0.03 setting to silence at 3.4 m. The revised glass curve gives a filtered 0.20 at about 2.3 m in either direction. A nearby Yell gives 0.30. Moving out to 5 m gives 0.08 for Normal and 0.125 for Yell. A driver’s window post used to hide the benefit of breaking the glass. After the adjustment, standing by that post with the pane gone gave 0.30, moving 15 cm toward the gap gave 0.45, opening the door gave 0.60 and shutting it gave 0.45. The opposite side gave 0.125. An open M2HB ring with intact side glass gave 0.30. All of these paths stayed muffled. No additional traces, voice streams, controls or radio changes.

**Predictability.** In Workbench the seven profile settings were applied at 16 head separations per scene, from roughly 0.9 to 13.5 m with 15 cm forward offset. The fixture used the production distance and geometry functions with the default near distances rounded to centimetres. In all 560 settings, stepping up the volume or moving closer never reduced the selected step. At each point a shot-out pane helped or matched intact glass. An open door helped or matched the missing pane. The 14 drivers also ran 72 bearings at 2, 3, 5 and 8 m with the Normal profile. Of 4,032 samples, all 864 around the closed BTR, LAV and BRDM gave zero. All eleven other drivers had a nonzero path at every sampled bearing through 5 m. The 14,976 marker reads were exact.

**Reforger rooms.** The installed `Character_Occlusion.sig` drives the direct shader’s filter. In MpTest, the native `SoundWorld.CalculateInterirorAt` sampled 50 positions around a stock FarmHouse_E_1L01 at 1.65 m. We passed three interior samples and one yard sample to private tone versions of the direct graph with the same outdoor listener. Across room sizes 49.37, 261.85 and 581.83, the 450 Hz event meter retained 93–98% of the yard reading and 4 kHz retained 20–22%. The revised glass setting raised the 450 Hz meter by 8.1–8.3 dB over the earlier 0.03 setting. This demonstrates filtering in the audio graph. It does not measure spoken words, final-device levels or the behavior of every wall or doorway. Keep the native room response.

**Dedicated retest after tuning.** Repeated the isolated EmptyArland calculation below with the revised glass, canvas, gun ring and post settings. Each update sampled 65 bodies, including 49 occupants. The 261 warm parked updates averaged 1.25 ms with 2 ms p95 and 3 ms maximum. The 260 moving updates averaged 2.81 ms with 5 ms p95, 6 ms p99 and 7 ms maximum. Ten moving vehicles and 110 door changes completed. Five BTR opening and closing cycles still gave filtered speech and then silence. Available memory reached 1,606 MiB. This headless fixture calls the listener explicitly. Real clients normally do the work.

#### Two-client and load tests before the gameplay pass

**Openings and voice effort.** The dedicated server changed the driver's front-left Window hit zone to zero health, leaving the rest of the Humvee intact. Both clients saw 0.03 through ordinary glass at roughly 2.3 m. Selecting Yell outside brought the driver’s setting to 0.08. At 5 m, Normal was silent and Yell gave 0.03. At 11 m neither carried. The broken pane, open door and reclosed door gave 0.45 → 0.60 → 0.45. The opposite side of the open vehicle gave 0.08. The armed Humvee with an open gun ring gave 0.125. All of these audible cabin paths selected the muffled marker. The sealed BTR-70 stayed silent through Yell. These values are direct gain settings before the native soundscape.

**Geometry regression.** A 14-driver Workbench run exercised 72 bearings at 2 m and ear height with Normal, 5 m and a lower source with Yell, then 8 m at ear height with Normal. All 648 positions around the closed LAV-25, BTR-70 and BRDM-2 drivers yielded zero. Ordinary side glass passed weak speech without opening a path through armored glass. The open M2HB station needed two air segments, from the driver to the station and through the roof. The 14,976 native marker reads returned the exact payload. The 46 MHz control still measured 8.7, 67.1 and 67.1 dB on the shut M1025, LAV and BTR respectively.

**Low doors.** The first survey missed both BTR-70 side doors. None of the driver’s eight horizontal rays or the overhead ray cleared the hull. A vertical sweep at both entry points found a lower opening accessible from a cargo seat. With a door open, an entry point lifted 0.7 m had clear air to the nearby passenger and the passenger position to the driver. Both routes failed when shut. With the new check, opening the left door brought the driver’s setting to 0.08 for a nearby voice on the left. It stayed at zero on the right. Both sides worked with both doors open. Shutting the left kept only the right. Shutting both restored zero. Three extra 70-path Workbench repeats over 14 vehicles with independent caches and selected doors open took 1.49 ms on average, 3 ms at p95 and 4 ms maximum across 177 warm passes. The three cold passes took 6, 6 and 8 ms. This is an isolated geometry check.

**Same-faction crew on Arland.** A fresh two-client session used a child of EmptyArland, with both US characters’ seat names checked on the server and both endpoints’ vehicle state checked on the clients. The M1025 driver and front passenger each saw 1 → 0.60 → 1 across stopped, 650 RPM idle and stopped. The intercom receive probe on each real vehicle dial kept its allowed, unmuted row with the same direct setting. In the armed Humvee the driver and occupied M2HB station each measured a filtered 0.125. The intact glass, broken pane, open door, opposite side, reclosed door and nearby shout all reproduced the earlier MpTest results. The exposed gunner and a bystander each received an unfiltered direct setting. From the same open side door of a BTR-70 a nearby talker reached the driver at 0.08 and the near left cargo seat at 0.125. The driver's return gave 0.05 and the cargo seat's 0.125. At the opposite plate the driver and bystander each got zero. The driver’s hatch gave 0.125 both ways. Closing the door or hatch restored zero.

**Dedicated performance.** One local diagnostic server and two local diagnostic clients, limited to 30 and 60 FPS respectively, ran with the standard ten-second recorder. One client sat in a Humvee. The other stood outside. A private fixture bound 64 more replicated character bodies to the two local direct mixers, with 48 in twelve vehicles and 16 on foot. It ran the production sampling and marker paths with 65 sources per listener. The server still had two network peers. This exercises geometry, markers and recording with no microphone, extra player connections or added radio traffic.

The 1080p run alternated distance-only and acoustic phases, 60 seconds each. Each fleet condition has two matched comparisons, one in each order. For motion, ten vehicles rolled 1.35–1.46 m back and forth. Eight vehicle doors and the listener’s door cycled every three seconds. Totals use both listeners. Whole-pass elapsed time has millisecond resolution. Exclude the first four seconds per phase for the distribution. For FPS and amortized cost include only complete report intervals clear of transitions.

| Scene | Direct update count | Mean / p95 / p99 / peak (ms) | Direct ms per rendered frame | Host / listener FPS |
| --- | ---: | ---: | ---: | ---: |
| Two players, distance | 1,344 | 0.025 / 0 / 1 / 1 | 0.005 | 30.00 / 60.00 |
| Two players, acoustics | 1,345 | 0.076 / 1 / 1 / 1 | 0.015 | 30.00 / 60.00 |
| Parked fleet, distance | 2,683 | 0.161 / 1 / 1 / 2 | 0.033 | 29.98 / 59.66 |
| Parked fleet, acoustics | 2,685 | 0.877 / 2 / 2 / 11 | 0.176 | 29.85 / 59.81 |
| Moving fleet, distance | 2,687 | 0.156 / 1 / 1 / 1 | 0.032 | 29.93 / 59.88 |
| Moving fleet, acoustics | 2,687 | 1.407 / 3 / 4 / 11 | 0.277 | 30.00 / 60.00 |

**Spikes and memory.** Two of the 5,372 fleet updates with acoustics exceeded 8 ms. Both took 11 ms on the outside listener. The maximum-mix frames in those intervals took 23 and 28 ms. Some frames took at least 50 ms in both modes. Slider never reached a quarter of one of those slow listener frames. The host’s worst parked acoustic frame was 136 ms with no measured radio work. Joining peaked at 571 ms. The server held about 992–994 MiB private memory across the matched fleet phases. Neither listener’s private memory grew across those phases. Windows available memory fell to 234 MiB during a third parked pair. Testing stopped there and both phases of that pair are excluded from the comparisons. A separate Everon attempt exhausted available memory during preload before both peers joined. These tests cannot rule out contention, the cost of actual voice packets or full-population load on a live terrain.

**Performance changes.** Check the listener first, skip an unnecessary third fan ray after two hits and stagger rechecks during door travel. In shorter 960 × 540 sessions the parked mean fell from 68 to 34 traces per update. During simultaneous door swings it fell from 170 to 112. The 1080p run measured 35 parked and 115 moving. That run preceded the low side-door fallback. Its two BTRs stayed closed.

**Arland follow-up on the low-door revision.** A private test under EmptyArland placed 65 real character sources on terrain, including 49 occupants. A headless dedicated fixture explicitly sampled the production listener calculation from an outside character. That calculation normally runs on the client. The test excluded rendering, live clients, audio, transport, marker application and the normal player roster. Ten vehicles moved and eleven doors cycled together. After a four-second guard per 30-second phase, the 261 parked passes averaged 1.22 ms with 2 ms p95 and 4 ms maximum. The 260 moving passes averaged 2.37 ms with 4 ms p95 and 6 ms maximum. All five BTR-70 door cycles gave a positive filtered driver voice when open and zero when shut. This checks the geometry under load separately from server frame time. Available Windows memory stayed above 3,160 MiB across 13 sampled checks. Exclude a preliminary run with a duplicate weather manager and a repeat interrupted by another multiplayer test. The latter recorded one 148 ms wall-clock update and an out-of-memory report with 359 MB free.

**Two clients on Arland.** On `64bbee1` both diagnostic clients at 960 × 540 saw the same 64 extra bodies, 48 seated, plus the other player. Ten vehicles travelled 1.45–1.71 m and eleven doors cycled every three seconds. Per 720 warmed updates the parked mean / p95 / peak was 0.97 / 2 / 4 ms and the moving result was 1.52 / 3 / 5 ms. This averaged 0.19 and 0.31 ms per rendered frame respectively. Host FPS was 29.90 and 30.00. Listener FPS was 59.95 and 60.00. All 78 reports over 40 host windows matched and none were rejected. No slow frame attributed a quarter of its time to Slider. One network reading outside the compared phases reported 2.7% loss. A concurrent process overlapped part of the moving phase. Treat this as corroboration on a shared machine.

**Streaming.** At 2,477 m on Arland both clients lost the remote character, mixer entry and direct indicator. All three returned after the players came back together. A powered 32 MHz radio remained eligible at both distances. Simulating a receive callback without speech did not light the radio indicator. This checks body cleanup and route eligibility only. Repeat with an actual transmission.

**Recorder.** The 1080p run produced 91 host intervals and 180 matching pairs of direct and radio listener reports. All joined by session, second, player and elapsed time. The 38 prior measurements matched local copies. The profile and session archives agreed. In a separate capacity check, 22 real reports plus 803 in-process copies went through the host recorder. Five 128-row batches took 1–2 ms to assemble and 2–3 ms to flush including both destinations. Exactly three deliberate bad inputs were rejected for size, duplicate timing and overflow. One valid legacy report contributed only a radio row. This tests recorder cost independently of networking. See [collecting the files](RADIO-PROPAGATION.md#live-server-benchmark).

**Listening and routing.** Before the gameplay pass both diagnostic clients on the dedicated server agreed on 0.03 through intact glass, 1 with the feature disabled, 0.03 after restoration and 0.60 through the open door. A listener's individual mute hid the incoming row and restoring it brought back the voice. The LAV-25 gave 0 → 0.125 → 1 → 0.125 → 0 across hatch and turnout changes. The real exterior handset and a simulated receive callback passed wired checks in both directions behind shut armor. The direct row stayed hidden. The cable stretch, whisper, distant Yell, spectator and living-state checks ran again. Local diagnostic sessions raised BI backend identity errors at join. The measured clients logged no script or audio errors. In mixed-faction sessions the second player could fail to enter an occupied vehicle despite a successful seat request. Only results with confirmed seat occupancy count.

#### First prototype, superseded measurements

The following checks describe the first prototype and explain the graph and scheduling decisions. The later glass, door, roof and timing results above supersede the original values.

**Two clients.** One local diagnostic dedicated server, two confirmed peers, 30 observations per peer and 302 assertions. M1025 driver and bystander agreed on shut → open → opposite side → shut at direct settings 0 → 1 → 0.08 → 0. An opt-out replicated to both peers restored 1 through the shut door. Muting the individual listener setting and restoring it respected the direct indicator and recovered the muffled path. A real engine start and stop gave 1 → 0.60 → 1 between the two front seats. At 5 m a speaker turning towards the listener gave 0.45 → 1. Whisper dropped out at 4 m. At 74 m Normal was silent and Yell selected 0.03. This checks the receiving client's decision wherever a packet arrives.

An early LAV run disagreed on turnout because the proxy could still report a seated occupant. After checking the open hatch and exposed head, both peers agreed on seated and raised states. The production exterior action connected both endpoints. A simulated receive call on each real dial passed intercom checks on logical channel 1 (710000 kHz) while both direct levels stayed zero. Moving off the cable released the exterior endpoint. A living speaker reached the spectator. The reverse direct row stayed hidden. Returning to living state reinstated the hull penalty. The server logged the local diagnostic session's BI backend identity exceptions at connection. Neither client logged a script or audio error during the measured run.

**Seat geometry.** Workbench used 13 real drivers, including wheeled armor, soft tops, open jeeps, a truck, two helicopters and an ambulance. For each seat, test 72 azimuths at 5° intervals. The four initial rings used (distance m, height above vehicle origin m, profile radius m) of (8, 1.65, 40), (5, 1.02, 100), (8, 0.45, 100) and (9, 2.30, 100). All 1,440 probes around the five sealed drivers returned zero. Repeat at (5, 1.65, 40) after opening available doors or hatches. The M1025 and covered M998 each had nine clear directions on the driver's side. The open LAV hatch exposed no clear horizontal direction from the seated position. Separate overhead and turned-out probes passed. At 46 MHz the radio solver still returned about 8.7 dB and 67.1 dB for the closed M1025 and LAV respectively, zero with the tested openings, and the original loss after closure. The covered M998 passed radio while muffling direct speech.

**Graph.** Three runs used 44 readings apiece. In private copies of the graph, a fixed tone replaced the microphone and an audio variable measured the event. The muffled/clear meter ratio ranged from 0.95 to 1.01 at 450 Hz and 0.32 to 0.38 at 4 kHz. Zero gain stayed silent. The dedicated gate fixture isolated the existing radio processing. Its radio and the raw return controls stayed within 3% when toggling the direct bit. A low-bit fixture distinguished all five control pairs. These readings show filter selection and isolation. Calibrated sound pressure levels and final-device output remain unmeasured. Script float tests covered 6,461,898 combinations and native character signals returned all 14,976 sampled marker values exactly.

**Cost.** Five runs, each with 60 simulated 75 ms passes, repeated the 13 driver geometries four times with independent caches and one exterior listener. System tick timing in milliseconds covered the path calculation only. Across 295 passes excluding the first of each run, staggering the routine refresh and ignoring permanent fake doors changed median / p95 / maximum from 1 / 6 / 13 to 1 / 4 / 8 ms. The first pass can still be expensive, up to 11 ms in the final set. These 52 paths exercise local geometry. Full-server performance remains open. After the scheduling change Workbench repeated all 4,680 directional probes with matching outcomes, including the open UH-1H at full rotor speed. Actual pairs, engine spin-down, hatch state, the 46 MHz comparison and tone controls were checked again. The multiplayer run preceded this scheduling change.

**Open.** A missing-body fixture admitted a powered 32 MHz dial while rejecting a mismatched dial, a vanished radio and direct speech. An additional 13 km multiplayer run did not launch. Recheck streaming out and back, live speech on both routes through a door transition, active Babel, spectator handoff, modded collision and cost in a moving convoy. The private editor reported zero output volume. Loopback yielded only the noise floor. Live intelligibility still requires a listening test.

## RT-1523F device prototype

28 December 2026. Isolated PC Workbench project, [controls and equipment](RT1523.md). Re-run these cases after changing the radio scripts, skeleton, input mappings or vehicle registration. The named evidence files stay outside the addon.

| Check | Result and scope |
| --- | --- |
| Control state | `RT31KeysCheck` passed 139,521 assertions, including channel grid enumeration, memory, offsets, menus, entry, long press, standby, deletion timers and idle status. These are state assertions, not individual manual play sessions. |
| Driver and exterior | `J-RackView.json` records native action selection, use, exit, a closed versus open door, a lit screen while leaning back and release on departure. All 16 keys, the selector and both switches were reachable. The in-engine input check used action values. Human sensitivity preferences remain open. |
| Camera path | `J-CameraMotion.json` records elapsed ms, horizontal and vertical offsets in thousandths of viewport height, tenths of a degree of vertical FOV, distance to the plate in mm and local view state. For the same M1025 driver approach the projected panel centre moved a cumulative 85.57% of screen height before tracking and 7.56% after. Passenger entry stayed between its starting offset and the centre. The open-door check moved continuously from 1.82 m to 0.21 m. |
| Picking | All 482 sampled selector vertices hit at each of nine stops. Both switch states used the same moving 139-point surface as the highlight. In `J-Antenna.json`, biasing samples toward the base sometimes moved them outside a bend. Sampling directly on the short whip, long whip and empty socket produced 13,785 hits and 52 correctly occluded points out of 13,837 on-screen samples. A separate 380 checks exercised 38 FR50, PRC-148, PRC-152 and PRC-343 surfaces from front and side angles and checked highlight creation. |
| Storage | `I-storage.json` covers the six named bags, supported Humvees, unsupported ambulance, occupancy and item identity. Check modded bags against their own limits. |
| Two clients, dedicated | `I-MP-Fixed3.json` passed 55 checks on the invisible installation. `I-MP-Range5.json` passed 99 for direct cargo. `I-MP-MotionD.json` passed 100 for the carrier route. A second crew member saw 46325, a nearby player outside saw the same physical page without control access, and moving away released the local glass. No panel menu was opened. An offline base-game identity lookup raised an exception at join. The checks completed. No voice quality claim follows from these tests. |
| Native assets | `TestI-native.json` confirms five decreasing levels on ten meshes, 26 retained identifiers, 5.43 MiB of XOB and 27.52 MiB of EDDS on disk. Imported geometry checks found no flat faces, collapsed UV triangles or opposing vertex normals. Distance views were inspected at about 0.5, 3, 8, 15 and 30 metres. The engine selects levels dynamically. No fixed distance is implied. |

### Field retransmission

**28–29 December 2026 · private SliderDistance and RF33Net worlds.** See [site setup, source manuals and limits](RADIO-RETRANSMISSION.md). Only the two authored station examples enable this feature. No test scenario or automatic test runs with the addon.

**Native control.** In an isolated SliderDistance session, we sent silent messages on 46 MHz with a listener 35 m from the sender, a station at 75 m and receivers at 150 m tuned to 46 and 58 MHz. With native ranges set to 100 m, an ordinary intermediate radio failed to extend delivery. A relay transceiver delivered the original 46 MHz message once at the far receiver, including when it was allowed to accept any input frequency. The 58 MHz receiver saw no translated message. Reducing the sender's range to 77 m still gave 0.4375 on the final 75 m leg. The engine determines delivery. Use separate receiver calculations for the quality of the recovered signal. Power, network, native tuning and range controls matter. Explicitly check mute as a muted destination can still receive a script message.

**Receiver and terrain.** Workbench passed 53,854 numeric checks covering noise composition, equipment, spacing and related gates. Two independent 10 dB SINAD stages yielded 7.40363 dB. Three 19 × 19 grids on Eden kept 501 dry endpoint pairs after water and distance exclusions. Compare a 1.5 m PRC-68 path at 46 MHz with the same endpoints via two PRC-77s and RC-292s, 46 MHz in and 58 MHz out. One grid moves the receiver, one varies both ends and one moves the source. A nonzero solved quality counts as open. These counts depend on this site, power, antenna height, siting and frequencies. They do not estimate island-wide coverage or intelligibility.

| Grid | Relay only | Direct only | Both | Neither | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Receiver moves | 41 | 0 | 18 | 132 | 191 |
| Both move | 13 | 13 | 15 | 78 | 119 |
| Source moves | 28 | 0 | 17 | 146 | 191 |
| Total | 82 | 13 | 50 | 356 | 501 |

No forwarded quality exceeded the weaker leg. Seven paths had output quality above 0.99 yet recovered quality below 0.60. Preserve the direct channel independently. The three unpaced batches took 75, 57 and 91 ms including CSV generation. This is a solver exercise and cannot predict a player's frame rate.

**Physical and network checks.** A solo field station accepted two separate portable cables, rejected reuse, indicated both directions and released one end on mast loss while retaining the other. Damage to either cabinet stopped the site. A loose loudspeaker assigned a bystander at 0.43 m, removed them at 64 m and admitted them again on return.

**Two clients, private server.** The final RF33Net sequence passed 72 checks. Six native messages arrived once each on the private receiver and each owner confirmed the destination dial, caller filter, site origin, field result and background-effects route. Two probes went through a dropped speaker. Leaving earshot closed that route, returning reopened it, and retuning the speaker closed it. The public proxy never became a selectable transmitter. Tests covered A to B, B to A, held-direction priority, re-keying, expiry, power, in-range and distant controls, retuning, a late listener, incompatible modes, cable transfer, mast destruction and a second idle station. A 14.29 dB lead won the same-channel contest. Giving that stronger carrier a different game network buried the authorized call without forwarding the rival. This is one geometry and one power difference.

One earlier check asked the client for the A-only state while deleting A in the same server step. The client legitimately saw neither cable. The final test acknowledges each intermediate state before deletion. Two other runs ended early under concurrent memory pressure. The completed private run used native script messages and locally invoked the normal receive callback. It did not send microphone audio. The isolated host also logged BI backend configuration errors and the clients a zero resource GUID at world load. No relay script exception, return duplication or replication failure appeared in the completed run.

**Mixed field equipment.** A separate combined Workbench build used two 5 W single-channel RT-1523F profiles, the COM201B tripod on A and the OE-254/GRC mast on B. In both directions the receiver used its own antenna. A to B measured 0.94 m in and 9.50 m out. B to A reversed the two references. The hardware codes represented 0.5 and 1.9 dB installed losses, the latter rounded from 1.85 dB. The station linked at 46/58 MHz and rejected 46/47 MHz at this separation. Both endpoints retained 25 kHz steps, 30.000–87.975 MHz. A remote operator could not unplug a cable. At the controls, unplugging B while keyed ended the call. The optional art prefabs required enabled damage components. With that change, destroying either aerial left the other connected and destroying the cabinet released both. The supplied PRC-77 examples work without this optional package.

**Budget.** The six complete server intervals of the 72-check PRC-77 run covered 60.02 s and 1,780 frames. They recorded 112 site steps, 96 input measurements, 23 audience probes and ten return admissions. The station used 27 ms cumulatively within 34 ms of dispatch. Peak total radio work was 2 ms in one frame, with zero slow radio frames or queue drops. The counters use a millisecond clock. The `site_ms` column is part of `dispatch_ms`. Never add it twice. These measurements cover a private two-client route check on an empty world. Re-run on a populated host with multiple sites, muted and unauthorized recipients, a new listener during a held call, and real VoN under packet loss. Verify the first syllable, no wrong-frequency speech, held-call retuning, automatic cleanup and loss beyond the original native media envelope.

**Mixed site with two clients.** The 24-stage field case passed all 37 checks. Four silent native messages reached exactly one private receiver apiece. Both client owners verified the selected radio, output direction and origin, including two passes by a dropped speaker. Five requested cable snapshots matched the identities of the streamed endpoints. Destroying the COM201B while keyed closed the route and left the OE-254 attached. The server recorded 36 steps, 35 path measurements, nine probes and four return admissions in two complete V7 intervals (20.026 s, 582 frames). Site work took 16 ms inside 17 ms of dispatch. The peak was 11 ms in the first interval and 1 ms in the second. Neither interval had a queue drop.

**First use.** Across nine development runs with both clients present, the first interval with site activity had a median per-frame peak of 2 ms of measured radio work and a maximum of 11 ms. The following 23 intervals had a median peak of 1 ms and a maximum of 2 ms. There were slow frames. The worst frame of the mixed test took 461 ms with 0 ms charged to measured radio work. No frame met the benchmark's slow-radio criterion (at least 50 ms, at least one quarter charged to radio work). These runs used evolving fixtures on one PC.

Two fresh, instrumented mixed runs each passed the same 37 checks. Both recorded 1 ms on the first step, all of it within the listener creation timer. The path and selection timers each read 0 ms on that step. These are inclusive millisecond clocks, so zero can still include sub-millisecond work. No later step reached 2 ms in either trace. The initial 11 ms did not recur and its cause remains open. Measure cold fan-out with many live listeners before adjusting scheduling or RF detail.

**Compatibility.** Applying the combined handset and relay diff to a clean copy of `de6e7c7` verified 39 file digests. The isolated solo build compiled, passed all 53,854 receiver checks again and loaded both US station variants. The unplugged station stayed unavailable. The wired pair rejected 46/47 MHz and recovered after retuning and a power cycle. No script errors appeared during Play. An engine `BlockListApi` instance was reported at editor shutdown. The diagnostic clients logged a zero resource GUID when loading the test world, before the station spawned. The native script messages and explicit receive callbacks do not establish actual microphone playback.

### Handset receiver gates

**28 December 2026 · SliderDistance · Workbench solo.** Sweep the PRC-148 and PRC-152 squelch settings 0–7 at fixed received powers. Check voice, hardware reports and the return used by radio background sounds. Test monitor against weak digital reception and stop/restart the receiver while a hardware inhibit is set. At +2.5 dB relative to the normal threshold, setting 7 formerly silenced speech while the sound return stayed at 0.723 and the meter still read +2.5 dB. The adjusted margin is −5.5 dB and both returns close. Of 1,087 checks, 375 failed on the original build and zero failed after the change. Default setting 3 passed on both. This tests decisions at solved link powers. It does not measure live audio, CPU cost or real keypad calibration.

### Installed gains and the live power budget

**28 December 2026 · SliderDistance · Workbench solo.** The question was whether two radios with the same radiated power, directivity and geometry produce the same dry received level. The [model contract](ANTENNA-PATTERNS.md#model-contract) assigns antenna gain to the hardware and surface loss to the path. The old reference pair had contributed equal and opposite terms. Revision `89d24e3` removes both from the live calculation. The [distance readout and V16 convention](RADIO-PROPAGATION.md#distance) remain compatible. Tests checked the internal terms and readout. They did not write a V16 capture.

**Power accounting.** Run 432 fixed links at four sites, 100 / 550 / 1,800 m spacing, transmitter heights 0.7 / 1.5 / 2.6 / 5 / 80 / 600 m and frequencies 30 / 38 / 46 / 54 / 68 / 76 MHz. Receiver height was 1.5 m over the first two distances and 10 m at 1,800 m. Each build passed 5,184 checks. These covered 1 mW through 1,000,000 mW and −40 through +10 dBi as arithmetic controls. Tenfold power added 10 dB. A 10 dB transmit gain increase offset a tenfold power reduction. Opposite terminal gains cancelled. Swapping the electronics while holding the RF inputs fixed preserved the dry power, without new terrain reads. A synthetic reflected field also agreed with the separate scattering equation. The largest analytic error on the combined build was below 0.000016 dB. The readout omits small steps and differed from the unrounded total by up to 0.344 dB.

**Regression.** Compare `1bc3039` with the isolated change. The recorded link, 585 mounted-path, 3,072 synthetic and 2,711 archive results differed by at most 0.0001 dB at export precision. Clearance decisions were unchanged. On the combined branch the 432-link export and stock inventory matched the isolated change byte for byte. All 20,420 geometry checks and 24 aircraft pairs passed again. Eight detached stock portables passed 128 dial and pattern checks. A temporary table on each test object exercised the same interference lookup after an antenna change, laying the whip flat and restoring the issued fit. No extra equipment or new portable pattern ships.

**Independent check.** Test a different quantity on the 5,783 saved profiles. On each terrain chord minimize the vertical gap in metres to the knife-edge clearance boundary, without using the solver's critical point or the measured field strengths. With fractional distance `u`, linear gap slope `m` per unit fraction and `s = 0.78 × sqrt(wavelength × distance / 2)`, the minimum of `gap(u) − s × sqrt(u × (1−u))` is at `(1 − m / sqrt(m² + s²)) / 2`, clamped to the chord. The sign agreed with the Workbench clearance classification on all 3,072 synthetic and 2,711 archive paths. Reversing each profile or shifting the reference elevation by 512 m left the independent decisions unchanged. Multiplying the individual power factors in watts on the 432 exported control links reproduced the logged dBm within 0.00011 dB. These checks validate the calculations on the sampled terrain. They cannot establish the absolute strength of a real installation.

**Combined receiver timing.** Repeat the [scheduled receiver test](#installed-antennas-and-clearance) on the combined branch. Exclude an earlier interrupted repeat where the test handset became unavailable. The complete run alternated the two arms four times per case, 48 runs of 640 steps each. Each entry is the median elapsed script time per 25 ms receiver update, in milliseconds. Compare the two columns within a row. Differences between Workbench sessions can include other machine load.

| Active links and motion | Generic whip | Directional table |
| --- | ---: | ---: |
| 1 fast | 0.040 | 0.037 |
| 8 fast | 0.166 | 0.180 |
| 16 fast | 0.303 | 0.347 |
| 48 fast | 0.696 | 0.738 |
| 48 stationary | 0.259 | 0.261 |
| 48 near ground, 4 m/s | 0.463 | 0.477 |

No links went missing after warmup. The largest recorded step was 2 ms on a 1 ms clock. At most three surveys ran per step. The oldest survey reached 675 ms while positions continued to advance. These numbers exclude player traffic, audio decoding, the mixer and rendering.

**Fresh reflection check.** In a separate 33,280-step replay, the scheduler protected the regular rotation on 488 expired priority requests. Seventy got a regular survey on that step. For the remaining 418, recompute only the reflection at the same predicted point. The strongest signal changed 23 times and eight of those comparisons had positive modeled clarity on at least one side. The largest new lead was under 0.312 dB, below the 2 dB hold. There were zero raw squelch reversals. One comparison crossed the buried-speech cutoff in the seven-link flypast with the generic whip. The maximum absolute clarity change was 0.034 on the 0–1 scale. This bounds the observed approximation in these cases. Audibility in real multiplayer traffic remains open.

### Installed antennas and clearance

**28 December 2026 · SliderDistance · Workbench solo.** [Model, source data, mount coordinates and limitations](ANTENNA-PATTERNS.md#model-contract). The implementation uses geometry and installed antenna data. The altitude-dependent and archive-specific candidates below were excluded. The two Workbench runs used a shared development checkout first, then a separate copy of radio revision `1bc3039` without the parallel uncommitted phone and handheld edits. Tests stayed outside the addon.

**Hardware.** Spawn and remove 39 catalog entries. Thirty vehicles included two unequipped cargo controls. A roof accessory was the third negative control. The other 28 vehicles provided 31 sets and 36 dials. Eight portable variants provided 16 more. Check 30, 32, 44, 46, 54, 68 and 76 MHz against an independent calculation. Of 364 probes, 225 were in the respective dial bands. No changes in the stock readback of power, tune or scalar gain. Maximum numerical gain error was below 0.000007 dB. This establishes consistency with the model. Absolute field strength remains open.

- At 83° yaw, 12° pitch and 29° roll, 13 vehicle variants used surveyed feed offsets. The 15 unresolved variants kept the upright height convention. Compare local coordinates and point velocity with `v_cm + ω × r`. Errors were below 0.46 mm and 0.000044 m/s. Cached and fresh positions matched. The maximum added tangent speed in this artificial turn was 4.45 m/s.
- At 46 MHz, compare previous height, revised height at the origin, then the complete local offset against a standing PRC-68. Three sites × five radii (100–4,000 m) × eight bearings × nine placements. Skip off-map points and endpoints below the one-metre dry-ground margin. For the 585 retained paths, median height-only change was −0.71 dB on the BRDM-2, +1.03 dB on M923A1 command and +0.54 dB on Ural command. Absolute combined change exceeded 1 dB on 63 paths, with P95 1.35 and maximum 2.83 dB. Raising the assumed 3.2 m dipole reference another 1.5 m added a median 1.05–1.14 dB by installation. That hypothetical offset is excluded.
- Hold power at 10 W, electronics and geometry identical. Change only the blade versus whip at 38, 46 and 54 MHz, over land and sea at 20, 80, 150 and 300 m. Across 24 pairs the 46 MHz difference was 7.4629 dB. Forward, reversed and rival comparisons agreed within 0.000006 dB, without new terrain reads or a change in reflection. No flight-attitude loss was added.
- Re-read the [M998 proxy plot](https://www.comrod.com/wp-content/uploads/VHF30512DB-HG.pdf#page=2) on all 181 channels from 32 to 68 MHz. Mean absolute difference from the existing curve was 0.304 dB, maximum 1.002 dB. The [signed rack pattern](ANTENNA-PATTERNS.md#applying-a-published-pattern) used both sides of the published plots. Against the digitized curves at 1° steps, absolute error including upper clipping had P95 0.16 / 0.16 / 0.91 dB at 30 / 60 / 88 MHz. This checks interpolation at the source frequencies. The 88 MHz row anchors the high end above the tested dial band. No hardware-specific accuracy is inferred between curves.

**Reciprocity and reuse.** 20,420 checks passed. These include 7,489 validation and paired geometry checks (600 reversed shapes), 1,728 desired/rival checks (192 warmed cache hits), 7,783 checks over 181 channels and 3,420 independent complex hillside launch checks. Reversal changed the ground return by at most 0.000005 dB. Cached rival differences stayed below 0.000007 dB with either orientation at each end. Invalid tables fall back to the analytic pattern. A test caught fractional frequency weights discarded by an integer comparison. Using the fractional remainder restored interpolation. The hardware and path panels showed the chosen pattern, dBi and the fractional clearance point. Both panels were closed after inspection.

**Elevated path geometry.** In a profile of `n` intervals, the local clearance divided by the first Fresnel radius is proportional to `g(x)/sqrt(x(n−x))`. On a positive linear gap, extrapolate the chord to the two ends as `a` and `b`. Its interior minimum occurs at `x = n a / (a+b)`, with squared score `4ab/n²`. Check only candidates inside that chord. After checking the end vertices, the endpoint terms of `g² − best × x(n−x)` are nonnegative. A nonnegative cross coefficient excludes any lower result. This prunes candidates during the original scan. A preliminary four-chord shortcut missed a near tie and was removed. The result is exact on the positive piecewise-linear profile, subject to floating-point error. It cannot invent obstacles between world samples. Blocked ridges retain the multi-edge solver. The smooth reference uses the same continuous minimum.

- On flat ground, 1.5 to 600 m over 2.2 km at 46 MHz puts the tightest gap 5.49 m from the low end. The old 64/128-interval results were 0.731 / 0.586 first-zone radii. Both now give 0.501. This corrects classification without a range or altitude switch. With curvature disabled, 800 pairs at 64 and 128 intervals disagreed on 14 clearance decisions before and zero afterward. Maximum loss difference fell from 3.41 dB to zero at reported precision.
- Offline, 10,800 flat controls and 24,000 varied profiles included 8,000 near ties. No reversal or clear-flag disagreement. Maximum error on 17,104 positive profiles was 0.000060 first-zone radii. Separately, 3,072 profiles run inside Workbench agreed with an independent chord calculation on every clear flag. P95 error was 0.0000022 radii, peak 0.000043. Maximum forward/reverse loss difference was 0.00010 dB.
- On 2,711 archived profiles, one of 966 positive-clearance paths changed its clear flag and the maximum absolute change was 2.62 dB. Among 1,745 obstructed paths no flag changed and the maximum change was 0.0049 dB from the smooth reference. Workbench agreed with the offline implementation within 0.00075 dB. The two sessions produced identical profile, stock and dry-site files.

**Why there is no elevated-path bonus.** [NTIA ITM](https://github.com/NTIA/itm/blob/master/src/LineOfSightLoss.cpp) provided a comparison for clear paths and diffraction. Adding its complete line-of-sight term would count ground interaction again. An exploratory screen of 25 variants improved mean absolute error on 111 [Virginia paths](https://its.ntia.gov/publications/download/91-282.pdf#page=11) from 10.10 to 8.63 dB, but moved seven profiles by more than 6 dB and one by 13.63 dB across the evaluation. It did not establish a general rule. A subsequent geometry-only trial weighted terrain exposure by the clear-zone area and the two terminal height fractions. Its equations were written down before opening the comparison groups. It improved the original subset from 10.10 to 9.97 dB and **worsened all four** further checks. Both candidates were dropped. The exploratory screen used its own reference reconstruction. Only compare runs with the same reconstruction. The [original ITM table](ANTENNA-PATTERNS.md#where-longleyrice-helps) used an earlier one.

| Further comparison, mean absolute error | Profiles | Existing ground term | Rejected trial |
| --- | ---: | ---: | ---: |
| BBC1A | 652 | 5.563 dB | 5.584 dB |
| BBC2A | 1,018 | 5.734 dB | 5.738 dB |
| DE2B | 1,104 | 14.622 dB | 14.626 dB |
| US3A | 189 | 18.683 dB | 18.799 dB |

The first three groups cover 20–40 km. US3A covers 1–40 km. These [ITU study datasets](https://www.itu.int/en/ITU-R/study-groups/rsg3/Pages/dtbank-vhf-uhf.aspx) include broadcast sites, higher frequencies and reconstructed terrain. US3A reused terrain data. Their value is in testing transfer. They do not establish tactical range, aircraft bank loss or an absolute gain correction.

**Cost.** Five alternating batches per timer, 1 ms clock resolution, no per-frame prints. In the isolated build, 48,000 path solves per arm on a 128-interval grid yielded median paired increases of 3.02 µs open and 1.46 µs obstructed relative to the old solver. The earlier mixed checkout measured +4.27 / +2.88 µs. Terrain reads were unchanged. Reusing a moving specular fit took median 1.48 / 2.65 / 3.34 µs with zero / one / two tabulated ends, 115,200 updates per arm. Reusing a stationary pair cost 0.14 µs. These are elapsed Script Tools batches in one editor, excluding network and mixer costs.

**Scheduled receiver load.** One Workbench listener at 32 MHz. Synthetic 5 W rack transmitters had the same nominal height, scalar gain and reports every 500 ms. Compare generic 3 m whip with the 3.2 m directional profile, alternating order over four repeats in each session. Each run advances 640 controls at 25 ms with the real sampler, motion, ray priority, carrier selection and interference. The 70 m/s run moves the test racks radially outward at an elevation 150 m above the initial receiver origin. A four-second reset deliberately stresses prediction. It does not represent installed aircraft hardware. Values are medians of each run's mean elapsed **ms per receiver update**, rounded. Differences within run-to-run variation do not demonstrate an improvement.

| Active links and motion | Development, generic | Development, directional | Isolated, generic | Isolated, directional |
| --- | ---: | ---: | ---: | ---: |
| 1 fast | 0.027 | 0.039 | 0.027 | 0.033 |
| 8 fast | 0.153 | 0.164 | 0.146 | 0.159 |
| 16 fast | 0.274 | 0.300 | 0.284 | 0.298 |
| 48 fast | 0.641 | 0.665 | 0.617 | 0.663 |
| 48 stationary | 0.233 | 0.230 | 0.227 | 0.227 |
| 48 near ground, 4 m/s | 0.434 | 0.418 | 0.417 | 0.413 |

All 96 runs preserved the refresh budget and correct pattern selection. All links acquired by step nine and none were missing after warmup. Fast 48-link runs used at most three ordinary refreshes per step, including priority. The oldest survey reached 700 ms with motion estimated between measurements. The largest individual recorded step across the runs was 2 ms on the coarse timer. This is a partial CPU benchmark. There were no voice streams, network delivery, real player contention or FPS measurements.

**What expired checks mean.** A separate 33,280-control replay used 1–11, 16 and 48 competing sources on two trajectories, including a continuous flypast. All 480 expired priority requests followed the rule against taking consecutive single turns from ordinary updates. The regular sampler handled 66 on that step. The test re-solved the other 414 reflections at the same predicted point, leaving direct power, noise and flutter fixed. A fresh return changed the instantaneous strongest signal 21 times, eight with positive modeled clarity. The largest resulting lead was 0.312 dB, below the 2 dB shared-EQ hold threshold. There were zero raw squelch reversals. Two steps crossed the buried-speech cutoff. The maximum absolute change in normalized clarity over all 414 comparisons was 0.036. Listening remains unverified for these modeled differences. Retain the fairness rule. Validate marginal moving FM speech, actual capture and client/server cost with real players before a multiplayer sign-off.

### Moving ground reflection

**28 December 2026 · SliderDistance · Workbench Play.** The [new single ground return](RADIO-PHYSICS.md#ground-reflection-in-motion) replaces the 50 m cutoff in the [initial investigation](TERRAIN-REFLECTIONS.md). Server policy still defaults to ground reflection on. It applies to repeat paths of the same transmission. Other operators compete by power. Broad hillside searches stay in diagnostics.

**Geometry and motion.** On in-game terrain, move simulated PRC-68 endpoints through 481 poses per path at 46 MHz, 25 ms apart. Compare the original calculation, a fresh fit every step, a 250 ms fit with moving phase, and the same cache with a spare early check whenever the production risk test asks. The last case isolates the reflection at a deliberately weak −1 dB margin before adding the return and 3 dB squelch hysteresis. Its gate agreed with fresh geometry at all 2,886 points, including four state changes. The small number of changes motivated a separate stress test. The fixed schedule used 49 profile reads per path. Extra checks restart the refresh interval.

| Path | Largest old → fresh step, dB | Worst cache error before → after priority, dB | Reads with priority |
| --- | ---: | ---: | ---: |
| Airfield flyover | 7.207 → 0.086 | 0.054 → 0.054 | 49 |
| Sea crossing | 4.395 → 0.335 | <0.001 → <0.001 | 49 |
| Tight turn | 2.515 → 1.204 | 1.921 → 0.401 | 94 |
| Ground control | 0 → 0 | 0 → 0 | 49 |
| Oblique flight | 1.634 → 0.443 | 0.309 → 0.240 | 88 |
| Sloping ground | 0.137 → 0.039 | 0.012 → 0.012 | 49 |

At the original 50.75 → 49 m transition, the new step was 0.043 dB. Over water the return ranged from −10.57 to +4.57 dB. With actual simulated path losses and fading the five elevated routes all had at least 35.9 dB to spare and full quality. Even the water route stayed 42.5 dB above opening. A dip in the field need not produce an audible dropout. The ground control had a weak section with zero reflection contribution.

**Receiver work.** Run the silent receiver with 1, 4, 16 and 48 synthetic sender reports on one 32 MHz dial. Compare ground reflection off/on/on/off and the reverse order, with 1,200 controls per setting per cell. Times are batch averages using the millisecond game timer. The test includes path updates, projection, verification and competition. It excludes rendering, audio, network traffic and the rest of the frame.

| Scenario | 1 sender, ms off → on | 4 | 16 | 48 |
| --- | ---: | ---: | ---: | ---: |
| Moving on foot | 0.028 → 0.022 | 0.052 → 0.061 | 0.177 → 0.177 | 0.403 → 0.417 |
| Stationary aloft | 0.014 → 0.023 | 0.028 → 0.039 | 0.080 → 0.085 | 0.193 → 0.219 |
| Moving aloft at 70 m/s | 0.026 → 0.038 | 0.073 → 0.083 | 0.183 → 0.256 | 0.429 → 0.620 |
| Moving near squelch | 0.029 → 0.034 | 0.076 → 0.111 | 0.178 → 0.282 | 0.446 → 0.650 |

All 38,400 controls on the final receiver respected the refresh limits. The longest timed step registered 1 ms. With 48 moving airborne signals, enabling the return added 0.191 ms per 25 ms control on average. The four paired differences ranged from 0.154 to 0.229 ms. At 48 near-threshold signals the mean increase was 0.204 ms. There were 659 priority checks and 680 controls with a deferred request in 1,200 enabled controls. The oldest measured path reached 700 ms. Small time differences on ground links fall within repeat variation.

An earlier 38,400-control run before the delayed-check and digital changes also stayed within budget. Moving aloft with 48 signals then cost 0.419 → 0.649 ms. Separate sessions can differ in CPU load and route. Do not attribute their timing difference to the scheduling change. On a separate clear 128-interval profile the fit took 38.3 µs, moving reprojection 1.61 µs and a stationary repeat 0.17 µs.

**Accuracy when busy.** In an offline stress test, combine 75 additional flight paths on five terrain exports with ten clock offsets and five power offsets. Use dry signal variations from the Workbench flights and compare against fresh fits. With one spare verification, mean squelch disagreement fell from 176.6 to 5.1 ms per 12 s run. Mean disagreement on the stronger of two competing carriers fell from 242 to 63 ms. Across 1,803,750 paired observations, all remaining disagreements were at leads below 2 dB. This tests instantaneous power ordering. The shared FM tone can stay with its prior owner across a near tie.

**When verification waits**, retain the current phase inside the fitted patch. Earlier tests rolled a predicted crossing back to the measured return. Forcing checks to wait until the next control produced 183 ms of mean gate disagreement and 265 ms of mean stronger-signal disagreement with that rollback. Continuing the projection reduced these to 93 and 144 ms. In the latter test, one choice differed at a lead of at least 2 dB and none at 6 dB. All times sum disagreement across a 12 s run.

**A remaining failure near squelch.** With fixed dry margins, a 3 dB hold band and every early check forced one turn late, 52 of 15,820 trials disagreed with fresh geometry for over 500 ms. All 52 started 1 dB below opening before the return. The cached gate stayed closed in 46 and open in six. In the longest case the fresh signal cleared opening by 0.10 dB for one 25 ms step. The cached calculation missed it. Both then stayed inside the hold band, leaving the gates in different states for 6.05 s. These are synthetic receiver decisions. They do not estimate audible dropout rates. Compare pending requests, actual gate state and packet timing on weak moving calls under load.

**Digital priority.** Replay the digital gate with a 100 ms closing delay on three sets of 75 routes. Use ten starting clocks and five margins per route. With a fixed rival at −2, +2 or +4 dB relative to opening, anticipating the decoder threshold instead of the carrier threshold reduced mean disagreement from 50.0 to 4.5 ms per 12 s run, with 3.4% more profile reads. Forcing a one-control delay gave 69.6 → 57.0 ms. With no rival the immediate check gave 37.4 → 6.2 ms with 7.9% fewer reads, but delayed checks gave 65.0 → 73.1 ms. This is a test of receiver decisions. It excludes codec sound, packets and competing refresh requests.

**Independent checks.** Workbench passed 6,970 ray and panel checks, 37 interfering-path checks, 25 receiver boundary checks and 733 checks of two competing signals. In 108 flat-water cases at 32, 46 and 68 MHz, the delayed policy reproduced all 84 changes of leader and all 24 unchanged outcomes.

**Probe orientation.** The first fixed probe reused one terrain profile through five orientations. In the final V2 export the sampled path shifted slightly and used four reads. Upright gain returned within 0.01 dB of its starting value. Both runs suppressed coherent returns for crossed antennas in either direction. The [Reflections and Scatter panels](RADIO-PROPAGATION.md#inspect-a-reflection) and 50-column CSV were checked in Play. The live speech path still needs a moving two-client listen.

An offline translation agreed with 2,034 analytic tilted-plane cases within 0.86 mm horizontally and 0.0032 dB. On 7,680 map pairs, reversing the link changed the term by less than 0.00005 dB. All 3,840 low controls stayed at zero. Repeating the [Nordic height sweep](TERRAIN-REFLECTIONS.md#a-real-vhf-height-sweep) with the implemented horizontal pattern reproduced stronger reception at 5 than at 10 m at all 51 frequencies. Height-centred RMS error was 3.99 dB at the estimated 60 m separation and 2.16 dB at 70 m. One directional antenna site at 138–148 MHz cannot establish absolute handheld or vehicle loss.

### Terrain reflections and phase

**28 December 2026 · Slider 50468c0 · offline.** See the [methods, cases and next checks](TERRAIN-REFLECTIONS.md) and [ACRE2 comparison, row 04](ACRE2-COMPARISON.md#radio-propagation-and-movement). Gameplay and defaults are unchanged.

**Realism.** The archived 46 MHz Everon flyover crossed the 50 m horizontal cutoff with a 7.20 dB step in the isolated reflection term. Recorded quality stayed at 1.0. On the exported terrain, simulating a 250 ms solve and a 25 ms control tick gave a 7.21 dB maximum step with the current calculation and 1.48 dB with a tilted, distance-scaled return, short-distance taper and prepared moving plane. A separate Nordic VHF measurement confirms a real height reversal. Predicted depth remains uncertain. Near squelch a stale fit could produce a false second mute.

**Performance.** A second fitted return changed one of 1,466 eligible dry links by at least 1 dB. Assigning exact phase to every hillside cell moved one result by 17.11 dB when the grid changed. Keep the wide search diagnostic. Checking predicted gate transitions immediately up to twice per interval added 1.61% more terrain solves to the low-receiver flight tests and 13.15% to the high ones. This is a deliberately difficult simulation of 20 additional tracks. Client cost, native speech and capture under load remain open.

### Interactive radio panels

**Issued presets.** In SliderDistance a server-side test set up faction, group and character rows on an actual squad member. Both handhelds retained COMMAND at 40500 kHz, replaced the faction's memory 5 with GROUP at 36500 kHz, and started on the character's EAGLE 1 at 50500 kHz in memory 86. The PRC-152 reported F. Only the matching PRC-148 received ONLY148 in memory 7. An off-grid 45551 kHz row left memory 4 unchanged. A PRC-148 edited to CHANGED retained that name after stow, drop and pickup. A separate rifleman prefab with a serialized preset array and a PRC-148 in its pants loaded memory 86 and inherited GROUP in memory 5. These checks used fixed frequencies. Dynamic net lookup, the Faction Manager inspector, dedicated replication and GC Lobby slot spawning were not exercised.

**27 December 2026, Workbench 1.9.0.42.** Tested the [PRC-148 JEM](PRC148-MENUS.md) prefab in SliderDistance with a private addon. These checks distinguish the real in-game inventory and transceiver from the simulated input events used to drive them.

- Before the display redesign, all 48 keypad sequences produced the expected LCD content. They cover MODE, group selection, ALT combinations, the lock, scan setup, programming, display adjustments and the status and maintenance branches. A center press over the LCD found no control and left the home page unchanged. The LCD has no entry in the hit list.
- The 41 shared control checks covered key travel and repeat, directional focus, rocker halves, detents, drag, cancellation, disabled or obscured targets and touch coordinates. A private 152 selector and keypad passed 29 cases. A two-bay rack, remote and detachable touch panel passed 44, including repeated key IDs, disconnect during drag and independent handles. See [radio controls](RADIO-CONTROLS.md) for the scope of those prototypes.
- All 19,281 frequencies on the 25 kHz grid from 30 to 512 MHz round-tripped through frequency entry. Retuning the transceiver to 150.125 MHz left the selected memory at 32 MHz. Editing a label preserved that temporary tune. Recall restored the stored frequency. Disabling then restoring a position preserved its assignment. Two memories retained distinct squelch values. An injected receive event matched only the intended transceiver and frequency and expired on schedule.
- Removing a whip moved that inventory entity into a pouch. Reattaching it preserved its identity. A separate short whip also fitted. Stowing during removal interrupted the transfer. The radio stayed powered with an empty socket and its advertised antenna changed accordingly.

- Live PRC-152 tests used the production mesh, 23 compiled bones, two inventory slots and a native transceiver. All 99 recall addresses passed. Preset 42 retained 40.200 MHz while temporarily tuned to 150.125 MHz. After programming, 42 and 43 retained independent names at 150.125 MHz. Scan changed the dial while preserving the selected home position. Both antennas returned to their own slots with their original entity IDs. Only the RF connection changed propagation.
- A host and one remote player shared the 148 panel at 1.005 m. Walking out to 32 m released the observer display. Returning to 1.25 m restored it. The observer saw the selector, page, edits and a key travel of 0.78 mm. Stow, drop and pickup by the other player retained the menu, preset and whip. The private volume change did not transfer. Unauthorized and stowed retunes were rejected.
- A host and one diagnostic client took 13 paired display readings at about 1 m on a production PRC-152. Eleven were identical. The remaining two showed VOL only to the holder, once in each direction. The remote player picked up preset 42 with a pending squelch level of 4 over a committed level of 3, confirmed the draft, selected 43 and dropped the handset on the monitor row in Radio Options. The host recovered that page and recalled 42 with level 4. The other player started with a personal level of 10 after the original holder had advanced to 11.
- The same session exercised a PRC-148 with a draft name on channel 4. Pickup and an observer leaving to 32.03 m then returning to 1.25 m preserved the draft label, selection and cursor. The remote view had no active display at 32.03 m. These are local-network checks with a host and one diagnostic client.
- After the LCD changes, native close-ups covered the JEM operational, frequency and programming screens and the 152 operating pages, large preset name and scrolling menu. Both fourth rows cleared the lower bezel. The powered-cell symbol assumes a serviceable battery. Exact Harris pixel pitch and discharge behavior are outside this test.
- In a second 148 pickup check the original operator saved brightness 4 and left contrast 5 pending over the committed 3. The next operator saw the same draft, confirmed it and returned the handset with a pending name edit. Both clients showed the same text, cursor and preview levels at each stable comparison.
- After removing the private fixtures, the standalone VoiceVolumeSliderDev project reloaded scripts with only Enfusion core and Arma Reforger as dependencies. Both prefab definitions opened with their device controller, native radio, replicated entity, storage, socket, mesh and rigid body. Gameplay and handoff trials used the private SliderDistance world.
- The loaded Workbench input map resolves sprint to Left Shift, direct speech to T, radio to Caps Lock and Cycle spoken language to an unassigned placeholder. The former Shift + T combo competed for sprint in the normal character context. This binding check did not inject keys, transmit speech or exercise an OS focus change. Verify both press orders with a physical keyboard.

**Volume and handoff retest.** In SliderDistance with one local peer, both PRC-148 screens showed VOLUME 110%. The receiving player started at 100% and the original player also started at 100% on return. The clock page and EAGLE 1 at 150.125 MHz survived the transfer. The PRC-152 went from 120% to 100% on pickup. Both screens then showed 130% on the LIGHT page. On return the host saw LIGHT and 100%. Bag transfers, late join, speaker output and ear routing were not measured in this test.

**Handset melee.** The native melee command stowed the gadget before impact in SliderDistance. Both handsets use a battery-first left-arm animation, with reach capped at 87% of arm length. The arm swings inward from the left shoulder over 145 ms. The radio stays upright as the elbow folds in. The bottom of the battery pauses for 23 ms at contact before the wrist rebounds. The server checks the holder at request and impact, limits swings to one every 800 ms and starts the sweep after 315 ms. The first obstacle on the reach or downward stroke stops the sweep. Stock melee damage handling uses the actual collider.

A PRC-148 test at about 0.8 m registered head damage. At 2 m a fresh target remained at 100 health. A strike request during inspection produced no attack. Before changing the sweep from straight to overhand, a remote PRC-152 hit at 0.9 m reduced a test character from 100 to 82.9 health. The peer respawned during the final overhand retest. Repeat that remote check and test controller input separately.

**Angled controls.** Project a ray from the dot into the local frame of the casing and each control. A keypad face uses its rounded rectangle. A dial or antenna uses the tapered surfaces between its measured rings and the end caps. The closest intersection wins, including the casing. The case bounds approximate bevels. In SliderDistance all seven PRC-148 front key centers returned their own IDs at 60 degrees of yaw and 56 degrees of pitch in separate trials. At 150 degrees of yaw none of those key centers hit a front key. The exposed whip remained selectable.

Performance remains open for physical consoles, many raised sets and simultaneous preset updates. Listening and controller trials require separate checks. The private fixtures and recordings live outside the release addon.

### First reports and crowded receivers

27 December 2026. Slider Dev on Everon in a private Workbench scene with one listener. No microphones or remote peers. The host used powered stock PRC-68 radios at 46 MHz, one test identity per set. The receiver got distinct, authorized test callbacks at 40 per second per identity. Moving cases reused 16 dry paths. Capture time ends when the receiver recognizes the expected carrier and competitors. It cannot establish first-word audibility.

**Where the old limit applied.** At `ef9637f` the engine delivered all 240 silent transmissions from 48 sets in five waves. Slider forwarded 64 equipment reports from the same 16 senders. A wave landing just short of a second could miss a slot. The separate [three-listener transport check](#stock-radios-and-listener-load) also reached 48 radios. Neither test establishes an engine limit on live voices.

**Workbench results before adding start credit.** Each row combines native hardware delivery with synthetic callbacks.

| Callers | Report period | Reports accepted | Callbacks processed | First complete capture | Peak slider update |
| --- | ---: | ---: | ---: | ---: | ---: |
| 10 | 500 ms | 80/80 | 1,600/1,600 | 29 ms | 1 ms |
| 20 | 500 ms | 160/160 | 3,200/3,200 | 30 ms | 1 ms |
| 20 | 750 ms | 140/140 | 4,000/4,000 | 40 ms | 1 ms |
| 48 | 1,000 ms | 240/288 | 11,520/11,520 | 33 ms | 1 ms |

All four runs admitted every sender in the first wave. There were no overdue callbacks, expired fixes or receiver fallbacks. Peaks exclude input, transport, native decoding and audio-thread work. Timer resolution was 1 ms. This host often ran above 350 frames/s. Do not project live FPS from these runs.

**Slower receivers.** The fixture restricted receiver update opportunities only. At 33 and 50 ms intervals the first scheduling attempt took 699 and 1,306 ms for 48 paths. The 50 ms run had 177 late callbacks. Prioritizing first measurements reduced the next runs to 404 and 406 ms with no late callbacks. A later 50 ms repeat took 556 ms. One path was 1,448 ms past its refresh time. The final refresh budget accounts for the elapsed control interval. In a separate trial a missing first position supplied after 525 ms recovered at 533 ms.

**Motion.** A 1,400-check engine sweep verified the first fix, bounded extrapolation, turns and teleports. After two matching fixes, the worst projection error through 62 m/s at 1.5 s fell from 15.5 m to less than 1 mm for straight constant-speed motion. Test braking, bends, water and replication changes in live play. A separate 12,288-point comparison found no measurable saving from an alternate fading calculation. The original remains.

**Late arrivals.** With 16 sets reporting every 500 ms, 32 more keyed together. A rigid rolling ceiling delayed first reports. Full capture took 1,063 ms after the join and the receiver logged ten fallback controls. The final host lets a new press spend saved credit. A missed sender has priority on a subsequent valid offer. No old packet is queued.

**Final verification scope.** The final scripts compiled. The last Play restart was unavailable. Offline replay reproduced seven earlier in-engine admission checks. In an idealized six-second late-join sequence, first reports passed for 48 instead of 32 identities. Total forwards stayed at 240 with a rolling peak of 64. All 48 starts passed across 1,248 additional arrival schedules, with up to 80 forwards in a trailing second. With up to 28 ms jitter all 83,536 offers across the 2, 10, 16 and 20 sender runs passed. At 48, repeats were paced and no gap reached the 2.5 s expiry. Above 48, every sender eventually received a turn in those runs, but some gaps exceeded 2.5 s. Another 1,320 offline ordering checks used fixed path costs across three detail modes. They do not measure CPU time.

**Open.** Repeat the late join and slow-frame cases in the final build. Begin with one caller and two radios stepping on each other, then busy simultaneous nets. Compare first words, `hardware_start_limited`, `hardware_paced`, late callbacks, fallback, bandwidth and peak frame attribution. The [15 ms peer spike](#stock-radios-and-listener-load) remains unresolved. Workbench wrote the 69-column `RadioServerV7.csv` and 43-column `RadioClientsV4.csv` layouts. See [live recorder](RADIO-PROPAGATION.md#live-server-benchmark) and [rollout](RADIO-ROLLOUT.md).

### Release defaults

27 December 2026, Reforger 1.9.0.42, `5f9adc9`. A private, solo Workbench scene loaded Reforger and Slider Dev. The current server profile lacked the recorder key. The older listener profile requested the signal display. Gameplay used equipment and three ridges. Both recorder sides started at 10 s. All 15 checked diagnostic switches and actions were idle, the world trace was hidden and the readout had no canvas. The native-resolution capture showed no Slider debug overlay. Switching Signal quality on created the waiting display. Switching it off released the canvas. Both preference files retained their original hashes.

A scratch policy check produced 10 s on first use, wrote 10 to the generated file, and retained 10 on a missing key. Explicit 0, 30 and −1 read back unchanged. The recorder starts only for a positive interval. The normal writer produced a 64-column server row at 10,002 ms and a 43-column local listener row at 10,001 ms. The fixture redirected the final writes to disposable files and verified the requested filenames. No remote audio or network load was generated. Play ended, the fixture was archived outside the addon and Workbench closed. The [previous two-peer run](#stock-radios-and-listener-load) covers remote reports.

The offline retail check examined 74 scripts. Only the live recorder retained a CSV append path and only the warning logger retained console printing. The deployment reader decoded both rows. Workbench reported the existing PacejkaPlotTool leak on reload, unrelated Chalk Line, Rally and CSI references and a missing AI world in the private scene. No Slider compile or runtime error appeared in this check. Validate the packaged build on the deployment stack.

### Stock radios and listener load

27 December 2026, Reforger 1.9.0.42. [Configuration](RADIO-ROLLOUT.md) at `da4ebf2` and [listener scheduling](../scripts/game/GRAY_VoiceSlider.c) at `79e88b6`. The private control and Dev projects share an Everon scene. One Workbench host and two Peer Tool clients operated on dry ground at 46 MHz. Both projects include the same silent transport and frame probe. Only Dev includes Slider and a separate receiver replay. At those revisions the recorder defaulted off. The current [release defaults](#release-defaults) enable it.

**Equipment.** The installed catalogue contained 284 vehicle nodes in the inspected stock families. Eighteen overrides cover 70 nodes through inheritance, including variants of the same vehicle. Nine portable paths resolve to five stock families. Of the templates with spawnable references, 68 equipped vehicles, nine exclusions and eight portables passed 85 checks in Play. Three paths had only static coverage (SP02 gunship, empty shark-nose gunship and COK PRC-77). Armed variants omit some passenger or gunner names from their parent. Only actual occupied seats establish access.

**Three operators.** The M1025 driver and first right passenger shared a 5 W rack and separate crew circuit. The passenger retuned the rack from 48 to 46.8 MHz and enabled its speaker at level 10. Switching off silenced the panel for both. Battery loss removed both endpoints. Repair restored the wire and preserved the deliberate rack shutdown and tuning. The left rear passenger had neither endpoint. On the BTR-70 the driver had intercom only, the turret had intercom and a 20 W rack, and the sampled rear passenger had neither. These checks compare server and owner state. They do not establish audible speech.

**Transport control, 0–16.** In each project the host received all 2,320 silent scripted radio messages across 0, 1, 4, 8 and 16 sources. The sequence ran forward and backward after a 60 s warmup, 10 s per load. Both runs used the same executable and measurement scripts, world, roster, dry positions, screen sizes and profiler mode (off). Native range was 1,300 m. Dev used the host’s 18,828 m ceiling (18,816 m on the remote dials). All test paths were inside both ranges.

At 16 senders, mean frame times on host, first peer and second peer were 8.12, 7.53 and 7.98 ms in the control and 8.05, 7.40 and 7.93 with Slider. The worst block p99 was 12, 11 and 12 ms in both. At eight senders, Slider was 0.14–0.19 ms slower. The control had 12 frames of at least 50 ms across three processes, all in the descending four-sender block, including a 158 ms frame. Slider had none. Total sample sizes were 35,652 and 38,017 frames. System load changed during the runs. This pair establishes delivery at short range and gives no reliable evidence of either an FPS gain or a sustained penalty. The envelope test does not send voice or run the receiver’s propagation and filtering code.

**Transport control, 0–48.** Repeated with 48 powered stock radios in three rows and 0, 16, 24, 32 and 48 sending four silent messages per second, then the reverse. All 9,600 messages reached the test dial on each build. There were no 50 ms frames in 34,353 control frames and 36,644 Slider frames. At 48 senders the worst block p99 was 13 ms on all three control processes and 12, 11, 12 ms with Slider. The idle periods also differed by 0.75–0.97 ms. Do not infer a frame-rate gain. This exercises stock envelope delivery inside the original range, without the remote voice payload or the mod’s hardware return fan-out.

**Receiver replay.** Every listener injected distinct authorized sender IDs into the production packet handler at a target 40 callbacks/s per speaker with moving hardware reports. The signal readout stayed on. Each of ten blocks lasted 6 s after an initial 4 s warmup. The host and peers shared the same machine. The timer measured whole milliseconds around the callback batch and mixer independently. The mixer already includes field work. Divide their combined time by elapsed seconds to compare runs with different frame rates. The peer column pools time across both processes.

| 16 simultaneous senders | Host script ms/s | Peer script ms/s | Host batch ms/s | Peer batch ms/s | Slowest all paths ready |
| --- | ---: | ---: | ---: | ---: | ---: |
| Repeated mix on arrival | 48.72 | 41.27 | 26.65 | 20.99 | 563 ms |
| Coalesced repeat packets | 23.79 | 22.57 | 4.66 | 4.41 | 263 ms |
| Listener events and cached lookups | 21.82 | 19.44 | 4.41 | 3.62 | 284 ms |

| Offered | Host ms/frame | Peer ms/frame | Longest wait for all paths | Highest block p99 host / peer |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 0.0052 | 0.0219 | — | 14 / 13 ms |
| 1 | 0.0581 | 0.0666 | 61 ms | 14 / 13 ms |
| 4 | 0.0919 | 0.0908 | 85 ms | 13 / 13 ms |
| 8 | 0.1274 | 0.1261 | 111 ms | 13 / 13 ms |
| 16 | 0.1911 | 0.1599 | 284 ms | 14 / 13 ms |

The last replay offered 41,586 callbacks with zero reported overflow, fallback or faults. That fixture did not independently check accepted counts. Nine of 30 blocks in each final descending sweep retained a previous rival peak before a fresh owner existed. Discard those peak counts. The largest timed mixer invocation was 1 ms. One idle host frame took 56 ms. The 2 ms peak budget applies to all charged work in a frame, so a mixer peak alone cannot certify it. An additional one-voice replay with up to 15 anonymous interfering powers used 6.49 ms/s on the host and 7.15 ms/s on peers at the highest load. Its inputs exercised the receiver only. No speech codec, live microphone, network voice fan-out, native DSP or full-server cost was timed here.

**Profiler.** The host without nearby marked bodies averaged 12.6 updates/s at about 112 frames/s. Both remote controllers on that host recorded zero mixer updates. The two clients 25 m apart still serviced body markers at frame rate. Reforger can read those before the receive callback. One fresh idle Frame snapshot showed 13.3 µs for the Slider class, compared with 36.3 µs in the earlier user capture. Treat these as examples. The overlay retained duplicate script generations after reload. Use a fresh process, record the mode, separate fixture rows, and never add nested function times to the class time.

**Failure at 17.** The fixed 16-slot version rejected 1,194 callbacks at 17 offered senders and kept the shared channel shut. No trial reached 17 ready paths. Reject its lower timing as a performance result.

**Receiver retest.** With the profiler off, three listeners ran 0, 1, 4, 8 and 17 delivered identities in both orders for four seconds per block. The revised probe checked independent handler counts and required an active owner before crediting a rival peak. All 28,620 offers reached the handlers. All six 17-caller blocks resolved every route and 16 rivals, at most 212 ms after block start. No fallback, late callbacks, stale peaks or signal errors. At 17 callers, input plus mixer averaged 0.1680 ms/frame on the host and 0.1504 on peers. The host had a 5 ms mixer sample at **four** callers. That exceeds the 2 ms peak target. No frame in the sweep reached 50 ms. Frame averages cannot rule out short stalls.

The control cadence, propagation model, antenna patterns, interference powers, squelch and voice filters were unchanged. The listener reuses a measured signal only in the current control update. It keeps full identity checks and repairs native marker resets between distance samples. The isolated late-arrival replay reached 32 simulated identities with up to 575 ms until the full collision. It was a one-listener stress probe with reused dry positions. Assess larger loads with real talkers, especially a weak mobile caller and new senders on the same frequency.

**Logging cost.** The same three listeners repeated the 0–16 receiver replay with the profiler off. Both with and without the [10 s recorder](RADIO-PROPAGATION.md#live-server-benchmark), all 41,586 offers reached their handlers. No fallback, overdue samples or stale peaks. The slowest complete acquisition took 213 ms without logging and 259 ms with it.

| 16 simulated senders | Host ms/frame | Peers ms/frame | Host ms/s | Peers ms/s |
| --- | ---: | ---: | ---: | ---: |
| Recorder off | 0.1302 | 0.1290 | 15.91 | 16.95 |
| Recorder on | 0.2068 | 0.1834 | 23.83 | 22.31 |

The two runs were sequential. Their difference includes run variation. At a 60 FPS baseline, adding 0.13 ms to every critical frame would cost about 0.46 FPS. Adding 0.21 ms would cost about 0.75 FPS. These estimates cover simulated receiver scripts only.

**Live recorder check.** Server V5 recorded 23 windows in 226.8 s, including a 6.71 s final window. Client V4 recorded 22 reports per listener with 13,862 callbacks each, no report gaps or rejections. Both remote listeners had connection samples. The host had none. In a separate equipment step, 16 validated reports produced 32 forwards. This did not simulate a busy voice server. Highest combined listener script time was 2 ms, including 1 ms each for input and receiver on the same frame. The server peaked at 1 ms in dispatch. Two peers had 52 and 69 ms frames in windows with zero callers and zero measured radio work on those frames. The clock resolves whole milliseconds. Investigate repeated peaks and missed calls under real traffic.

**High-load receiver, 27 December.** Three local listeners exercised 0, 16, 24, 32 and 48 synthetic same-frequency senders for six seconds each in both directions. Each identity had an independent receiver record. The moving reports reused 16 dry paths. The profiler and file recorder were off for the timed blocks. Timers measure elapsed script time to the nearest millisecond. The host also runs a local listener.

| Senders | Synchronized host / peers, ms per frame | Four staggered groups host / peers, ms per frame | Longest complete acquisition, ms |
| ---: | ---: | ---: | ---: |
| 0 | 0.011 / 0.014 | 0.009 / 0.020 | — |
| 16 | 0.151 / 0.146 | 0.275 / 0.264 | 232 |
| 24 | 0.191 / 0.183 | 0.315 / 0.319 | 390 |
| 32 | 0.227 / 0.188 | 0.308 / 0.288 | 406 |
| 48 | 0.269 / 0.239 | 0.344 / 0.324 | 624 |

All 172,080 synchronized and 171,832 staggered callbacks reached their handlers. Each active block reached the expected sender and rival counts with no fallback, overdue callback or control error. No frame reached 50 ms. The staggered case includes extra timers. Frames were also slower during its first half. Do not infer a precise packet scheduling penalty. Three synchronized blocks exceeded 0.25 ms average. With staggered input, 17 blocks exceeded an average or peak target. At 32 senders one peer recorded 15 ms in the update including 13 ms of movement and fading. Each ascending 16, 24 and 32 block exceeded 2 ms somewhere. No descending block or 48-sender block did. Investigate the spike before general release. These timers can include scheduling delays.

At 48 staggered senders the peers spent 35.65 ms/s on the measured script work. The receiver used 21.61 ms/s including 11.66 for motion and 7.29 for sampling. Packet and equipment input took 11.16 ms/s. Other mixer work took 2.87 ms/s. Nested timings must not be added twice. The separate Script Profiler overlay also identified motion and path measurement. A mid-call arrival run reached 32 identities with up to 657 ms for full capture and an existing route up to 932 ms past its refresh due time. The profiler mode changed during that run. Use those observations to target a repeat, and exclude that run from FPS estimates. Acquisition of all paths is distinct from measured speech onset.

**Hardware report contention.** Before [the scheduling revision](#first-reports-and-crowded-receivers), the server allowance was 16 equipment returns per listener per rolling second. In a local 20 s admission test with 48 stable, synchronized sources reporting once per second, only 16 distinct sources ever passed, 320 of 960 offers. A separate bounded prototype admitted 48 of 48, 960 of 960. This check used the admission objects without sending network traffic. It does not demonstrate that higher fan-out is affordable. The replay above injected hardware reports locally and cannot test this limiter. This earlier pass left the policy unchanged.

**Earlier recorder, server V4 and listener V3.** Two clients issued 24 validated equipment reports. The host forwarded 48 copies with 18 cache hits and six fresh solves. Eight server windows and 21 listener windows decoded with the 59-column server and 38-column listener schemas. Three milliseconds of dispatch over 2,147 frames, 1 ms peak, no limited or dropped work. This small run verifies accounting and replication of the three detail modes. It does not establish recorder overhead under network voice.

### Simultaneous headset speech

On 27 December 2026, a private solo Workbench test used two stock receivers and two temporary character signals. The real receive history and mixer kept the left dial at 30% and the right at 170% in either packet order. Changing ears, muting one dial, retuning to an alternate route and expiring both calls restored the expected markers. When only the right caller lacked a marker, the shared left and right gains read 0 and 2.40416.

A separate test replaced the microphone stream with two finite tones in copies of the processing graph. It kept the direct path connected, used private mixer variables, and measured the Workbench render session before Windows mute. A silent direct marker isolated the radio return. The 800 Hz tone measured -47.65 dBFS on the left and the 1400 Hz tone measured -41.97 dBFS on the right. Both readings held during simultaneous playback and exchanged sides when routing was reversed. A 50% dial or player level reduced just that caller by 6.02 dB. Across twelve steady-state cases, nonzero channels were within 0.001 dB of the expected gains. The muted sides measured zero. Tests covered both single-ear mutes, player mute and one unmarked caller.

A second twelve-case run checked proximity, the common return, spectator audio, closed radio, player mute and the ends of the volume range. Direct balance stayed within 0.02 dB of the ordinary marker in both vehicle states. A 10% left dial measured -67.65 dBFS. A 200% right dial with a 200% player setting measured -35.61 dBFS.

The input tables passed 3,126,240 headset combinations and 105,217 existing marker or endpoint cases. Keep the separate two-channel player level stage after the two returns join. Combining it with the individual channel volumes bypassed player mute in Workbench. An earlier graph with extra serial buses initialized but returned invalid playback handles. Check actual audio after graph edits.

A live network test still needs two talkers and a listener. Start on different nets, reverse the order, change one level during overlap and move each talker beyond character replication. Expect separate ears with two marked voices or one of each. When neither body is available, native audio provides only a shared return. Also check the first sound block before the receive notification and any nearby proximity speech. See [voice routing](VOICE-ROUTING.md) for the marker format.

### Radio event returns

27 December 2026 · [Listener](../scripts/game/Radio/GRAY_RelayReceiver.c) · [Event controls](../Relay/Receiver.conf) · [Voice chain](../sounds/VON/GRAY_Slider.acp)

**Reproduction.** A Workbench stereo capture reproduced centered rifle fire and motors even on left and right dials. With a fixed sample, both ears stayed within 0.01 dB when the event supplied left and right signals. Adding resource paths and enabling channel updates on the bus did not help. The same mixer, mono fold and stereo output isolated either ear when fed from an audio variable. The mixer therefore preserves stereo.

**Control lifetime.** A second capture compared 16 plays of the same waveform. We changed the private variables 400 ms into each play. With updates enabled the muted side came back. With updates disabled the opposite channel stayed near −96.7 dBFS and moving the low-pass cutoff from 2,850 to 200 Hz reduced output by 28.46 dB. A main level of 0.25 measured about −12 dB. The event bus takes amplitude. Each return now writes all 21 [private variables](../Relay/Receiver.conf) before playback and keeps the main level on the event signal. The receiver, overload and ear inputs sample once at start. Leave the update flags clear on these pins.

**Offline checks.** Across 91 projects, all 806 active paths from 235 sound nodes reach a stereo return. Twelve direct links in the M2 and helicopter crash projects now pass through the corresponding mono inputs. All 762 stereo buses have the level, receiver and ear controls. All 1,092 receiver filter instances matched the order, DSP parameters and control wires of the 12 live voice filters. Source banks, shaders and mixer definitions were unchanged. A 720-case amplitude check covered mute, 200% dial and radio gains, 500% player gain and hardware trim. Single-ear amplitude matched √2 times the centered channel within 0.00001. Another 43,200 combinations varied speaker gain, balance and ear selection. Peak input was 42.64 or less for personal dials and 168.86 or less for speaker cases against a signal limit of 256.

**Production playback.** Six isolated Workbench plays used an AK and a BRDM-2, each centered, left and right. Centered channel levels matched. On a single ear the opposite channel measured −96.69 to −96.75 dBFS. Separation was 39.38–39.69 dB for the rifle and 43.10–43.40 dB for the motor. Individual takes vary in sample and gain, so the comparison of the 25% boost uses a fixed source at the same receiver settings.

**Fixed source.** A copy of the production motor return buses, receiver pins and filters used one recorded phrase and a fixed PRC-68 response. The 25% lift measured +1.938 dB with the same controls. Left and right each measured +3.011 dB relative to one centered channel. The opposite side stayed at −96.70 and −96.69 dBFS. Setting the low-pass cutoff to 200 Hz reduced the aligned signal by 17.84 dB. The next event restored the normal response. A second playback in the same project started 353 ms later on the other ear at one quarter amplitude. The first changed by less than 0.001 dB and the second matched its target within 0.001 dB.

**Active route.** A motor and a rifle transient started together. Switching left then right removed the transient and preserved the motor's original 950 ms deadline through both changes. It expired on the next check past that deadline.

**Two clients.** Seven native scripted transmissions exercised a private handheld, a listen-only receiver with both ear selections, source power loss, retuning, a listener dial at zero and restored stereo. The listening client's rifle and motor measured −41.61/−96.68 dBFS on left, −96.69/−40.73 on right and −44.52 on both channels after centering. All three rejection cases stayed near −97 dBFS. The monitor used the stock voice response on all 18 filter controls, with unity gain. The test started at scripted radio transmission and did not require microphone capture.

**Tail lifetime.** The engine reports `IsSoundPlayed` when playback has finished. The earlier cleanup could end live returns after 250 ms. With a known-length sample in a real return slot, the corrected tick kept it at 444 ms, removed a muted copy immediately and released the remaining slot at the first check after completion.

**Open.** Repeat with microphone PTT, a lost signal, a change of ear during the loop, a rack and simultaneous dials. Check levels against speech and measure the cost of a saturated return pool. Voice and events use separate native streams and each event holds the receiver settings sampled at launch.

### Spectator speech and monitored radios

27 December 2026 · [Local mix](../scripts/game/GRAY_VoiceSlider.c) · [Speaker marker](../scripts/game/GRAY_SpeakerGain.c) · [Voice graph](../sounds/VON/GRAY_Slider.acp)

**Session log follow-up, 27 December.** The retail client recorded 3,756 stock zero-frequency warnings during TTT and six spectator receive-gap warnings across three GC missions. In SliderDistance, 204 display checks passed on real widgets for logical channels 1–4, 46 MHz, overflow and direct speech. No zero-frequency warning recurred. Ten simulated route checks passed for private and shared mute, overlapping returns, hold expiry, retuning and spectator exit. Eight injected callback times produced two qualifying gaps with a 550 ms peak and one past the hold. The 203 gain checks covered 0–200%, native mute and a private JSON round trip. No live microphone was used.

The host and Peer Tool joined 2/2. The [recorder](RADIO-PROPAGATION.md#live-server-benchmark) produced 69 server, 43 host-side client and 43 local columns. All 38 metrics matched the server for 47 completed host-listener windows and 38 peer windows across the audit runs. Recheck on retail with the TTT spectator channel, a boosted profile returning to an unmodded menu, and continuous spectator speech while monitoring another radio. Compare the listener recording with the callback counters. Callback timing alone cannot establish missing words or quantify the original session's CPU cost.

**Map finding.** The Trench Assault R-107M at approximately (1986, 5.8, 3141) matches the Zarichne buildings layer instance with replication, radio and inventory components disabled. Treat it as a terrain prop. No change to portable radio replication was indicated.

**Observation.** The supplied briefing recording contains short in-speech level drops around 27.73 and 28.36–28.54 seconds. Several reach the background level for roughly 6–22 ms. The final mix peaks well below clipping. This is consistent with missing or suppressed samples but does not identify where the interruption happened. The session log has no matching append failure. The older 250–900 ms callback warning cannot measure gaps of this duration.

**Installed receiver.** Inspection of 1.9.0.42 in Ghidra showed the packet handler at RVA `0x2a2ad0` handing batches to per-player streams. The receiver at `0x7ee060` appends successful decodes and checks activity downstream. The storage allocation at `0xe608e0` is not a jitter setting. No amplitude gate was found in those paths. The native event samples the per-body signal before the script receive callback. Neither the sender's capture nor packet arrival can be reconstructed from the listener's video.

**Replay.** Fixed prerecorded speech replaced the native stream in isolated copies of the earlier and current graphs. Workbench process loopback captured 17 trials at 44.1 kHz without a recording discontinuity. The earlier shared selector could send the same living caller through either clean or filtered audio as spectator callbacks and timeouts changed. With the same two selector states, marked field speech held −40.91 dBFS through the receiver, while marked spectator speech stayed within 0.01 dB of its clean control. A separate check covered all 105,210 marker, percentage and vehicle combinations. Simultaneous speakers without body markers still share one fallback.

**Levels.** A 20 dB difference between two copies of speech narrowed to 15.87 dB with spectator compression. The former 60% setting reduced the processed sample by 4.44 dB relative to 100%. Either the master or dial at 200% added about 6 dB, and mute returned to the −96.7 dBFS noise floor. For the same field sample, left, right and both ears matched in total power within 0.01 dB. The selected ear gained 3.01 dB.

**Spectator reference, 27 December.** With the revised [listener setting](VOICE-ROUTING.md), Workbench reported a preference of 100 and the audio graph returned 0.60 on the spectator master at unity boost. Direct and normal radio were 1.00. A private profile test passed 54 checks across nine levels, two legacy formats and the new version, including muted and custom settings. Saved legacy 60 becomes 100. A newly selected 60 remains 60. These are graph and settings checks. The listening measurement above predates this remapping.

**Dropouts.** The test removed 6, 11, 12, 14 and 21 ms from prerecorded speech. After alignment against the uninterrupted sample, the largest step at the ten edges fell from 0.02672 to 0.01126 full scale (7.5 dB). Median improvement after matching local level was 2.61 dB. The filter softens clicks. Of 64 ms removed, 53.81 ms still measured at least 20 dB below the uninterrupted speech band, compared with 54.65 ms before. A simultaneous sender and listener recording is needed to distinguish suppression at capture from a delivery gap.

**Controls.** Workbench loaded Direct, Radio and Spectator at 200%, 175% and 200% in a scratch profile. Fresh defaults, migration, explicit 100%, saved preferences, channel changes and out-of-band rejection passed. The radio panel accepted both 46.2 and 462 for 46.2 MHz. An incomplete entry cleared after 1.339 seconds. The trials used the input handlers and native widgets without injecting operating-system keystrokes.

**Lobby integration.** With the Arland example running in preview, the local fallback read clean 1 / FX 0. Inserting a listen-only receiver in the production spectator storage changed it to 0 / 1 before voice activity. Removing it restored 1 / 0. The group receive handler selected the priority icon on a priority row. A faction presentation event selected the white frequency icon on that same row and returned to idle on expiry. The unassigned faction dial was muted. This check did not transmit from a second client.

**Combined voice level.** The native Voice Chat widget kept its 1% steps and showed 200%. With cloned containers, 24 changes reached the stock handler exactly once each and retained valid native levels. The extra gain applies to four speech controls. A 200% selection added 6.02 dB, 200% with a 200% channel added 12.04 dB, and mute returned to the −96.68 dBFS noise floor. Restart persistence with a live profile remains unverified.

**Spectator receiver variant.** A mode can use its own listener prefab to delay new radio streams. A finite-source comparison of a 210 ms prebuffer measured 203–213 ms added startup time without a level change. The normal radio event also has a proximity send. A near speaker at full direct gain leaked through a muted receiver at about −49 dBFS. Omitting this send on the spectator receiver alone reduced both channels to about −97 dBFS. Independent direct speech was preserved. The ordinary character still requires the parallel send. Only the integrating spectator prefab changes the sound event. The spectator mixer keeps dial and caller gain for 500 ms to cover the queued samples, while players in the field retain 250 ms.

### Humvee speaker and channel PTT

**30 December 2026, selected radio and HUD.** Two diagnostic clients joined an isolated SliderLocal dedicated server. With a parked and a manually held handset, selecting the PRC-68 produced no pickup request. Selecting the primary M1025 rack requested the handset. Both native HUDs showed 32.000 MHz on send and receive using simulated keyed state and receive callbacks. The seated client retained the speaker with the handset lifted, measured positive stereo gain while receiving and zero while the server reported the rack keyed in half duplex. This supersedes the private handset preference below. No microphone samples were sent.

30 December 2026 · [Crew guide](VEHICLE-INTERCOM.md#humvee-speaker-and-push-to-talk) · [PTT implementation](../scripts/game/Radio/Intercom/GRAY_SpeakerPTT.c)

**32 MHz rack regression.** On a dedicated SliderLocal server with two diagnostic clients, the M1025 driver's powered PRC-68 suppressed assignment of the LS-671 listener before any packet arrived. Switching the personal set off restored it. With the fix, the driver retained a powered 32000 kHz speaker return alongside the PRC-68. The client measured left and right speaker gains of 0.237 and 0.666. Lifting the handset switched to its private return. The manual press resolved the native rack transmitter even during the interval before the wheel selected it. Returning the phone restored the speaker.

Silent scripted transmissions reached the opposite player in both directions with the outside PRC-68, then with an equipped RT-1523F carrier and the outside PRC-68 switched off. Both clients logged no script errors. The offline server logged the usual backend identity errors. This checks routing and gain. Live microphone delivery, perceived loudness and simultaneous operators remain open.

An isolated SliderLocal Play test used the M1025, native compartments and simulated channel-key edges. The driver and rear passenger had no intercom or automatic headset patch. Direct speech activated without a keyed dial. With the personal radio off, the driver received a hidden 48 MHz listener at vehicle coordinates (0.028, 1.032, 0.245) at level 10. The listener followed tuning to 48.2 MHz and returned after channel release.

A sustained press borrowed one handset and keyed the primary dial. Release returned it both in a seat and through an open bay. Manual pickup survived key-up. A short press with no held input cleared the pending request. A loan without renewals expired after three seconds. A second character was denied by default and admitted with exclusivity off. Its release left the first loan intact. The armed M1025, covered M998 and M997 spawned with intercom off, speaker at 10 and exclusivity enabled. This supersedes the Humvee assignments below.

Open checks include live speech, spatial listening with a second client, simultaneous transmitters and network cost. The second character tested ownership only.

### Vehicle crew stations and door pickup

29 December 2026 · [Crew guide and references](VEHICLE-INTERCOM.md) · [Crew controller](../scripts/game/Radio/Intercom/GRAY_CrewController.c) · [Private returns](../scripts/game/Radio/Intercom/GRAY_CrewReturn.c) · [Previous speech playback](#intercom-voice-delivery)

**Scope.** Tests ran in an isolated Workbench addon with actual compartments, action contexts and Slider components. Local diagnostic calls supplied the actions and compared the resulting selectors, permissions, return dials and volume. The private fixture and measurements stay outside the release. Changes in this series supersede the general exterior actions and the earlier equipment assignments. The measurement builds did not all contain the same art and scripts.

**Authority.** On a dedicated server with two diagnostic clients, the 37-stage US pass produced 148 server and client observations. The later 62-stage pass produced 248. Each stage recorded each operator on the server and on that operator's client. Crew were connected on entry and ordinary passengers were available but disconnected. The sequence exercised independent plugs, borrower contention and return, receiver power, radio work and monitoring, priority, the commander's permission switch and R-124 recall. The early fixture used different vehicle fits. Repeat packet delivery and competing physical grabs on the final loadout before drawing conclusions about those integrations.

**Installed equipment.** On the revised M1025, one driver and the front passenger had a single rack. The armed variant had a crew circuit and two radio dials. A rear passenger started with all three returns off. Borrowing the rack handset enabled A alone. In the driver test, B remained at 6 and crew remained at 6 while a test LS-671 J2 connection changed A from 0 to 13. The pulled knob set the public speaker to 9 without changing the private handset. Returning it removed A and preserved B. A passenger's attempted amplifier change was rejected. An unplugged LAV-25 operator taking a C-2298 handset had crew receive and transmit and two monitored radio returns without radio transmit. The local station volume took all three returns from 6 to 0 and back. These checks cover the controller and private listeners. The first pass selected J2 in the fixture.

**Physical controls.** With the installed LS-671 and H-250, both front seats reached the lever and the volume knob using ordinary free look. The test issued gestures through the panel after native projection, hit and visibility checks. Turning power off and on moved the switch, changed the lamp and cut and restored the primary return. Pulling the knob 3.3 mm and taking three steps raised the public level to 3 and left the handset at 10. Pushing the knob in and turning down twice changed the handset to 8 while the speaker stayed at 3. The other operator could adjust both. A rear passenger could borrow the phone and could not operate the shared controls. A cold load without the separate direct-voice build reproduced the driver result.

**Socket ownership.** The M151A2 and M923A1 single outlets originally showed a connected headset while the operator held a phone. With the correction, the driver in each vehicle transferred the same socket to the handset and back. The M923A1 middle passenger also regained the original headset connection. A rear M151A2 passenger started and ended unplugged. In the LAV the two plugs stayed at distinct C-2298 positions. With the headset on J803, taking the J802 handset enabled A transmit and returning it restored radio monitoring only.

**Door and cord.** Each of the four M1025 openings rejected pickup when closed and accepted it through its open aperture. The initial external test used the RT audio connector. The limit was 3.65 m from the physical boot. With an earlier length check the receiver stayed out at 3.50 m and returned at 4.19 m. A later pass with the continuous lead solver started runs at the boot and used the selected opening only to begin the first sweep. Front samples used 1.79 and 1.81 m and rear samples 2.22 and 2.25 m. A further driver test reached 2.44 m with one active view. Returning restored the parked receiver. The door hardware and rack audio connector are separate. The production J2 check repeated all four pickups. Every flexible lead left the same boot at (−0.014, 0.980, 0.17905) m in vehicle space. Front runs measured 1.79 and 2.11 m and rear runs 2.28 and 2.52 m. The active count returned to zero on hangup and only the parked view remained.

**Public audio.** The local speaker check used a grille origin and controlled ear positions. The M998 opening gave 1.0. On an enclosed M1025 the near side changed from 0.20 to 0.60 when the door opened and the opposite side stayed at 0.20. Sealed BTR-70, BRDM-2 and LAV-25 samples gave zero. An open BTR side door and LAV rear door gave 0.35 nearby and zero on the opposite side. Same-cabin gain was 1. On this machine, batches of 10,000 cached speaker distance evaluations took 5–9 ms per batch. These timings omit physics, packet delivery, rendering and the audio device.

**Listener enclosure.** A second run checked the other direction and the combination of two hulls. An outside speaker reached a closed M1025 at 0.20, the driver's open side at 0.60 and the opposite side at 0.20. Applying the second closed M1025's loss to that source yielded 0.04, 0.12 and 0.04 respectively. A seated BTR-70 driver's portable gave zero to the person outside the closed hull, then 1.0 to the same person after boarding. Outside audio into that BTR gave zero. The open M998 admitted 1.0. The selection loop took 12–16 ms per 10,000 evaluations with these additional checks.

**VoN.** With the [separate door-acoustics build](https://github.com/burn0ut7/Voice-Volume-Slider/tree/e0951f1420e2721c86173a1ca3fa9001999a6b84) overlaid in the private test, a sealed BTR blocked the outside mouth path. In adjacent seats the listener's direct gain was 0.9035 both before and after plugging in. The extra wired return changed from absent to level 10. The LAV driver had full nearby gain with the station at 10, 0 and 8, when unplugged, when holding a handset, and after returning it. Injected receiver callbacks exercised the mixer with an actual character and the current receiver. Restoring the native vehicle bit succeeded after each comparison. A muted private return preserved the direct path.

**Control and display.** With no key held, the engine reported the direct input context active but its action value and trigger were zero. The release guard now tests the trigger. In nine controller-state checks with capture off, an uninterrupted proximity hold lost its wire and an existing direct hold stayed direct. A released key, toggle, pause, channel press, rack transmitter, inactive capture state or missing hold action could not use this continuation. The display exercise injected a local ID into native callbacks. Previously a direct callback overwrote CH 1 or 48 MHz. The same-frame pair now leaves one row showing the receiving line. After 300 ms of simulated silence the next direct callback switched the row back to direct. Normal fade removed the row.

**Held speech through a disconnect.** In the unmodified shared build at `f2cddaa`, the controller kept a held proximity action on power loss but the plug handler still stopped it on physical removal. A cold build with the corrected plug handler and station controls kept the same proximity hold active on unplug, MAIN PWR off and an open breaker. Restoring each connection did not key the crew circuit in the middle of the hold. Key-up stopped the action. With no hold it stopped immediately. Turning the listener's master down to zero closed only the private return. The fixture supplied the held input state and never opened the device microphone.

**Offline signal checks.** Evaluated the authored signal operations with float32 markers for 26 direct gain steps, two vehicle states, two language states, 501 player levels, public, blocked and 60 private ear and level codes. Added both spectator banks. The shared build passed 3,231,450 combinations. The private prototype passed 9,692,346 including both door filters. No direct gain, language, player level, radio gate, headset pan, spectator or mute mismatches were observed.

**Recorded markers.** For each test the fixture sampled the actual character signal for direct speech, combined direct and radio, and direct with the radio blocked. Across the saved checks, 46 sets gave 138 matching values with the shared signals. One more filtered set gave 141 values on the prototype. The tests covered dial levels 0, 3, 8 and 10 with player levels 0, 100 and 136 percent. The direct gain stayed in the same slot across all three states. Player mute and stereo gains matched the controls. Release restored the original signal.

**Rapid wheel turns.** In the isolated dial build the test sent a sequence of wheel turns through the crew controller with the client's displayed setting held stale. Five turns advanced the handset from 10 to 15. Further turns stopped at 20. The opposite direction worked on the next turn. Switching to the other volume preserved both levels. The LAV commander's selector stopped at each end of its range. A request for a previously occupied seat and a rear passenger's LS request were rejected. A projected LS control test also moved the knob between speaker and handset, changed both settings and cycled power. The physical power indicator and the actual radio agreed. The private fixture checked 3,264 dial inputs without a mismatch.

**Parked receiver.** With the observer at 14.55 m the empty Humvee showed one parked handset on one receiver. The driver reused the same receiver. Lifting the handset hid its parked copy. There was no remaining installation at 26.5 m or 95.8 m. The model stayed unloaded at 15.3 m on the way back and appeared once at 6.35 m. The cradle check uses squared distance, a 15 m load radius and an 18 m release radius. Parked knobs stop moving after their transitions.

**A single continuous press.** The private test held the controller's direct input through an actual plug removal, waited 435 ms for the jack and reconnected it without lifting the key. Across 85 updates the selected route changed from the crew transmitter to proximity at removal. It stayed on proximity for the 44 updates after reconnection. Key-up ended the hold. The same check for MAIN PWR and the circuit breaker kept proximity active through restoration. Turning the private volume down and up kept the selected transmitter. The fixture blocked microphone activation. These are route checks.

**Seated handsets.** In a clean test world the native action selected the seated operator's own context on all nine LAV-25 stations, four M151A2 seats and three M923A1 command cab seats. A request at the neighboring seat failed in each case. The test invoked the selected action, checked the wrist and receiver after 1.3 and 2.04 seconds and returned the phone through that action. Each pickup and return succeeded. The gunner's action and station stayed together at −41°, +104° and 0° of turret traverse with the handset raised. The commander kept both C-2298 plugs and the working AM-1780 on the shared support.

**Why the turret is different.** The LAV's vehicle collision shape spans the opening under the commander. In a 21 × 21 grid of short vertical traces, the detailed mesh left the middle clear and the combined vehicle layers blocked it. The in-turret phone uses the same local contact checks as that station's headset. The rack lead reaching out of an open door still checks the hull. A loose receiver starts in the lifting hand. An installed cradle still supplies the starting pose.

**Changing a handset circuit.** The M1025 driver borrowed the rack H-250, removed the crew headset and clicked the open FFCS J2. At 38 ms neither line carried the handset. The first connected sample was at 859 ms, with the connector in the new socket and the receiver still on the wrist. WORK INT, A and B selected the crew circuit, first dial and second dial in turn. Adding a monitor line and adjusting volume preserved a manual selection. Removing the FFCS plug during a simulated held T left only local speech. The rack was connected by the sample at 1,246 ms. All 253 controller updates retained the direct path until release. Retrying the old plug request did not reverse the move.

**Single-switch handset.** With no wearable at LAV-25 passenger station L02, J802 keyed the crew at INT ONLY, the first radio at ALL or A and the second at C. B refused transmit. Clicking the plug moved it to J803. Both dials were receive-only at ALL. The non-commander could not key into the crew on C. With both sockets occupied, a separate crew key left the handset switch up. A radio key on the phone depressed its button. The imported button moved from 21.40 mm to 19.94 mm on the model X axis, then returned to 21.40 mm. The M923A1 receiver keyed either independent set, including the second when the operator's own lead was listen-only.

**Wheel and handoff.** Workbench opened the native voice wheel over an aimed station. Both the behind-wheel socket click and the return action were unavailable until close. The dial labels showed A and B on the LAV, separate rack numbers on the command truck and RX on monitored lines. A neutral-look pass and an aimed pass each covered all 16 pickup positions. A separate M997 check exercised the two automatic cab positions, automatic medic, both initially unplugged patients, manual patient connection and the reach limits on the front phone. The native input handlers were called from a private test addon. These checks did not capture a microphone or establish delivery to another human listener.

**Vehicle coverage.** Private Play worlds loaded 276 wheeled and helicopter prefab entries from the stock vehicle catalog, including the optional Rally content. The 70 equipped entries exposed 70 racks, 39 crew circuits and 31 rack handsets. Five LAV entries also provided crew station handsets. The check resolved all 479 compartment entries on the equipped prefabs. Of these, 201 connected on entry and 278 were manual. It checked closed and missing doors separately. An inherited action on a sealed M997 rear wall is unavailable. The other 206 prefabs kept their stock equipment.

A separate parent and path review covered 196 local GC definitions. There were 90 inherited fits, 80 matches to optional profiles, 25 with no added equipment and one abstract root. Three definitions override a stock prefab with the same GUID. These files were checked by ancestry. The optional resolver passed 207 path checks across 69 definitions, including case changes and near matches. This does not verify every third-party model in Play.

**Panel sampling.** In the same private world, each timing loop sampled a complete control group 3,000 times. Resolving the panel once for the group cut the observed AM-1780 batches from 38–54 ms to 10–17 ms, C-2298 batches from 11–21 ms to 6–11 ms and FFCS batches from 21–28 ms to 6–10 ms. These numbers measure script work only.

**Manual override during plug travel.** The left rear LAV passenger borrowed the H-250 with no headset, then moved it from J802 to J803. The controller still showed the transfer pending 180 ms after the request. A different radio was chosen 355 ms into that transfer. The selection was unchanged at the 490, 1,350 and 1,850 ms samples.

**Still open.** The offline checks did not record microphone traffic. The current diagnostic device reported zero output level. A separate [fixed-speech trial](#intercom-voice-delivery) predates this revision. For the live check use one person holding T, one plugged-in listener and a third person within earshot. Repeat with the listener's master at zero, powered off, disconnected, out of earshot, behind armor and on a different vehicle's identically numbered channel. The bystander must hear only the appropriate direct path and any actual public speaker. Repeat with competing RF traffic, a moving vehicle and lower frame rates. Check that a momentary hold ends on release and that changing a plug, entering a seat or turning a knob never starts the microphone.

### Intercom voice delivery

27 December 2026 · [Vehicle equipment](../scripts/game/Radio/GRAY_VehicleComms.c) · [Private receiver](../scripts/game/Radio/GRAY_SpeakerReceiver.c) · [Direct speech](../scripts/game/modded/GRAY_SCR_VoNComponent_M.c)

**Failure.** Crew reported silence on intercom and nearby. The previous gain function returned zero for all direct speech from a character with a powered headset. The [earlier vehicle trials](#installed-hardware-and-crew-circuits) exercised radio messages and station settings. A hierarchy-only terminal can receive a scripted ping even when native VoN cannot resolve its listener.

**Installed build.** Reforger MCP inspection of game 1.9.0.42 at RVA `0x2a2ee0` shows nearby recipients collected before the keyed radio is resolved by ID and dial. The [radio delivery path](#live-speaker-routing) at `0x5f5630` follows the receiving item's parent slot to find an ordinary character. These are inferred native paths with indirect calls and analysis warnings. The script declarations provide no alternative ordinary listener registration.

**Change and retest.** Keep the transmitter on the vehicle endpoint. Give each wearer a second private receiver slot beside the existing loudspeaker slot. Power the return only after checking the wearer, slot, replication parent and associated terminal. Bind callbacks to the current headset so the correct mixer and controls apply. Keep normal direct gain for crew and the absolute proximity block for spectators. Check two-way microphone delivery, nearby and distant direct speech, personal mute, ear selection, simultaneous speaker use, power loss, seat changes and cleanup. Include another vehicle on the same displayed channel. Test rack-only reception separately with competing handhelds powered off.

**Offline regression.** An extracted-method replay with engine objects mocked passed 2,493 assertions. At 1 m the normal profile changed from zero to unity for a crew speaker. Direct gain matched an unconnected character from 0 to 100 m, with processing enabled and disabled. Spectator direct gain stayed zero. Checks also covered 256 combinations of valid and stale headset state, delayed insertion, retry, power, mute, retuning and loss of the slot. This replay cannot establish native speech delivery or perceived loudness.

**Workbench and network.** With Slider and Lobby loaded on the non-Lobby SliderDistance world, the solo M1025 driver selected the production intercom transmitter, retained direct gain 1 at 1 m and received a scripted ping. A separate dedicated run connected two diagnostic clients. Both occupied crew stations, mapped a powered private headset to the correct terminal and received the same scripted transmission (recipient mask 3). Power-off and mute each closed only the first return. Power-on and unmute restored it. Both retained unity direct gain throughout and released the receiver slots on exit. The test vehicle was removed. This verifies the device, recipient and gain paths. It did not send microphone samples or record a bystander.

**Crew and bystander playback.** A second dedicated test used nine stages and reversed the crew roles. Each sending client resolved the production intercom transmitter. Scripted transmissions reached the authorized headset and the client mapped the private item to its terminal. The fixture substituted a fixed phrase for the network stream using the remote body's live gain marker. With direct isolated out, the listener measured −36.75 dBFS on the first headset play and −96.69 dBFS with the headset off. Restoring the direct path made the same speaker audible with the headset still off. A dismounted listener heard the direct event at 4.78 m and 4.89 m, with silence at 118.91 m. Reboarding restored the headset level. This exercises the routes and sample output separately from live microphone transport.

**Test environment.** The combined project in embedded localhost rejected its standalone client on a script protocol checksum mismatch despite matching Game module checksums. The dedicated server and two diagnostic peers connected normally with the protocol checks in place. Offline server registration logged identity errors. The two clients logged no script errors. No addon-free baseline was captured.

### External radio speakers

26 December 2026 · [Controls](VOICE-ROUTING.md#radio-loudspeakers) · [Server selection](../scripts/game/Radio/GRAY_RadioSpeaker.c) · [Listener](../scripts/game/Radio/GRAY_SpeakerReceiver.c)

**Choice of delivery.** The installed 1.9.0.42 declarations in `game/data/data007.pak`, catalogue `90448523757d4188af863affe0425b0f`, give `VoNComponent.OnReceive` a player, receiving dial, frequency and quality. They expose no decoded sample buffer or handle to move. The radio shader in [Slider](../sounds/VON/GRAY_Slider.acp) has a shared stereo output. A listener-side pan alone would miss anyone without native radio delivery.

| Option | Server work | Client work and limitations |
| --- | --- | --- |
| Use only the listener's own received audio | No new recipients | Cheap. A bystander without that net hears nothing. |
| Give everyone a dial on every open speaker | Adds native radio recipients across the map | Distant clients receive unnecessary voice and event traffic. Muting those clients locally cannot save that bandwidth. |
| Test one private dial near the listener | Check a bounded set of devices and players every 200 ms while enabled. Add native recipients only nearby. | Reuse the codec, field model, effects and mixer. One speaker wins. A new listener can miss the start while the device registers. |

The prototype follows the third option. The server validates the operator and dial. The receiver's replication node belongs under the listener's player controller. Its physical entity follows the character on both machines. The server never sends scripted voice samples or a moving speaker coordinate. It still pays for the receiver, native packets, existing hardware reports, interference and background-event deliveries. Clients localize from the replicated item, carrier or station. Foreign-interference paths reuse up to 16 cache keys on each transmitter. No new timer runs when the speaker list is empty.

**Bounds.** At 128 players and the 16-set limit there are at most 10,240 player and source pairs per second at 5 Hz. The original prototype requested both radio lists once per nearby character per pass. The [performance review](#speaker-performance-review) describes the event-driven revision. Each listener can hold one extra dial. The prototype admits up to four new listeners per pass and 24 concurrently across a mission. With five nearby eligible listeners a single caller could therefore add five native destinations, compared with up to 127 for all other players. Measure bytes separately. At the limit, established listeners retain service and player iteration order decides admission. A saturated group of 24 takes six passes to fill.

**Replication experiment.** In SliderDistance on Workbench 1.9.0.42, two local Peer Tool clients checked each receiver ID with `Replication.FindItem`. A free node using only `GameRplSchedulerInsertionCtx.OnlyRelevantTo` was visible to the other client. Standalone streaming flags also failed the isolation check. Parenting the replication node to the listener's controller hid it on the other client. Initially the intended client could resolve its receiver but had no usable character attachment. The proxy now moves from its own controller to the matching character for VoN. The network parent stays private.

**Local traffic.** The host held a silent 44 MHz PRC-68. Two Peer Tool clients connected through separate loopback counters that forwarded each datagram unchanged and recorded only byte totals and counts in 100 ms bins. The server log confirmed both ports. The clients stood 3 m and 20 m away horizontally, then traded places. Only the nearer one got a private receiver in either arrangement.

| Six-second sample windows | Windows | Median to the near peer | Median to the far peer |
| --- | ---: | ---: | ---: |
| Speaker off | 9 | 8,402 B/s | 8,366 B/s |
| Speaker on, no speech | 8 | 8,381 B/s | 8,446 B/s |

Each sample started 1.3 seconds after the bin containing a toggle or status result. Both peers received the same datagram count in every paired window. Background traffic varied more than the change in the medians. The test could not resolve an ongoing cost for a stationary idle speaker. The figures include other game traffic and exclude UDP/IP headers. They cannot estimate live voice bandwidth.

Across 14 starts and 14 stops the scheduler counted 14 receiver creations, 574 updates and 52 ms of scheduling. For each toggle, compare server payload bytes to the near and far clients over the 500 ms starting in the control result's bin. Subtract the average near-minus-far difference over the preceding and following 500 ms. The median estimated increment was **246 bytes to start** and **43 bytes to stop**. Individual estimates ranged from 149 to 325 bytes for starts and −168 to 258 for stops. The negative values show the background variation. These are estimates for this scene, not fixed packet sizes.

To reduce creation traffic at the cutoff, a new listener must cross inside 97% of the audible radius. Existing listeners keep the full fade and leave at the original radius. At 97% a source directly ahead is already 43 to 49 dB below the private reference by the gain formula. Alternating 50 times between 99% and 101% of each radius caused 50 unnecessary starts per set in the original offline replay and zero with this margin. A return to 96% reconnected and moving to 100% released the receiver.

In a separate Workbench run, a dropped PRC-68 retained the original receiver at 7.902 m and released it at 8.101 m. On return the listener had no receiver at 7.901 m and got a new one at 7.653 m. A tighter second approach confirmed no receiver at 7.772 m and a new receiver at 7.751 m. Powering down the set removed it. These distances are from the character's ear to the radio.

**Vehicle check.** The temporary harness enabled intercom on the otherwise rack-only test M998 in memory. The remote listener at 3 m resolved its own powered, receive-only endpoint for intercom channel 1 and for a 46.4 MHz rack. The observer outside intercom range saw neither a personal receiver nor the listener's. Inside the wider rack radius, the observer resolved its own receiver and still could not resolve the first listener's. Both followed a live retune to 47.2 MHz with unchanged receiver IDs. Switching off released both. Dismount and moving from 3 to 8 m also removed the intercom receiver in earlier runs.

In the vehicle run, a temporary recorder read the production server counters. Over 159 active updates the scheduler accumulated 20 ms with three starts, two simultaneous listeners at peak and a maximum recorded frame contribution of 1 ms. The count stayed at 159 after switch-off. This is a small hosted test on a millisecond clock. It excludes codec, engine replication, network bytes, client playback and the costs of real speech.

**Portable check.** A remote player toggled a carried PRC-68 at 46.5 MHz through the production request RPC. Only the host at 3 m received a listener node. Neither remote client could resolve it. Reversing the roles at 44 MHz, the receiving peer reported a character parent, receive permission and no transmit permission. Tuning its own dial to 44 MHz removed the extra receiver.

The host dropped the active radio. A peer roughly 250 m away sent a silent native `ScriptedRadioMessage` and a separate production hardware report at each step. The test counted only speaker receivers on the native message. No other carried set in the audience was tuned to the channel.

| Host and second peer, horizontal offsets | Native deliveries | Hardware reports forwarded |
| --- | ---: | ---: |
| +3 m and +20 m | 1 | 1 |
| −3 m and +5 m | 2 | 2 |
| +15 m and +5 m | 1 | 1 |
| +15 m and +20 m | 0 | 0 |

With a synthetic receive callback on the actual listener dial, the host's left/right power controls changed from 0.06188/0.00946 to 0.00868/0.07607 when crossing the set. After the host returned, a different player picked up the set. All extra receivers disappeared and the timer stopped. The portable run accumulated 18 ms over 400 active updates, five starts, two simultaneous listeners at peak and at most 1 ms recorded in a frame. Neither run opened the microphone. The tests establish native message delivery, ownership, release and mixer state. Live speech, sound quality and production bandwidth remain open.

**Offline checks.** A helper outside the addon evaluated the arithmetic from `Project` and the decisions from `Nearest` and `Assign` in JavaScript with substitute engine objects. All 38,520 azimuth and distance samples were bounded and symmetric with a monotone power sum and silent cutoff. A right-side source at 1 m produced 0.0676 left and 0.7774 right in mixer power units. At 1 m and 4 m in front the figures per ear were 0.4225 and 0.02641. The 128-player replay covered operator exclusion, matched dials, dead listeners, switching preference, 1,000 unchanged ticks without churn, the start and listener caps, and release at the boundary. These checks cannot exercise engine replication, native delivery or the audio thread.

**Selection cost in Workbench.** A temporary subclass timed 16 calls to the production source refresh followed by repeated nearest-set checks. It reused a single player's real PRC-68 and inventory with synthetic source positions. Each cell lists the total milliseconds for two runs of 120 passes each, on a millisecond clock. These are repeated calls on one character. Player enumeration, receiver creation, radio traffic, codec and playback are outside the measurement.

| Work per pass | Original | Preformatted channel strings | Skip a previously matched channel |
| --- | ---: | ---: | ---: |
| 128 checks outside all radii | 37, 31 | 53, 42 | 39, 40 |
| 128 nearby checks, all 16 sets on the listener's own channel | 368, 371 | 446, 454 | 119, 118 |
| 24 nearby checks on a different frequency | 37, 36 | 83, 75 | 35, 39 |

The last column was the baseline for the subsequent offline review. A matching personal dial excludes later sets with the same frequency and key for that listener in this pass. The crowded case fell from 3.08 to 0.99 ms per pass on average, with a maximum of 2 ms in the final runs. No checks returned a speaker in the first two cases. All 2,880 eligible checks per run returned one in the third. Another 2,880 checks on the same frequency with a different key also returned a speaker. The small differences outside range are inconclusive. This test does not establish a 128-client frame budget.

**Rendered speech.** In a separate single-player SliderDistance run, three temporary copies of the current voice graph substituted the stock English `CP_MOVE_ENGAGE_CONTACTS_S1_P1_V1` phrase for the network stream. The probes excluded direct speech, bounded the noise source and measured the sound event's amplitude every 10 ms for 2.12 s. One retained the stereo mapping. The two ear probes duplicated the selected ear's gain across both outputs. The hardware response was fixed to Patrol FM at quality 1 or 0.35. The normal mix followed a real private dial and then the listener dial created by dropping that set. Workbench stayed muted in Windows. These are in-engine event amplitudes before the final device mix.

| Listener relative to dropped set | Left probe peak | Right probe peak | Stereo peak | Stereo vs private |
| --- | ---: | ---: | ---: | ---: |
| Private reference | 0.3849 | 0.3854 | 0.3857 | 0 dB |
| Standing over it | 0.1981 | 0.1969 | 0.1976 | −5.8 dB |
| 3 m east | 0.0956 | 0.0374 | 0.0728 | −14.5 dB |
| 3 m west | 0.0353 | 0.1045 | 0.0781 | −13.9 dB |
| 6 m west | 0.0170 | 0.0560 | 0.0414 | −19.4 dB |
| Player muted, 3 m east | 0 | 0 | 0 | Silent |

Offsets are horizontal. Uneven ground and head position affect the actual separation. At 11 m the listener node was gone. The weak-link run raised the noise control from 0.125 to 0.818 for both routes. At 3 m east the weak phrase peaked at 0.0733, 14.4 dB under its weak private reference. This confirms the spatial gain after filtering for a repeated phrase. It does not establish codec behavior, intelligibility or isolation during overlapping live calls.

**Hand, spectator and disconnect checks.** The stock gadget manager moved the PRC-68 from storage to the operator's hand and back. The sound position matched the held item on both samples. The listener kept the same receiver. Inspecting a stowed radio used the torso position because the item still reported a location at the character's feet. Entering spectator mode as the listener released the receiver and leaving allowed it back. Entering as the operator closed the speaker and leaving kept it private.

Two disconnects exposed separate problems. An AI-controlled soldier kept its former player's speaker open. A hidden receiver could also outlive its controller by over 30 seconds. The server now checks who controls each carrier and tracks the receiver itself for cleanup. With two players listening to each other's sets, the host had no receiver on the first check after disconnection and the departed player's recorded receiver ID no longer resolved on the next lookup. In a repeat with the peer's radio dropped first, only the departed player's receiver disappeared. The host could leave range, return and hear the same set again. Powering down the set stopped the scheduler. The combined retest recorded 576 active passes, 67 ms accumulated, five starts, two listeners at peak and a maximum measured 1 ms per pass.

After the selection change, a dropped set followed a retune from 44 to 45 MHz with one receiver ID. Muting the source removed the receiver and the counter stayed at 80 passes. The final script reload without the temporary harness succeeded. Workbench still reported three unrelated resource errors for `TrenchAssault.ent`.

**Next live checks.** Use a distant microphone sender, a speaker operator and an untuned bystander. Compare a fourth player outside earshot. Turn and move while listening, then repeat with a muted personal dial and overlapping traffic. Repeat with a rack and intercom, including a second vehicle on the same displayed channel. Compare weak-link filtering, language, panning, PTT release and first-word clipping with the operator. With `RadioBenchmarkSeconds` enabled, compare equal dedicated runs with zero, one, eight and 24 extra listeners. The server reports `[VoiceSlider] speakers` ticks, peak listeners, starts and scheduling milliseconds alongside the normal benchmark. Measure network bytes independently.

#### Speaker performance review

26 December 2026 · Offline comparison against `56ea6b2` · [Radio events](../scripts/game/Radio/GRAY_SpeakerDials.c) · [Interference](../scripts/game/Radio/GRAY_RadioRival.c)

**Where the work runs.** The server limits the native audience before voice delivery. Client subscriptions would require distributing speaker availability, tracking movement and validating each request on the server. Muting unwanted streams on the client would still deliver them. The current design adds neither a discovery RPC nor a position stream. Only listeners with an active route calculate stereo gains. A successful projection can be shared within the frame across speech, the mix and effects. Personal reception keeps its own cover probe. A speaker-only route probes the set's location.

The 200 ms server pass runs while a speaker exists. Movement, source ownership, vehicle access, power, frequency, key and mute can change during a call. The pass checks those conditions and maintains the private dial. It skips stance work outside horizontal range. A player inside horizontal range can need one extra horizontal test before full 3D comparisons.

The first eligible approach reads the public handheld and backpack lists. A late initial loadout can seed them again. The installed `SCR_GadgetManagerComponent.c` sends addition and removal events after updating its lists. The generated `BaseRadioComponent.c` declares frequency, key and power callbacks on server and client. The server subscribes only for nearby characters. Vehicle publication updates the two non-inventory endpoints. A retuned speaker invalidates its own match bit. A personal radio change invalidates that listener's matches. Power level, aerial and mast changes refresh the published hardware. A watch expires after ten unused passes or on shutdown. The audio route still ends on the first failed range or eligibility check.

**Offline replay.** Helpers outside the addon extracted the script methods and supplied substitute engine objects. The table counts work in the specified scenarios. It cannot estimate elapsed engine time.

| Scenario | Previous | Revised |
| --- | ---: | ---: |
| 128 nearby, one powered personal dial each, 16 matching sets, 1,000 selection passes | 256,000 list copies and 128,000 personal frequency reads | 256 copies and 128 reads, all on the first pass |
| 128 distant, 16 sets, one pass | 128 ear-height reads | 0, with the same 2,048 candidate pairs |
| 120 unchanged private receiver assignments | 120 component searches and 120 attachment calls | 0 of either, with 120 key and 120 frequency checks |
| Six requests for one dropped set in one client frame | 6 projections | 1 projection |
| Interference reports to 128 single-dial listeners, ten rounds | 82,432 listener comparisons | 1,279 map reads and 1,152 dial comparisons |
| 24 listeners each using 50 successive speaker IDs in one transmission | 1,200 tracked entries and release calls | 24 entries and release calls |

Selection matched the previous implementation for 20,000 independent cases and 10,000 sequential changes including movement, pickup, drop, retuning, vehicle devices and power. Separate checks covered late loadouts, lost references, event cleanup, controller replacement, multiple physical dials, out-of-range release, failed retunes, parent and spectator rejection, source changes within a frame and 38,520 spatial samples. The interference stress case deliberately replaced receivers much more often than expected in play. Only one temporary speaker per listener survives in a sender's release list. Physical dials remain distinct.

**Remaining costs.** Entry concentrates the initial list reads and subscriptions in a single pass. Four starts per pass limit receiver creation, not initial radio checks. At 20 starts per second the earlier 246-byte median suggests roughly 4.9 kB/s for creation alone under continuous churn. This is a scenario estimate. The cap of 24 extra listeners limits destinations per caller, with no equivalent cap on simultaneous callers. Each accepted voice stream still costs native transport and client decoding. Existing background limits allow 24 batches per second per recipient shared across personal and speaker routes. With 24 listeners that leaves room for up to 576 such deliveries per second before other limits. A host-local delivery need not send a packet. Hardware reports and interference have separate costs. The optional `RadioCrowding` feature is off by default and has its own nearby gadget scans during transmissions.

**Verification still open.** No compile, play session or audio capture accompanied this revision. On the next available engine run verify the events on the authority, delayed loadouts, stow/drop, radio transfers, rack changes, mast changes and shutdown. Compare cold entry, steady state and a moving crowd. Include a 128-person group already tuned to the same net. In a settled group the new `seeds` and `checks` interval totals should fall to zero. `hardware`, `relays` and `rivals` count speaker deliveries within the existing server totals, including local calls and interference clears. They add no messages or CSV fields. Compare frame-time tails, first-word latency and bytes with the speaker off and on for identical speech and simultaneous callers.

#### Live speaker routing

26 December 2026 · [Controller](../scripts/game/Radio/GRAY_SpeakerController.c) · [Private receiver](../scripts/game/Radio/GRAY_SpeakerReceiver.c) · [Voice callbacks](../scripts/game/Radio/GRAY_RelayRadio.c)

**Reported failure.** A standalone player switched on the speaker, dropped the radio and stood beside it. The Workbench player transmitted by radio beyond talking distance. The standalone listener heard nothing from the set. The Workbench player also reported silence near the set. The first observation already fails remote reception independently of self-return. There was no receiver trace for that attempt. The earlier scripted radio ping checked reachability, the forced receive call checked gain and the recorded phrase checked the graph. None exercised live VoN from capture through the dropped speaker.

**Comparison with racks.** The previous speaker already followed the character like the rack and intercom. The G menu supplies transmit controls for those vehicle endpoints. A successful transmission from a rack, a menu test or a scripted radio delivery does not establish which device received native speech. Preserve the working vehicle setup. Isolate the receiving dial in a separate trial with no matching personal radio and no direct voice in range.

**Native inspection.** Reforger MCP and Ghidra 12.1.4, installed 1.9.0.42. These are inferred paths for this build. The inspected delivery functions decompiled on all three targets. Analysis had warnings, incomplete coverage and indirect calls. Addresses are relative to the image base.

| Step | Observation |
| --- | --- |
| Game `0x2a2ee0` | The direct audience excludes the sender. The radio branch constructs a native radio message and shares the recipient table. |
| Game `0x5f5630`, Workbench `0xf7aa20`, dedicated server `0x5ce8b0` | The receiving entity's own VoN component is accepted through an active-editor check. Normal delivery looks up the inventory item, follows storage to the root character, then adds or updates that character's VoN entry with receiver ID and dial information. |
| Game `0x448b90` and `0x271c00` | The registered `InventoryItemComponent.GetParentSlot` accessor follows the same link at item offset `0x60` as radio delivery. A hierarchy parent alone cannot establish that link. |
| Game `0x2a2910` and `0x2a2ad0` | Dispatch checks social restrictions. Reception resolves the player and radio transceiver. On the ordinary unmuted path, stream processing precedes the script callback. The inspected radio dispatch has no obvious equivalent to the direct sender exclusion. Self-return remains unverified. |

**Revision.** A dedicated equipment slot on base characters follows the stock pattern for restricted items excluded from saved loadouts. It accepts only the temporary zero-weight listener assigned to that character. No gadget or menu controls are added. The actual speaker stays on its carrier, vehicle or the ground. Only qualifying nearby listeners get a receiver. The server checks its parent slot and controller replication parent before power-up. Check `speaker.slot` for insertion failures and `speaker.owner` for an incomplete or lost attachment. A lingering gadget reference to the dropped radio cannot count as a competing personal dial.

The existing validated hardware report and key release admit a caller near a second set on the same net. The report expires after 2.5 seconds. The exception requires a separate owned, powered and unmuted transmitter. The local mix accepts a self callback only on the assigned receiver for the current wearer. There is no microphone replay, new voice RPC or inventory polling. Setup can miss the start of a call. Intercom transmissions do not send the hardware report.

**Offline checks.** The extracted selection, ownership and callback methods passed cases for an untuned bystander, a stale dropped reference, release, timeout, wrong device, wrong wearer, missing slot, wrong replication parent, mute, key, frequency and range. The broader selection and event replays passed again. Mocks cannot validate storage insertion, receiver visibility, native delivery or playback. The earlier 246-byte estimate predates this slot. Measure per-character overhead even with speakers off, traffic during entry and speech, and cleanup on pickup, death and disconnect.

**Next listening test.** Restart both builds with matching scripts and prefabs. Use SliderDistance and manual PTT. Keep only the sending application's playback muted for the remote test. Confirm ordinary handheld reception first at the same frequency, key, distance and direction. Start with Workbench sending to the standalone player, then reverse. Drop that receiver with its speaker on and remove competing tuned dials. Compare 1 m, left and right at 3 m, and beyond 8 m. With a second tuned transmitter beside the box, leave its playback audible for the self test.

The external diagnostic `GRAY_NativeVoiceProbe.c` provides `SpeakerTrace(playerId)` for the test addon. Compare the server snapshot and the owner's `SPK_OWNER` totals before, during and after speech. Check assignment, slot, power, matching ID, callback deltas, projection, mixer and actual words in order. Verify a third peer cannot resolve the private receiver. Check the G menu, accessible slots, weight, save/load and cleanup. Repeat with rack and intercom receivers isolated. A nonzero gain or callback count alone cannot pass the listening test.

#### Receiver ownership after insertion

26 December 2026 · [Receiver](../scripts/game/Radio/GRAY_SpeakerReceiver.c) · [Controller](../scripts/game/Radio/GRAY_SpeakerController.c)

**Failed listening test on `ea7a735`.** The standalone listener still heard silence after dropping an enabled speaker. Workbench session `logs_2026-12-26_10-09-52` recorded `speaker.owner slot=2` at 10:59:01.927 and 11:01:08.516. Here `slot=2` identifies the player. The combined check rejected a receiver before it could serve that listener. It could not distinguish a missing inventory slot from a changed network parent. The second warning followed the inventory interaction by approximately the three-second startup timeout.

**Investigation.** In the installed game, Ghidra traced `TryInsertItemInStorage` from RVA `0x460e00` to `0x460c50`. The request can return success after queuing the operation at `0x460980`. The storage path at `0x435b60` calls the same native parent setter at `0x9554f0` as `RplNode.SetParent`. A private parent checked only before insertion can therefore be replaced. The logs do not prove which ownership field changed in either run.

**Change.** A completion callback checks the equipped item against its dedicated slot and wearer. The existing assignment pass covers synchronous insertion and late slot visibility. Only during setup can the server restore the controller parent, once per receiver. It checks the result before publishing the listener ID or applying power. Cancellation detaches the callback. Active receivers that lose ownership close. The rate-limited `speaker.owner` warning now distinguishes rejected operations, missing slots, wrong storage, wearer changes and replication failure.

**Offline regression.** A substitute inventory operation moved the receiver from the private controller to the character while keeping the intended slot. The previous check failed. The revised methods restored the parent once and published one ID across 1,000 stable passes. An unchanged parent took zero repairs. Failed insertion, a refused parent change, cancellation, the wrong wearer or storage and a missing slot all kept the new receiver off. The model cannot measure native replication or demonstrate audible speech.

**Still open.** Repeat the [listening sequence](#live-speaker-routing) with both peers on the revision. Check private visibility during insertion as well as after power-up. Verify the controller owns the replication node, the character still owns the item, the remote voice produces callbacks on the assigned receiver and the words are audible. Repeat after leaving and re-entering range.

#### Speaker volume and call starts

26 December 2026 · [Dial controls](VOICE-ROUTING.md#radio-loudspeakers) · [Selection](../scripts/game/Radio/GRAY_RadioSpeaker.c) · [Gain](../scripts/game/Radio/GRAY_SpeakerReceiver.c)

**Listening report.** After the ownership repair in `9bea243`, the player heard speech from a dropped radio. They reported a loud or centered start, different processing from the handheld, and missing speaker audio when the transmitter was also within direct hearing range. They also reported no self-return on the transmitter. A later report described good playback and requested more volume. It did not separately confirm nearby reception or self-return.

**Call starts.** An offline replay of the previous mixer found both channels back at unity after a 250 ms gap. The owner now keeps the assigned receiver positioned between calls. This does not open the carrier. A recently dropped dial stops counting as a second receiver on the same physical set. Genuine private overlap keeps the private ear selection and cannot boost it above its own level. For a single call without geometry after the normal grace period, both routes keep the same receiver processing at clear quality without added noise. The first validated hardware report can admit the transmitter to a different set on the same net using the existing startup budget. A silent radio press can now cause an initial hardware report. Actual playback still requires native delivery.

**Source volume.** A portable starts at the dial level, defaulting to 100% for a silent dial. The radio replicates the active dial index plus one and the 0–20 public step. The server validates possession, key restrictions, power, frequency and bounds. An adjustment cannot enable a speaker. Picking up the same powered set changes the operator without changing public volume or copying private settings. Racks use the [shared knob](#panel-and-crew-retest). The listener profile carries the step in bits 8–12. Zero releases listeners and stops enumeration when all sources are silent.

**Distance.** The portable and rack radius in metres is `step + min(step, 5)`. Intercom retains 6 m. Both ends use the public step. Admission remains at 97% of range. The direct voice power law uses exponent one, a 1.5 m near distance capped at half range and a smoothstep taper across the outer half. Convert power to amplitude once with the pan, then apply the knob. Private voice keeps its 10% tail. Side separation is about 16 dB and rear gain is 55% of the front.

Offline replay covered 157,563 positions at 1 cm intervals across all three kinds and 21 levels. Checks included decreasing front gain, increasing level at fixed range, silence at and beyond the edge, mirrored ears and equal front/side power. Values are front amplitude per ear relative to a 100% private call. Listening and actual bandwidth at maximum range remain open.

| Distance | 10% | 50% | 100% | 200% |
| --- | ---: | ---: | ---: | ---: |
| 1 m | 0.1000 | 0.5000 | 1.0000 | 2.0000 |
| 5 m | 0.0000 | 0.1500 | 0.3000 | 0.6000 |
| 10 m | 0.0000 | 0.0000 | 0.1111 | 0.3000 |
| 15 m | 0.0000 | 0.0000 | 0.0000 | 0.1792 |
| 20 m | 0.0000 | 0.0000 | 0.0000 | 0.0528 |
| 23 m | 0.0000 | 0.0000 | 0.0000 | 0.0089 |
| 25 m | 0.0000 | 0.0000 | 0.0000 | 0.0000 |

**Offline scope.** Extracted script methods with substitute entities, clocks and audio controls passed 38,160 position cases at all eleven levels and 2,112 combinations of level and receiver metadata. Rebinding an unchanged profile 40 times caused no further replication bumps. The mixer kept its balance through a 13 s pause. The field controller gave matching handheld and speaker inputs to the response and bus in 32 FM, digital, diagnostic and position cases. An adjacent listener and a keyed transmitter both qualified in the assignment replay. These checks cannot establish audible output.

**Load.** In a synthetic 16 × 8 grid of untuned players at 4 m spacing around one dropped radio, 12 qualified at 8 m and 68 at 20 m before admission limits. Repeating selection 1,000 times at rest caused no further radio list copies. Four starts per 200 ms and 24 simultaneous listeners still bound the service. The older idle and startup traffic measurements above predate the ownership and range changes. Measure actual voice bandwidth again with a crowded channel.

**Pickup and duplicate reception.** On SliderDistance with Workbench and two Peer Tool clients, a host switched on a PRC-68 at 47.4 MHz, raised public output to 200% and retained 100% private volume. Both bystanders acquired listeners. Dropping added the host. Pickup kept the frequency, 25 m radius and public step 20. The new owner released its extra listener. The former owner's adjustment failed and the new owner set 50%. Walking the host outside 10 m released its listener and returning restored it.

On a second pass at 50%, synthetic receive callbacks from about 2 m gave speaker gains 0.0843 and 0.5233. A simultaneous private dial on a different frequency retained shared attenuation at 0.3748 per ear. Retuning it to 47.4 MHz restored private 1.0 per ear during the duplicate. Resetting both stereo controls to zero behind the mixer's cache recovered to 1.0 on the next private call. This fault injection produces a deliberate `radio.gain` warning. These checks cover mixer variables, not live microphone output.

**Open checks.** Compare the same transmission on the handheld and dropped set. Listen at 1 m for clipping, then turn left and right across a pause. Set 100%, 50% and 0% before dropping and while carried. Check faint speech at 20 m on 200% and silence at 25 m. Check silence at 10 m on 50%. Keep the listener beside the set and move the transmitter through the direct voice cutoff. Test the transmitter's own playback separately on a second set. Repeat with a rack, then test the intercom at its shorter radius.

### Receiver listening tests

[Receiver design](RADIO-VOICE.md) · [Select a path](RADIO-VOICE.md#select-a-voice-path) · [Performance and realism](RADIO-ARCHITECTURE.md#2b-voice-processing)

This follow-up supersedes the untested prototype plan below. The question was whether a listener could hear what changed in the link, distinguish sets and still follow a short call. The private evidence folder is `RadioAcousticsLab/Receiver26` beside the addon. Start with `Listen.html`. Reference recordings, derivative comparisons, the recorder and test fixtures stay outside the product.

**Protocol.** Each measured take used SliderDistance in Play. Stop the Peer Tool client, check for one player and one Workbench process, then capture only that process tree. Reject unrecognized clients, Workbench children and buffer discontinuities. From pass 4 a separately verified Steam game could stay open outside the recorded process tree. Check process identity before and throughout capture. For the later speech tests pause the local scene effects bus, then restore it at the end or on timeout. Keep application gain fixed. The only speech input is a finite prerecorded bank substituted for network input on a copy of the current graph. Use 100% player gain unless testing the marker. Record the active controls and align each take to the source phrase. Measure raw output before matching levels for listening. Some takes include quiet game ambience. This test exercises receiver DSP after decoding. It cannot measure network codec loss, real mouth-to-ear latency or the speaker’s microphone.

**Matched speech.** In pass 3 (`9629c05`), ten captures covered 116 cases, including deliberately silent controls. No recorder discontinuities or failed variable writes. Four speakers on the [NTIA demo](https://its.ntia.gov/research/qoe/audio-quality-research/public-safety-audio-quality/speech-intelligibility-demo-learn/speech-intelligibility-demo-listen) say “pin”, “hark”, “wig” and “tip”. The full-band Opus example supplies the same input each time. Compare each output to that input with short-time objective intelligibility (STOI). These short, correlated examples give a directional check only. A score is neither a human word-correct fraction nor a measure of authenticity.

| Condition | Original | Hardware, pass 3 |
| --- | ---: | ---: |
| Clear FM | 0.84 | 0.90 |
| FM 0.05 dB above opening | 0.66 | 0.80 |
| Clear digital | 0.88 | 0.89 |
| Digital at Q 0.28 | 0.81 | 0.81 |

**What a known receiver did.** The [Utah VHF Society’s constant-level comparison, Table 2](https://utahvhfs.org/dstar_testing.html) pairs an IC-91AD transmitter and IC-2200H receiver. For each level the operator measured a 1 kHz tone at ±3 kHz FM deviation, played speech in wide FM and repeated the test in D-STAR. In the [12 dB recording](https://utahvhfs.org/dstar_WFM_sig_level_12dbSINAD_1a.mp3), compare FM around 13 s with the garbled start around 33 s and recovered words around 36 s. In the [7 dB recording](https://utahvhfs.org/dstar_WFM_sig_level_7dbSINAD_1a.mp3), compare FM around 11 s and digital around 57 s. In the [3 dB recording](https://utahvhfs.org/dstar_WFM_sig_level_3dbSINAD_1a.mp3), the operator briefly raised the input to get lock. Speech disintegrates as the boost goes away. The level labels are analog SINAD. The difference between recognizable and understandable speech was most striking on digital. The [mobile comparison](https://utahvhfs.org/freqfaq1.shtml) also had pronounced gaps. It contains natural pauses, so gap length alone cannot estimate frame loss.

**Noise target.** In each tone interval (2–9 s), analyze the MP3 in 300–3,500 Hz and reject the tone with a 950–1,050 Hz bandstop. For the 12, 7 and 3 dB runs respectively, residual crest factors were 17.5, 15.6 and 14.2 dB. The 99.5th percentile of 1 ms RMS exceeded the median by 13.4, 9.7 and 7.9 dB. As the signal deteriorated, more of the noise was continuous. Mean power density in 350–750 Hz was about 5 dB above 750–1,500 Hz, excluding the region within 100 Hz of the tone. These are descriptive statistics of compressed recordings, with the speaker output and test equipment in the chain.

A separate offline experiment modulated a 96 kHz complex carrier, added noise, limited bandwidth, demodulated FM and applied de-emphasis to the same four-speaker input. Near opening, low-band excess was 4.7 dB. For the game, align the repeated speech with a fractional delay, match its scale and subtract the clear take. The residual includes any changing distortion and scene sounds. This is a useful check on noise color, with a different input and receiver from the tone test. A residual-to-speech ratio on these words is not a SINAD measurement.

**Independent listening.** Four independent AI listeners reviewed shuffled recordings with labels withheld and separate questions about realism and mission preference. Across successive passes the listeners favored restrained noise on a strong carrier. The older continuous wash could obscure “hark”. The pass 3 reviewers heard the room fade and loss of syllables, but found some short handset, speaker and matched-radio clips hard to separate. One picked out the wide transmitter feeding the narrow receiver as the darkest example. Both wanted a smoother synthetic quality to digital vowels. These were iterative reviews of overlapping material. Recognition of a repeated phrase can outlast actual intelligibility. No human listener study or statistically independent word scores are claimed.

**Variation.** Six separate starts at fixed marginal reception gave 7–12 FM bursts per short call. The digital controls spent 0–553 ms in partial damage across six starts. These are local control counters. The carrier gate also closes independently. Count closed time separately from full digital erasures. In a good link the receiver should not manufacture either fault.

**Doorway and motion.** Replay the propagation fixture’s 46 MHz Everon room loss (`RF26Door1.csv`, site 25, track 1, clear walk checks) at two chosen margins. This is a virtual traverse with a 125 ms sample interval and a 25 ms playback control interval. The original distant site was too weak throughout. Keep the measured 0 → 2.20 → 5.69 → 2.71 → 0 dB wall loss and replace the outside margin. Apply the wall loss once. At +10 dB the words survive. At +4 dB, the minimum is −1.69 dB. Listen for the break in “hark” and the return near “wig”. This shows why a building need not interrupt every call. The mobile replays keep their original margins. Compare the sustained road fade (track 1, station 2) to the brief aircraft dip (track 7, station 3) in `RF26Mobile2.csv`. Neither replay moves a player or injects a network call.

**Route isolation.** With the same direct-only source, five cases spanning an open, impaired, shut or wired receiver and a radio event with only its direct branch audible fell within 0.016 LU of one another in pass 3. With no direct component, closing RF or muting the player left scene ambience. Solo crew checks used actual M1025 and UH-1H driver terminals and a local call fixture. The wired headset requested 500–3000 Hz in the vehicle and 350–5200 Hz in the aircraft, with no carrier bed, deviation clipping or loss modulation. A concurrent rack input took the shared bus. Wired processing returned once RF expired. Those are requested filter settings. The transducer and the rest of the graph determine the response at the ear.

**Cost.** Time scripted control work separately from mixer work. In pass 3, 16,384 scripted updates took 6 ms Original, 13 ms Hardware FM and 11 ms Hardware digital on this host. Timer resolution is coarse. Exclude the incomplete pass 3 mixer trial because an event failed to start. A pass 2 counterbalanced run on the named WASAPI thread found median paired increases of 6.66 and 12.58 million cycles/s for one and four FM streams and 15.20 million cycles/s for four digital streams. Five pairs per comparison and unrelated mixer work make this a regression screen. It does not establish client frame cost.

**Listening pass 4.** Compare two filters on the same short spoken input, with scene effects suspended. Changing the four-tap delay from dry to fully wet changed integrated loudness by less than 0.001 LU. After fractional alignment the difference signal was about 50 dB below the original in 300–3,500 Hz. Even at full mix it did little. The zero-feedback modulated delay produced audible pitch breakup at full mix. Limiting it to partially damaged blocks keeps that warble out of ordinary speech. With all six candidates the post-mute level fell below −99 dBFS. See `r4_fx`, `r4_wet` and `r4_dips`. The graph still gates the processed signal downstream.

In the marginal FM comparison, moving more power into isolated transients left an impression of knocking in the gaps between syllables. A blind AI reviewer separately flagged those knocks and paired a hidden duplicate correctly. They favored the steadier background for realism and preferred quieter pauses for a mission. The offline discriminator simulation also stood out for its constant coarse buzz. Preserve the distinction between a more plausible receiver and the clearest possible prompt.

The eight pass 4 recordings covered 72 cases with 1,456 process isolation checks, no buffer discontinuities, no failed control writes and eight confirmations that scene effects resumed. One pass 3 test had incorrectly assumed a 4,000 Hz maximum. It had flagged 1,680 ticks in each analog run. In pass 4 a per-model calculation verified these were legitimate 4,050 Hz RF-10 requests, inside the graph’s 5,000 Hz control range. Each of the three checks passed all 15,360 ticks.

In a separate masked review of 39 clips, the reviewer picked the handset for its consonants on both receive sets. They described the headset as full and the panel or integral speaker as nasal. They could not identify the model confidently. On digital the most strongly modulated damaged-block variant sounded most like failure. Several clear recordings were effectively tied. The hard return from silence sounded mechanical. That led to easing back the first surviving control interval on marginal calls.

#### Receiver pass 5

**Digital acquisition.** Start a fresh call for each of 2,048 seeds at each fixed quality. Check the first opportunity, silence through 356 ms if missed and a retry at 360 ms. The carrier gate may be open while the decoder is still seeking. These are programmed probabilities with a cadence inspired by [ETSI DMR framing](https://www.etsi.org/deliver/etsi_ts/102300_102399/10236101/02.03.01_60/ts_10236101v020301p.pdf#page=21). They do not predict the bit error rate of a particular receiver.

| Input quality Q | Missed first lock | Still waiting after retry |
| ---: | ---: | ---: |
| 1.00 | 0 | 0 |
| 0.42 | 0 | 0 |
| 0.35 | 170 | 12 |
| 0.28 | 724 | 243 |
| 0.27 | 830 | 322 |
| 0.26 | 968 | 462 |

**Electrical impulses.** In a separate clear call, apply a full-strength pulse 65 ms after keying. In 1,261 of those 2,048 seeds digital went silent through 119 ms, recovered at 120 ms and counted the gap exactly once. Repeating the same probe in each quality batch reuses the same seeds. FM remained silent if already closed. With FM open, the largest noise control reached 4.057 on a scale capped at 4.8. No failure in `r5_lock.txt`. This tests receiver response to an injected impulse. The RF team measures the field strength reaching the set.

**Controls.** Three runs of 15,360 ticks passed on the host, including filter bounds, release, gain and recovery. The preview made 986 writes in 1,600 updates. No writes failed and the gameplay mix was unchanged. Script timings for 16,384 calls were 9, 17 and 16 ms for Original, Hardware FM and Hardware digital. See `r5_checks.txt`. These wall-clock observations include scheduling noise.

**Matched rerun.** On the joint build with [the pass 5 receiver](../scripts/game/Radio/GRAY_RadioResponse.c), all eight takes aligned to the source. The standard deviation of the offsets was 2.4 ms. The signal measured 130–350 ms after the programmed gate closed was below −99 dBFS in all eight cases. Each score uses the same four spoken prompts as the earlier matched test.

| Condition | Original | Hardware, pass 5 |
| --- | ---: | ---: |
| Clear FM | 0.84 | 0.90 |
| FM 0.05 dB above opening | 0.66 | 0.76 |
| Clear digital | 0.88 | 0.90 |
| Digital at Q 0.28 | 0.78 | 0.82 |

The threshold case produced 28 bursts and a more continuous background. Moving noise into the speech band reduced this score relative to pass 3. At Q 0.28 this particular seed produced about 0.89 s of partial speech and no full erasure. The Original treatment fully suppressed about 2.0 s. Change the initial seed before generalizing from that contrast. The fixed prompt and variable script scheduling make the last digit particularly unstable. See `r5_words.csv` and `r5_words-timeline.csv`.

**Noise comparison.** Align the clean and marginal speech to a fractional sample in 300–3,500 Hz, fit a single gain and measure the residual. The PRC-68 test is 0.05 dB above opening. The final column compares mean power density in 350–750 Hz with 750–1,500 Hz. A positive value means more low-mid noise. See `demod.py`, `fm-comparison-r5.csv` and `utah-tone-metrics.csv`.

| Test | Fitted speech / residual | Residual crest | 1 ms RMS p99.5 above median | Low-mid tilt |
| --- | ---: | ---: | ---: | ---: |
| Independent 96 kHz FM model | 10.3 dB | 22.7 dB | 17.7 dB | +4.7 dB |
| Workbench Original | 1.1 dB | 12.9 dB | 6.6 dB | +3.5 dB |
| Workbench Hardware pass 4 | 14.8 dB | 17.1 dB | 10.4 dB | −2.7 dB |
| Workbench Hardware pass 5 | 11.5 dB | 15.6 dB | 9.3 dB | +4.8 dB |
| Pass 5, repeated | 11.6 dB | 18.0 dB | 9.2 dB | +4.8 dB |

The new spectrum is closer both to the separate FM simulation and to the low-mid tilt of the Utah receiver. The peaks are still less impulsive than the simulated discriminator. The speech fit includes nonlinear processing and alignment error. Do not read the second column as measured SINAD or equate a software PRC-68 with a measured IC-2200H.

**Acquired digital calls.** After 300 ms at full quality, switch to a fixed input. In `r5_digital-timeline.csv` the Q 0.40 take spent 314 ms in partial speech, with no full erasure. Q 0.24 had 871 ms of partial speech, 53 ms muted. At Q 0.18 those durations were 1,246 ms and 1,188 ms respectively. In the deeper time-varying fade the carrier gate closed for 2,962 ms, with another 198 ms waiting for synchronization. The first and last words of the four prompts came through. These are individual 7,620 ms control traces, including the initial clear portion. Gaps can fall in speech or in pauses. The timeline shows the interval from each newly applied state to its successor. The running diagnostic counters credit the elapsed control step to the new state and count only in-gate losses. This explains small discrepancies with the CSV counters and the larger difference when squelch closes.

**Building and vehicle traces.** In pass 5 both +10 dB doorway takes stayed open for all 7.62 s. At +4 dB FM ran a 78 ms tail, then closed for 1,290 ms. Digital muted for 79 ms before closing for 1,423 ms and spent another 54 ms acquiring. The wall cut the final consonant of “hark”. Speech returned in time for “wig”. In the road replay FM squelch stayed closed for a total of 3,390 ms. The aircraft dip gave 55 ms of FM tail without fully closing, while digital briefly closed and spent 324 ms reacquiring. These measurements use the recorded control changes in `r5_cover-timeline.csv`. Timing at the output also depends on the engine mixer.

**Relaunch check.** The original Play session ended after the four speech and cover recordings. After reopening SliderDistance, the project ran in local Play with the Peer Tool client stopped. Recheck the target executable, parent, process creation time, absence of child processes, one player, application level and audio bank readiness. Repeat the strong PRC-68 case first. Before level matching the original take was −44.4988 LUFS and the repeat −44.4991 LUFS. After fractional alignment the fitted speech was 31.9 dB above the difference signal. These values check comparability between these two sessions. They do not imply that individual samples or time-varying noise are identical.

**Seven matched pairs.** Using a common clear input, the matched analog calls ranged from 0.894 to 0.903 STOI in `r5_gear.csv`. The R-148 was 3.76 LU louder than the RF-10. Changing the transmitter from the matched 12.5 kHz set to the PRC-68 on the same narrow receiver reduced energy in 1,800–3,400 Hz relative to 750–1,800 Hz by 7.4 dB. This is a controlled EQ comparison. Actual mismatch also changes recovered quality in the RF model.

**First hearing.** Before testing, select one word in each of 16 sentences from [Open Speech Repository, American English recordings 0014 and 0034](https://www.voiptroubleshooter.com/open_speech/american.html). Pair two sentences per call. Two independent AI listeners transcribed each call once with no replay. Randomize order and cross the treatment between listeners so the same person never hears the same words twice. Working files are `trial.py`, `trial-audio.csv`, `trial-result.csv` and `review-First.md`. The source is 8 kHz speech. The 16 delivered clips measured within 0.002 LU of −25 LUFS after matching. Both systems retained 14 of 16 targets.

| Condition | Original targets / 4 | Hardware targets / 4 | Original mean STOI | Hardware mean STOI |
| --- | ---: | ---: | ---: | ---: |
| Threshold FM | 3 | 4 | 0.607 | 0.701 |
| Varying co-channel advantage | 3 | 3 | 0.621 | 0.716 |
| Digital Q 0.28 after acquisition | 4 | 4 | 0.824 | 0.827 |
| Digital Q 0.20 after acquisition | 4 | 3 | 0.733 | 0.640 |

Both reviewers identified their Hardware threshold FM take as the most convincing noisy transmission. Both described abrupt cuts on Hardware digital at Q 0.20. Neither heard “sickness” in the competing-signal example. With one target per sentence and only two listeners, the counts miss some audible damage. They do not establish a human preference or a general change in word recognition.

**Panel controls.** On the live graph copy, play speech alone and receiver noise alone. Measure each channel relative to its own unattenuated reference. A raw gain of 0.25 yielded −12.04 dB for speech and −12.20 dB for noise. At 0.81 these were −1.83 and −1.77 dB. On a single leg at 0.09 they were −20.91 and −20.90 dB. Muted and zero legs were below −96.6 dBFS. All 32 checks passed in `r5_panel-legs.csv`. These are raw control gains, independent of how a vehicle panel maps knob positions.

**Direct path and isolation.** Four direct-only controls with different receiver settings measured −54.18 dBFS RMS within 0.003 dB in `r5_wired.csv`. With direct still enabled, shutting just the receiver left −54.19 dBFS. Player gain zero returned to the −99.7 dBFS floor. The 14 accepted pass 5 captures covered 148 cases with 2,358 identity checks. All 14 released the temporary pause on scene effects. No discontinuity or failed write was reported. A separate attempt stopped when the process list changed. Its empty WAV was excluded. A new preflight and a new filename were required.

**Pass 5 timing.** On one workstation, run five counterbalanced sets of six conditions including idle, one and four concurrent voices. The audio output thread used a median of 62.28 and 64.46 million cycles/s at one voice for Original and Hardware FM. At four voices the corresponding medians were 80.62 and 88.81. The median *paired* increments were 2.62 and 11.55 million cycles/s. Four Hardware digital voices added 12.33 million relative to four Original voices. The one-voice differences included both signs. Clock-origin estimates varied by 12.1 ms. These samples cover the named WASAPI thread, including mixing. They do not measure total CPU use, codec capacity or end-to-end latency.

#### Receiver pass 6

**Why the crackle could sound familiar.** In pass 5, an increment of one in the call seed had the same effect as advancing the detector by one 25 ms interval. Every impulse also used exactly one interval and the same filter mix. The older storm preview repeated at 100 and 125 ms spacings. In blinded assessment the equal-power collision resembled a smooth wash of noise. A version with amplitude modulation on the noise branch and a short gate on some peaks was preferred for field sound. The listener preferred less interference for mission use. The shipped approximation still receives only the permitted voice and a power report.

**Timing experiment.** Hold Q at 0.338, the FM impulse share at 0.974, motion at zero and all competing signals off. The offline test `rhythm.cpp` uses the transcribed receiver laws in `law.h` and `law5.h`, with 2,048 seeds per treatment, 20 seconds per seed. The measured values below are control commands before the audio filters. They are tuning choices.

| Weak FM control | Pass 5 | Pass 6 |
| --- | ---: | ---: |
| Burst starts per second | 5.05 | 3.53 |
| Time in a burst | 12.6% | 12.8% |
| Seconds with no new burst | 0.0% | 5.0% |
| 10th, 50th and 90th percentile spacing, ms | 50, 150, 425 | 75, 175, 650 |
| Variance / mean of starts per second | 0.54 | 1.22 |
| Largest absolute correlation between adjacent seeds at offsets of 0–5 ticks | 1.000 | 0.001 |
| Widths of 25, 50 and 75 ms | 100%, 0%, 0% | 64.2%, 26.2%, 9.6% |

The fraction of one-second windows without an onset at Q 0.47 rose from 15.8% to 29.2%. At Q 1.0 and in the stationary hiss-only control there were no bursts. Fast and slow control schedules from 10 to 100 ms plus a varying 10–88 ms schedule produced mean squared noise commands within 0.09 dB of one another. At 100 ms the number of distinct onsets fell to 1.07/s. Missed transients stay missed. The controller does not replay a backlog. A test of 8,192 synthetic paired flashes gave 7,413 different onset and duration masks, before level variation.

**Bounds.** The script transcription matched 4,915,200 legacy control updates and passed 983,040 Hardware bounds checks. Held digital input at Q 0.28 produced 16.76% damaged blocks against a target of 16.81%, with 3.00% completely lost. A pulse at 65 ms erased the rest of the current digital block in 1,299 of 2,048 cases and ended at 120 ms. This screen excludes network delivery and native effects.

**Workbench control replay.** The same 16-bit permutation now serves weather and receiver draws. All 65,536 inputs matched the earlier permutation in Workbench. Receiver timing also mixes the time slot with the call key before the draw. A test of 96 eight-second calls in the engine held the weak conditions above. Across 30,720 ticks the receiver issued 2,676 attacks, occupying 3,903 intervals. There were 1,694 single, 706 double and 258 triple intervals completed before call end. Eighteen were still active at the cutoff. Thirty-four of the 768 seconds had no new attack. Two further runs of the same length at full quieting and at the weak setting with only hiss produced no attacks. Three 15,360-tick filter and gate runs, 1,600 preview updates, the 10 sample banks and all six sets of 2,048 acquisition checks passed. The engine reproduced the 1,299 digital pulse erasures at 65 ms. See `r6_checks.txt` and `r6_lock.txt` in the private lab.

**Isolated recording check.** Ten batches of 84 cases in total passed 1,794 process checks with the external client stopped. The recorder reported zero discontinuities. All ten resumed scene effects. This replay used prerecorded speech, a finite test bank in the integration project and the live processing chain. It did not key a microphone. The two new sentence batches used the same eight matched prompts as pass 5. They were checked as waveforms and kept separate from the earlier first-hearing results.

* **Fixed weak signal.** Four different seeds gave 24, 25, 22 and 36 attacks. Integrated levels ranged from −44.54 to −44.33 LUFS. The longest observed groups in the four recordings lasted 79–80 ms, compared with 32 ms in two pass 5 runs. Timing is sampled at control updates. Some adjacent attacks merged on the trace. Correlation between the four new activity masks peaked at 0.135 over shifts of ±50 ms. This compares independent calls. Forced same-seed replays still resembled each other, which is useful for comparing sets. The speech-to-residual estimates were 11.05–11.72 dB, with the 350–750 Hz residual 4.63–4.89 dB above 750–1,500 Hz. See `cadence-calls.csv` and `cadence-pairs.csv`.
* **Changing capture.** Against equal power, the four-word test gave 0.574 STOI. With 0.5, 1, 1.8, 3 and 6 dB advantage, the scores rose to 0.620, 0.694, 0.767, 0.788 and 0.833. A different simulation added two modulated carriers before the discriminator. It used 15, 150 and 520 Hz carrier offsets, four source orders and eight power differences. At equal input the two voices made roughly equal contributions. With just 1 dB lead, the median projection onto the stronger isolated demodulated waveform was 25.6 dB above the weaker one. This steep change is sensitive to IF filtering, speech, noise and oscillator assumptions. These 96 offline cases are recorded separately in `paired.csv`. They cannot establish an in-game per-caller capture ratio.
* **Digital and cover.** The four-word full-quieting, marginal FM, clean digital and Q 0.28 digital scores were 0.903, 0.760, 0.896 and 0.809. The two acquired runs at Q 0.28 with different seeds lost 157 and 373 ms on the control timeline. On the same rebased doorway trace, +10 dB stayed open. At +4 dB the FM tail lasted 76 ms followed by 1,293 ms closed. Digital closed for 1,423 ms and then spent 52 ms acquiring. These wall values are repeatable replays of measured geometry with controlled starting margins.
* **Masked review.** A fresh AI listener compared 29 shuffled files including references and hidden duplicates. The reviewer recognized the duplicate weak-FM call and tie. They preferred the new rougher tie for realism and the older one for mission clarity. They preferred the earlier weak-FM tone and reported a thump on one of the new calls. The new storm example won its group, but successive flashes still landed near the same words. This prompted a final reduction of the loudest peaks and replacement of the periodic preview windows. See `review-Cypress.md`. This was an AI preference check, not a human listening panel.

#### Receiver pass 7

**Final tuning.** A blind AI reviewer heard a thump on one weak FM call. This pass rounds the highest attacks and narrows the burst filter mix to 0.43–0.60. It leaves the clean speech path, output voicing and timing law in place. After a fresh Workbench reload the three 30,720-tick runs reproduced the 2,676 weak-signal attacks and zero attacks in each control. Three 15,360-tick runs passed with zero filter errors. The preview made 1,150 writes across 1,600 updates, with no failed writes or changes to live controls.

**Storm preview.** The Hardware preview uses a private instance of the distant-flash simulation. It looks for a populated interval and moves the listening window near its first stroke. A PRC-68 at 46 MHz and −63 dBm supplies a common reference. The weather clock, real lightning callbacks and each player's actual carrier stay independent of this preview. On the 25 ms control grid, 256 paired inputs agreed. First nonzero pulses ranged from 150 to 1,600 ms, changing between 252 of 255 successive trials. This measures variation in a short demonstration. It cannot estimate how often lightning will occur in the field. See `r7_checks.txt`.

**Repeated speech.** With the same PRC-68 at 0.05 dB above opening, four call seeds produced 22, 25, 33 and 35 burst starts. Integrated speech plus noise ranged from −44.51 to −44.30 LUFS. Some adjacent starts merged on the control timeline. The longest observed group per call lasted 79–82 ms. Across these different calls the largest absolute correlation of the burst masks within ±50 ms was 0.163. The two marginal digital calls spent 206 and 342 ms muted on that timeline.

**Peak check.** The offline comparison aligns each weak call to the unchanged pass 6 clear control, fits the level and subtracts that speech in the 300–3,500 Hz band. It measures the residual, which also includes distortion. The table gives the range across four recordings per version. Each version used different calls. These few observations support the softer peak setting without establishing a universal improvement.

| Measured residual | Pass 6 | Pass 7 |
| --- | ---: | ---: |
| 99.5th percentile above median, 1 ms windows | 8.85–11.12 dB | 8.54–9.24 dB |
| 99.5th percentile above median, 25 ms windows | 6.01–8.97 dB | 5.15–5.94 dB |
| Fitted speech level above residual | 11.05–11.72 dB | 11.62–12.03 dB |

**Matched storms.** The four FM recordings first registered a burst at 498, 686, 1,431 and 1,551 ms. Corresponding digital cases spent 27, 128, 0 and 0 ms muted on the control trace. A stroke can be audible on FM without interrupting digital speech. Each comparison used the same simulated weather input across the two modes. The second FM recording lost the first word despite an open control trace. Its first programmed burst occurred later, at 686 ms. The recorder reported no stream discontinuity. The cause of the missing onset is unresolved. The listening page omits this pair, retains the other three and preserves the original case numbers. All four traces remain available for the timing check. These are prerecorded speech tests on a single isolated host. They leave live two-speaker reception, human preferences and absolute radio matching open.

**Closeout.** The two final batches aligned all 16 cases, passed 376 process isolation checks, reported zero output discontinuities and restored scene effects. Across passes 6 and 7 this brings the total to 100 cases and 2,170 checks. No second client, system mix or microphone contributed audio. The latest Workbench reload reported no script errors. The three old TrenchAssault resource messages are outside this test. After recording, all 79 temporary voice fixtures were matched against their manifest and removed from the integration addon. The local study retains the original captures, two short comparisons, a listening page and its control tests outside the product.

### Hardware voice prototype

Research branch following `238c7d8` · [Voice path](RADIO-VOICE.md#hardware-voice-prototype) · [Controls and exports](RADIO-PROPAGATION.md#receiver-families-and-signal-lab). Implementation and experimental design only. Testing is paused. No compile result, recordings, player feedback or performance measurements for this revision.

**Predictions for a future session.** These are expected controls derived from the implementation. Check the audio separately.

| Change one variable | Expected observation |
| --- | --- |
| Field weak, Hiss then Clicks then Motion | Same Q and voice gain. Hiss has zero added bursts. Clicks favors short peaks. Motion has a smaller impulse weight. |
| FM detector on PRC-68, alone, vary margin | Below opening the gate stays closed. On acquired calls the three valid power shares sum to one, within rounding. Increasing margin should reduce static. |
| Same receiver, bring a competitor from 12 dB behind to a tie | Rival share grows. Compare a tie against a similarly weak isolated link. A competitor with no authorized voice must supply no speech. |
| PRC-68 sender and Modern preview receiver | A 9 kHz test deviation fits 2.5 kHz of excursion after reserving 3 kHz for speech on either side of the 11 kHz band. Expect mismatch 0.722 and post-filter mix 0.889. Repeat with Match for zero mismatch. |
| Digital damage, full phrase, uninterrupted 25 ms controls | Six damaged slots. Five softened slots total 250 ms, one muted slot totals 50 ms. Gain returns on the next clean slot. Check missing ticks before interpreting a mismatch. |
| Change output alone on a matched pair | Receiver EQ changes. Signal, limiter, drop timing, routing and player gain stay fixed. Compare the default, prefab override and diagnostic override. |

**Peer Tool.** On dry ground, compare both previous graphs and current Original, Balanced and Hardware using the same speech and delivery path. Check onset, stale static after PTT, subsequent calls, rapid retunes, native quality isolation, Babel, mute, ear routing, spectator transitions and direct speech. Compare shuffled level-matched clips with the [reference bank](RADIO-VOICE.md#listen-first). Preserve raw levels and ask independent listeners for transcription, realism and long-session comfort separately.

Use two transmitting clients and a third listener on one frequency. Sweep the challenger through equality, 2 dB and 6 dB. Reverse the order and stop the dominant transmitter. Save the rolling history during each event. Compare the immediately selected caller with any retained EQ, speech gains and control gaps. Repeat with separate channels and unresolved geometry. A shared output alone cannot prove isolation.

**Release and overlap checks.** During Hardware FM, stop the stronger caller while the weaker one continues. Compare the selected owner's age with the last packet age. Expect a change on the first control tick at or after 70 ms without a callback from the old owner. If the sole remaining sender has no position yet, expect a hushed bus during acquisition. Release both, then check the last successful voice and noise writes for zero before measuring audible release. Bring intercom in during a weak FM call and repeat in reverse order. Expect an untreated bus with no generated carrier during the 150 ms intercom guard. Correlate audio and [trace](RADIO-PROPAGATION.md) timestamps separately.

**Performance.** Compare control batches, native audio-thread CPU, whole-frame times, write counts, failures and missed ticks separately. Include the old graph, current zero-mix nodes, one active event and four local events. Keep trace collection off for baseline runs, then repeat with the panel on. Export between timing windows. The external replay helper has additional cases for Hardware. Synthetic local events cannot establish live networking cost or concurrent caller behavior. No change to production defaults is proposed before this comparison.

### Balanced voice prototype

26 December 2026 · [Controls and tuning](RADIO-VOICE.md#balanced-voice-prototype) · Performance and realism both open. The earlier Workbench comparisons below cover Original through Dynamic only.

**Preliminary evidence.** Before the testing pause, an intermediate build loaded scripts in GraySliderIntegration without reported script errors. An offline C++ translation compared the four existing settings with `391b492` across 6,912,000 control comparisons and found no mismatch. A separate sweep exercised 1,440,000 envelope updates and 3,600 reset and closure cases. Those checks predate the final transmitter, dip reporting, compression override and overlap counter edits. They provide no timing or listening result for the new audio graph. The final revision awaits compilation and in-game validation.

**Next session, when requested**

1. Compare the graph at `391b492`, current Original and Balanced. Keep the same dry-ground positions, device pair, mic input, receiver gain and phrase. Check mute, direct speech, ear routing, spectator transitions, channel changes and return to Original. Vary native quality with modeled Q held fixed. Check for static after weak-link release against the pre-call noise floor, separately from the PTT click.
2. Compare clear, weak and equal-power FM with two different voices. Change the sender alone, then the receiver alone. Include Light and Dynamic. Save raw levels before loudness matching. Use shuffled anonymous clips alongside the [reference recordings](RADIO-VOICE.md) and score word accuracy, realism and fatigue independently. For digital, compare clear and marginal speech against the offline codec proxies. Count missed words separately from partial dips and full losses.
3. Record idle, one-call and overlapping-call windows in shuffled order. Separate script control time and failed or skipped writes from process, audio-thread and frame-time deltas. Include the dry graph to expose any native work at zero mix. Simultaneous local replays exercise mixing only. They cannot establish voice networking cost.
4. Use two actual Peer Tool clients on one frequency. Stagger their starts, overlap, reverse the stronger caller and release each in turn. Repeat on different channels to check fallback. Take [gameplay snapshots](RADIO-PROPAGATION.md) during each phase and compare counter deltas once per receiver. Require actual receive callbacks from both clients, check for overflow and compare audible transitions to bus ownership. Save a separate server benchmark for a populated session.

Keep all listening material and replay helpers outside the addon. No Balanced recordings, independent listening scores, multiplayer results or mixer timings are available yet.

### Workbench voice trial

26 December 2026 · Diagnostic prototype on GraySliderIntegration, SliderDistance, Workbench 1.9.0.42. [Listening controls](RADIO-VOICE.md#workbench-voice-trial). All listening files, the test helper and raw traces stay outside the release. No new microphone capture.

**Control cost.** With the host and SliderPeer1 connected through Peer Tool, run the same 16,384 receiver updates per batch across eight fixed inputs from Q 1 to 0. Use four mixed-order batches per mode. Time with the engine millisecond clock, include starts, gating and a checksum, exclude the graph and its variable writes. Each mode reproduced its checksum. The first two columns exercise the same envelope because EQ is set at call start on the bus.

| 16,384 updates, ms | Original | Speaker EQ | Light | Dynamic |
| --- | --- | --- | --- | --- |
| Analog FM | 5, 6, 6, 6 | 6, 5, 5, 6 | 7, 7, 6, 7 | 9, 8, 8, 10 |
| Digital | 7, 7, 6, 7 | 5, 5, 6, 5 | 6, 6, 6, 6 | 6, 6, 6, 7 |

Median FM cost was about 0.37 µs per Original update and 0.52 µs per Dynamic update. This batch estimate applies to a shared receiver. Total frame time was outside the test. The Python reference simulates RF samples offline. The game updates a control envelope at up to 40 Hz and uses native audio effects. The audio thread, network and multiple simultaneous talkers remain unmeasured here.

**Baseline.** Compare the arithmetic of the original envelope at `967752b` with the new Original mode, translating both to C++ outside the game. Across 1,728,000 calls to Tick, voice, clip, noise, gaps, loss, gate and dropout matched. A further 1,152,000 updates and 2,880 close/reset cases checked ranges, strong-signal behavior and silence. This check covers scalar logic only. The first run caught the legacy digital model's occasional dropout at 0.55. Kept that behavior on Original. Dynamic rounds out very low probabilities.

**Playback.** A test-only copy of the live audio graph substitutes an earlier 1.94 s microphone recording for the incoming stream. It limits the otherwise continuous noise generator to 2.49 s. The same carrier, speech, HP, LP, clip and routing controls remain connected. Each event uses one injected phrase at normal player gain. Stop both controls after 2.13 s and leave a gap before the next event. Measure unnormalized 44.1 kHz process output, then make matched listening copies. No claim about the live network codec follows from this test.

Windows muted the first stock-voice recording despite 322 successful writes. Discarded it. Two-player replay on dry ground, 252.562 m apart at 46 MHz, gave 16 aligned takes, 317 successful writes including fixture setup and restoration, 4,747 coalesced writes, 1,240 control updates and zero failures. The 16 ms accumulated callback time excludes initial setup, release and audio mixing. Light reduced measured clear FM loudness by 11.07 LU. Added fixed gain after the clipper, isolated from direct voice, with unity on Original. See the matched rerun below.

**Rerun with output trim.** Restarted the same project to reload the graph. Workbench returned to single-player. Automatic approval review blocked a menu action to restore multiplayer, so the following measurements use local embedded Play. The bank bypasses network transport in both runs. Raw audio came from Workbench process loopback with no reported discontinuities. Each take was aligned to the input, measured before loudness matching and checked for the end of the carrier. The diagnostic audio handle and output volume functions returned zero even during successful playback.

| Output difference from Original on the same phrase, LU | Speaker EQ | Light | Dynamic |
| --- | ---: | ---: | ---: |
| FM, Q 1 | −0.45 | −0.70 | −0.70 |
| FM, Q 0.33334 | +0.38 | −0.62 | −0.36 |
| Digital, Q 1 | −0.03 | −0.18 | −0.18 |
| Digital, Q 0.30 | −0.21 | −0.32 | −1.50 |

- All 16 takes aligned. The fixed FM trim produced +10.31 dB RMS on clear Light compared with the untrimmed run. Clear Original differed by 0.01 dB. At equal listening loudness, Light increased 300–600 Hz by 5.88 dB and reduced 2.2–3.2 kHz by 4.13 dB relative to Original. Across 14 points on the measured IC-91AD sweep, calculated biquad error decreased from 7.49 to 3.71 dB RMS. That comparison excludes clipping and does not specify a PRC-68 response.
- Dynamic generated ten brief bursts on weak FM, zero on clear FM and 591 ms of erased digital speech in the weak test window. Median output at 2.26–2.48 s was −71.76 dBFS versus −72.05 dBFS before calls. This verifies the scripted mute in the replay. Live PTT latency still needs a separate test.
- Across these 16 events the helper recorded 1,327 updates, 332 successful writes including setup and cleanup, 5,097 skips and zero failures. Accumulated time in the timed update and bus calls was 7 ms, maximum 1 ms. Those millisecond timings are coarse. No new automatic console logging.
- Eight additional events verified native-quality isolation, mute, receiver families and equal-power interference. Holding the model at Q 1, changing the event's native quality between 0.056, 0.41 and 0.96 varied raw RMS by 0.017 dB total. Aligned 350–3,500 Hz correlations against 0.96 exceeded 0.99. A 0% player marker returned −71.36 dBFS against a −69.96 dBFS ambient window. Classic and Modern gave different output on the same input. At Q 0.2325 and zero dB lead, Light had no impulses and Dynamic had 17. This was one speech source with simulated rival power. Two real transmitters and changing replication radius still need live checks.

**Independent listening.** Two fresh AI reviewers each heard 11 randomized candidates and three references twice, with separately shuffled labels. The references were the [Utah IC-91AD FM and D-STAR pair](https://utahvhfs.org/dstar_codec_behavior.html) and [historic field traffic](https://www.25thida.org/audio/). FFmpeg verified −27.0 to −26.9 LUFS and a maximum true peak of −8.2 dBFS across the 28 files. The common input contains the end of a preceding syllable. Faint outdoor ambience, including a chirp on one digital take, is present in the process output. Do not attribute every transient to radio processing. Weak-link references were unmatched. One short voice, two AI reviews and no player panel limit these conclusions.

| Case | Closest to radio | Preferred in play |
| --- | --- | --- |
| Clear FM | Speaker EQ for both, one tie with Light | Both tied Speaker EQ with Light |
| Marginal FM | Both chose Original's brighter hiss | Both tied Light with Dynamic and found Original tiring |
| Clear digital | Original, one near tie | Light, one near tie |
| Marginal digital | Dynamic, one tie with Original | Both chose Original. Dynamic interrupted “test” |

Keep Original as the control. Try Speaker EQ first on clear FM, then compare Light with Original near squelch. The listeners did not reliably separate Dynamic from Light on marginal FM. Increasing dropout severity would cost words. Favor clearer digital speech and test an actual supported codec separately.

**Final check.** Restored the Windows Workbench session to muted at 15% volume. Script reload with the fixtures removed compiled 5,815 game files with zero script errors. Workbench logged unrelated TrenchAssault GUID errors and a PacejkaPlotTool teardown leak. Play stopped on the clean SliderDistance world. The new menu controls and CSV format compiled. A manual UI and export pass remains open.

**Local evidence.** Under `RadioAcousticsLab/VoiceBench/Engine`, `voicecost.csv` contains the timing runs. `mic01` is the pre-trim peer run, `mic02` the corrected local run and `mic04` the extra eight events. Each has raw WAV, timed text and CSV. The incomplete `mic03` capture was excluded. See the local README for the three listening reels. The private replay bank and helper have been removed from the loaded test addon.

### Native radio delivery

30 December 2026 · Reforger 1.9.0.42 · private dedicated server and two diagnostic clients. The test drove the broadcast and proximity actions, counted native capture and receive events and sampled the HUD. It supplied no receive callbacks. Both players used US PRC-68s on 32 MHz.

The separate vehicle filter chain introduced with direct acoustics reproduced the failure on SliderLocal and an Everon test layer. Capture continued and direct speech arrived, but neither client received radio callbacks. Stock Everon and the December 27 graph passed. Moving both low-pass filters to the end of the existing direct chain restored both directions on both maps. Each Everon listener counted 179 radio callbacks and 68 direct callbacks.

On SliderLocal the driver selected the M1025 rack with the personal radio off. The fixture held the channel action across frames and suppressed synthetic release events until key-up. The server reported the rack keyed at 32000 kHz. The outside PRC-68 counted 176 radio callbacks. The reply arrived on Radio_VoiceListener with the handset returned. Both endpoints displayed 32.000 MHz on send and receive. These checks cover routing and HUD state. Physical keyboard input, audible quality, panel attenuation and full-match performance remain unmeasured.

### Voice listening study

26 December 2026 · Offline, using hardware from `de983ec`. [Reference recordings, circuit terminology and next trial](RADIO-VOICE.md). Open the sibling `RadioAcousticsLab/VoiceBench/Listen.html` with its local exports folder. No changes to live audio. Scores below apply only to these inputs.

**Reference and method.** The Utah IC-91AD slow sweep gave +5.56 dB at 450 Hz and −11.37 dB at 2,450 Hz relative to 1 kHz. Fit a high-pass and low-pass biquad to 14 samples of the right FM channel from 325–2,450 Hz. RMS error was 0.14 dB on those points. Fitting halfway between Patrol and this response gave 0.13 dB error against that midpoint. The test source and recording are part of the response. No calibration of a PRC-68 is implied.

The detailed FM path uses speech filtering, complementary emphasis, deviation limiting, complex FM at 96 kHz, band-limited receiver noise, phase-difference detection and output EQ. The listening tests use the generic 3 kHz rated swing, 5 kHz limit and 16 kHz IF. Hardware examples use the actual table. Two authorized local voices compete in the collision with a 300 Hz carrier offset and a scripted change of lead. Neither the offset nor the fades are claimed as typical field measurements.

**Blind listening.** Two independent AI reviewers heard the same 14 candidates under separate randomized assignments with five reference excerpts. A third heard nine candidates and three references in a new draw, swapping talkers and including two revisions. Each received just numbered audio, the type of link and which clips served as context. No methods, scores, expected answers, previous verdicts or identity keys. The candidates were 4.85 or 5 s long. These are listening judgments, not a panel of players. No paired weak-link or collision capture was available.

| Question | Most comfortable or preferred | Most realistic |
| --- | --- | --- |
| Clear FM, NTIA words | Both included Balanced FM first. One tied it with the darker fit. | One tied Balanced with the darker fit. One chose EQ change only. |
| Clear FM, recorded mic follow-up | Light receiver above Patrol and Balanced. | Light receiver tied with Patrol. |
| Weak FM, both rounds | First two chose steady hiss and detailed FM respectively. Third chose steady hiss. | All three chose stronger crackle. Both first-round listeners ranked it last for comfort. The quieter follow-up crackle lost on both counts. |
| Digital, clear | All three chose filtered speech alone. | All three included AMR-NB first. One tied it with Codec 2. |
| Digital, missing bursts | Both tied the hard mute and one-frame repeat. | Same tie. Several bursts fell in quiet speech. No basis to buy a delay buffer yet. |
| Two analog stations | Split between mixing and capture. | Both chose capture. One found the pitched buzz tiring. |

**Level control.** Mono 24 kHz exports target −27 LUFS with a [BS.1770-style meter](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I%21%21PDF-E.pdf). FFmpeg independently measured −27.3 to −26.6 LUFS and at most −2.9 dBTP across 61 files. The page offers 59 distinct clips. Two additional Classic renders use the generic channel fixture. The original blinded excerpts were downsampled to 16 kHz and inadvertently metered as 24 kHz. Rechecking the saved draws at the right rate found at most 0.254 LU within a candidate group and 1.165 LU across contextual references. Retained the original draws and corrected future exports. The reviews refer to the original draws.

**Speech detail.** [Short-Time Objective Intelligibility](https://sps.ewi.tudelft.nl/pubs/Taal2011_1.pdf) against the same input after a single bounded delay alignment. These comparisons used 7.35 s excerpts. Scores are not word accuracy, realism ratings or comparisons of identical RF conditions. The microphone and NTIA full-band Opus demo have different starting spectra.

| Candidate | Recorded mic | Test words |
| --- | ---: | ---: |
| Patrol graph approximation | .929 | .889 |
| Balanced detailed FM | .919 | .957 |
| Light receiver | .979 | .978 |
| Strong crackle | .891 | .774 |
| AMR-NB | .898 | .908 |
| Codec 2 | .864 | .898 |

The EQ-only candidate had the smallest mean absolute spectral difference from NTIA simulated FM on matched words, 1.86 dB in twelve log bands from 300–3,200 Hz. The dark fit differed by 7.59 dB. Filtered-only digital was spectrally closer to P25 half rate than AMR-NB, yet listeners favored the codec texture for realism. A single spectrum does not select a winner.

**Signal and gating.** With a 1 kHz tone, the detailed FM detector's median SINAD over five noise seeds fell from 25.83 dB at 10 dB carrier/noise to 20.79 at 8, 13.31 at 6 and 6.81 at 4. This illustrates threshold behavior, not a replacement for the game's squelch. All 1,072 simulated releases reached exact zero after a 5 ms final ramp. Native VoN buffers and the game's PTT callback delay are outside that test. The device matrix passed 64 analog, four synthetic digital and 32 incompatible silent cases.

**Performance open.** Python and SciPy, 31 warmed runs on one second of mono audio per method. Median / 95th percentile ms were 0.117 / 0.124 for EQ, 0.424 / 0.507 for the light receiver, 1.094 / 1.113 for the weak proxy and 10.196 / 10.288 for detailed FM. No file access, codec process launch, multiplayer, script-control or game mixer cost is included. These are comparative offline measurements. Repeat in Peer Tool before assigning a performance pass.

### Whole-frame cost against no mod

26 December 2026, commit `391b492`, Ryzen 7 9800X3D, PerfBench scene on Everon with 64 radio operators and 12 vehicles. The scene script has no mod references, so the identical scene runs with and without the mod. Frame rates were uncapped. Simulated callers entered where delivered packets and hardware reports arrive.

**Decision** — No optimization and no new performance setting. Nothing measured was large enough to justify giving up realism.

**Working budget**, chosen after these measurements: average script work within 1.5% of a 60 fps frame (0.25 ms), and no more than 2 ms in any single frame.

| Real game client, 640 x 360 | Whole frame | Mod script per frame |
| --- | ---: | ---: |
| No mod, three runs | 3.64-3.65 ms | - |
| Mod, no call, readout off | 3.68-3.72 ms | 0.017 ms |
| Mod, no call, readout on | 3.61-3.64 ms | 0.016 ms |
| Mod, one moving caller, readout on | 3.67-3.70 ms | 0.026 ms |
| Mod, four moving callers, readout off | 3.65-3.71 ms | 0.035 ms |
| Control, about 0.18 ms of added work | 3.89-3.92 ms | - |

The control shows the frame clock can see a cost of that size. Differences under about 0.05 ms are within the spread. A build with diagnostics gave the same results in one run.

**Repeated at 2560 x 1440** on an RTX 5090, with default graphics settings, full resolution scale and vertical sync off. The log confirmed a 2560 x 1440 back buffer in every run.

| Real game client, 2560 x 1440 | Whole frame |
| --- | ---: |
| No mod, six launches | 3.41-3.63 ms, mean 3.51 |
| Mod alone, no call, three launches | 3.39-3.73 ms, mean 3.55 |
| Mod with the caller script, no call, readout off or on, three launches | 3.59-3.73 ms |
| One moving caller, same launches | 3.64-3.72 ms |
| Four moving callers, same launches | 3.57-3.82 ms |

Launches differed by up to 0.3 ms, more than the effect. A second test switched the mod's per-frame client loop on and off every 3.5 seconds inside one running game. With no call, the loop cost 0.006 ms and 0.036 ms per frame in two runs, about 0.02 ms on average or 0.6% of a frame. The script clock gave 0.018 ms idle, 0.025 ms with one caller and 0.033 ms with four. Judge client changes with the switched test, not by comparing launches.

| Dedicated server | Result |
| --- | --- |
| Nobody talking, three pairs | 0.74 ms per frame with the mod, 0.79 ms without. The difference is run-to-run variation. |
| Ten moving talkers, one report a second each, 32 enemy listeners on their frequency | 44-46 ms of script per second, or 0.75 ms per frame at 60 fps. The queue holds single frames to 2 ms. |

The loaded server case is over the average budget. Nearly all of it is fresh terrain paths to enemies on the talker's own frequency. It is a deliberate extreme, and `RadioInterference` already turns that work off.

| Part | Cost |
| --- | ---: |
| Fresh terrain path, 500 m to 5 km, 64 to 256 points | 0.05-0.22 ms |
| Listening to four callers at 25 m/s, headless | 0.043 ms per frame |
| Voice volume refresh for 60 players, about 13 times a second | 0.115 ms |
| Voice volume markers for 60 players, every frame | 0.013 ms |
| Transmitter cover check outdoors | 0.006-0.007 ms |
| Routing one empty radio message to 64 radios | 0.05 ms |
| Routing one hardware report to 64 radios, no players attached | 0.11-0.12 ms |
| Crowding scan per nearby player (earlier build) | 0.006 ms |

**Not covered** - Real connected players, sending reports to each of them, network bytes, live microphone audio, slower computers, and modded maps in this whole-frame test. Headless parts stub the audio writes.

### Connected server check

A dedicated server ran the same Everon scene with one 2560 x 1440 game client and four headless clients on one PC. The headless clients keyed backpack radios for four of every six seconds through the mod's real client report, two on the player's side and two on an enemy key at the same frequency. The game client saw clear calls, an overlapping caller and enemy interference. There was no microphone, so test code stood in for voice packets.

| Server frame limit off, two runs each | Server frame | 1440p client frame |
| --- | ---: | ---: |
| No mod, clients connected and silent | 1.07, 1.09 ms | 2.94, 3.58 ms |
| Mod, recording off, clients keying | 1.08, 1.06 ms | 3.68, 2.99 ms |
| Mod, recording on, clients keying | 1.06, 1.05 ms | 3.03, 2.90 ms |

The server showed no measurable cost. The client landed near 2.9 or 3.6 ms with and without the mod, so launches cannot resolve its cost here. In the 60 fps run the server's radio work took 1.2 ms per second, with a 2 ms peak in one frame.

**Recorder cost**, timed over 100,000 calls: about 0.0002-0.0003 ms per server frame and 0.0006-0.0007 ms per client frame while recording, and 0.0001 ms per client frame while off. Each file write took at most 1 ms, once per interval. The client's timer total covers all of the slider's per-frame work and came to about 0.8% of a frame.

Not covered: internet latency, real voice, more than five connections or a second PC.

### Moving handset leads

29 December 2026, Workbench 1.9.0.42. Recheck [the vehicle cord](RADIO-CORDS.md#using-a-humvee-receiver) when the attachment, solver or collision layers change. The fixture uses a real M1025, a seated character, a door opened from outside and the normal handset action. A separate fixture moves one tip along fixed trajectories in vehicle coordinates for reproducibility. The release contains neither fixture.

**Cost of discovering a contact.** Three batches of 5,000 segments from the same RT-1523 towards the driver side in an occupied Humvee. The script timer includes the same endpoint calculation in each batch. Empty loop median was 1 ms.

| Probe | Median per batch | Blocked paths |
| --- | ---: | ---: |
| Centre ray | 22 ms | 4,389 |
| 10.5 mm sphere | 240 ms | 4,399 median |
| Ray followed by a sphere on a miss | 33 ms | 4,535 |
| Sphere followed by a ray on a miss | 254 ms | 4,535 |

Both orders kept all contacts detected by either test in this fixture. A sweep could miss the window while the ray hit it. A ray could pass beside trim where the wire would scrape. The faster ordering benefits most during blocked searches. Every clear path still needs both. This is an isolated query test. Total script time also includes the contact solver, character pose and mesh updates.

**Native joint trial.** A separate rig in free space used [dynamic capsules](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfacePhysics.html) and [physics joints](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfacePhysicsJoint.html) at 60 Hz. Both handles were held 2.22 m apart. Fourteen links and two endpoint bodies used 15 joints. The ball joints settled with about 44 cm of drop and a maximum 20 mm separation between link ends. With eight links the comparable values were 29 cm and 14 mm. The 14-link spring variant settled with about 63 cm of drop. The springs intentionally allow extension. These observations depend on the selected mass, size, damping and engine settings. They do not measure native solver cost. A flexible cord with two fixed sockets and no impulses on people benefited from a local constraint solve and collision queries.

**Continuity.** A whole-line shortcut could move the wire through the rear window. Replayed the front opening, travel behind the closed rear door, a reversal, the outside of the open door and a low hand. A centreline-only test missed contact on the rendered spring. The repeat checks the skin guides at the winding radius plus the jacket, records rejected frames separately, and tracks which side of the pillar the cable crosses. The pillar measurement is a test assertion only. The runtime has no routing table.

**Door geometry.** On the open M1025 driver door the moving box reached x = −1.963 m in vehicle space. The owner bounds ended at −1.735 m. World rays missed part of the outer panel. For moving boxes outside the owner bounds the solver also tests the ray in the box's own axes. It composes the direct body and shape transforms. The individual geometry world transform reported the closed pose in this fixture. The runtime reads the actual dimensions from physics. It has no door coordinates, preferred side or fixed intermediate contacts.

**Matched probes.** Four equipped occupants, the same door, RT jack and two reversible walks, 234 updates per walk including 58 forced stationary samples. A separate untimed pass checked each of 58 intervals between mesh guides at its extended radius, with the jacket included. The timing covers the solver and guide preparation, without drawing, in three rotating batches per walk. All variants had the live moving box check. The numbers describe this build on one host.

| World probe | Median around door | Median past rear window | Frames touching geometry out of 468 |
| --- | ---: | ---: | ---: |
| Centre ray | 98 ms | 73 ms | 398 |
| Centre plus four offset rays | 195 ms | 131 ms | 398 |
| Sphere at 15 mm | 187 ms | 127 ms | 0 |
| Ray then 15 mm clearance | 188 ms | 150 ms | 0 |
| Ray then 19 mm clearance | 242 ms | 157 ms | 0 |

The centre ray also missed 13 centreline intersections in the rear walk. Four peripheral rays protected the centre but left the outer turns touching the vest. A ray is a useful early rejection in blocked searches. Checking width on surviving spans costs more when the line is already clear. The 15 mm variants above cleared the two driver walks. Additional hand heights and seats exposed occasional contact against arms and equipment, so the broader test includes all four doors.

**Occupied vehicle replay.** With the 19 mm query radius and a 2 mm subdivision tolerance, the test moved a tip through five out-and-back trajectories from each of two connector poses at all four open doors, one door at a time. Four US characters occupied the seats. All 9,360 sampled poses crossed the intended opening. There were no rejected poses or detected intersections across 542,880 guide intervals. This run included the endpoints of a simulated speaker jack and the direct radio jack. The synthetic test deliberately exercised geometric reach beyond the normal breakaway. It did not exercise the server release, graphical frame time or every possible loadout.

**Station checks.** The fitted LAV commander panel and intercom followed the turret through a 66 degree sweep. All nine LAV seats and the armed Humvee positions were checked separately. The C-2298 has independent RAD and INT jack actions. The FFCS momentary override returns to VOX. The amplifier recovers after power and breaker changes. A second private test verified all four Humvee door pickups and return on closing, with the single parked receiver and live receiver taking turns. Test speech and shared routing separately from the visual checks.

**Coil clearance.** Retest the occupied four-door fixture with the low pull aimed past the door's outer edge. At the right rear corner the old guide adjustment pushed the spring 3.06 mm into the moving panel even though the line connecting the original bends had room. Confirmed by minimizing distance from each affected interval to the oriented solid and subtracting the current jacket radius, independently of world traces. Project only the inward part of the guide correction onto that panel's tangent. Use the same cached physical box for the adjustment and leave the cable endpoints and simulated length alone. After the change, low pulls from both sockets at 20 different speeds passed 12,088 poses and 701,104 guide intervals with no detected intersection, rejected pose or change of opening.

**Motion and return, 29 December 2026.** A nearly stationary hand could make a free chain hit the same sleeve on successive ticks. The supported solver keeps the contact order and integrates the remaining sag. Run the recorded 120 hand positions and original frame times three times from the same LS-671 socket, with 24 settling samples before each run. Across 357 frame intervals, guide 44 moved 2.32 mm RMS in the earlier prototype and 0.188 mm with the supported solver. Its largest step fell from 8.76 to 0.515 mm. The free end stayed within 0.26 mm of the target. All distances come from consecutive native poses in the private fixture.

A second test extended and relaxed the cord across the transition to free motion at 30, 60 and 120 Hz. A near-straight initialization used to erase the rendered dip on release. Carrying the last drawn sag into the free chain cut the 60 Hz transition from 67.19 to 2.67 mm on the long lead and from 39.60 to 2.06 mm on the short one, including motion of the pin. All six transitions stayed below 4.58 mm.

For the release test, log the last ordered contact line in mount space. Track the flexible end at every drawn frame until the return reaches the final 30 cm of docking. Check that it stays within 2 mm of that line and that paid length never increases by more than 3 mm. Continue checking attachment to the receiver and arrival at the hook through the docking movement. Using the real loan path, manual return, overreach and closing an occupied Humvee door all reached the hook. At 7.56 m a viewer used to lose the return with the loan. The same viewer now received 12 poses over 0.40 s, including the hook. At 30.41 m that loan created no return and its rack and cord views were already gone. Pole trials in both directions took 392–399 ms. Neither reversed direction during unwrapping. The largest socket error on those runs was 0.74 mm. A separate 504-sample reach replay found 18 early releases when a slow server reused the client's small per-frame slide limit. Scaling travel on the authority cleared those false releases while an actual overreach still returned the handset.

**Crew leads.** Move the shoulder ends of four seated leads by sinusoidal offsets of 56, 27 and 69 mm on the three axes at 60 updates per second. Time 300 successive updates of all four from script. The earlier version took 246 ms and 2,400 constraint passes. One damped pass per crew lead took 72–132 ms across six runs with 1,200 passes each. The median was 98 ms, or 0.327 ms per update for all four. With constant pins after settling, 1,200 forced calls took 5–8 ms and performed no solves, probes or writes.

The nine-seat LAV test used real seats, scripted crew and the same controlled movement. Five batches of 250 group updates took 243, 244, 254, 264 and 281 ms with guide readback disabled. That gives a median of 1.016 ms per update for all nine. A separate diagnostic sampled every third guide on each moving lead. For the three camera tests, peak movement fell from 69–95 mm to 3.4–11.8 mm. No sampled guide exceeded 15 mm on the repeat. Turning the camera away from the nine wearers for 2.46 s produced no lead frame callbacks, solves, probes or mesh writes. At 30.27 m none of the nine had a local view. Over 3.82 s they made 45 camera checks in total and ran no wire updates. All nine resumed when the camera returned to 1.58 m.

The final four-seat test recorded 600 advances in 2.50 s at 1.39 m, 120 in 2.71 s at 7.04 m and none at 14.97 or 30.06 m. Facing away at 1.39 m also stopped all advances, probes, mesh updates and collar reads. The four wearers made 24 camera checks in 3.99 s at 30.06 m. Moving back to 1.39 m restored all four, with 528 advances in 2.20 s. These are local script and native-call timings with scripted occupants. They do not measure GPU time, remote voice traffic or a nine-client mission.

### Stability at a wound post

30 December 2026 UTC. In BenchMotion, take the desk handset out to the right of the white post, walk around the far side and stop facing it. The hand stayed nearly stationary while the incoming leg of the coil snapped up and down. On one frame the worst guide moved 101.9 mm as the hand moved 0.72 mm. The width probe kept discovering the post that already owned the winding. Increasing the visual radius by 4 mm stopped that but also lifted the cord off the surface.

**Realism — passed in this scene.** Move only the probe clear of the winding. Use the actual tangent once when joining to the coil. The second live run had 600 updates with no extra contacts or jumps over 3 mm beyond hand travel. Peak guide motion was 0.65 mm or less. After a one-second warmup, replay four seconds of hand sway at 30, 60, 120 and 200 Hz. Peak excess motion stayed below 0.4 mm. Faster sweeps in both directions at 120 Hz stayed below 0.8 mm. A full extra turn stayed attached. The stationary replay showed no drift. Raked, tapered and irregular supports still depend on the cylinder estimate.

**Performance — partial.** The 120 Hz sway replay made 120 span sweeps over five seconds including warmup. The test forced a refresh every five steps. A separate four-second reproduction with the overlapping probe made 403 sweeps in the same refresh regime. These count attempts to resolve the incoming leg, not individual engine ray calls or total frame time. The moving coil updates its tangent after 0.3 mm of hand travel. The checks for an unwrapped cord are unchanged.

### Held radio connection

**Realism — partial.** In local Workbench Play a CT-3 connected to the PRC-148. A private probe compared the first rendered ring against the plug's live `i_cable` and the last ring against the chest switch after animation. During pickup the previous gap reached 120 mm. During a four-second pitch sweep (±0.5 radians at 6 radians/s) 542 of 954 frames exceeded 2 mm, peaking at 63.63 mm. Following the animated plug reduced peak error to 0.149 mm on pickup and 0.150 mm over 941 frames of the same sweep. Clicking the socket in inspection removed and reconnected the plug. Repeated inspection turns peaked at 0.153 mm over 1,951 frames, with the chest end within 0.006 mm. In the open position the cap joint measured (−46.85, 201.21, −6.55) mm in radio space. Closing returned it to (−17.30, 209.00, −6.55) mm. Remote observation and other character rigs remain open.

**Performance — partial.** Three batches of 1,500 calls on one raised radio measured 0–1 ms total for checking a stationary tip, 8–9 ms for alternating 3 mm movements with a partial update and 35–44 ms for rebuilding all 45 rings. These are script and bone submission times using a millisecond timer, excluding solver, GPU and frame scheduling costs. A separate 386-frame stowed sample recorded zero steps and zero draws of the lower cable.

**Pickup and motion before adding socket resistance — partial.** Before the change, an ordinary draw put the cable over the PRC-148 screen in 348 of 428 sampled frames. Steering only the first two links behind the plug allowed the cable to slide back across the display within half a second. Guiding the upper half on draw and checking the link crossing at the rear face cleared the screen and keypad in both PRC-148 draws (518 and 571 samples) and both PRC-152 draws (563 and 565). These checks project the ring centres onto the front in first person, starting 250 ms into the lift. The PRC-152 used the same test rectangle for comparison. Turning the 148 through inspection allowed the lead to slide forward again.

The largest consecutive change at the PRC-148 middle ring in chest coordinates fell from 1.01 to 0.18 mm at idle and from 17.09 to 2.19 mm through the pitch sweep. The PRC-152 measured 0.093 and 4.54 mm respectively. The samples were local, roughly four seconds each at 396–492 frames/s. Frame-to-frame distances depend on frame rate. Recheck slower systems and remote animation before generalizing.

**Bend cost before adding socket resistance — partial.** Three batches of 1,500 moving updates with 3 mm alternating displacements took 39–41 ms for the interpolated curve (26–27 µs per update) versus 35–36 ms for a direct full redraw. After settling, 1,500 partial corrections took 8–9 ms. Updating the rendered bend adds no world queries or physics steps. This measures only the local cable update and bone writes.

**Socket rotation — partial.** Local Workbench test with a 40 mm bend radius. After a sudden 90° change in pull, the first free link turned 36.7° in 200 ms at low tension and 82.9° at 55% tension. At 95.5% tension, the earlier response measured 95.2° at that point. Shortening the damping time from 38 to 12 ms reduced this to 91.4°. A reversal at sample 96 settled within 0.04° of −90° by sample 220 at each load. The axial sample stayed straight. These are gameplay settings, without calibration against real rubber.

With the full chain and both endpoints fixed, rotate the socket through 90°, reverse to −90° and return to centre in 5° increments at 60 Hz. The unkeyed control stayed asleep. At 0.28 and 0.59 m horizontal separation, both keyed chains woke, followed the socket with at most 5.8 mm of first-link movement per step, kept zero endpoint error and went back to sleep within the 340-step run.

**Held motion after adding resistance — partial.** During rapid forward and reverse movement a correction near the hand pushed one node 156 mm while the plug moved 3.2 mm, moving the middle ring up to 25 mm in one frame. Spreading corrections over substeps and smoothing the free bend reduced the largest middle-ring step to 7.8, 5.6 and 6.7 mm on three local runs at 230–280 frames/s. The tip stayed within 0.15 mm of the plug. The idle and pitch checks reached 0.27 and 6.54 mm per frame. The final four draws had zero screen or keypad crossings in 669 samples on the 148 and 687 on the 152. Turning the 148 could still bring the wire in front of the screen.

**Local cost after adding resistance — partial.** In three further batches of 1,500 updates each, unchanged tips took less than one timer tick per batch, partial corrections took 9–17 ms, moving interpolation took 46–55 ms and a full redraw took 37–70 ms. That gives roughly 31–37 µs per interpolated update. This excludes active collision solving, other players and GPU time. The new angular response uses existing solver steps, attachment transforms and the 90 ms equipment inspection. It adds no rays or network updates.

### Desk handset and rack clearance

30 December 2026 UTC. BenchMotion, standalone RT-1523 on its mounting plate. Take the handset from behind the set, crouch, go prone and stand again. Repeat from the front and both sides, then start crouched at the back. Return the handset after each run.

**Realism — partial.** The former route moved to the edge beside the socket as the hand dropped below the tabletop. In the rear reproduction the largest displacement among 25 samples along the line in one update was 408.6 mm. The handset end moved at most 8 mm per update. With a continuous span from the plug, the largest sample displacement through the rear stance cycle was 15.2 mm. All five runs returned to the cradle.

Across 12,734 recorded updates, the instrumented client read the coil guide joints and sampled between them. No sample entered the combined radio and mount envelope, tabletop or apron after allowing for the winding and jacket. The smallest estimated margins were 1.2 mm at the case and 10.1 mm at the table. These are measurements against simple collision volumes in this scene. Different props and obstructions can give different results.

**Performance — partial.** The rack adds one cached box to the existing segment tests. A first observation from below can also probe for a support. There is no extra recurring timer or visibility ray. Timed in isolated Play with the real rack as the origin, 1,104 client steps at 16 angles took 27 ms total. Another 208 coarse reach steps, 656 low-start steps and 516 steps pulling the end under the table and back also cleared. All 2,484 steps produced a valid route. These timings cover the span solver only. Remote interpolation and other tables remain unverified.

### Observing a handset

A private test world on Reforger 1.9.0.42 used two local diagnostic clients and a dedicated server. The operator opened the LAV rear door and took the H-250 through the normal handset action. Initially the observer saw a raised empty hand at 2.54 m. The call was already replicated, but one rejected cable path kept the grip at zero. At 21.74 m the entire view stopped, leaving the wrist 0.64 m from the head.

**Presentation and replication.** In a separate run the second client joined after pickup and saw the receiver and coiled lead. Moving the observer about 4.6 km away deleted the caller's local character. On returning, the observer saw the ongoing call again. Repeating the unload and hanging up before the observer returned left the hand down and the watcher stopped. The first unload exposed a finger reset against a deleted skeleton. After the cleanup guard the clients logged no script exceptions. The local server still logged stock identity errors because it had no BI backend connection.

A small receiver could be culled independently of a raised hand. With the hand attachment inheriting parent visibility, the observer saw the phone at 22.7 m and 38.5 m in magnified views. At 38.5 m the wrist was about 0.20 m from the head and dropped to 0.56 m on release. Re-borrowing restored the grip. At 74.7 m the receiver was attached, the engine reported it rendered and the wrist was 0.21 m from the head. Visibility still depends on the streamed character and endpoint. These checks cover one vehicle and local connections. High latency, other loadouts and voice playback remain ungraded.

**Performance.** In a 2.27 s stationary sample after stream-in, the observer counted 68 view steps and 17 span solves, about 30 and 7.5 per second. Moving from 22.7 m to 38.5 m left the solve count at 38 over 4.47 s. The observer kept a wrist child and used the existing slow link check. No new replicated fields or per-frame messages were added. Counts measure work frequency for one call. CPU and GPU time with several simultaneous calls remain open.

### Wire frame usage

30 December 2026 UTC. The [crew visibility tests](#crew-visibility-and-moving-contacts) below describe the first pass. The following tests cover the subsequent changes to sampling, contact recovery and skinning.

**Performance — partial.** In the Workbench frame statistics, one moving sample showed 252.5 µs for GRAY_LeadView, 79.0 µs for GRAY_LeadPath, 64.7 µs for GRAY_LeadSpan and 46.6 µs for GRAY_LeadCoil. Step, Advance and Sweep call into one another. Adding those times would count some work twice. The lab also had per-frame clearance samplers. Those were disabled for the timing runs.

A fixed-pose comparison averaged 125.9 µs to draw the supported coil. Writing its 106 joint transforms alone took 6.5 µs. Carrying the previous orientation along the curve with periodic normalization reduced the draw to 111.7 µs in that test. The solver now also compares the cleared curve to the last mesh it actually sent. Changes in shape or distance along the cable of 0.3 mm or more cause an update. Changes to the connector axes or flexible length can trigger one sooner. This preserves the full coil and prevents small changes accumulating unnoticed.

With a crew patch and a raised phone on the same local wearer, repeatedly reverse direction in the driver's seat. Run 6.2 seconds each at 60, 144, uncapped, 144 and 60 callbacks per second. The harness paces the wire callbacks, leaving game rendering uncapped. Sum the two views' post-frame times and station checks, then divide by the number of handset frames. The baseline includes the first visibility pass. The timer resolves whole milliseconds, so these are aggregate script estimates on one machine.

| Callback rate | Earlier µs/frame | Updated µs/frame | Earlier span probes/s | Updated span probes/s | Earlier coil rebuilds/s | Updated coil rebuilds/s |
|---|---:|---:|---:|---:|---:|---:|
| 60 | 543 | 520 | 954 | 990 | 60 | 57 |
| 144 | 409 | 337 | 2,244 | 1,906 | 143 | 112 |
| Uncapped | 415 | 338 | 3,275 | 2,876 | 197 | 160 |

The 144 Hz sample saved about 18% of the measured script time. At 60 Hz the difference was small, probe count rose and one span update was unable to publish a clear route. The previous valid route stays in use until a retry succeeds. A span probe can include a ray and sphere sweep. Contact paths varied between runs and the uncapped rate changed from 197 to 191 Hz. These results do not establish a change in game FPS or GPU time.

With four seated crew in view, 320 solves, 566 span probes and 320 mesh updates ran in 1.33 seconds. Looking away for 1.34 seconds left 56 ordinary station checks and zero wire callbacks, solves, probes or mesh updates. At 31.36 m only eight range checks ran over 1.32 seconds. The median of six batches of 300 forced updates for all four moving headsets was 0.288 ms per group update, close to the earlier 0.30 ms. Three settled batches took 0.013–0.017 ms per group update with no solves or draws. Sleeping and culling made the largest difference for the crew.

**Realism — partial.** A fixed 60 Hz limit missed fast hand movement. The final version permits early handset samples based on the last measured wrist clearance. It reuses the existing contact data without an extra cast. In a separate clearance pass, 2,962 headset samples and 2,964 coil samples stayed outside the hand and sleeve margins. For 900 handset updates the median was 12 span probes, the 95th percentile was 20 and the maximum was 61. All 12 turns back into view restored a valid visible route in 3–91 ms. One turn needed retries.

In the final crossing tests, 12 moving soldiers and 12 moving props (six barrels and six crates) crossed a 2.40 m lead and moved back. Both the visual and server paths cleared and returned to the original length in all 24 runs. The earlier rifle contact discrepancy below remains a limitation for more complex wraps.

In the desk test a soldier crossed between a stationary caller and the radio. Measured reach increased from 1.65 to 2.22 m before automatic release. The lead reeled back and the handset returned to the cradle. The 255 samples recorded no rejected route.

### Crew visibility and moving contacts

First pass on 30 December 2026 UTC, before the [frame usage changes](#wire-frame-usage). The private BenchMotion world used the Slider scripts with counters in a separate addon. The client runs the visibility check when the station already samples nearby wearers. It adds no timer or line-of-sight ray. If any part of the run is in view, the whole cord stays eligible for simulation. The server still measures reach independently.

**Performance — partial.** Animate four M1025 headset leads, look through the left window, then look back at the leads. Repeat from 31 m. These are counts over each interval, including all four leads.

| View | Time | Solves | Contact probes | Mesh updates |
|---|---:|---:|---:|---:|
| Left window, previous code | 1.24 s | 150 | 258 | 150 |
| Left window, updated code | 1.33 s | 0 | 0 | 0 |
| All four leads in view | 1.28 s | 308 | 505 | 308 |
| Outside at 31.36 m | 1.26 s | 0 | 0 | 0 |

The hidden patches stopped their frame callbacks. At 31.36 m all views had retired and the four wearers made eight range checks. With a raised phone hidden for 1.08 s, 224 callbacks maintained the grip with no sleeve tracking, span solves, cable probes or skin writes. Lifting, exchanging and returning a handset, moving a plug and winding a lead outside the vehicle remain active while looking away.

The camera test took 1–23 ms for 10,000 decisions on one lead, or about 0.1–2.3 µs each depending on the view. Six batches of 300 forced updates with four moving patches took 86–95 ms each, a median of 0.30 ms per update for all four together. Three settled batches took 6 ms each without probes or skin writes. These are script timings on one PC. GPU cost, network latency and scaling across occupied vehicles remain open.

**Visibility — partial.** Sweep through 24 headings and five elevations from inside and outside the cab. Compare the decision to spheres at actual skinned joints. For four patches the engine marked 647 of 960 cases as rendered. The combined test kept 132, including all 117 with a visible joint. In another 240 views with a raised handset and a single patch, it kept 55 handset cords and 39 patches, including all 47 and 27 respectively with visible joints. An opaque dashboard can still hide a cord inside the field of view.

**Looking back.** During steering, alternate between an outward view for 252–438 ms and the handset view for 347–426 ms. Time the first update with the handset visible and a valid route. Of 98 turns back, 98 reached that state before the test switched views. Median time among those was 52 ms, the 95th percentile was 90 ms and the maximum was 93 ms. This includes the wait for the next station check. It does not measure the display pipeline.

**Contact — partial.** Raise the receiver and steer in both directions with a patch still fitted. The wearer is excluded from the world casts, so two capsules follow elbow, wrist and knuckles. These approximate the sleeve and palm. For each of the two cables, 1,750 centreline samples across 5 steering reversals showed no clearance violations at thresholds of 69 mm from the forearm axis and 56 mm from the hand axis.

**Recovery — partial.** Replay routes 0.05–1 s out of date while steering. In the first comparison the original solver accepted 3,037 of 3,188. Pulling a trapped tangent back along the two neighbouring legs kept all 3,037 and recovered 138 more. Up to eight attempts at a frozen pose cost 151,908 segment checks in total, versus 69,834 without recovery. This deliberately concentrates failures. In play the solver keeps its budget of 280 checks per attempt and spreads retries over later samples. A check can include a ray and a sphere sweep. A failed solve retains the previous valid route.

A further paired test compared the single-bend repair with a version that also checks the neighbouring bend and can move a trapped pair together. Both paths had up to eight attempts in the lab.

| Frozen input | Pairs | Both cleared | New only | Previous only | Neither | Previous checks | New checks |
|---|---:|---:|---:|---:|---:|---:|---:|
| Recent routes | 3,319 | 3,266 | 45 | 0 | 8 | 196,758 | 122,204 |
| Spoke between two bends | 200 | 34 | 166 | 0 | 0 | 375,995 | 32,101 |
| Incoming section against the wheel | 181 | 109 | 68 | 0 | 4 | 106,731 | 31,956 |

The last two rows reuse measured stuck shapes as the arm and wheel turn. These counts concentrate on contact failures. A longer route may still be valid. The recent-route comparison produced 2 increases over 5 cm, the largest 14 cm. The solver kept the last clear route when both versions failed.

**Moving supports — partial.** The private GrayWireCatchLab sampled the visible path every 50 ms and the server path every fifth sample. A moving prop and a soldier each crossed a 2.40 m lead in 12 trials. Both paths returned to their initial length. In 12 separate trials the free end circled an equipped soldier through 310°. Moving the soldier 0.70 m sideways with fixed endpoints lengthened both arms of the cord in all 12 runs. The rendered route reached 4.15–4.78 m and the server measured 4.21–4.79 m. Unwinding recovered the 0.47 m direct span in all 12.

These trials continued past normal release to test unwinding. In two of 12 additional chest-height trials, a rifle retained a visual contact after the server had cleared it. The resulting length difference could briefly exceed a metre. Crouching and going prone cleared all 12 on both sides. The cord exerts no force on the soldier or prop.

**Door and desk checks.** With an occupied Humvee and the left door open, replay 28 recorded handset positions 18 times. Both solvers accepted all 504 samples. During a desk call a soldier crossing the cord increased the server length from 1.78 m to 2.28 m. After release the visible route shortened from 2.21 m to 0.15 m before the handset settled.

### Flexible cable ends

30 December 2026 UTC. Cold start in a separate Workbench project using the production [connector and cord code](RADIO-CORDS.md#motion-contact-and-stretch). The private fixture drove real attachments and sampled the resulting centreline. The measurements below are single-machine script timings. They exclude GPU cost, networking and live microphone audio.

- **Headsets.** Seven configurations covered field, crew, R-148, dual radio, listen-only, a hidden run and AN/PRC-68. Across 7,560 animated steps with 84 detail checks, the rendered endpoints stayed within 0.001 mm of their pins. The largest departure from a fitted sleeve axis was 1.01° up close and 11.45° with the distant mesh. The lower plug followed a 54 mm removal stroke. The captive gland stayed on its radio. The largest discrepancy between a measured plug bone and the simulated end was below 0.01 mm.
- **Loose ends.** Removing both direction constraints from a settled span woke the links. The first links fell 29 and 31 mm below the pins. The rendering pass added no sideways bias. After the span settled, restoring one direction woke it again. This checks free rotation at a known position. It does not create a dropped item.
- **Bending and cost.** Six moving spans covered sideways, downward, upward, short, extended and opposing pulls. In 7,200 steps there were no endpoint gaps or reversals in the ten rings nearest either plug. All six settled to sleep. These sweeps took 342 ms total including both mesh sampling paths. The separate head turns and rig changes took 252 ms for 7,560 steps, about 0.033 ms per step. These are stress tests. They do not measure an entire multiplayer frame.
- **In the LAV.** Across 25 samples of a seated head turn, the visible cable left the earcup and chest plug within 0.65° of their sleeve directions. The run kept its endpoints while the camera moved across both distance thresholds and back through first person. The earlier native bounds assertion during repeated rig swaps did not recur on the cold pass after giving each visual its own skeleton.
- **Handset regression.** Aimed pickup, lift, return and rejection at a different station passed for all nine LAV seats, four M151 seats and three M923A1 command truck seats. The isolated world had no live microphone input.

### Wearable audio connections

29 December 2026. [Controls, equipment and authoring](RADIO-CONNECTIONS.md). Ran in an isolated Slider project with a separate test addon. The harness invokes the production wheel, panel targets, station actions, controller requests and equipment callbacks. There are no test hooks in the release addon.

**Performance** — Partial. An initial in-engine comparison used the same equipped MPU5, solver, pose, visibility and camera with the previous procedural renderer and the two skinned tubes. Five batches per case, median wall time from the script timer, rounded to the nearest millisecond. The harness forces every active call, including the calls normally skipped at rest.

| Forced work per batch | Procedural mesh | Native skinned mesh |
| --- | ---: | ---: |
| 490 lower lead steps, stowed | 90 ms | 30 ms |
| 490 lower lead steps, raised | 95 ms | 43 ms |
| 430 upper lead redraws | 27 ms | 3 ms |

The independent visual comparison preferred 45 rings to 27 for the tight turns at the radio. The final choice uses the 45-ring patch and a separate 13-ring collar. The comparison predates the additional sleeve and webbing supports. These script timings omit deferred rendering, skinning and GPU cost. They do not predict frame rate in a crowded vehicle. On a nearby remote stowed set the lower lead was posed once and stayed idle. The server constructed no wearable. At a separation of about 30 m the remote set and desk views disappeared, while the connection stayed valid.

A repeat with the finished arm and vest fit measured 40 ms stowed and 46 ms raised per 490 forced steps. The steady stowed check took 11 ms per 8,500 calls with zero added steps. The five-batch seated check used an intercom, a driver in 6B2 and Lifchik and the other outlets inactive. Median cost was 7 ms per 1,800 stationary checks, 13 ms per 420 forced redraws and 48 ms per 370 forced active steps.

With steering inputs of 0, +48%, +95%, −45%, −96% and 0, each stopped pose went to sleep. Checked the 45 rendered samples and the connecting segments against the upper arm and forearm joint lines. The closest approach on the steering side was about 81 mm. The passenger's folded arm needed an outside route and the driver's raised arm needed an underside route. These are proxy clearances. A visual review covered both seat mounts, the inside and outside of the sleeve and a listen-only splice on the MG and ALICE webbing. A close view can still show an abrupt entry into a strap.

A local crowd test used 32 spawned characters with real PRC-148s in their inventory, all connected through the same production equip and visibility code. At 28 m all 32 connections remained valid and no views existed. At 13 m on approach, eight characters were in the 12–14 m band and none had a view. Moving into the group created 32 views. Across the next 7.38 seconds the lower lead step counter stayed at 32 total with zero post-frame calls. Head movement still produced collar updates. Turning away held the upper redraw count at 1,947 over 3.19 seconds, including 200 range checks. On departure the eight characters in the band retained their views, then all views were gone by 19 m. Disconnecting everyone stopped all 32 watchers. With the camera back in the group, the cumulative check count held at 5,256 for 3.93 seconds. This exercised local presentation on one machine. The network trial used two clients.

**Realism and operation** — Partial. Clicked the empty sockets and seated plugs of the PRC-148, PRC-152, PRC-343, MPU5 and FR50 with the actual handheld panel's hit test. Compared raised and stowed equipment, first and third person, and the desk, command truck and seated intercom. Verified four head pitches against the rendered CT-3 outlet with less than 0.8 mm of drift. Checked the R-148 earphone and captive switch, the H-161, integrated DH-132A and both TSh-4 variants. Checked stock and raised vest pouches, a switch to the Lifchik, and dropping the vest containing a connected radio. A disconnected button inhibited transmission on the selected set, and reconnecting it allowed keying. The handset and headset respected the same rack reservation.

A dedicated server and two clients exercised 21 steps. Both wearers selected their own portable. The observer saw a pocket shell while inventory was private, then the actual raised radio. Changing headset, going listen-only, returning to the pocket, occupying and freeing the desk, leaving relevance range, entering the same vehicle, switching from intercom to portable, exiting, losing the radio and disconnecting cleared or retained the intended lead. Requests targeting someone else's set or carrying old selection state left the current connection unchanged.

On the final cold load, all 427 field checks across the 63 server and client snapshots passed. The checks read connection type, visual presence, watcher lifetime, jack ownership, the hand and pocket models and the intercom and rack terminals. No cable or attachment errors appeared in the startup logs. The local multiplayer test world still logged missing AI world and unconfigured Bohemia backend messages.

The checks exercise state and routing decisions. They do not establish perceived speech quality. Repeat with live talkers, a physical controller, more seat animations, mixed third-party clothing and a crowded client before grading either dimension complete.

### Installed hardware and crew circuits

**Current scope.** The [equipment guide](RADIO-HARDWARE.md) lists the five stock portables and the installations used by Reforger vehicles. The tests below include experimental handhelds, packs and alternative vehicle antennas evaluated during development. Those extra presets were removed in 8b305aa. The measurements are retained for comparison.

**Stock equipment retest, 27 December.** The final solo Workbench build passed 38,382 assertions across 13 calls. A saved two-dial prefab with obsolete options fell back to its native PRC-68, retained two valid custom antennas and shared its power setting across dials. All 195 rack and compatibility checks passed. Five frequencies and 15 choices at each end gave 1,125 combinations with one terrain read. Three batches of 1,000 antenna changes took 4, 3 and 2 ms with no additional terrain reads. These are local script timings.

26 December 2026. See [equipment choices and sources](RADIO-HARDWARE.md). These tests used VoiceVolumeSliderDev with the separate GraySliderIntegration addon on SliderDistance. The primary checks use the public endpoint, server and radio-message paths. The test addon supplies fixtures. No test methods or active timers are part of the release.

**First hardware build** — At 46 MHz a 1 W PRC-68 pair kept 33.2446 dB of terminal loss and a −112.20 dBm countryside opening threshold. All 87 preset, control, compatibility, gain and calibration assertions passed. The 12,192 power and antenna round trips covered catalog entries, custom lengths and gains, and both whip poses. At 32, 46, 54, 68 and 76 MHz, changing the two terminals in all 405 combinations of the nine new antennas changed the budget as expected within 0.001 dB. The fixed link read terrain once.

**Performance** — In a running two-player Workbench session, 30 batches of 50,000 antenna evaluations on 46 MHz took a median 12 ms, range 11–20 ms. The same 30 batches retuning every call across 32–68 MHz took a median 14 ms, range 11–43 ms. This includes script loop and timer noise. Ten cases covered the issued tape, custom 71 cm whip, three MBITR antennas, two manpack choices, AS-1729, short vehicle and airborne blade. This measures terminal cost. It does not measure the audio graph or network capacity.

**First peer session** — At about 253 m two live controllers used new kits on stock dial entities. The owner cycled a 5 W MBITR blade to the short broadband antenna, then to 100 mW. The server and peer agreed, and the receiving hardware report contained each selection. The PRC-117F changed from 10 W and a blade to 1 W and a sectional. Foreign and stale dial checks failed closed. A mast rejected the wrong feed and accepted the correct one. Swapping was blocked while plugged in. Unplugging restored the issued blade with the selected 100 mW. Some first-pass diagnostic reads exceeded the 2.5 s report lifetime. Only fresh field samples count for power comparisons.

**Elevation** — The offline replay used 34,632 poses from the propagation run, including 19,240 airborne and 18,173 obstructed samples across all modes. At 30°, 45°, 60° and 90° the clear vertical pair loses 2.30, 5.31, 9.28 and 12.27 dB. On a 70 m/s overhead pass the maximum change over 25 ms was 0.1214 dB and minimum dry margin remained +41.67 dB. No dry gate changed on these routes. The angular correction was zero on blocked profiles. The diffuse fraction and the transition to a clear ray are gameplay assumptions. Bank angles, body shadows and true aircraft radiation patterns remain unmeasured.

**Interference parity** — The propagation team's 4,320 paths covered upright and horizontal combinations at 32, 46 and 68 MHz. Matching the 64-interval sampling budget gave maximum disagreement of 0.000031 dB between wanted and interfering calculations. The server reused 2,160 paths across receiver orientation changes. Comparing 64 against 128 intervals reached a 3.86 dB peak on the usual routes and 33.22 dB on a steep cliff. That sampling difference is independent of the antenna curve.

**R-148 calibration** — At 46 MHz the 1 W model with a 1.5 m whip and 0.8 µV normal-channel sensitivity yields an estimated −108.63 dBm opening threshold and 5.87 km over level average ground. The handset manual describes a 6 km planning figure, with squelch preferably off at the fringe. A 10 dB gate is a design choice. Raising it to the full 20 dB sensitivity-test ratio would give 4.96 km in this calculation. The game retains one representative receiver and the native tuning plan.

**Second hardware build** — All 87 configuration checks, 12,200 packed selections, 500 link combinations, 21 angular cases, seven vertical path checks, 15 receiver cases and nine saved-prefab checks passed. The 500 paths needed a single terrain read. The vertical 162 m case gave −65.4614 dBm in both directions and the interference calculation. Removing the elevation correction for a horizontal receive fit returned −53.1957 dBm before its separate flat penalty. The experiment read the same 12.2657 dB as the live calculation. Three runs of 1,000 swaps over cached paths took 6, 7 and 6 ms without further terrain reads. The saved two-dial radio cycled the issued blade, a custom 112 cm whip, +2.5 dBi and a compatible dual-band spare, then returned to the blade.

**Joint retest, 27 December.** Thirteen Workbench calls passed 40,387 assertions. These include 12,240 packing checks, 22,561 orientation and terminal-loss checks, and 1,125 directed combinations of 15 antennas at five frequencies using one terrain read. Three runs of 1,000 cached swaps took 3, 3 and 2 ms with no new terrain reads. The 46 MHz reference pair still lost 33.2446 dB. In the 162 m overhead case the upright pair received −65.4614 dBm. Crossing one whip replaced the 12.2657 dB elevation loss with 16.5369 dB of mismatch, giving −69.7326 dBm. This supersedes the separate flat penalty above.

**Crew access, with one host and one peer** — Use a powered station and test both local and remote seats. Wait through a station update after boarding, changing power or leaving. Compare the owner's endpoint with the server's. Send a silent native scripted message to test delivery separately from any listening test.

| Setup | Observed result |
| --- | --- |
| M1025 driver and front passenger | Both received Crew and the 5 W rack. One intercom message reached the other headset and none reached an RF dial. Tuning the rack to 46.6 MHz changed the driver's dial. An invalid crew frequency immediately failed the access check and returned to the crew line. Switching the intercom off and on removed and restored access without losing the rack. |
| Two M1025s about 23 m apart | Powered intercoms on identical frequencies had different vehicle keys. The second vehicle received zero messages. |
| BTR-70 | Driver had R-124 only. Both turret seats had R-124 and the 20 W rack. The sampled cargo seat had neither. Both ends agreed on all four seats. |
| UH-1H pilot | Aircraft intercom and two dials at 48 and 32 MHz on the same 10 W whip. Both ends agreed. |
| LAV-25 driver and exterior user | Driver had two dials on the 35 W rack. The rear jack gave the outside operator a handset and one intercom message. Leaving the 3 m cable radius removed the terminal. |
| Custom rack and generic intercom | The explicit 25 W FM 25 kit, 1.9 m antenna and panel output replaced a 35 W vehicle default. Both machines showed channel 2, then channel 5. The report preserved the 3.25 m mount. |

The receiver got hardware reports for the BTR-70 at 2.12 m and UH-1H at 3.54 m. An early probe sent isolated callbacks 200–250 ms apart and read immediately. Each gap exceeded the 150 ms link hold, so the readings mixed a newly initialized link with the preceding sample. Discard these field powers. The station and report checks above read separate live state. Silent messages do not establish microphone delivery or sound quality.

### Sectional vehicle antennas

Historical comparison. The game uses the full 4 m installation. The shortened sections and emergency wire remain lab cases.

[R-123M technical description, §2 and table 1](https://djvu.online/file/sydr7daMd6BVN), 1983. The 20 W set has a four-section whip and an emergency wire. The manual separates a 20 km minimum with the noise suppressor off from a table of approximate planning distances. The installation uses an R-107M receiver proxy. Its 1.5 µV rating differs from the R-123M limits of 2.5 µV with suppression off and 4 µV with it on. The native game still controls channel eligibility.

**Relative check.** At long range on smooth ground the model loses approximately 40 dB per decade of distance. Assigning each reduced whip `20 log10(4 / length_m)` dB below the full one predicts a relative distance of `sqrt(length_a × length_b) / 4`. The following normalized column uses the manual's full pair as the reference. The last column is an independent calculation with the selected profiles, 2.12 m high bases, a rural noise floor, 46 MHz, dry average ground and a 10 dB modeled voice criterion in the indicated direction. It excludes native delivery, local interference and terrain obstructions.

| First → second | Planning km | Normalized km | Modeled readable km |
| --- | ---: | ---: | ---: |
| 4 → 4 m | 28 | 28 | 20.6 |
| 3 → 4 m | 25 | 24.2 | 17.8 |
| 3 → 3 m | 20 | 21.0 | 16.6 |
| 2 → 4 m | 20 | 19.8 | 14.6 |
| 2 → 2 m | 14 | 14.0 | 11.9 |
| 1 → 4 m | 10 | 14.0 | 10.3 |
| 1 → 1 m | 8 | 7.0 | 6.3 |
| Wire → 4 m | 4 | 5.0 | 3.7 |
| Wire → wire | 1 | 0.9 | 0.8 |

A separate best fit for each shortened whip lowered the normalized mean absolute error across six combinations from 1.16 to 1.12 km. The simple rule retains the ordering with fewer assumptions. The 1 → 4 m combination remains a poor relative match. Fitting the two emergency-wire rows gives a 29.9 dB penalty, rounded to 30 dB. Do not apply the ordinary short-whip curve again.

The 4 m datum is an effective 0 dBi at the terminal, chosen with the receiver proxy. At 46 MHz the earlier broadband-whip estimate gave 12.2 km at the same voice criterion. The selected installation gives 20.6 km, or 29.1 km at the much weaker 1 dB unsquelched audibility floor. These model outputs are a calibration check against the source used to build the model. The manual supplies no installed gain plot, site profile, or identical speech criterion. The game never checks a table distance.

### Live hardware reports

A repeat two-player run kept ten silent observation callbacks 50 ms apart, then read the settled link. Five 48 MHz vehicle reports reached the 1 W reference over approximately 253 m. The last callback was 59–70 ms old. All five links were ready, with one terrain read each and zero building loss. The powers below are model results from actual game endpoints, not field measurements.

| Vehicle | Mount height | TX | Received |
| --- | ---: | ---: | ---: |
| M998 covered | 1.09 m | 5 W | −62.35 dBm |
| M998 uncovered | 1.09 m | 5 W | −62.35 dBm |
| BTR-70, four sections | 2.12 m | 20 W | −49.42 dBm |
| UH-1H on the ground | 3.54 m | 10 W | −58.16 dBm |
| Test installation, 1.9 m aerial | 3.25 m | 25 W | −56.60 dBm |

At 46 MHz with the same portable endpoints, a 5 W MBITR changed from −62.49 dBm with the VHF blade to −86.15 dBm with the short broadband antenna. Stepping down to 100 mW gave −103.14 dBm. The measured changes of 23.67 and 16.99 dB agreed with the catalog interpolation and output ratio. The 1 W manpack with the 265 cm sectional gave −65.61 dBm on the short path and −134.82 dBm with zero quality on the distant path.

### Two-way equipment comparison

The original survey included 28 configurations. Sixteen use stock radios, vehicle installations or the ground mast. The other twelve are development comparisons.

The external test used the game's 46 MHz field model, 128 terrain intervals and 28 equipment choices at La Court on Everon (4536, 6264). Each remote site had a standing 1 W PRC-68. It ran both directions at each dry site on a 25 × 25 grid. A direction counted if the modeled receiver opened and quality reached one third, the 10 dB reference. Each direction used its actual receiver and ambient noise. The calculation omitted buildings, time-varying fades, player traffic and voice processing. It sampled terrain at the endpoints and along the path. These counts describe the sampled sites, with no guarantee of voice delivery.

| Field equipment | Outgoing | Reply | Both ways | Both ways on wider grid |
| --- | ---: | ---: | ---: | ---: |
| PRC-68 tape | 253 | 253 | 253 | 68 |
| PRC-77 tape | 303 | 271 | 271 | 78 |
| PRC-77 sectional | 366 | 303 | 303 | 89 |
| R-107M, 1 W | 323 | 279 | 279 | 80 |
| R-107M, 5 W | 387 | 279 | 279 | 80 |
| RF-10, 1.5 m | 323 | 303 | 303 | 89 |
| RF-10, 0.5 m | 240 | 247 | 240 | 59 |
| MBITR, 0.1 W VHF blade | 204 | 312 | 204 | 50 |
| MBITR, 5 W short broadband | 146 | 166 | 146 | 38 |
| AN/PRC-117F, 10 W sectional | 430 | 319 | 319 | 96 |
| M998, 5 W | 401 | 302 | 302 | 88 |
| M1025, 5 W | 418 | 308 | 308 | 90 |
| LAV-25, 35 W | 503 | 308 | 308 | 90 |
| BTR-70, four sections | 519 | 316 | 316 | 96 |
| BTR-70, one section | 401 | 244 | 244 | 61 |
| BTR-70, emergency wire | 244 | 90 | 90 | 18 |
| UH-1H, parked | 450 | 313 | 313 | 92 |
| UH-1H, 100 m above terrain | 563 | 553 | 553 | 217 |
| PRC-68, RC-292 | 444 | 352 | 352 | 108 |

The main square was 4 km across with 563 usable sites. The wider square was 9 km across with 279. The VHF blade at 100 mW outperformed the short broadband antenna at 5 W here. Increasing output alone let more stations hear the call without improving reception of their replies.

Reusing geometry across all equipment gave 1,126 terrain reads for 31,528 directed budgets on the smaller square and 558 for 15,624 on the larger. Summed test work took 854 and 544 ms respectively, with peaks of 11 and 10 ms per four-site batch. After subtracting transmitter power, reversing a link differed by at most 0.00132 dB and 0.00075 dB. These are offline study costs in Workbench, separate from live frame timing.

#### Manpack orientation

[Peter Mangiacotti's Ohio State thesis, table 3-2](https://etd.ohiolink.edu/acprod/odb_etd/ws/send_file/send?accession=osu1755856164851455&disposition=inline) compares a manpack antenna model with measurements from a Naval Regional Procurement Office study. At 40 and 50 MHz the measured front-to-back differences were 1 and 2.5 dB. In that arrangement the direction through the wearer was stronger. Treating the body as a fixed obstruction on that side would give the wrong sign.

A sensitivity check used the 46 MHz terrain margins from the 4 km square. With the original PRC-77 tape and a remote PRC-68 it reproduced all 563 two-direction classifications. Interpolating the measured difference gave 1.9 dB. The trial distributed that contrast in one broad cosine lobe, normalized to unit mean power in azimuth. This gives +0.85 dB forward and −1.05 dB rearward. For each of 360 headings the same correction applied in either direction at the pack. The remote antenna and ambient noise stayed fixed.

The reference gave 271 sites with two-way reception. With the illustrative lobe the range was 268–275. The median number of sites that changed classification was five, with a maximum of eight. Substituting the larger 5.5 dB contrast measured at 60 MHz changed at most 23 sites on the same **46 MHz** paths. That last case isolates the effect of lobe depth while retaining 46 MHz propagation.

The game keeps azimuth independent of the wearer. The study gives no installed pattern for the current equipment and stance. Replicating heading while stationary would add work at both ends and require matching changes to interfering signals. The results above bound the effect of this particular approximation on one grid.

### Polarization of two whips

Use the orientation **of the pair**. For the same terminal gains and a level path, VV and HH have no mismatch. VH and HV each pay one cross-polarization loss. V means upright, H means laid flat. The code treats two horizontal whips as parallel and broadside to the path. It cannot tell whether a real whip points at the other station.

[ITU-R P.1406, §5.1.1](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1406-0-199907-S%21%21PDF-E.pdf#page=6) reports typical cross-polarization discrimination near 18 dB at 35 MHz. The [NTIA Colorado comparisons](#terminal-exposure) give a median of 12.3 dB at 101.5 MHz. The model interpolates in log frequency, holding the endpoints outside that interval. At 46 MHz the mismatch is 16.54 dB. These anchors approximate a typical mobile link. They leave considerable site-to-site variation unexplained.

| Comparison, dB | Previous rule | Pair rule |
| --- | ---: | ---: |
| HH loss relative to VV, level path | 24.19 | 0 |
| Cross-polarization discrimination at 101.5 MHz | 0 | 12.30 |
| Mean absolute error, 376 matched HH minus VV observations | 21.76 | 5.72 |
| Mean absolute error, 171 complete polarization comparisons | 12.92 | 4.44 |

Discrimination is half the sum of HV and VH losses minus half the sum of HH and VV losses. Adding 12.09 dB for each horizontal terminal cancels out in that contrast. The matched HH measurements averaged 2.54 dB above VV near 101 MHz. The game leaves that smaller difference unresolved pending better evidence for the ground contribution at tactical frequencies. This is a descriptive comparison with data used to choose the rule. The earlier [stance test](#antennas-and-stance) considered near-ground wave excitation alone.

The receiver keeps its own antenna efficiency when it estimates external noise. A tilt at the distant transmitter can change the signal but cannot lower that receiver's ambient noise. The rival cache removes the original pair term before applying the correct one for a new receiver orientation. No extra propagation samples or network fields are needed.

**Engine check, 27 December.** On 360 route positions at 32, 46 and 68 MHz, `RF26Matrix2.csv` contains 1,080 groups of four orientations. Each group had the same receiver efficiency and cover on all four links. Both crossed pairs lost the expected amount relative to HH within 0.001 dB after CSV rounding. HH paid no mismatch. This held with either 64 or 128 path samples. At the same 64-sample resolution, the server’s interference estimate after receiver correction and the wanted power agreed within 0.000031 dB across all 4,320 cases, including 2,160 changes that reused the existing path. Changing sampling resolution can still change terrain loss, especially at a cliff.

A separate 128-case sequence at 32, 46, 68 and 101.5 MHz tested ground, overhead, oblique and very short links in both orders. The 16 combinations of geometry and frequency used 16 fresh terrain evaluations. Flipping the antennas needed none. Sixty-four changes reused the interfering path. Reversing a link changed power by at most 0.000016 dB. The largest wanted versus interfering error was 0.000008 dB. The receiver’s external noise stayed fixed.

### RF-10 whips

The [RF-10 technical description, figs. 53 and 54, printed p. 107](https://vu9967.cz/files/technika/rf-10/spoj_21-57-1_rf-10_technicky_popis_1_dil.pdf#page=54) plots both whips against the same dipole. The frequency plot gives a more direct comparison than the [1 km and 5 km planning distances](https://www.wd8das.net/RF-10/English-Operating-Instructions.pdf#page=4). The latter include terrain and operating conditions.

| Frequency in MHz | 44 | 46 | 48 | 50 | 52 | 54 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.5 m loss relative to the dipole, dB | 3.4 | 3.0 | 2.5 | 2.8 | 3.6 | 4.9 |
| 0.5 m loss relative to the dipole, dB | 16.0 | 13.3 | 9.4 | 10.0 | 11.1 | 13.3 |
| Difference at one end, dB | 12.6 | 10.3 | 6.9 | 7.2 | 7.5 | 8.4 |

Both curves use the same offset. The 1.5 m loss stays at 6.877 dB at 46 MHz. Subtract the graph's 3.0 dB reference from that value, then add the interpolated graph loss. Outside the graph, hold the nearest endpoint. The 54 MHz point bounds the last 53.975 MHz channel. This preserves the common equipment calibration and avoids charging for whip length or frequency a second time.

A separate trace sampled the scan every 250 kHz at 41 frequencies. Relative to the long whip at 46 MHz, maximum discrepancies were 0.20 and 0.19 dB for the two curves. The maximum error in the gap between them fell from 7.39 to 0.22 dB. These numbers check interpolation of the printed curves. They cannot establish field accuracy. Body orientation in fig. 53 is a separate effect.

At 46 MHz the calculated flat opening distance for two long whips stays at 5.71 km. With two short whips it changes from 1.43 to 2.21 km. Across the graph the predicted flat distances are 4.52–5.83 and 1.71–3.19 km. The short pair still exceeds the nominal wooded-terrain distance. A hard range limit would erase the channel effect and bypass the terrain calculation.

A second run put a 1 W RF-10 at **both** ends of the [Everon test grid](#two-way-equipment-comparison). The table counts sites where both directions reached the 10 dB reference, out of 279 dry sites on the 9 km square. The length-only control used ordinary whips of the same dimensions. The 54 MHz column tests the curve boundary.

| Whips on the two sets | 44 MHz | 46 MHz | 48 MHz | 50 MHz | 52 MHz | 54 MHz |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Two 1.5 m | 128 | 128 | 128 | 127 | 120 | 109 |
| One of each | 79 | 84 | 99 | 96 | 90 | 80 |
| Two 0.5 m | 50 | 61 | 86 | 81 | 74 | 54 |
| Two 0.5 m, length only | 44 | 44 | 43 | 43 | 43 | 43 |

On the 4 km square the short pair cleared 245 of 563 sites at 46 MHz and 297 at 48 MHz. With only a length estimate it cleared 177 and 175. The long pair reached 383 and 385 using the measured curves. The gain from changing frequency depends on the fitted antennas and terrain.

### Shared vehicle controls

These checks used a local Workbench host and the actual Peer Tool owner in SliderDistance. The test-only M1025 had a two-dial VRC-family installation set to 5 W, a second single-dial fixed 25 W installation and one common wired crew circuit. This extra radio is a test fit. The shipped M1025 has one set. Native power and frequency changes were made on the remote owner. The test read both terminals on the authority and requested fresh owner-side readbacks.

- **Tuning and power.** The passenger set A1 to 46.8 MHz, A2 to 47.2 and B to 47.0. Both players agreed. Selecting 35 W on A changed both A dials. B stayed at 25 W. Switching A off stopped both A dials while B and both headsets remained available. Switching just the passenger line off left the driver's headset active. Both players left with B off and found B off on return. All three frequencies survived.
- **Panel speaker.** One active panel gave one hull source for two seats. A second set gave a second source. The operators changed a single level from 10 to 8 to 9 while both personal levels stayed at 10. Requests for a different operator's endpoint or a stale frequency left it alone. Muting a headset did not turn the panel off. The first build copied the selecting operator's private level on a dial change. This exposed a missing volume control on the physical set.
- **Nearby listeners.** After dismounting, the driver received one silent native test message on the panel receiver and none on the wired or other routes. A retune to 47.8 MHz and back followed the source. An empty hull kept one source and two listeners with the expected 35 W installation, panel output and opposite stereo balances. Re-entering showed level 8 and removed the duplicate reception. Switching the speaker off removed both the listener and its source.
- **Supply.** The test M1025 had two battery hit zones, its engine off and no active power component. Destroying one battery left communications available. Taking out the second during a rack report cleared its shared keyed state and withdrew both rack entries and intercom. Repeating the outage with the handheld keyed left that report in place. A single battery repair restored the same native endpoint IDs and all tuning. A headset that had been switched off remained off. A powered headset resumed. The common line delivered one silent message to its intended receiver and no others.
- **Work.** On this two-player fixture 10,000 cached station and supply checks took 4 ms. All 64 successive server-side retunes mirrored synchronously in 6 ms total, including restoration of the selected channel. These are local script timings. Neither result measures network round trip, simultaneous crews or a dedicated server.
- **Exterior and damage.** The LAV-25 rear intercom handset received a single message. Disabling the only battery disconnected the handset and denied a new connection. Repair allowed the outside operator to reconnect. Moving 6 m from the 3 m cable disconnected again. Destroying an empty M1025 test hull more than 180 m from both players denied service despite two healthy batteries.
- **Command trucks.** The M923A1 issued two 35 W sets at 48 and 32 MHz. The Ural-4320 issued two 20 W sets at 48 and 38 MHz. The owner saw distinct slot numbers. Retuning the second radio to 47 MHz left the first at 48 MHz on both trucks.

The offline verifier passed 1,166 assertions over 168 saved calls, including component fields, record validity, access checks and cleanup. That is a check count, not a count of independent gameplay scenarios. The players returned on foot with the original 46 MHz radios and a 252.57 m separation. Workbench reported no script errors. Separate [duplex checks](RADIO-PHYSICS.md#multiple-transmitters) covered the keyed state. This run did not use the microphone or evaluate audibility by ear.

#### Panel and crew retest

The second two-player run checked the shared knob independently of the operator who selected it. The driver set a headset to 8. The passenger kept 10 and muted the private dial. On the panel, the operators changed 10 to 8 to 9. Moving the speaker from A1 to A2, selecting A1 again and switching the speaker off and back on each preserved 9. Set B started at 10. The passenger could turn the panel down to 0 while muted. That withdrew the outside listener. Restoring 9 brought the listener back and left the headset muted.

- **Busy set.** With A1 projected, a half-duplex transmission report on either A1 or A2 gave zero left and right gain on A. Reports on B left A audible. Release restored A. The check sampled during a reported press and after release. It did not measure live speech latency.
- **Two panels.** The receiver outside the hull initially selected the idle A panel at 46.8 MHz. A validated handheld transmission at 46 MHz selected B. Separately, B could monitor a call from A when both were tuned to 46 MHz. After release a personal receiver on the net again suppressed the duplicate panel feed.
- **Supply and recovery.** With both batteries out, both sets, the line and the panel feed went away. Repair restored the three frequencies. The speaker stayed off until selected again, then resumed at 9. Pausing each service in turn during terminal issue left the other two available. Each recovered without disturbing the others.
- **Exterior radio jack.** The operator outside the M923A1 changed B from 32 to 47 MHz. A remained at 48 MHz on both terminals. The cab selected the B speaker. The exterior operator saw 10 and turned it off for both. Disconnecting the cable left the cab in control of both radios.
- **Cost.** Two runs of 256 unchanged crew checks each took 5 ms on the host and 8–9 ms for the remote player on the server. Endpoint identities stayed stable. Ten thousand cached supply checks took 3 ms. Sixty-four retunes on A took 2 ms, as did 64 on B. These local timings exclude network transit.

The offline verifier passed 845 assertions over 148 station and setup calls. The panel checks used production control handlers, server reports and receiver coefficients. They do not establish perceived loudness or how simultaneous calls sound on one bus.

**Output level.** A separate isolated Workbench playback on 27 December tested both stereo channels with recorded speech and receiver noise. All 32 checks passed in `r5_panel-legs.csv`. A channel gain of 0.25 reduced speech by 12.04 dB and noise by 12.20 dB. The largest error at a nonzero gain was 0.155 dB. Muted, closed and zero-gain channels stayed below −96.6 dBFS. This verifies the [gain convention](#speaker-volume-and-call-starts). It does not measure intelligibility outside a moving vehicle.

**Projection.** In Workbench, 344 checks covered the eleven public volume positions, mirrored balance, the rear and overhead directions and the cutoff. At 15 m directly ahead, full level gave 0.5683 per ear. Side panning preserved the predicted two-channel RMS gain within 0.000001. A loop of 50,000 projections including vector construction took 14 ms on this host. The timing excludes listener discovery, sound rendering and network work.

#### Panel changes during a call

On 27 December, a single Workbench operator used two physical sets on one vehicle. Set A had two dials. Its second dial reported a silent 46 MHz transmission while the operator retuned set B to that frequency, enabled its speaker or raised the speaker from zero. Before the fix all three changes gave a valid receive path, but B lacked the active carrier marker used to choose between panels for nearby listeners.

The server now rechecks the existing player list after a relevant panel change or an overlapping caller’s release. It verifies current ownership, power, key, frequency and transmitter identity. Steady panels need no additional player search. A second 45-call run marked B active in all three cases and cleared it on release. Retuning A while keyed retained its busy state. Both runs restored the operator to within 2 mm of the starting position. An offline replay of 4,441 control transitions found no incorrect choices or repeated searches while idle.

This verifies the server state with one operator. The earlier two-player run covered shared controls and nearby reception. Live overlapping voices and a remote listener during these three changes were outside the solo test.

### Ground antenna check

26 December 2026. The [Army manual page](https://armyintelligence.tpub.com/is11325/Antenna-System-Rc-292-30.htm) says an RC-292 increases the range of FM sets by 50 to 200 percent. The mast settings came from published figures before this comparison, and nothing was adjusted to fit it.

| Flat ground, 46 MHz, mast at one end | Mast sends | Mast hears |
| --- | ---: | ---: |
| PRC-68 tape | +251% | +130% |
| PRC-77 tape | +191% | +96% |
| R-148 and R-107M whips | +100% | +82% |
| RF-10 long whip | +100% | +60% |

Hearing gains less because the better antenna also collects more outside noise.

Calls that open on Everon, 300 random land pairs per distance, the other end standing with its issued whip:

| Distance | PRC-68 none / mast sends / mast hears / both | PRC-77 none / mast sends / mast hears / both |
| ---: | ---: | ---: |
| 1 km | 69 / 98 / 94 / 99% | 83 / 99 / 97 / 100% |
| 2 km | 38 / 77 / 62 / 94% | 56 / 86 / 72 / 97% |
| 3 km | 30 / 59 / 46 / 75% | 42 / 67 / 55 / 80% |
| 5 km | 13 / 32 / 20 / 55% | 17 / 45 / 27 / 62% |

**Passed.** Headless debug and normal builds, with real soldiers and the stock mast: connect, refuse a second or distant user, hold at 9 m, release at 15 m, on death and when the mast is deleted. A connected client saw the connection, the 9 m height and the release.

**Open.** The action prompt on screen, a voice call through the mast, dropping the radio and boarding a vehicle. The stock model's bounds reach 19.9 m, taller than the real 9 m mast, and its look in game is unchecked. The published height is used. The test copy's resource index was edited by hand to register the prefab. Workbench must register it in the real one.

### Short whips and the loading coil

26 December 2026. Each published range was turned into the antenna loss it implies at 46 MHz over flat ground. Shared rules of the form `C + slope × log10(quarter wave / length)` were then compared over seven whips.

| Rule | RMS error per whip | Range against published |
| --- | ---: | ---: |
| 7 dB, slope 20 (before) | 4.6 dB | 0.83 to 2.28 |
| 5.8 dB measured, slope 20 | 5.3 dB | 0.91 to 2.61 |
| 5.8 dB measured, slope 25 | 3.4 dB | 0.90 to 1.89 |
| **5.8 dB measured, slope 30** | **2.4 dB** | **0.79 to 1.47** |
| 5.8 dB measured, slope 35 | 3.3 dB | 0.43 to 1.21 |

- **Why 30.** Radiation resistance falls with length squared and coil loss rises as length falls, which together give length cubed. The slope was not free to take any value, but the same ranges also favor it, so they are not an independent proof.
- **Outside check.** The [Comrod APX05](https://www.comrod.com/wp-content/uploads/APX05.pdf) 0.5 m whip has a plotted gain from 30 to 54 MHz. Slope 30 fits its shape best of 20, 25 and 30, with 1.2 dB error against 1.7 for 20. Its absolute gain is about 8 to 12 dB better than ours. It is a modern matched whip with no stated body or test mount.
- **Against it.** Direct pairs of whips on one set suggest a gentler slope: 14.5 dB for the PRC-68 against 20.3 here, 4.4 for the PRC-77 against 7.6, and about 9 on the RF-10 gain curves against 14.3. The RF-10 range pair suggests more than 14.
- **Tried and dropped.** A fuller wire model with case size, coil quality and body resistance reached 2.4 dB at best with three fitted numbers.

**In game.** Debug and normal builds gave identical results. Six made-up radios from 100 mW with a 20 cm whip to 50 W with 250 cm opened from 0.3 to 17.9 km without any radio-specific setting. A custom length matches a catalog whip of the same length. The channel spread stays within 2.0 dB from 30 to 76 MHz. No live call.

The [channel sweep](#antenna-channel-sweep) below used the earlier 7 dB and slope 20.

### Antenna channel sweep

26 December 2026, offline comparison against `1a61cd2`. [Current rule and settings](RADIO-PROPAGATION.md#radio-hardware). The lab script `SliderPropagationLab/Isolation/antenna-sweep.cjs` translated the Enforce calculation bodies to JavaScript and used double precision. The inputs were level average ground, rural noise, identical sets at both ends, 1.5 m portables and a 2.6 m rack. The table excludes terrain obstacles, native delivery, weather and voice processing.

For each pair, hold the distance where that pair just opens at 46 MHz. Sweep 30–76 MHz every 25 kHz. The figures are the difference between highest and lowest margin above squelch in dB. Smaller means less channel dependence. This wide sweep includes frequencies some sets cannot tune.

| Pair | Previous | Fixed 46 MHz antenna loss | Prototype |
| --- | ---: | ---: | ---: |
| PRC-68 tape | 2.78 | 11.17 | 0.82 |
| PRC-68 short | 2.11 | 13.89 | 1.90 |
| PRC-77 tape | 3.14 | 9.90 | 0.36 |
| PRC-77 sectional | 7.15 | 7.15 | 1.21 |
| R-148 / R-107M, each paired with itself | 5.34 | 11.92 | 1.12 |
| RF-10 long | 3.57 | 7.62 | 0.99 |
| RF-10 short | 2.49 | 12.27 | 1.26 |
| 1 W rack with reference electronics | 3.95 | 3.95 | 0.51 |
| FM 25 with 1 m whip | 3.99 | 6.57 | 1.48 |
| FM 12.5 with 1.23 m whip | 3.14 | 4.68 | 2.29 |

**Choice.** Freezing all antenna losses exposed the strong low-frequency advantage of the ground path. We compared common slopes from 10 to 20 dB per decade on a 1 MHz grid. A slope of 15 gave the smallest worst spread across those 11 setups, 2.29 dB. Using that full correction on raised racks gave a 4.20 dB spread. Half the correction worked better at 2.6 m. At 46 MHz all catalog losses and the eleven opening distances were preserved.

**Actual tuning steps.** At 200 kHz steps across 32–68 MHz, the PRC-68 tape spread fell from 2.14 to 0.71 dB. Its short whip went from 1.59 to 1.66 dB. The R-148 across 38–54 MHz fell from 1.00 to 0.52 dB. On all 1,841 wide-sweep samples, swapping one antenna changed the terminal loss by 13.50 dB for the PRC-68, 5.06 dB for the PRC-77 and 9.54 dB for the RF-10. A receiver also picks up more outside noise with the better antenna.

**Limits.** At 3 km, PRC-68 tape to default rack spread fell from 2.73 to 1.80 dB, reverse from 3.89 to 2.35 dB. Two hypothetical 4.2 m mounts gave 3.66 dB and two 10 m mounts gave 8.96 dB. The response targets ordinary vehicles. The vertical offset ignores vehicle tilt and the location of the actual antenna socket. Measured installed gain stays constant. Neither estimates nor the correction are measured gain curves.

**Regression checks.** 142,410 loss cases covered 14 catalog codes, 1,000 lengths and 501 installed gains on both mount types at 47 frequencies. Checked the flat penalty, gain bounds, monotonic length and the interference cutoff. 15,150 equipment combinations and 5,760 pose combinations round-tripped. A mock station shared the vehicle origin across two seats and an exterior operator and handled a swap and disconnect. These checks exercise the equations and bit layout only.

**Performance open.** Counted calls to log10 in 50,000 warm, single-channel lookups per group. Catalog and custom length both fell from 50,000 to zero and flat catalog whips from 100,000 to zero. The cache holds 163 floats and one last channel correction. An alternating channel recomputes the correction. Rack height replaces cabin loss in existing reports. No extra RPC or periodic log. Measure actual script time and network cost in game.

**Workbench pending.** The local GraySliderIntegration addon has a silent, on-demand `GRAY_AntennaCheck(int test)` on `GameMode_Plain1` → `SCR_AdditionalGameModeSettingsComponent`. Inputs 0–4 run tape, short, sectional, rack and custom 71 cm. Expect spreads of 0.82, 1.90, 1.21, 0.51 and 0.82 dB respectively, within 0.02 dB. Record the returned milliseconds for 50,000 warm lookups separately from the sweep.

**Peer Tool pending.** On dry land, compare live hardware, margin and CSV at 32, 46 and 68 MHz for matching PRC-68s. Swap one whip, reverse the call, then repeat through the rack at two heights. Check driver, passenger with access, exterior operator, handheld in a cabin, foreign interference and a moving vehicle beyond body replication. Verify the same AGL for each operator on a parked vehicle and the absence of extra terrain reads on stationary retunes. Repeat at a crest and under load. The earlier Peer Tool results below predate this change.

### Custom whips and FM presets

25 December 2026, Workbench 1.9.0.42, SliderDistance with one Peer Tool client. See [configuration and assumptions](RADIO-PROPAGATION.md#choosing-a-radio-and-antenna). These tests checked calculations and native transport. They did not measure real antenna gain or record speech.

**Length sweep.** These values predate the [shared whip rule](RADIO-PROPAGATION.md#radio-hardware). The game reported these estimated terminal losses in dB. Smaller values pass more signal and more external noise. Length never increases the terrain sampling height.

| Whip | 30 MHz | 46 MHz | 88 MHz |
| --- | ---: | ---: | ---: |
| 15 cm | 34.61 | 30.90 | 25.27 |
| 90 cm | 19.05 | 15.34 | 9.70 |
| 150 cm | 14.61 | 10.90 | 5.27 |
| 238 cm | 10.60 | 6.89 | 4.88 |
| 300 cm | 8.59 | 4.88 | 4.88 |
| 1,000 cm | 4.88 | 4.88 | 4.88 |

**Radio presets.** With ambient noise excluded, the FM 25 and FM 12.5 models opened at −119.04 and −120.15 dBm. The interference model predicted 35.15 and 52.91 dB of rejection at a 12.5 kHz offset. These are outputs of the existing filter approximation. Native channel steps and routing stayed unchanged.

**Paired check.** On dry ground 252.56 m apart at 46 MHz, a temporary helper set the hardware on registered PRC-68s. One used FM 25, 3,500 mW and a 238 cm whip. The other used FM 12.5, 50,000 mW and +2.5 dBi. Native equipment reports supplied both ends to simulated voice callbacks. Host and peer agreed on both model IDs, power, antenna codes and losses in both directions. At 50 W the calculated received level was −30.59 dBm on the host and −30.58 dBm after reversing the configurations. Each observed link used one terrain scan. Returning both sets to Auto restored the 1 W tape configuration. Server delivery remained 18,828 m.

**Controls and boundaries.** The server cycled the custom antenna through both BNC choices and back, and 3,500 → 100 → 3,500 mW preserved the antenna. The panel and HUD displayed both input types and the locked 1,000 cm and −40 dBi limits. The test called the adjustment handler directly. All 7,575 packing checks, including 70 legacy comparisons, 13,635 loss checks and 1,501 custom swap cycles passed. Four probes straddling the server traffic cutoff passed with +2.5 and −40 dBi. The receiver noise calculation distinguished +2.5 dBi from zero gain. Rack selection was checked numerically. A mounted vehicle and saved custom prefab remain field tests.

**Cost.** Three local runs of 50,000 loss lookups took 7–8 ms for a catalog antenna and 6–7 ms for each numerical mode. This includes the benchmark loop. The wider gain bounds can require more server hardware lookups near the interference cutoff. Measure that cost during a crowded multiplayer test.

### Model voice selection

25 December 2026, Workbench 1.9.0.42, SliderDistance and one Peer Tool client at 46 MHz. A temporary test applied different [model overrides](RADIO-PROPAGATION.md#receiver-families-and-signal-lab) to registered PRC-68s on both machines. Native equipment reports and synthetic receive callbacks drove the normal field and audio controls. No microphone capture or listening assessment.

All 42 checks passed across six transmitter IDs and seven receiver selections, including Auto and an invalid selection. The receiver fell back to the PRC-68 for both. **From radio** followed the resolved model. Manual Modern previews remained selectable. Matched-family settings, gate closure and the digital response passed numerical checks.

At 252.57 m on dry ground the following controls were observed at full modeled clarity.

| Sender → listener | Clipper mix | Receiver passband | Hiss control |
| --- | ---: | ---: | ---: |
| PRC-68 → PRC-68 | 90% | 500–3350 Hz | 0.25 |
| R-107M → PRC-68 | 96% | 500–3350 Hz | 0.25 |
| PRC-68 → R-107M | 90% | 625–2950 Hz | 0.3375 |

Delaying the R-148 report by 450 ms changed the PRC-68 listener's clipper mix from 90% to 96%. The open count stayed at one and the envelope advanced from 157 to 674 ms. The receiver EQ and hiss held steady. At the original 605.32 m position, two PRC-68s were below modeled squelch. These results check routing and control values. Test perceived differences with matched speech and real hardware references.

**Small changes** — The audio bus normally skips changes under 0.01. Switching transmitter families at 605.32 m initially kept the previous clip mix of 0.971788 instead of 0.967403. The first write on a family change now bypasses that tolerance for the clipper alone. On the repeat the bus matched 0.971791 then 0.967404 with the same receiving R-107M model. Both clients reported zero failed control writes.

### Power and antenna swaps

25 December 2026, Workbench 1.9.0.42, SliderDistance and one Peer Tool client. [Controls, prefab settings and sources](RADIO-PROPAGATION.md#changing-hardware). Both players stood on dry ground 605.32 m apart. This is a hardware test. Silent native messages exercised delivery. Repeated synthetic receive events held a field link open while real radio reports supplied power and antenna settings. No microphone, listening test or change to voice processing.

| Sender → listener at 46 MHz | Received | Change |
| --- | ---: | ---: |
| PRC-68 tape → tape | −117.538 dBm | Reference |
| Tape → short or short → tape | −130.260 dBm | −12.72 dB |
| Short → short | −142.983 dBm | −25.45 dB |
| R-107M 5 W → R-148 | −97.555 dBm | Reference |
| R-107M 1 W → R-148 | −104.544 dBm | −6.99 dB |

The antenna swap changed the rural noise floor from −116.46 to −117.12 dBm on the receiving end only. A −124 dBm reference rival passed the traffic cutoff with the tape and failed with the short whip. Restoring each setting restored the original power. Each link reused one terrain scan. Server delivery stayed at 18,828 m. The peer showed 18,816 m before and after. No delivery radius enters these calculations.

**Acceptance checks** — The server rejected a request for another player's radio, a stale tuning and a powered-off set. Two simultaneous step requests advanced once. Both PRC-68 dials shared the same selection at 46 and 48 MHz. Separate PRC-68s stayed independent. The 74-column V10 CSV identified each antenna and its loss. A mixed-key experiment changing a spawned R-107M to match a PRC-68 gave an unconfirmed transmitter. The matched stock R-107M and R-148 delivered correctly. Do not assume rekeying an existing radio will refresh native delivery.

**Authoring** — Local temporary child prefabs loaded a 3,500/100 mW BNC set and a 100,000 mW rack. The portable stepped from the 0.4 m whip to 1 m and kept its existing audio family. The rack rejected the PRC-68 whip and used the vehicle antenna. Workbench read the custom attributes but reported invalid replication GUIDs for both temporary prefabs. This proves local configuration only. The paired tests above used registered stock prefabs.

**Peer verification** — A second test applied custom settings on the server to a registered PRC-68. The peer changed the antenna and stepped from 3,500 to 100 mW. Workbench received the 100 mW, 0.4 m BNC configuration at −132.52 dBm. The 46 MHz receiver kept its own tape antenna. The real voice wheel displayed both control hints, confirmed the server-selected antenna and power, and showed fixed power when appropriate. The original bracket keys appeared as parentheses. Both clients resolved the new defaults, and the Workbench wheel showed `-` for TX power and `=` for antenna on both radio types. The test invoked the wheel callbacks through the engine after selecting real entries. Physical keyboard and controller input remain untested.

**Replay** — All 135 combinations of socket and initial antenna, 1,805 prone heading and dial combinations, and 14,000 checks of the two fast cutoff bounds passed. At 46 MHz, 13 transmitting antennas × 13 receiving antennas × 5 powers gave 845 link budgets. This numerical sweep deliberately includes combinations unavailable to operators. Worst absolute error against the calculated change and the server interference path was below 0.00002 dB. All 65 changed transmitter configurations missed the old cache and hit on immediate repeat. A predicted sender reproduced the 12.72 dB change. Two terrain reads in this replay include switching the 64-interval test path to normal 128-interval reception.

**Cost** — 5,000 cached reads including antenna loss took 4 ms in the local host. Resolving the same prefab ancestry and mount on each lookup took 40–41 ms in that comparison. This times lookup strategies only. The test target was no fresh terrain reads for a stationary equipment change. Concurrent player counts, packet loss, cross-build behavior and network cost under load remain open.

**Range check** — At 46 MHz, same set and antenna at both ends, 1.5 m mounts, rural noise and the flat-ground fit. These are calculated opening distances in 10 m steps. Squelch can open before words are intelligible. No hard distance limits were added.

| Pair | Issued | Alternative |
| --- | ---: | ---: |
| PRC-68 | 2.02 km tape | 0.39 km short |
| PRC-77 | 3.17 km tape | 4.86 km sectional |
| RF-10 | 4.20 km long | 1.48 km short |
| R-107M | 7.43 km at 5 W | 4.69 km at 1 W |

The RF-10 short whip still exceeds its roughly 1 km planning range. The PRC-77 comparison borrows a ratio from another set. Check both on actual terrain before claiming a realism pass.

### Flutter depth and speech quality

25 December 2026, Workbench 1.9.0.42, SliderDistance and one Peer Tool client. A temporary companion addon replayed positions through the production wave model, FM receiver and 25 ms envelope. See [Signal flutter](RADIO-PROPAGATION.md#signal-flutter) for controls. The earlier **Gameplay** setting is now **Reduced**. Compare the current [server defaults](#realism-defaults-and-assists).

**Real signal.** [ITU-R P.1406-2 §§3.2.2–3.3](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1406-2-201507-I%21%21PDF-E.pdf#page=6) describes rapid spatial fading and local nulls of 30 dB or more. At 46 MHz a half wavelength spans 3.26 m. The [Rayleigh model](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1057-7-202208-I%21%21PDF-E.pdf#page=9) gives a useful reference for many scattered waves with no dominant path. The probability of power falling at least D dB below the local median is `1 − 2^(−10^(−D/10))`. For 10, 20 and 30 dB the fractions are about 6.70%, 0.69% and 0.069%. These are theoretical spatial fractions. They do not predict lost words. [ACRE2](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) uses LOS Multipath by default and gives no universal percentage target for speech loss.

**Reduced option.** Keep the existing frequency-dependent spatial field and compress its effect on the receiver. A PRC-68 just 3 dB above squelch has 0.701 clarity. Subtracting 2 dB drops it to 0.435. With Reduced the same dip costs 0.2 dB, about 0.03 clarity. The 0.5 dB limit is a playability choice. The full model also uses estimated scattering strengths, so neither mode is a calibration against a particular set in the field.

**Moving tests.** At 46 MHz two PRC-68s had a constant underlying signal 3 dB above squelch. Each speed and scattering condition had 12 straight 10-second runs, 4,800 samples. The table shows equal steady and scattered power (K = 0 dB). Loss compares instantaneous quality with the same call without flutter. Gate closure includes the 100 ms hold. The closed fraction can be much smaller than the fraction of poor samples.

| Speed | Full loss ≥0.30 | Gameplay loss ≥0.30 | Full time closed | Gameplay time closed | Worst Gameplay loss |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1.5 m/s | 30.7% | 0% | 25.5% | 0% | 0.067 |
| 15 m/s | 32.6% | 0% | 7.9% | 0% | 0.067 |
| 65 m/s | 33.4% | 0% | 0.5% | 0% | 0.067 |

All 57,600 samples across K = +12, 0 and −10 dB, including stationary tests, lost less than 0.068 against the baseline on Gameplay. The old model lost at least 0.30 on 11,659 samples. A rapid trough-to-peak change can still exceed the loss against the baseline. The largest adjacent change was 0.120 at 65 m/s. In the 10-second driving preview, Gameplay spanned 0.635–0.757, Off held 0.701 and Full spanned 0–1.

**Hardware sweep.** Across 25 transmitter and receiver pairs, 501 margins per pair from −5 to +20 dB in 0.05 dB steps and raw stress inputs of −30 and +12 dB, the largest drop was 0.0694 and the largest rise was 0.0611. No carrier crossed squelch from flutter alone. Range, antennas, terrain, weather, buildings, other callers and the receive envelope retain their existing rules.

**Repeatability and cost.** At 75 positions there were no changes across 1,500 stationary repeats. Switching to Full, Off and back to Gameplay at each position reproduced the raw value, zero and the original softened value exactly. A first check using a literal 46 MHz instead of the live kHz conversion differed by up to 0.008 dB. Matching the conversion removed the discrepancy. All 12 displayed flutter marks agreed with independent comparisons to two decimals, including competing calls. A moving test showed a 0.6 dB swing and settled to steady at rest.

Four batches of 5,000 moving wave calculations per mode took 11–13 ms per batch on Full and 12–13 ms on Gameplay. The clock resolves milliseconds. No new terrain probes, messages or audio callbacks were added. This isolated replay does not measure whole-client performance or spoken intelligibility. Listen on foot and in vehicles, especially as the underlying path crosses squelch.

### Server benchmark verification

25 December 2026, Workbench 1.9.0.42 with one Peer Tool client on SliderDistance. See [live server benchmark](RADIO-PROPAGATION.md#live-server-benchmark) for setup and CSV definitions. The existing host policy omitted the setting and recording stayed off. A temporary companion addon used separate policy and CSV files to exercise the production reader and recorder on the host. It called the recorder's end handler to close each test. The two PRC-68s were 252.6 m apart on dry ground at 46 MHz. No live microphone traffic.

| Check | Observation |
| --- | --- |
| Policy and cadence | Values 1 and 345 clamped to 5 and 300 seconds. The 5-second run wrote 14 regular rows and one partial row. Actual full intervals were 5.0–6.0 seconds, depending on when the one-second sampler ran. |
| File and frame data | One header across both sessions. All 16 rows had 34 numeric fields. The first session reported two connected players throughout. Recalculating FPS from frames and duration agreed within 0.01 FPS. Quiet intervals reset to zero work. |
| Routing | One matching hardware report and one background sound batch each reached a recipient. Repeated foreign transmissions generated 17 cache hits. Release and forced expiry each cancelled one queued job. Only the expired job counted as expired, aged 1,018 ms. |
| Synthetic overload | The CSV and queue counters agreed on 643 deferred jobs, 128 replacements, two cancellations, peak depth 512, 104 drops and zero remaining. Synthetic jobs bypass native delivery and do not carry a report age. |
| Cost check | Four 512-path bursts in off/on/on/off order completed in 206/214/222/236 ms across 26/27/28/28 frames. All powers matched. The second session's final row reported exactly 1,024 completed jobs and 982 deferrals. This small comparison cannot resolve the recorder's CPU cost. It excluded periodic writes during these bursts. |
| Console output | No benchmark messages on successful writes. A simulated append failure produced one warning and no further attempts over the next interval. |

**Open** — Check enabled startup, natural mission end, storage latency and observer cost on the real server. Match its network statistics to the same UTC windows during a crowded session. Peak work measures only the instrumented callbacks at millisecond resolution.

### Server interference bursts

25 December 2026, Workbench 1.9.0.42, SliderDistance on Everon. The [earlier replay](#foreign-radio-paths) found that every path needed a new terrain profile when the transmitter moved. This test synchronized 1, 4 or 8 transmitters with 64 synthetic listeners each at 46 MHz. It compared fresh calculations in a single frame with [queued calculations](../scripts/game/Radio/GRAY_RivalQueue.c) at the same coordinates. One Peer Tool client was connected.

| Fresh paths | Single frame | Queued frames | Most jobs in one frame | Last result | Power mismatches |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 64 | 5–6 ms | 4–5 | 16–24 | 24–40 ms | 0 |
| 256 | 17 ms | 12–14 | 24 | 84–104 ms | 0 |
| 512 | 35–40 ms | 28–31 | 24 | 226–238 ms | 0 |

Ranges cover two runs each at 64 and 512 paths and three at 256. The server stopped starting jobs after 24 jobs or 2 ms in a frame. The queue reported a 2 ms peak using the engine elapsed timer. An independent check subtracting clock readings at the first and last completed job in each frame reported up to 4 ms. Treat 2 ms as a scheduling target. A job already running can finish later. The replay measured the real propagation solver and queue, excluding native fan-out, eligibility checks, expiry, network traffic and audio.

In a separate burst, 128 newer readings replaced 128 pending jobs. Only the replacements ran and all powers matched. With 640 distinct jobs, 24 ran immediately, 512 waited and 104 were dropped. The queue drained in both cases. No work on decoded voice passes through this queue.

**Load limit** — The same 28–31 frames at 30 frames per second would take about 900–1,000 ms to reach the last frame. Real jobs expire at 500 ms and newer reports supersede older ones. A busy server can miss some interference. Measure cancellations, drops, traffic and tail latency with moving players on a loaded server before setting a player capacity.

**Peer Tool** — Two PRC-68s on dry ground 252.6 m apart used different faction keys at 46 MHz. Both a forced delay and an ordinary immediate report took a simulated friendly call from 1.00 to 0.00 and back to 1.00 when the interference ended. Five separate queued reports were cancelled after release, transmitter retune, receiver mute, receiver retune and forced expiry. None registered an active listener. These checks used native scripted radio delivery and a simulated friendly call. They did not capture microphone audio.

**Antenna cutoff** — The old −130 dBm check used a 0.71 m reference whip. With a 3 m rack antenna, a −131 dBm reference signal changed modeled RF-10 quality from 0.648 to 0.556 at 46 MHz with the desired signal 2 dB above squelch. The old check discarded that signal. The server now accounts for receiver gain before discarding it. The client still applies the gain once to the reference reading.

For five sets and the fallback profile, carried and mounted, 301 levels from −150 to −120 dBm gave 3,612 comparisons. Cached whip losses matched the original formula exactly. The shortcut using the maximum antenna gain rejected zero eligible cases. Gain admitted 963 additional cases on this evenly spaced grid. This count does not estimate traffic in a match. The cutoff remains a traffic policy and needs a listening check near squelch.

### Terrain loop locals

28 December 2026, Everon, dedicated server build. The terrain, cover and ridge loops read their arrays and counts from locals. The arithmetic and its order are unchanged. Old and new classes alternated in one process, ten rounds of 1,000 fresh paths each, 64 points.

| Path | Before | After | Total time |
| ---: | ---: | ---: | ---: |
| 500 m | 49 µs | 44 µs | 8% less |
| 2 km | 47 µs | 44 µs | 7% less |
| 5 km | 56 µs | 56 µs | 5% less |

Before and after are medians, on a 1 ms clock with other programs running. **Results.** 0 of 12,000 paths differed in any of 13 compared outputs. Separate runs gave the same 1,200 link budgets at 32, 46 and 68 MHz with 64 to 256 points. Two servers started together often fail to open their ports, so compare versions inside one process.

### Radio optimization follow-up

25 December 2026, Workbench 1.9.0.42, SliderDistance on Everon and a local Peer Tool client. These checks include the hardware model in `da48242`. A temporary companion addon compared the old and new loops in the same process. The tests used a millisecond clock and stubbed final audio writes. They measure script work, excluding frame presentation, microphone audio and network load.

#### Foreign radio paths

The server still calculates terrain for a transmitter the listener cannot decode. This keeps the transmitter position private. The test exercised 64 synthetic listeners over 24 reports each, with 64 terrain intervals per link. It compared every power reading and the −130 dBm forwarding decision with the uncached solver. It excludes radio routing and serialization.

| Workload | Terrain reads before → after | Batch time before → after |
| --- | ---: | ---: |
| Stationary, normal 2 s reports | 1,536 → 512 | 109 → 34 ms |
| Stationary, stress at 250 ms | 1,536 → 128 | 123 → 11 ms |
| One listener moves 10 cm per report | 1,536 → 134 | 114 → 12 ms |
| Sender moves 4 m per report | 1,536 → 1,536 | 122 → 121 ms |
| Changes to frequency, power, cover, tilt, posture and elevation | 1,536 → 768 | 119 → 60 ms |

The 250 ms cases stress the solver. Stationary callers normally report every two seconds. The five-second cache window therefore reused two of every three reports in the normal run. A further check alternated the vehicle mount every report, resulting in 1,536 fresh reads and 109 ms for both solvers. Every paired server replay agreed on power and forwarding. A cache miss always takes a fresh profile so a nearby listener cannot inherit another path.

**Peer Tool** — Native hardware messages at 46 MHz on different faction keys, 252.6 m apart on dry ground. A synthetic friendly call on the peer was clear at 1.00, drowned out at 0.00, then clear again after release. Repeated host checks showed one cached listener, then zero on release. A separate 9.88 km path was cached without forwarding the faint signal. No voice recording was made.

#### Receiver work

The previous [reflection benchmark](#cost-of-optional-reflections) identified mountain bounces as the expensive effect. The revised search retains eight bearings per link per control tick, 180 bearings per antenna and 25 m ring spacing. It drops zero-power slopes and stops past the perpendicular bisector. In 60 paired searches, 41 had a usable reflection. Loss and strongest reflecting position matched the previous search in every case with a reflection. The other 19 agreed on no reflection. The checks included hills, elevated transmitters, close pairs and vertically aligned endpoints. Sky and slope geometry were simulated.

| Replay | Before | After |
| --- | ---: | ---: |
| Twelve ordinary reflection searches | 364 ms | 176 ms |
| Twelve with one antenna raised 250 m | 465 ms | 98 ms |
| 16,000 stationary effect updates | 58 ms | 20 ms |
| 16,000 moving effect updates | 62 ms | 60 ms |
| One moving caller with reflections, 800 ticks | 598 ms | 167 ms |
| Four moving callers with reflections, 800 ticks | 2,247 ms | 602 ms |
| Four moving callers with flutter and no reflections, 800 ticks | 107 ms | 107 ms |
| Five callers exceeding capacity, 800 ticks | 97 ms | 3 ms |

A second four-caller reflection run took 2,048 → 531 ms. Across both runs this averages 0.66–0.75 ms per 25 ms tick after optimization. The two ordinary four-caller runs took 107 → 107 and 102 → 93 ms. The aggregate of power, effects and capture lead matched in each paired run. All 6,400 flutter comparisons matched across motion, frequency changes, resets and switching the effect off and on. The overflow replay dropped from 640 terrain reads to zero, then resumed processing on the surviving call. Mixed dead calls still sampled two links and stayed silent. Intercom opened the bus.

These are controlled replays. The 64 receiver positions were synthetic. Measure live network costs and high-percentile frame times before changing the default effects. The next useful stress test is many moving foreign transmitters and listeners. A moving transmitter still forces every path to be sampled.

### Radio performance audit

25 December 2026, Workbench 1.9.0.42 and one local Peer Tool client on SliderDistance, Everon. The baseline is `6ba7741`. Measurements used the production scripts with temporary instrumentation in a separate addon. They use a millisecond clock and exclude rendering and live microphone audio.

**Decision** — Send a single server-sampled motion report through the existing hardware route, then use the same terrain code on every listener. A dedicated server no longer keeps pending tickets, runs the 250 ms follow loop or samples each recipient's terrain. It still verifies radio access, samples the transmitter's cover, handles native delivery and sends the eligible owner messages. A listen host also runs one listener.

#### Movement outside body replication

Ten 10-second tracks per row, 46 MHz, with a ground receiver and 125 ms reference samples. The flight tracks start 180 m above ground. The turning aircraft starts a 0.45 rad/s turn after two seconds. The old follow column reproduces the 10 m movement test at 250 ms plus mandatory two-second updates. These are idealized motion samples with zero network delay and the same propagation model across all alternatives.

| Transmitter | Hold for 2 s, mean absolute error | Old follow | Prediction | Reports in 100 s |
| --- | ---: | ---: | ---: | ---: |
| Walk, 2 m/s | 0.137 dB | 0.137 dB | 0 dB | 100 |
| Drive, 25 m/s | 1.406 dB | 0.342 dB | 0 dB | 104 |
| Straight flight, 70 m/s | 0.737 dB | 0.052 dB | 0 dB | 140 |
| Turning flight, 70 m/s | 0.722 dB | 0.052 dB | 0.027 dB | 190 |

All 3,200 predicted samples agreed with the reference squelch decision. In the straight cases the supplied velocity exactly describes horizontal travel. Actual acceleration and packet timing are less favorable. Early testing found a 21 dB driving error when an update reused the previous road height. Reprojecting the corrected position onto the ground removed it. Over a turn the largest error was 0.85 dB.

Interpolating a full report behind would trail a 70 m/s aircraft by 52.5 m at 750 ms intervals. Predict forward and interpolate only the correction. A separate check covered 108 combinations of set, cover and posture, stale and duplicate timestamps, a stop, a teleport and the 1.25 s prediction limit. With a 125 ms sample age and two isolated dropped reports, the 70 m/s straight-flight replay had a peak position error of 26.25 m. Its largest movement between 125 ms checks was 21.88 m versus a 140 m jump when holding for two seconds.

**Peer Tool** — Two powered PRC-68s on dry ground, 46 MHz. The host sent silent hardware reports through native radio delivery. At 3,150 m the peer lacked the body and measured −165.014 dBm against −165.006 dBm on the host. Three accepted reports were 11–38 ms old. Retuning the recipient to 46.2 MHz or muting the dial prevented the report. Returning to 46 MHz or unmuting restored it. At 257 m the peer used the replicated body. At a simulated age of 2.7 s the absent-body estimate expired and a present body stayed usable. The receiving test injected the observation into a separate field after real hardware delivery. No microphone or voice codec was involved.

#### Server and listener work

| Batch | Elapsed across three runs | Scope |
| --- | ---: | --- |
| 1,200 baseline terrain paths | 115–122 ms | Balanced, moving 46 MHz link including the former remote power calculation |
| 1,200 current terrain paths | 155–167 ms | Same moving geometry, different Play session. The per-path timing was higher. No claim of a faster terrain solver. |
| 1,200 transmitter snapshots | 8–9 ms | Real standing body and radio outdoors, including cover, motion and hardware lookup |
| 12,800 receiving dial validations | 41–46 ms | Same real owner and dial, with power, frequency, key and mute checks |
| One moving predicted link for 20 simulated seconds | 17–22 ms | 800 listener ticks, 27 reports, 160 terrain reads |
| Four moving predicted links for 20 simulated seconds | 70–72 ms | 800 listener ticks, 108 reports, 640 terrain reads |

The first row used a separate Play session. The remaining rows used the revised client and host. In 5,000 stationary repeats per run there were zero additional terrain reads. Listener batches included observation, path sampling and environmental effects. They exclude network serialization, the final audio bus and rendering. The four-link result averages 0.09 ms per 25 ms control interval. It does not bound the slowest frame. A Workbench check displayed the predicted transmitter, distance, power, sample age, cover and terrain on **Live hardware**.

The old fast-flight case could require four server terrain calculations a second per distant listener. At 64 distant listeners that is 256 calculations/s. Applying the measured median for new paths gives about 25 ms of aggregate script work per second, excluding networking. The new path needs zero server terrain calculations for those recipients. Native routing, eligibility checks and outgoing messages still scale with listeners. Sender snapshots are larger and include game position, even for nearby eligible listeners. See [delivery details and the location tradeoff](RADIO-PROPAGATION.md#distant-listeners).

#### Receiver early exits

Use routing and cached inputs first. Distance alone would drop valid links. In the dry Everon replay at 46 MHz, the same 7.95 km horizontal path (x = 1,850 to 9,800 m, z = 5,400 m) gave −168.09 dBm at 1 W with antennas at 1.5 m and −62.11 dBm with both at 501.5 m. At 5 W the results were −161.10 and −55.12 dBm. The FM threshold is −113 dBm. These are simulated path results, with no live transmission or extra effects. A caller just below squelch can also affect another signal within the 12 dB capture window.

Three paired Workbench runs used the same host frame for each pair, reversing the order on the second pass. Each run covered 800 control ticks at 25 ms intervals with simulated 70 m/s senders and a real receiving PRC-68. The comparison starts with listener prediction already installed. It includes the full receiver loop, diagnostic switches, ranking and envelope, with the final audio writes stubbed. A separate aborted peer join was excluded.

| Active calls | Before | After | Terrain reads before → after |
| --- | ---: | ---: | ---: |
| One | 462–524 ms | 457–507 ms | 160 → 160 |
| Four on one channel | 1,911–2,020 ms | 1,861–2,028 ms | 640 → 640 |
| Five, beyond mixer capacity | 1,936–2,189 ms | 2–3 ms | 640 → 0 |

The valid-call timing ranges overlap for one and four callers. The Workbench loop read enabled diagnostic effects. The controlled replay below isolates their cost. The clear win is avoiding useless work during bypass. All 800 overflow ticks still selected the original bypass behavior. Receiver cover probes fell from 50 to zero. A retuned dial and mixed frequencies also skipped sampling, while a valid dial with an unknown sender still attempted resolution. Every pair matched on the aggregate received level plus capture lead, fallback count, recovery and idle release.

For 20,000 stationary effect updates, median dry time fell from 116 to 97 ms. At 70% rain the median fell from 115 to 105 ms, with a slower outlier at 138 ms after the change. The dry shortcut still updates the lightning detector. Across 960 comparison steps with frequency, movement, noise switch, reset and diagnostic changes, local noise, rain noise and total dB matched exactly.

#### Cost of optional reflections

A separate trace found all three optional effects enabled in Workbench. Of 1,906–1,966 ms for four moving callers, the effects took 1,822–1,890 ms. The terrain solver alone still completed 240 new paths in 27–28 ms. To separate the effects, the test held the three switches at the combinations below and restored them on return. Same 800 control ticks and 70 m/s motion, Balanced detail, audio writes stubbed. The four-link runs repeated in reverse order.

| Optional effects | One link | Four links | Average per four-link tick |
| --- | ---: | ---: | ---: |
| None | 18 ms | 72–83 ms | 0.09–0.10 ms |
| Flutter and aircraft ground bounce | 22 ms | 81–88 ms | 0.10–0.11 ms |
| Both plus mountain bounces | 471 ms | 1,919 ms twice | 2.40 ms |

Mountain bounces dominate this moving case. A stationary link can reuse a finished search until either endpoint moves 25 m. Keep this experiment off by default. Before enabling it broadly, compare a shared allowance across callers with the current eight bearings per active link per tick. Check the age of a finished reflection during flight and whether it actually changes the gate or capture winner. The averages above exclude rendering, network traffic and native voice processing.

#### Maps without density data

The earlier [Chernarus result](#modded-maps) was 4–11 s of elapsed queue time for 947 cells on 30 simultaneous paths. It did not measure a frame stall. The old implementation already cached cells. Its synchronous survey, uncapped completed cache and full terrain refreshes while waiting were the problems.

On Everon the original survey took 3–5 ms in one call. Two runs of the revised survey took 80 callbacks each, with 9 ms of total measured work and a 1 ms peak on this machine. Both chose native data. The earlier client and headless counts differed for trees, so platform and streaming coverage still matter.

With both fallback layers forced on Everon, 947 unique cells took 158 callbacks before and 81–82 after. The revised runs used 5–6 ms of work in total, with a peak measured slice of 1 ms, and finished in 318–325 ms of elapsed Workbench time. The 1.75 km path submitted first got its cover in 3–4 callbacks (21–29 ms). It applied 3.87 dB of cover, matching a fresh calculation exactly. It scanned terrain once instead of twice. Reading those cells again queued nothing. A separate overflow test capped the queue at 1,024, evicted the oldest completed cells and held both density tables at 8,192 completed entries.

This is a controlled fallback test on Everon. Its wall time cannot predict frame time on Chernarus. At one callback per frame, 82 callbacks would span about 2.7 s at 30 fps, and the first four would span about 133 ms. Heavy cells can take more callbacks.

**Remaining risks** — Profile network bytes and frame percentiles with many real listeners, especially near a moving speaker. Compare client tree counts on Chernarus and Arghandab with actual streamed assets. Test aircraft turning behind ridges with real latency. Building destruction still queries nearby buildings after a collapse and revisits the accumulated damage list. Measure a barrage separately before changing that system.

### Duplex and capture checks

The original results below predate [independent speech gains](#two-voices-on-one-frequency), [weak-carrier tracking](#walking-off-a-plank) and [shared transmitter arbitration](#two-operators-on-one-transmitter). The latest trace uses [RadioDuplexV2.csv](RADIO-PHYSICS.md#duplex-and-capture).

26 December 2026, SliderDistance on the GraySliderIntegration Workbench host and one Peer Tool client, dry ground on Everon. Build through `be95081`. [Policy, units and limits](RADIO-PHYSICS.md#duplex-and-capture). The experiments below distinguish native voice, injected radio reports, receiver calculations and a shared playback graph.

**Live microphone.** Two PRC-68s at 46 MHz, 252.56 m apart. Only counters were saved for this call. The first and last unkeyed periods received 174 and 157 callbacks. During two simultaneous half-duplex periods the host received 157 and 153 callbacks from the peer. Slider blocked all 310 on that set. Reforger therefore delivered speech during PTT in this build. Full duplex allowed 130 of 133 during the intervening period. Three arrived while the previous policy was still effective. The test ended back in half duplex. These counts measure admission before mixing. They cannot establish audible silence or show when a listener heard the transition.

**First packet.** Reread the policy on the packet path while keyed. Eight immediate changes in the two-player fixture passed on the first synthetic packet and restored the original policy. The combined policy and marker checks passed 1,014 cases. Repeat the policy transition with live speech before marking the live case fixed. An offline enumeration checked 104,208 normal and inhibited markers, 1,002 spectator encodings and seven boundary or foreign values.

**Two sets in one vehicle.** Two real occupants of an M1025 test installation used validated key reports without microphone audio. The primary 5 W set watched 48 and 32 MHz. An independent 25 W set also listened on 32 MHz. On the remote seat, half duplex closed both primary dials and left the other set open. A switch to the auxiliary without an explicit release reversed the masks. With opposite operators on separate sets, each saw the other set busy. Normal release and a missed release checked at 2.75 s both cleared the state. Full duplex retained physical key state with every receive mask open. A separate wired message delivered once. The test restored the original policy, vehicle and handheld setup. This run did not try two operators on the same transmitter.

**Capture and power.** Synthetic paths used production ranking, receiver and control code. Across 980 cases all 824 unambiguous winners matched independent calculations. Reversing order preserved the result. Worst aggregate C/I difference was 0.000013 dB, worst quality difference 0.00000056. Two competitors 6 dB below the caller gave 2.990 dB total C/I. Two, three and four equal signals gave 0.232, 0.100 and 0.053 quality in this fixture. In 480 handoff samples an advantage under 2 dB held the incumbent until it expired in the fixture. A sustained 2 to under 6 dB reversal took 75 ms and a 6 dB reversal was immediate. The hold time is a gameplay choice. No physical time constant was measured.

**Debugging.** A synthetic panel replay used −85 dBm wanted, −89 dBm decoded and −91 dBm anonymous. The lead was 4.00 dB, aggregate C/I 1.876 dB and quality 0.284. The panel's LIVE tag means its sampled state was fresh. The signal levels were injected. The trace exported 128 rows of 22 numeric fields without player identity or frequency. Hardware V15 exported 138 unique columns and five rows. The path and history checks exported 184 rows × 51 fields and four rows × 16 fields.

**Timing.** Paired ABBA batches on the Workbench host isolated the processing after ranking. Each case had 65,536 iterations per arm. Zero, one and three decoded rivals changed from 0.259 to 0.580, 0.473 to 0.855 and 0.656 to 1.328 µs per evaluation. Three decoded plus eight anonymous changed from 1.679 to 3.052 µs, an increase of 1.373 µs with a 95% interval of 1.19–1.56. No networking, mixer, voice decoding, terrain or server queue times are included. Use the [interval recorder](RADIO-PROPAGATION.md#live-server-benchmark) on a populated server.

### Matched controls and capture

27 December, local SliderDistance host, Peer Tool stopped. The channel and master checks passed 16,665 and 84 cases respectively. A separate 26-event playback replaced the microphone with the same short phrase in a copy of the radio graph. Process-only capture had zero discontinuities. Matched the 400–3,500 Hz waveform to a full-level event on the same route and ear. The acceptance limits were 0.4 dB active error and 40 dB rejection.

- Player 25%, 50% and 200% gave −12.04, −6.02 and +6.02 dB. Three independent 50% stages together gave −18.10 to −18.11 dB. Worst active radio error was 0.072 dB. Muted signal measured at least 60.98 dB below the reference.
- With the earlier gain curve a weaker marked FM caller at 0, 3, 6, 9 and 12 dB behind produced approximately 0, 1.53, 6.04, 15.93 and at least 62.29 dB attenuation. A radio block preserved direct speech. For spatial direct sound, pool the two ears by reference energy. Maximum paired error was 0.085 dB. The shadowed ear alone was as much as 0.82 dB low.
- The controls returned to their previous values. The test verifies transfer of the requested gains to audible output on this build. It bypasses live packet delivery, microphone dynamics and the arbitration of real calls.

### Realism defaults and assists

27 December 2026, `2d3cfed`, Workbench 1.9.0.42, solo SliderDistance. A private companion ran the [mission defaults](RADIO-PHYSICS.md#server-defaults-and-assists), an assisted setup, older explicit overrides, interference disabled with crowding requested, a partial file and a fresh file after cleanup. Both passes completed all 2,270 checks with zero script errors. They covered config creation and round trip, the effects of all eight receiver IDs on cold and held signals, strongly masked speech, release, 0–100 dB cabin encoding and rack bypass. Explicit settings survived. The new bits follow all 23 existing ones. Each test restored the mission policy before returning. No player settings changed.

**A weak call on foot.** We repeated the [plank path](#walking-off-a-plank) with two modeled PRC-68s. The 81 points span about 7.6 horizontal metres. We fed each fresh calculation to the production hardware gate for two 25 ms ticks, giving 4.05 s of continuous input. At the largest vertical step (3.35 s) the receiver was already closed on the 48 MHz default run. The 48 MHz margin ranged from −18.69 to +6.72 dB at full depth, or −3.30 to +0.50 dB at reduced depth. Multipath creates both peaks and nulls. Reducing it can also remove a recovery.

| Fading and hold band | Gate closed at 48 MHz | Gate closed at 46 MHz |
| --- | ---: | ---: |
| Full, 3 dB (default) | 900 ms across two dips | 725 ms |
| Full, 6 dB | 750 ms across two dips | 625 ms |
| Reduced, 3 dB | Last 625 ms | Last 225 ms |
| Reduced, 6 dB | 0 ms | 0 ms |

The 48 MHz default gate closed at 1.125 and 3.175 s, reopening at 1.550 and 3.650 s. At reduced depth and 3 dB, both calls stayed closed at the end of the replay. An independent threshold replay matched all 1,296 gate states. These numbers describe sampled receiver controls for a particular walk. They cannot establish word loss, packet delivery or the cause of the original recording. The full model uses estimated scattering and the hull estimate may miss leaks. Test live speech and an occupied vehicle before claiming field accuracy.

**Reflection and cost.** We compared 81 clear elevated paths over water with 81 low links over the same water. The reflected ray exceeded 3 dB in absolute value at 59 elevated positions, ranging from −23.18 to +5.80 dB. It contributed zero on the low paths and both walks. The effect followed height through one cached terrain profile. Ground reflection now reuses the previous fit until the path, frequency or reflecting polarization changes. Diffuse fading still follows motion on each control tick.

All 26 shared values in each of 324 rows matched before and after caching at CSV precision. Four repeats of 512 axis, frequency and height comparisons matched a fresh calculation within 0.0001 dB. On one fixed elevated link, four interleaved trials of 1,000 updates each took 2–3 ms cached and 17–20 ms forcing a fresh fit. The timer resolves milliseconds. These timings include the local effects update. Moving-link cost and off-channel traffic on a populated server remain open. [Record the policy and load](RADIO-PROPAGATION.md#live-server-benchmark) together.

### Walking off a plank

27 December 2026, 48 MHz, two modeled AN/PRC-68s. A screen recording lost speech mid-word around 2.25 s. The speech band was near the ambient floor by 2.30 s, with boards still in view. The transmitter’s channel label remained visible. The remote listener’s packet ages, gate and powers were missing. The reproduction tests one plausible cause. The actual cause remains unconfirmed. This first test used reduced fading. The [same route with full fading](#realism-defaults-and-assists) gives different margins.

**Path.** Reconstruct a short route from three nearby position samples. Use a vertical world trace for the walking surface plus a 4 cm foot offset and 1.5 m antenna height. Run the production link on 113 points, five geometry variants, two directions and two frequencies (2,260 rows). The first dial on the original snapshots was 46 MHz. A fresh equipment check found 48 MHz on the second dial and a native delivery radius of 18,828 m. The table uses the moving transmitter, fixed listener and fresh 48 MHz surface trace.

| Position | Path length | Antenna above terrain | Signal before local variation | Margin above opening after local variation |
| --- | ---: | ---: | ---: | ---: |
| Upper boards | 1,228.18 m | 2.60 m | −112.59 dBm | +0.36 dB |
| Lower boards | 1,231.61 m | 2.40 m | −114.42 dBm | −1.19 dB |
| Ground | 1,234.30 m | 1.54 m | −116.32 dBm | −3.10 dB |

Free-space loss rose by only 0.04 dB. Ground excess rose by 0.97 dB and terrain including clutter by 2.71 dB. Neither end incurred building loss. The model crossed its original opening threshold while still on the boards. No material-specific switch was involved. Exact low-antenna losses remain [uncertain](#terminal-exposure).

**Receiver.** Compare a fixed threshold with [3 dB of FM hysteresis](RADIO-PHYSICS.md#when-a-weak-signal-disappears) in `472c96f`. Replay one point per 50 ms, sweeping every phase of 200, 250 and 500 ms sample periods at 25 ms control intervals. Use fresh and reused paths. All 75,788 checks passed across the receiver controls and 380 walks. A same-dial change to digital had carried over analog state in an earlier run. Resetting the decoder on that change passed the rerun. The traced walks each opened and closed once. Every ground-only cold start stayed closed. Whenever the previous receiver had positive input, the new value agreed within 0.00001.

**Audio.** Replayed a fixed phrase in Workbench. On the reused path the last 10 ms block above −73 dBFS moved from 2.15 to 4.90 s. With fresh paths it moved from 1.62 to 4.15 s. Reversing the walk closed the new gate at 3.68 s and reopened it at 6.61 s. An isolated start at −2.88 dB measured −99.7 dBFS RMS. One blinded listener preferred the longer weak reception but flagged two loud bursts. More hiss was present than in the submitted recording. These timings follow the replay speed and geometry. No extra release timer was added.

**Next field check.** Record both ends of a continuous call, then a distinct release and re-key at the same spot. Keep the receiver’s Live hardware history open. Save immediately on dropout. Compare `packet_age_ms`, `owner_age_ms`, `sent_voice`, `sent_noise`, signal, floor and opening threshold. An increasing packet age can end speech independently of a falling margin. Compare the cached path with a fresh path at the same pose before changing terrain gain.

### Two voices on one frequency

27 December 2026, `e8735e0`. [ACRE’s PRC-77](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc77/radio/fnc_handleMultipleTransmissions.sqf#L175-L208) ranks transmissions and can leave no winner at a tie. [Leentvaar and Flint](https://2n3904.net/library/CaptureEffectFM.pdf#page=3) show how receiver bandwidth affects FM capture. The [hardware tests](#fm-receiver-reference-checks) constrain total interference. To estimate the audible share of each authorized voice we also demodulated two simultaneous FM signals with independent modulation, receiver noise and 15, 150 or 520 Hz relative offset.

**Calibration.** A 96-case reference used two pairs of [Open Speech Repository](https://www.voiptroubleshooter.com/open_speech/american.html) phrases, both source orders and eight power differences. Another 288 cases used different phrases and three margins. Fit each result to both solo demodulations. Across 24 cell medians the earlier curve missed the relative speech level by 13.8 dB on average. The [bounded voltage model](RADIO-PHYSICS.md#multiple-transmitters) missed by 0.71 dB after nominal whole-percent gain rounding, with ratios capped at 40 dB for scoring. This measures agreement with a synthetic receiver. It does not validate the absolute threshold of historic hardware.

**Workbench.** Two independent local radio events used separate sender markers and the receiver graph. Peer Tool was stopped during isolated playback. The stronger signal had a 1 dB lead in this table. The columns give the fitted level difference between the two voices at the output. RF levels and SINAD are separate measurements.

| Stronger signal above opening | Offline median speech advantage | Workbench speech advantage |
| --- | ---: | ---: |
| 20 dB | 27.3 dB | 23.7 dB, 25.9 dB reversing the lead |
| 10 dB | 12.1 dB | 11.0 dB |
| 3 dB | 5.6 dB | 5.1 dB |

The last two rows are supplementary. The two speaker tracks required a 6.87 ms relative alignment, beyond the original 6 ms fit window. Both equal-power controls reproduced that offset. Use these for separation only. A separate take drifted by over 80 ms during playback and is excluded from timing conclusions.

At equal power on a good link, the fit differed by 0.08 dB. Sweeping ±3 dB changed the selected speaker twice. Keying the stronger caller twice mid-sentence gave that voice about 26 dB of advantage during each overlap. With the listener keyed, two half-duplex windows measured −97.2 dBFS and the intervening full-duplex window measured −52.2 dBFS. A single blinded listener preferred the new ±1 dB cases and the moving crossover. The stronger voice sometimes sounded too clean to reveal a collision. Sudden keying sounded edited and the tie was fatiguing. Repeated phrases made recognition easier.

**Controls and cost.** The 980 competition cases and 480 handoff samples passed against independent power arithmetic. The strongest eligible signal now changes immediately. Only the shared transmitter EQ can wait. Another 4,249 checks covered 240 static pairs and 1,320 motion samples. No extra terrain queries or per-sample audio processing were added by the gain calculation. In 32 paired batches per scene, 65,536 evaluations per arm, the former strongest-only calculation and the current one took 0.290 → 0.473 µs for one voice, 0.458 → 1.007 µs for two, 0.534 → 1.770 µs for four, and 1.587 → 3.632 µs for four plus eight anonymous rivals. The largest increase was 2.045 µs (paired bootstrap 95% interval 1.85–2.26). This times the receiver calculation after ranking. Network, mixing and populated-server load remain open.

### Two operators on one transmitter

27 December 2026, `86153cf`, SliderDistance host plus one Peer Tool client. Two crew in an M1025 shared set A with 46.8 and 47.2 MHz dials, set B at 47 MHz and a wired circuit. Exercise both key orders, both dials, a retune by the owner, an independent simultaneous claim, switching, release and a deliberately missed release. The first valid claim retained its transmitter under both policies. A second operator could use the independent set.

All ten remote state samples matched in each policy. The client inhibited the busy receiver on all five applicable half-duplex samples and allowed it on all five full-duplex samples. The other five samples in each run had no remote key. One silent wired test arrived once. The eight first-packet policy checks passed again. The fixture restored half duplex, cleared both leases, removed the vehicle and left both users on foot. These were validated key reports and client observations. Simultaneous live microphone onsets before busy replication still need a listening test.

### FM receiver reference checks

A script replayed 819 receiver combinations in Workbench. Seven presets × three carrier-to-noise ratios × 39 interference conditions covered C/I from −12 to +25 dB and a quiet channel. SINAD differed by at most 0.000053 dB from independent arithmetic. The three noise fractions summed to one when valid. This verifies implementation consistency. The measurements below test the model itself.

| Published bench | Measurement | Initial curve | Reading |
| --- | --- | --- | --- |
| [NTIA 79-27, Tables 1–2](https://its.ntia.gov/publications/download/79-27_ocr.pdf#page=19) | For 12 dB SINAD, nine strong-signal cases needed 2–8.5 dB of carrier over the sum of interferers. At 20 dB C/I they measured 24–30 dB SINAD. | With the interference term alone, 5.72 dB required and 26.01 dB SINAD. Mean absolute errors 1.81 and 2.17 dB. | One 171.8 MHz receiver with a 10.1 kHz IF, −80 dBm wanted, 1 kHz wanted and 400 Hz interfering tones, 1/3/5 kHz deviation, one to three unwanted carriers. No 171.8 MHz hardware was inferred. |
| [NTIA 99-358, §4 and Table 3](https://its.ntia.gov/publications/download/99-358_ocr.pdf#page=20) | Analog into analog at sensitivity +3 dB needed 4.5–5.5 dB C/I in nine cases. The table measures unwanted relative to sensitivity, so subtract its signed entry from 3 dB. | 6.72–8.73 dB, mean error +2.62 dB. | Too pessimistic near threshold. Use the 12.5 and 25 kHz presets and an interpolated middle bandwidth for comparison only. The test radio and our hardware differ. |

These checks use the reports' SINAD criteria. Neither establishes a universal capture ratio, a speech intelligibility score, or the behavior of a digital decoder. The [ETSI limit](RADIO-PHYSICS.md#multiple-transmitters) constrains a starting point. Keep strong and near-sensitivity results separate when testing changes.

#### Receiver weighting and impulses

The revised FM25 and FM12 presets use the [reference de-emphasis curve](RADIO-PHYSICS.md#receiver-noise-and-signal-strength). At sensitivity +3 dB the nine predictions now span 6.06–7.18 dB. Mean absolute error fell from 2.62 to 1.52 dB. They remain too pessimistic. The strong interference-only results above are unchanged. A blanket 2 dB capture advantage improved the original weak-signal score to 0.62 dB and worsened the strong 12 dB score to 2.38 dB. We rejected it.

On ten [single-carrier readings](https://its.ntia.gov/publications/download/99-358_ocr.pdf#page=10) from 6 to 30 dB SINAD, normalized to the measured 12 dB sensitivity point, mean absolute error fell from 1.18 to 1.04 dB. This tests the shape and includes the reference point. The 35 dB reading lies above the simulation's clean-speech reference and is excluded. Ten approximate nonzero points through 30 dB read from [NTIA 79-27, Fig. 3](https://its.ntia.gov/publications/download/79-27_ocr.pdf#page=15) gave 9.26 → 4.84 dB. The test IF and deviation differ from our hardware. Keep those tests separate.

A second 819-case Workbench sweep passed. Across 7,448 combinations of seven transmitters, seven receivers, 19 C/N and eight C/I values, the greatest difference from the independent calculation was 0.00045 dB including the rounded field threshold. The other five radios had no gate changes in the sweep. At 46 MHz with 14.15 dB antenna loss, the rural opening level shifted by −0.20 dB for FM25 and −1.88 dB for FM12. The corresponding town shifts were −0.31 and −2.61 dB. Both need 5.23 dB less C/N to reach 30 dB SINAD. Terminated sensitivity stayed fixed.

Timed in Workbench on the same host with a local peer starting. Each of 32 blocks per receiver ran 4,096 calls in each of four batches, alternating original, revised, revised and original. The 95% intervals resample whole blocks. Costs cover only receiver arithmetic.

| Receiver | Original µs per call | Revised µs per call | 95% interval for added µs |
| --- | ---: | ---: | ---: |
| PRC-68 | 0.587 | 0.595 | −0.034 to +0.053 |
| FM25 | 0.568 | 0.561 | −0.076 to +0.057 |
| FM12 | 0.595 | 0.622 | −0.031 to +0.088 |

A separate 325-case check varied applied fading, path power, floor and impulse strength. A −99 dBm impulse against a −100 dBm carrier with −6, 0 and +6 dB fade drove 0.65, 0.35 and 0.05 respectively. All matched, including disabled flutter. These are normalized controls, not probabilities of a lightning strike. The 980 contests, 480 handoff samples and eight first-packet checks also repeated without disagreement.

### Terrain measurements and wave checks

26 December 2026. Compare **excess transmission loss in dB above free space** on matched terrain profiles. The [NTIA legacy archive](https://its.ntia.gov/data/legacy-radio-propagation-data) includes [Colorado measurements](https://its.ntia.gov/publications/download/IER_38-ITSA_38.pdf#page=20) and the [Ohio study](https://its.ntia.gov/publications/details?pub=2006). Use vertical polarization at 49.70 MHz in Ohio and 49.72 MHz in Colorado, over 1 through 20 km and at most 5% discrepancy between recorded and profile distance. Keep the five one-sided limits separate. The available profiles do not resolve every tree, wall, terminal or antenna pattern.

| Region | Observations | Previous mean absolute error | Revised error | What changed |
| --- | ---: | ---: | ---: | --- |
| Plains | 84 | 19.65 dB | 8.07 dB | Much less optimistic. A flat baseline reached 6.74 dB here. |
| Mountains | 32 | 13.20 dB | 12.60 dB | Too few independent sites to establish improvement. |
| Ohio | 133 | 7.84 dB | 7.31 dB | Initial geographic holdout. The paired interval for improvement crosses zero. Bias changed from −3.25 to +4.10 dB. |
| All | 249 at 125 sites | 12.51 dB | 8.24 dB | Site bootstrap 95% interval for improvement 2.94–5.62 dB. Bias −0.82 dB. The 90th percentile absolute error is 17.39 dB. |

The frozen candidate scored 8.28 dB overall. Later checks reused the holdout, so the final figure is exploratory. About half the revised predictions were within 6 dB. Three of five censored limits were violated. Interpret a marginal path as uncertain. The Workbench solver and external replay agreed within 0.00043 dB on 2,874 values from 479 profiles.

[NTIA ITM](https://github.com/NTIA/itm) in the comparison configuration gave 16.14 dB mean absolute error with warnings on 172 cases. The official verification cases matched within 0.0048 dB. The [P.1812-8](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1812-8-202509-I!!PDF-E.pdf) diffraction term alone gave 13.94 dB. These numbers describe these inputs and assumptions. They do not rank the complete standards.

**Independent wave check.** A scalar parabolic-equation reference reproduced 18 flat cases within 0.051 dB and eight knife edges within 0.005 dB. On two terrain samples with convergence and slope checks, mean absolute disagreement fell from 3.99 to 3.46 dB across 528 accepted cases and from 4.25 to 3.70 dB across 611. Steep faces and isolated short ridges remain weak points. In a separate triangular obstruction sweep, a correction reduced mean error from 2.04 to 1.36 dB but missed one held-out path by 19.40 dB. Keep it out of gameplay. See [ITU-R P.1145](https://www.itu.int/dms_pub/itu-r/opb/rep/R-REP-P.1145-1990-PDF-E.pdf#page=5) for the terrain and wave mechanisms.

**Map and continuity.** The Workbench Coverage panel at Lacourt predicted 260 of 624 cells open in the 4 km view, against 302 with the earlier model. At TX (4536, 6264), three dry receivers exactly 1 km away at (5336, 5664), (4536, 5264) and (3936, 7064) showed +19.84, +18.41 and −20.07 dB margin at 46 MHz. A 2,940-case reversal sweep differed by at most 0.002 dB. In a 128-segment walking replay, step changes above 3 dB fell from 34 to seven and those above 6 dB from seven to zero. A larger 65,280-step replay still had three above 6 dB, worst 11.07 dB. Do not promise smooth movement through a cliff.

#### Six Everon profiles

Use the PRC-68 pair at 1 W with 1.5 m transmit height, default terrain, standard receiver and no time-varying effects. Ground elevations came from Workbench on Everon. The first test origin was X 4536, Z 6264. Its three 1 km receivers were at (5336, 5664), (4536, 5264) and (3936, 7064). At 46 MHz and 1.5 m receive height, their margins above squelch were +19.84, +18.41 and −20.07 dB. The last route had a 71.49 m obstruction above the straight ray. A 30 m receiver reached +1.61 dB there. This is a height change in the path solver, with no change to the engine delivery radius.

Three additional 2 km links started at (6048, 6112) and ended at (7248, 4512), (7648, 4912) and (6048, 8112). For all six paths compare 64, 128 and 256 segment limits, 32, 46 and 68 MHz, and 0.7, 1.5, 2.6, 30 and 120 m receivers. Across 270 results and 1,986 terrain points the power budget closed within 0.00053 dB. An independent check of the ray and first Fresnel radius at the selected obstacle agreed within 0.001 m and 0.000064 of the radius. The largest margin change between the 128 and 256 limits was 0.96 dB on these paths.

### Terminal exposure

The low antenna comparison is still a **realism failure**. On 124 paired paths, moving from a 0.55–0.60 m bumper installation to a 1.7 m roof installation gave a median 2.10 dB improvement (95% interval 0.95–3.65). The model gave 0.58 dB. The [field setup](https://its.ntia.gov/publications/download/IER_38-ITSA_38-2.pdf#page=9) also changed the immediate surroundings of the antenna. A constant crouching penalty would confound height, installation and local cover.

**Polarization.** At 101.5 MHz, 171 complete comparisons over 58 Colorado sites gave median cross-polarization discrimination of 12.3 dB (10th–90th percentile 6.15–20.05). For each comparison subtract average matched loss (VV and HH) from average crossed loss (VH and HV). This describes a mismatch between ends. It gives no basis for charging two independent mismatch penalties when both ends are horizontal.

**Orientation check.** Across 376 pairs at 127 Colorado and Ohio locations with matched frequency, height and route at 101.5 or 101.8 MHz, the horizontal pair had 2.54 dB more loss on average (each location weighted equally, bootstrap interval 1.50–3.61). The same vertical solver scored 6.85 dB mean absolute error on the vertical observations and 7.10 on the horizontal observations. The horizontal bias was −2.23 dB. This is an out-of-band comparison. Do not add a universal offset.

**High terminals.** An independent [Virginia study](https://its.ntia.gov/publications/download/91-282.pdf#page=11) used horizontal directional antennas at 75.98 MHz. Use the archive's nominal 15 m transmitter, 2, 12.1 or 15 m receiver, terrain profiles and excess loss. Take the median of repeated observations with the same path, receiver, siting and height. With the same distance screen and endpoint coordinates within 0.005°, 136 observations on 116 paths remained. Mean absolute error **increased** from 8.00 to 9.29 dB (95% interval for the increase 0.71–1.96). Bias was +8.17 dB. The largest systematic miss was on open, high installations. Its sign is opposite to the horizontal bias above. Keep this failure separate from the low vertical whip score.

The 283 Virginia profiles replayed at all three nominal heights agreed with the external calculation within 0.00005 dB. A separate scalar wave check reproduced the analytic flat-ground solution to 0.041 dB in 24 tests. On the 111 high open measurements, the average excess loss was 5.11 dB measured, 11.28 dB in the horizontal wave calculation, 11.94 dB in the vertical one and 14.88 dB in the game. Omitting the extra ground loss cut the game's error on that group from 9.95 to 5.55 dB, but worsened the 13 low measurements from 8.72 to 14.55 dB. Reconstructing the physics from a single terrain slice does not resolve site selection, pointing or lateral paths.

### Canopy height

Canopy and rooftop relief is a geometric estimate. A map density value gives no exact tree species, building height or material. Apply the height taper to the corresponding end only. In the Workbench doorway replay two 8 s approaches were usable and one was obstructed. Peak additional loss was 5.69 dB against 5.71 dB from a 32-ray comparison. Intermediate samples differed by up to 1.83 dB. The comparison is against more rays in the same scene. Real wall attenuation still needs measurements.

### Moving radios and water

**Seating and motion.** Six vehicles and two control cases gave 20 seat checks. Using a seated 0.7 m handheld reference reduced median vertical error relative to the observed eye from 0.780 to 0.033 m, with 0.106 m worst error. The [mounted radio](RADIO-HARDWARE.md) uses its own installation. The 2,442 packing checks passed. Replaying 18 routes × four stations × 481 samples in Workbench used a 1 W PRC-68 and compared the scheduled updates with a fresh solution every 25 ms. Scripted tracks supplied the motion on game terrain.

- Over 32,708 ordinary samples with a simulated 100 ms report delay, remote prediction had 0.269 dB absolute error at the 95th percentile, worst 3.003 dB. The 21 different gate decisions lay within 0.812 dB of threshold. The streamed comparison had 0.214 dB at the 95th percentile and 28 gate differences within 1.792 dB.
- Road and air routes had 0.322 and 0.195 dB remote error at the 95th percentile. Over water it fell from 0.857 to 0.416 dB and on the heave track from 1.826 to 0.564 dB. The excluded cliff had 2.355 dB at the 95th percentile and a 5.315 dB peak.
- In 4,320 path comparisons, desired and interfering solves at the same 64-segment budget agreed within 0.000031 dB with 2,160 cache hits. Changing from 64 to 128 segments produced an ordinary 95th percentile difference of 2.035 dB and a 33.22 dB cliff outlier. Equal formulas alone cannot correct undersampling.
- In 360 paired timing batches, fresh calculations averaged 202.55 → 198.38 µs and cached 6.47 → 6.34 µs. Retunes rose from 14.84 to 18.58 µs with no new reads. The interval for the increase was 1.30–6.25 µs. Report processing was 10.31 → 10.61 µs. These are microbenchmarks on one host.

**Water.** Use mean surface level for the path and separate antenna immersion. A 1,746-case 1 cm sweep through the wave tolerance at 32, 46 and 68 MHz reduced saltwater gate differences from 24 of 582 to zero and worst loss error from 20.11 to 0.115 dB. Freshwater worst error fell from 4.61 to 0.144 dB. A floating, unoccupied BTR supplied 4,961 physics samples. False submergence of two synthetic high antennas fell from 240 and 74 to zero at the tested report delays. A low handheld remained difficult. In the delay matrix, false wet samples fell from 2,303 to 1,566 and missed wet samples from 1,567 to 1,210. A 500 ms delay missed every onset in that test. Never place a player underwater to calibrate the reference pair.

The 30 MHz land-to-sea gain check improved from 16.40 to 5.51 dB mean absolute disagreement against [NTIA LFMF](https://github.com/NTIA/LFMF). That is the end of the reference's band. A separate [150.0625 MHz ship study](https://engjournal.kics.or.kr/digital-library/35603) with 53 m and 6 m terminals measured a 3.79 path-loss exponent over 0.7–20 km. The model went from 3.59 to 3.50, a regression. Treat the water correction as an approximation with explicit frequency and terminal limits.

### Terrain detail and interference

27 December, Workbench on Everon. Sampled 18 routes × four receiving sites × five moving positions × three bands. All 1,080 cases completed at caps of 64, 128, 256 and 512 segments, with the same receiver, 5 dB indoor loss and transmitter pose. The finest cap was still active on 45 links. Treat 512 as a numerical reference. It is neither field data nor an exact solution.

| Scene | 64 vs 512, mean absolute error | 128 vs 512 | 256 vs 512 | Gate disagreements at 64 / 128 / 256 |
| --- | ---: | ---: | ---: | ---: |
| Roads, flight, sea and other ordinary paths, 1,020 cases | 0.490 dB | 0.123 dB | 0.019 dB | 7 / 3 / 0 |
| Steep cliff, 60 cases | 14.112 dB | 7.231 dB | 3.548 dB | 36 / 10 / 5 |

Replayed each distinct ordered pair of positions for the same receiver and frequency as two transmitters. Of 4,320 simulated contests, 2,688 had both signals above the reference gate. Using 128 segments for the wanted caller and 64 for the anonymous rival reversed 47 leads of at least 1 dB, including six of at least 3 dB. At 128 for both there were zero such reversals. Mean absolute C/I error fell from 0.311 to 0.055 dB. Only eight above-gate pairs came from the cliff. Cases share paths and do not represent independent live calls. The result demonstrates why different sampling rules can favor one caller.

Balanced 64/128/128/64 and reverse order across 72 route and receiver pairs at 46 MHz. Timed 24 moving evaluations per batch after a warm-up. Means were 50.64 and 78.27 µs per evaluation. The 95% bootstrap interval for the difference, resampling site and route pairs, was +22.42 to +32.99 µs. This excludes radio lookup, queueing, packet delivery and audio.

### Radio realism review

25 December 2026, Workbench 1.9.0.42, SliderDistance on Everon. A temporary test addon ran the production signal and receiver code on virtual endpoints. No player moved into water. Results below describe signal calculations and control values. Live audio, network handoff and performance under load are separate checks.

**Decision** — Default to Three ridges locally and for server estimates. It reduced the [held-out simulation errors](#three-ridges) on both maps, preserved every clear path in this replay and closed the two deep shadows. The comparison model is a numerical simulation. Low hills on Kunar remain a risk of excessive loss.

| Check | Result |
| --- | --- |
| Flat ground | At 46 MHz with 1.5 m aerials, ordinary refraction and rural noise, last open in 10 m steps was 3.22, 4.59 and 5.08 km for 1, 3.5 and 5 W. Quiet background gave 3.73, 5.31 and 5.87 km. No power increases or differences between Site and Three ridges from 100 m to 7.2 km. |
| Dry terrain | 600 random paths with seed 46 at 32, 46 and 68 MHz. Three ridges opened 313 against 383 for Site. All 80 paths with positive clearance agreed in power. Reversing the ends changed power by at most 0.0044 dB and changed zero gate decisions. No invalid readings. |
| Gully and ridge | Move the receiver ±25 m east and west of each [comparison point](#three-ridges) in 1 m steps. Site opened 51/51 on each route. Three ridges opened 0/51 on each. At the centres the predicted powers were −120.44 and −122.25 dBm, before background noise. |
| Walking | At Z 5400, TX X 1850, RX X 2020 to 3645 in 5 m steps, move 1 m east and compare with a fresh profile. Site originally kept stale endpoint ground 285/326 times and disagreed on squelch once. Both models now have zero stale endpoints and zero gate disagreements. Cached interior terrain still differs by up to 1.31 dB for Site and 2.80 dB for Three ridges. |
| Water | At X 850, Z 5400 put the virtual aerial 1.5 m under the sea and the other 100 m above. Separations of 0, 1, 3 and 100 m all incurred 100 dB of submerged loss. Injecting a 120 dB reflected path formerly reopened the call at 3 and 100 m. All four now stay closed. A 0.5 m shore crossing at X 1306.5 and back returned 0 → 100 → 0 dB. |
| Wet terrain and remote estimates | 66 paths × dry, half wet, soaked and weather disabled, with a room plus roof capped at 20 dB. The weather adjustment reached 2.21 dB in magnitude. Local power and reconstructed server power agreed within 0.00002 dB with receiver noise applied once. No gate disagreements. Both calculations ran in one process. |
| Diagnostic agreement | Base power matched the panel to 0.00002 dB over 600 Three ridges and 450 Site checks. For each 25 × 25 coverage grid at the gully, 54 dry spot checks matched fresh gameplay margins within 0.00002 dB. History kept both model names. The 108 height checks passed with reversal error under 0.00011 dB over repeat runs. |
| Patrol FM | After 20 steps of 25 ms each at −60 and −112.9 dBm, speech gain stayed at 1 while the hiss control rose from 0.397 to 1.175. Four steps below squelch closed the gate. A test lightning pulse left both controls at zero. The next sample at −113 dBm reopened it. |

**Next check** — Speak continuously across a shallow crest, then a deep shadow, on the same dial. Compare speech and squelch at both ends of body replication in dry and wet weather. Record the native delivery flag separately from modeled power.

### Caching and pre-baking

25 December 2026, Everon, 46 MHz, 1.5 m antennas.

**Baked heights.** A 10 m height grid in a script array took 106 ms to build. Reading it cost 0.116 µs against 0.082 µs for the engine's `GetSurfaceY`. The engine already keeps terrain in memory, so our copy is slower.

**Baked or shared paths.** Snap both ends of 700 links to the middle of a grid cell, then compare with the exact answer:

| Cell | Mean error | 95% | Open or closed changed | Pairs for Everon, one byte each |
|---|---:|---:|---:|---:|
| 10 m | 0.35 dB | 1.2 dB | 0.9% | about 1.3 TB |
| 25 m | 0.82 dB | 2.8 dB | 2.0% | about 34 GB |
| 50 m | 1.54 dB | 4.9 dB | 3.6% | about 2.1 GB |
| 100 m | 2.50 dB | 7.7 dB | 3.9% | about 130 MB |

Each table fits one frequency and one pair of antenna heights. A live path costs about 53 µs, so neither is worth it.

**Destruction.** The engine's woods and town map is pre-baked and static. Deleting all 626 trees within 80 m left forest at 1. Deleting all 218 building pieces within 80 m of a town point left city at 1. Terrain height and player movement are read live.

**Destruction layer.** The server now compares fallen buildings with those still standing within 40 m and sends one percentage per affected 32 m cell. Town density is scaled by it, and held paths resample. Checks on Everon at (9720, 1440), 46 MHz over 2.5 km:

| Buildings destroyed | Still standing in the centre cell | Town loss |
| --- | --- | --- |
| 0 | 100% | 6.3 dB |
| 37 | 4% | 1.3 dB |

A client that joined after the first 15 fell received the same 25 cells as the server, then followed the next live update. Resettling all 52 cells took 7.6 ms, once. A link costs about 58 µs with nothing destroyed and 63 µs with 500 damaged cells. Woods are not covered: all 389 trees sampled in one Everon wood are plain `Tree` entities, and the one tested has no damage manager. Smaller destructible plants were not counted. Buildings that are repaired or rebuilt are not added back.

**Dedicated server rooms.** `SoundWorld.CalculateInterirorAt` at the middle of the same 1,021 building pieces found 164 indoors in Workbench Play and none on the headless server, although every request was answered. A dedicated server now traces instead: one ray up to find a building overhead, then eight sideways up to 15 m. Six or more hits on that same building count as a room. The nine rays cost about 20 µs. Against the engine's answer in Workbench, at random points in the open: 89% agreement in 308 house, garage and shop points (engine 232 indoors, traces 208, both 203), and 88% across all 1,029 points. Extra rooms are mostly under piers and against retaining walls. Clients and Workbench still use the engine.

**Other mods.** ACRE2 loads the map's terrain file into its native extension once, then recalculates each radio pair as soon as the last result returns and uses the previous result meanwhile. The [Tactical Radio Environment](https://github.com/ZsombiiHUN/tactical-radio-environment) fork (`8b18f0b`) also caches trees and buildings around each antenna for 5 seconds on a 5 m grid, so cut trees show up after that. Neither stores finished paths for a whole map. Network emulators do [precompute path loss](https://webarchive.library.unt.edu/web/20110504131048/http://www.fcc.gov/pshs/docs/clearinghouse/PSHSB-Technique_for_Determining_Radio-signal_Propagation_in_an_Emulated_Wireless_Environment-paper2009.pdf) when node positions are known in advance.

### Fast vehicles and helicopters

This historical trial used server estimates for distant speakers. See the [performance audit](#radio-performance-audit) for the replacement. That estimate used to refresh only with the sender's 2 s report. The server in this trial repeated it as either end moved. This headless replay compares held values with a fresh calculation on 24 random tracks of 10 s each on Everon, 46 MHz, listener standing, starting 0.6–4 km apart:

| Speaker | Mean / 95th percentile error, every 2 s | Now | Wrong squelch state, before → now | Answers per second |
| --- | --- | --- | --- | --- |
| Walking, 2 m/s | 0.10 / 0.41 dB | same | 0% → 0% | 0.5 |
| Driving, 25 m/s | 0.81 / 3.6 dB | 0.21 / 0.85 dB | 2.7% → 0.7% | 2 |
| Flying, 70 m/s, 20 m up | 1.40 / 5.0 dB | 0.12 / 0.53 dB | 4.4% → 0.5% | 4 |
| Flying, 70 m/s, 150 m up | 0.77 / 2.9 dB | 0.06 / 0.29 dB | 1.1% → 0.1% | 4 |

Streamed speakers refresh within 125 ms after 6 m, and a similar replay gave them a mean error of at most 0.12 dB. The replay excludes network delay and the queue.

A dedicated server with two game clients 3.5 km apart confirmed the exchange. The listener got one answer per 2 s while the sender stood still and about four per second while it was moved at 70 m/s. Extra answers stopped when it did. The sender was teleported along the ground, not flown, and its reports were scripted instead of spoken.

Each answer costs one link calculation, about 60 µs. The server handles at most six per frame, and repeats wait while 64 or more are queued. Many listeners on one fast speaker have not been load tested.

### Mountains, gullies and bounces

Research only. No gameplay code changed. 25 December 2026, Everon and Kunar, 46 MHz, 1.5 m antennas.

**Method.** The game exported its ground heights on a 10 m grid and its own loss on random 0.5 to 6 km links. A separate split-step wave simulation solved the first 700 dry links per map along the same terrain. It matched exact knife-edge theory within about 0.1 dB. Halving its step changed the mean by 0.2 dB or less. Both were tied at 3.25 km on flat ground. Woods and towns were removed from both sides.

**Result.** The Site model is good in the open and too generous behind hills. Numbers are model loss minus simulated loss, mean and standard deviation in dB. Negative means our signal is too strong.

| Highest ground above the direct line | Everon now | Everon, three-edge | Kunar now | Kunar, three-edge |
| --- | ---: | ---: | ---: | ---: |
| None | 0.7 / 4.0 | 0.7 / 4.0 | 1.1 / 1.4 | 1.1 / 1.4 |
| 0–20 m | −2.2 / 4.3 | 2.3 / 5.5 | 2.3 / 3.4 | 10.7 / 3.4 |
| 20–75 m | −9.7 / 7.2 | 2.5 / 7.2 | −5.5 / 8.7 | 7.7 / 6.6 |
| 75–200 m | −19.0 / 9.2 | −2.1 / 8.7 | −9.3 / 10.4 | 3.1 / 6.6 |
| Over 200 m | −27.4 / 10.4 | −3.2 / 12.5 | −18.7 / 14.5 | −2.0 / 12.5 |
| One end 15 m or more below its surroundings | −15.7 / 10.4 | −0.5 / 8.8 | −21.1 / 14.1 | −2.5 / 13.0 |
| Links wrongly open or closed at 1 W | 20% | 9% | 6% | 4% |

Behind more than 75 m of ground on Everon, 33% of links open now. The simulation opens 6% and three-edge 1%.

**Cause.** Bullington replaces all terrain with one imaginary ridge. [P.526-16 §4.6.2](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I!!PDF-E.pdf) says this generally underestimates loss except over a true single edge. The earlier ITU agreement check used Bullington on both sides, so it could not show this.

**Three-edge candidate.** The cascaded knife edge in [P.526-9 §4.4.2](https://itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-9-200508-S!!PDF-E.pdf) adds the worst ridge on each side of the main one. It was used with ITU's constants and the game's 128-point cap, faded in as main-edge loss goes from 6 to 12 dB. Nothing was fitted to the simulation. It overshoots low ridges on Kunar. Later ITU editions replaced it for general use. It needs two more passes over stored heights and no extra terrain reads. In-game cost is not measured.

**Bounces and other effects**

| Effect | Finding | Verdict |
| --- | --- | --- |
| Mountain bounce | Estimated with [P.1406-2 §4.3](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1406-2-201507-I!!PDF-E.pdf) for every slope both ends can see. With forested slopes it beat the path over the ridge on 0–4% of blocked Everon links and 4–24% on Kunar. Bare slopes reach 33%. | Second. Matters most in steep valleys, once ridge loss is right. |
| Bending around a hill | Median change −0.2 to −1.6 dB. One link in ten gained up to 1.1 to 3.5 dB. | Skip. |
| Ground bounce, foot | Already inside the portable range fit. | Do not add twice. |
| Ground bounce, aircraft | Two aircraft 150 m up have calculated flat-ground nulls near 6.9, 3.5 and 2.3 km. Not modeled. Real terrain softens them. | Later, as mild fading. |
| Fast fading | P.1406-2 §3.3 describes minima at least half a wavelength apart and fades of 30 dB or more in woods and towns. At 46 MHz that is up to 0.5 per second walking, 8 driving at 25 m/s and 21 flying at 70 m/s. Our signal is smooth. | Strong candidate. Local audio effect, no terrain or network cost. |
| Sky reflection | Near-vertical skywave is a 2–10 MHz effect and [fades out by 30 MHz](https://en.wikipedia.org/wiki/Near_vertical_incidence_skywave). Sporadic E returns low VHF [hundreds of kilometres away](https://en.wikipedia.org/wiki/Sporadic_E_propagation). | Skip for these radios. Possible for a future HF set. |
| Ducting | [Mostly higher frequencies and long flat or sea paths](https://en.wikipedia.org/wiki/Tropospheric_propagation). | Skip. |

ACRE2 also sums up to ten terrain reflections in its [multipath model](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Arma/signal/models/los_simple.cpp).

**Limits.** The simulation is two-dimensional, over bare ground treated as a perfect reflector. It is not field measurement. Real gullies fill in somewhat from trees and nearby slopes, so treat the gap as large but not exact.

**Curvature.** Earth's bulge, with normal refraction, is 0.4 m at 5 km, 1.5 m at 10 km and 5.9 m at 20 km. Adding it to 800 links of 3 to 18 km changed simulated loss by about 0.1 dB on average and under 0.5 dB on 95%. It costs almost nothing, so it is now [included](#weather-and-lightning).

#### Three ridges

Built as **Gameplay model → Three ridges**. The [follow-up replay](#radio-realism-review) supports using it by default. The blend was softened to 10–20 dB of main-ridge loss, which removed most of the overshoot on low ridges. The table uses 2,142 new dry links that played no part in choosing the blend. Model minus simulation, mean and standard deviation in dB.

| Highest ground above the direct line | Everon Site | Everon three ridges | Kunar Site | Kunar three ridges |
| --- | ---: | ---: | ---: | ---: |
| None | 1.1 / 4.4 | 1.1 / 4.4 | 1.1 / 1.6 | 1.1 / 1.6 |
| 0–20 m | −1.9 / 4.8 | −1.2 / 4.7 | 3.3 / 4.6 | 5.4 / 3.6 |
| 20–75 m | −8.9 / 6.9 | −1.8 / 7.3 | −10.0 / 9.4 | 0.6 / 6.9 |
| 75–200 m | −18.3 / 9.2 | −1.9 / 9.5 | −10.1 / 12.4 | 3.2 / 7.3 |
| Over 200 m | −27.7 / 11.2 | −3.4 / 12.0 | −18.9 / 17.0 | −3.0 / 14.2 |
| One end 15 m or more below its surroundings | −14.9 / 11.2 | −2.0 / 9.2 | −22.7 / 14.5 | −5.2 / 13.3 |
| Wrongly open or closed at 1 W | 19.8% | 8.4% | 6.3% | 3.7% |

- **Cost:** a new path takes about 81 µs against 64 µs on Everon, and 65 against 56 µs on Kunar. Cached paths do not repeat it.
- **Checks:** 3,000 links gave no invalid powers. Reversing a link changed it by at most 0.28 dB. The panel path matched gameplay on 600 links.
- **Side effect:** average signal over random links drops by 5 to 8 dB, because many links cross hills. Ranges on open ground do not change.
- **Compare on Everon** at X, Z. Gully: 8190, 2203 to 8834, 2086, −100 dBm on Site and −121 on Three ridges. Ridge: 9998, 3107 to 8675, 4111, −105 and −122. Squelch closes at −113. Use **Source → Pin here** at one end, move to the other, then switch models.
- Both local and server calculations now start on Three ridges. A Workbench menu override affects only that process.

The [follow-up replay](#radio-realism-review) covers both spots. Listening and real vehicle crossings remain open.

#### Short hills

25 December 2026. A caller 592 m away behind a 41 m hill on Everon was silent. The ground wave was solved numerically along that profile and 263 other blocked paths of 150 m to 2.7 km on Everon and Kunar, at 46 MHz with 1.5 m antennas over average soil (permittivity 15, 0.005 S/m), tied to the same 3.25 km flat reference as the portable fit. The solver matches flat-ground theory to 0.1 dB. It is a two-dimensional calculation over dry, bare ground. Results in the deepest shadows vary by a few dB with solver settings, and paths that varied by more than 3 dB were left out.

**Cause** — Three ridges added ITU-R's flat 10 dB at every distance. That suits long links. Over short hills the ground wave keeps most of it. The [earlier simulation](#three-ridges) treated soil as a perfect mirror, which hides this.

**Change** — The extra is now 4 dB per km minus 4 dB, up to 10 dB, and the total added to the main edge cannot fall below zero. Links of 3.5 km and longer lose only the former 0.04 dB per km.

| Against the solved ground wave | Site | Three ridges before | Three ridges now |
| --- | ---: | ---: | ---: |
| Mean extra loss | -0.2 dB | +8.1 dB | +3.4 dB |
| RMS error | 7.1 dB | 11.0 dB | 6.7 dB |
| Silent, should be heard | 0 | 35 | 15 |
| Heard, should be silent | 26 | 2 | 5 |

| Received power before noise | Solved | Before | Now |
| --- | ---: | ---: | ---: |
| Reported hill, 592 m | -101 dBm | -107.8 dBm | -98.0 dBm |
| Gully, 658 m | -107 dBm | closed | -108.6 dBm |
| Mountain, 1.66 km | -105 dBm | closed | -113.6 dBm |

These rows leave out trees. With the map's woods loaded the reported hill gives -98.2 dBm, the gully -113.1 dBm and the mountain -114.7 dBm. Quiet countryside then adds up to 2.2 dB of margin. The hill is noisy but readable, and the gully and mountain are barely audible, close to squelch. The solved wave is stronger than both.

**Open** — The first live reading was about 8 dB below the replay of the reported hill. With the caller placed on the logged position, a second client now reads -96 dBm and quality 0.33, matching the replay. The earlier gap was probably position or stance, but was not reproduced. Kunar links over 1.5 km still lose about 6 dB too much. Woods, water and soil differences are not in the solver. No field measurement or listening test yet.

#### Steep ground

25 December 2026. The [short hill](#short-hills) check was repeated on 872 blocked paths, 434 of them short (under 1 km) and 438 long (1.5 to 3.5 km), on Everon and Kunar. The solver is the same method with a faster matrix build. It matches the earlier answers within about 2 dB.

**Cause** — No constant fitted both maps. Kunar needed about 4.5 dB less loss than Everon. The difference is the ground around each antenna. On flat ground the reflection cancels a ray that leaves along the surface. Where the horizon stands steeply above the slope at a player's feet, it no longer does. Ground slope explained more of the error than ridge height, number of ridges or ridge width.

**Change** — Three ridges now adds 4.5 dB per km (up to 3.5 km) minus 10.5 dB, minus a fifth of the reflection gain at both ends. That gain runs from -20 dB along the ground to 6 dB, using the average slope over the first 30 m.

| Against the solved ground wave | Before | Now |
| --- | ---: | ---: |
| RMS error | 7.7 dB | 6.8 dB |
| Mean error, Kunar 1.5 to 3.5 km | +5.2 dB | +1.4 dB |
| Mean error, Everon 1.5 to 3.5 km | -0.8 dB | -2.5 dB |
| Mean error, Kunar under 1 km | +4.6 dB | +1.5 dB |
| Silent, should be heard | 55 | 24 |
| Heard, should be silent | 23 | 50 |

Fitted on Everon alone, the term cut the Kunar bias from +5.0 to +1.1 dB. Fitted on Kunar alone, it left Everon at -2.0 dB (+0.6 before) with a slightly lower RMS. The game code matches the fitting script on 438 long paths, 0.01 dB apart on average and 1.8 dB at worst.

| Received power before noise and woods | Solved | Before | Now |
| --- | ---: | ---: | ---: |
| Reported hill, 592 m | -101 dBm | -98.0 dBm | -95.6 dBm |
| Gully, 658 m | -107 dBm | -108.6 dBm | -103.6 dBm |
| Mountain, 1.66 km | -105 dBm | -113.6 dBm | -105.8 dBm |

**Open** — Errors now lean slightly toward hearing calls that should be silent. Single paths still miss by about 7 dB. Paths over 3.5 km were not solved. No field measurement.

#### Ground wave

25 December 2026. The old distance curve was a line through ACRE2's range guide. It was compared with Norton's exact ground wave over flat average ground, for antennas from 0.38 to 100 m and 30 to 80 MHz.

| Loss over free space, 46 MHz, antennas left out | 500 m | 1.5 km | 3.25 km | 8 km |
| --- | ---: | ---: | ---: | ---: |
| Exact, both standing | 22.8 dB | 32.3 dB | 39.0 dB | 46.8 dB |
| Old curve | 26.6 dB | 33.7 dB | 38.8 dB | 44.6 dB |
| New formula | 22.4 dB | 31.9 dB | 38.7 dB | 46.5 dB |

The old curve met the exact answer at its 3.25 km anchor and drifted either side. It was up to 12 dB off for a prone player, because its height rule was meant for taller antennas.

Checked on the 872 solved paths of [Steep ground](#steep-ground), with the hill constants left alone:

| | Old curve | Ground wave |
| --- | ---: | ---: |
| RMS error | 6.8 dB | 6.0 dB |
| Mean error, Everon under 1 km / 1.5 to 3.5 km | +0.1 / -2.5 dB | -0.3 / -1.1 dB |
| Mean error, Kunar under 1 km / 1.5 to 3.5 km | +1.5 / +1.4 dB | +0.3 / +0.1 dB |
| Silent, should be heard | 24 | 21 |
| Heard, should be silent | 50 | 49 |

The solved level was tied to the old curve at 3.25 km, where the two formulas agree, so the tie favors neither. Height no longer makes up for a short whip: two aircraft lose about 20 dB against the old curve. There is still no field measurement.

#### Towns and rooms

25 December 2026. Real roof heights were traced on a 2 m grid around 160 outdoor points near buildings on Everon, and around 160 each on Mogadishu and Chernarus. Each roof was treated as a screen the wave can pass over or round (ITU-R P.526 finite-width screen) at 46 MHz, from eight directions.

| Everon town density | Before | Now | From the real roofs |
| --- | ---: | ---: | ---: |
| 0.02 to 0.10 | 2.9 dB | 0.7 dB | 0.8 dB |
| 0.10 to 0.25 | 4.0 dB | 1.0 dB | 1.0 dB |
| 0.25 to 0.50 | 4.5 dB | 1.3 dB | 1.3 dB |
| 0.50 to 0.80 | 5.6 dB | 1.8 dB | 1.9 dB |
| Over 0.80 | 6.6 dB | 2.3 dB | 2.7 dB |

The old model reached full rooftop loss after 30 m of town and counted houses all along the path. It now counts buildings within 100 m of each player and reaches the full loss five times more slowly. RMS error fell from 3.8 to 2.0 dB. Mogadishu and Chernarus averaged 1.1 and 1.3 dB from their roofs. Their model loss was not compared, because the density map does not load in that test.

A dense street of three or four storeys would lose more, around 10 dB at VHF. Reforger towns have wide gaps, and a 6.5 m wave bends round a house. The loss is an average and does not follow a single wall.

**Rooms** now cost 10 dB instead of 14 dB. Published losses vary widely:

- ITU-R P.2109 gives a median near 9.5 dB for traditional buildings, extrapolated down from 80 MHz.
- [NTIA 92-155](https://its.ntia.gov/publications/download/92-155.pdf) lists 2 to 5 dB for a brick wall at 30 MHz.
- It lists 5 dB just inside and 16 dB deep inside telephone exchanges at 70 MHz, and about 24 dB on the main floor of large New York buildings at 35 MHz.

One value cannot cover both a cottage and a concrete block. A size rule with 18 dB for large buildings was tried and replaced by the walls below.

#### Walls

25 December 2026. When the game says a player is indoors, 32 rays leave the antenna in all directions above the horizon. Each tracks the share of the wave that gets through every building surface and the share turned into heat. There is no list of buildings and no size rule.

`loss = 10 log10((through + soaked + floor) / (through (1 + floor)))`

This is a power balance. What a wall turns back stays inside and tries again, so only soaked up power is lost. `floor` is the 65% of a wave that average ground soaks up. It also applies outside, so with no walls the loss is zero.

| Surface, from the game's material | Loss per crossing at 46 MHz | Basis |
| --- | ---: | --- |
| Concrete, 0.2 m with steel bars | 16.9 dB turned back, 1.4 dB of the rest soaked up | Bar grid, 12 mm bars every 250 mm, plus P.2040 absorption. A [laboratory paper](https://www.mdpi.com/2076-3417/16/14/7291) search listing gave about 16 dB. |
| Brick, stone, tile, 0.3 m | 3.6 dB | P.2040. NTIA 92-155 lists 2 to 5 dB at 30 MHz. |
| Soil, 1 m | 2.1 dB | Average ground |
| Wood, glass, roof tiles | about 0 dB | P.2040 for wood. Glass and roof tiles are assumed clear. |
| Sheet metal | opaque | Capped at 40 dB |

The [P.2040 constants](https://www.mathworks.com/help/antenna/ref/buildingmaterialpermittivity.html) for brick and concrete are stated from 1 GHz up, so 46 MHz is an extrapolation. Thicknesses and bar spacing are typical values, not read from the model.

| Rooms sampled | Median | Middle 80% |
| --- | ---: | ---: |
| Everon, 112 | 4.7 dB | 0.9 to 19.0 dB |
| Mogadishu, 118 | 7.2 dB | 1.0 to 21.3 dB |

[ITU-R BS.2214](https://www.itu.int/dms_pub/itu-r/opb/rep/R-REP-BS.2214-5-2020-PDF-E.pdf) gives a mean of 8 dB for buildings at 47 to 68 MHz. That figure was not used to set anything. Wooden houses came out at 0 dB, brick village houses 2 to 10, barracks 6 to 8, municipal offices 25 and metal warehouses 30 to 36.

**Exact check** — The first version averaged the rays and ignored trapped power. A 3-D wave solution (FDTD, 0.25 m cells, 2 m of average soil, vertical wave at 40 and 52 MHz from the end and the side) of eight empty sample buildings showed it was too harsh. A plain sheet of this concrete came out at 16.3 dB against 16.9 to 17.4 in theory.

| 24 × 12 × 9 m unless noted | Exact | First version | Power balance |
| --- | ---: | ---: | ---: |
| Brick house, 10 × 8 × 6 m | 4.3 dB | 2.3 dB | 2.3 dB |
| Reinforced concrete, half windows | 2.4 dB | 9.0 dB | 5.9 dB |
| Reinforced concrete, big windows | 1.4 dB | 5.9 dB | 3.4 dB |
| Reinforced concrete, no windows | 11.0 dB | 22.0 dB | 18.0 dB |
| Plain concrete, half windows | 2.1 dB | 2.4 dB | 2.4 dB |
| Metal shed, 4 × 4 m door | 10.1 dB | 14.8 dB | 11.4 dB |
| Metal shed with windows | 12.4 dB | 11.5 dB | 8.1 dB |
| Reinforced concrete, half windows and inner walls | 4.7 dB | 14.5 dB | 11.0 dB |
| RMS error | | 6.2 dB | 4.0 dB |

Field measurements collected in [NTIA 92-155](https://its.ntia.gov/publications/download/92-155.pdf) agree with the lower figures. A steel-framed concrete office with windows lost 0 dB at 70 and 80 MHz, and the report's curve for windowed commercial buildings bottoms out at about 2 dB near 60 MHz (pages 30 and 41). Windowless telephone offices lost 15 dB at 35 MHz near the wall and 34 dB 14 m inside. Eleven large New York buildings averaged 24 dB with a spread of 14 dB against the street outside. None of these set a value here.

Within one building the exact level varied by 7 to 22 dB between good and bad spots, so stepping toward a window should matter. The 2 m cells show part of that.

**Cost** — Headless server on this PC.

| | Time |
| --- | ---: |
| New 2 m spot, first 8 rays, about 24 traces | 0.17 to 0.24 ms |
| Three later visits that finish the spot | about the same each, at most one per 25 ms |
| Finished spot | 0.0014 ms |
| Outdoors | nothing |

Results are shared by everyone in the same 2 m spot and kept for 30 s, so a destroyed wall is noticed. All 32 rays at once cost about 0.6 ms, which is why they are spread out.

**Limits** — With 8 of 32 rays the answer is off by 3 to 6 dB (RMS) for up to a second. Windows count only where a ray meets one. The direction of the other radio is ignored. Bunkers depend on how their model's materials are named. Vehicle roofs are still a flat 8 dB.

#### Vehicles

[GRAY_RadioCabin](../scripts/game/Radio/GRAY_RadioCabin.c) replaces the flat 8 dB. It sends 256 rays from the occupant's head, 64 per visit. Metal and armor stop a ray. Glass, canvas, plastic and open doors let it out. An unknown material counts as metal. Two things then give the loss:

- **Share of the view that is open.** It is treated as one round hole in a metal sheet with the same view. The static field behind such a hole has an exact answer. A metal body on the ground gathers three times the field, as a hemisphere does.
- **Rim of the opening against the wave.** An opening whose rim reaches one wavelength (6.5 m at 46 MHz) lets the signal straight in. Smaller ones cut it off quickly.

No number was fitted. Exact wave solves (0.15 m cells, 46 MHz, broadside and end-on, averaged over head positions) check it:

| Shape | Exact loss, dB | Model, dB | Old |
|---|---|---|---|
| Car, glass all round | 1.1 | 0.0 | 8 |
| Humvee, doors off | 2.7 | 0.4 | 8 |
| Truck cab | 3.3 | 1.7 | 8 |
| Open truck bed | 1.0 | 0.0 | 0 |
| Helicopter, side doors open | -3.0 | 0.8 | 8 |
| Van, windows in front only | 13.5 | 7.5 | 8 |
| BTR, two hatches open | 34.1 | 23.7 | 8 |
| BTR, one hatch open | 37.0 | 26.2 | 8 |
| BTR, four small slits | 43.3 | 41.4 | 8 |

The typical error is 5.7 dB, against 18.3 dB for the old value. The model is too kind to armor with an open hatch.

In the game, at 46 MHz, across all seats:

| Vehicle | Loss, dB |
|---|---|
| M151A2, M998, UAZ-469, UAZ-452, S105, S1203 | 0 |
| M923A1 and Ural truck cabs and beds | 0 to 4 |
| M1025 armored Humvee | 0 to 19 |
| UH-1H | 0 to 16 |
| Mi-8MT | 0 in the cockpit, 21 to 58 in the cabin |
| BTR-70 | 43 to 67 |
| BRDM-2, LAV-25 | 67 |

67 dB means no gap was found between 256 rays. It is a floor set by the ray count, not a measurement. Over water a PRC-68 pair then reaches 54 m, against 547 m at 45 dB and 1.9 km at 30 dB. No published measurement of a handheld inside a closed armored vehicle was found.

**Turned out and riding on top** — Turned-out crew count as outside. So does anyone whose head is above the hull, because the rays start at the real head position. A turned-out sender is reported within about 250 ms, instead of up to 2 s. Tested offline with real characters:

| Case | Loss, dB |
|---|---|
| BTR-70 and BRDM-2 commander, LAV-25 driver, gunner and commander, turned out | 0 |
| M1025 roof gunner | 0 |
| Head 0.8 m or 1.7 m above the roof of a BTR-70, BRDM-2, LAV-25, M1025 or M151A2, six spots each | 0 |
| Character standing on a BTR-70 without a seat | 0 |
| BTR-70 crew beside an open hatch | 67 falls to 49 |
| BRDM-2 crew beside an open hatch | 67 falls to 40 to 44 |

**What manuals say**

- [FM 7-7 (1985)](https://www.bits.de/NRANEU/others/amd-us-archive/FM7-7(85).pdf), sections D-6 and D-7, covers the M113. The squad's PRC-68 is issued for dismounted use. Mounted teams use the vehicle's GRC-160. Three people talk through the intercom and radios, and the rest of the squad listens on the radio's loudspeaker. The GRC-160 plans for 12 km in the vehicle and up to 8 km when carried as a PRC-77. The manual gives no figure for a handheld inside the hull.
- A [1979 APCO letter](https://www.ojp.gov/pdffiles1/Digitization/87012NCJRS.pdf) to police agencies says portables work worse inside a vehicle because the body shields them, and better when plugged into an outside antenna. It gives no figure.
- [General Electric figures](https://www.softwright.com/faq/engineering/Building%20and%20Body%20Loss%20Values.html), quoted second-hand, put a hip radio at 17 dB of loss outside and 25 dB in the driver's seat at 150 to 174 MHz. The difference suggests about 8 dB for a car at that frequency. A radio lying on the seat loses 36 dB, and one plugged into a roof antenna loses 2 dB.
- Nothing was found for the BTR-70, LAV-25, R-148 or R-107M. The official copies of two Marine Corps radio handbooks refused automated reading. A [public copy](https://qsl.net/k/kg5zsu/resources/USMC_Radio_Operator's_Handbook.pdf) of the Radio Operator's Handbook has no figure for handhelds in vehicles either.

So the direction and the free rack antenna are supported. The 0 dB for cars and jeeps may be too kind. The model covers the metal shell only, not a handheld antenna being detuned by metal close to it.

Rack endpoints ignore this loss, because their antenna is outside. Passenger access to racks stays off by default, so passengers in closed armor depend on their handhelds.

A new batch of 64 rays costs 0.25 to 0.74 ms. A seat needs four, at least 400 ms apart on a receiver. After that a lookup takes 1 to 2.4 microseconds. Answers last 30 seconds, so damage is noticed. Opening a door or hatch, or moving the head by 0.5 m, starts a new one. The server sends the sender's loss in spare bits of the existing report, so traffic does not grow. Not yet tested on a live call.

### Antennas and stance

**Historical model.** The [pair rule](#polarization-of-two-whips) supersedes the fixed horizontal loss below. Stance still sets the physical height. The following near-ground estimates document the previous implementation.

26 December 2026, Workbench 1.9.0.42. A flat 5 dB penalty for lying down is gone. The whip now stays upright in every stance and lying down only lowers it.

**What soldiers are taught**

- The [PRC-77 operator manual](https://www.cryptomuseum.com/radio/prc77/files/prc77_opr.pdf) (TM 11-5820-667-12, page 2-8, Figure 2-6) says the antenna should be vertical to the ground. When the operator or set is at an angle, adjust it back to vertical. The short whip has a spring base for this. The figure shows a prone man with an upright whip.
- The same page allows a horizontal whip only when an upright one would give the operator away. It then works best broadside.
- The Marine Corps [Radio Operator's Handbook](https://qsl.net/k/kg5zsu/resources/USMC_Radio_Operator's_Handbook.pdf) (MCRP 3-40.3B, pages 3-7, 3-8 and 4-6) says the body shapes the signal of short-whip sets. A backpack set works best to the front, a PRC-68 in a chest pocket best over the back. It gives no dB values, so facing is not modeled.

**ACRE2** ties the antenna to the soldier's spine. A key bends it by 50 degrees, and an optional setting keeps it near upright automatically. Our rule matches that automatic setting.

**Calculated** on flat average ground (permittivity 15, 0.005 S/m), per end, compared with an upright whip at the same height. Heights are 1.50, 1.05 and 0.38 m.

| MHz | Standing to crouched | Standing to prone, whip upright | Whip laid flat, pointing at the other radio |
| ---: | ---: | ---: | ---: |
| 30 | 0.1 dB | 0.2 dB | 12 dB more |
| 46 | 0.3 dB | 0.5 dB | 12 dB more |
| 76 | 0.6 dB | 1.2 dB | 12 dB more |

- The ground wave treats a low upright whip as if it stood about 4 m up at 46 MHz, so 1.1 m of real height hardly matters on open ground.
- A flat whip launches the ground wave weaker by sqrt(e - 1)/e. Two flat whips side by side lose 16 to 21 dB per end. At 40 dB per tenfold distance, 12 dB halves the range. The old 5 dB was too harsh for an upright whip and too kind for a flat one.
- The flat figures are formulas for a short whip over flat ground. They leave out the body and were not measured.

**In game**, offline on Everon with real characters. Eye heights were 1.60, 1.07 and 0.31 m standing, crouched and prone. Over 400 random paths of 200 to 2,000 m at 46 MHz:

| Lying down | Median | 90th percentile | Worst |
| --- | ---: | ---: | ---: |
| One player | 0.6 dB | 1.9 dB | 10.9 dB |
| Both players | 1.2 dB | 3.2 dB | 12.2 dB |

The large losses come from ground that blocks the lower whip. The prone heading left the network message, and the model, stance and vehicle loss still arrive intact. Compiled and run with and without debug tools. Not tested on a live call.

**Laying it flat is supported, with no player key.** A soldier may lay the whip down to stay hidden, at the cost of range. Each carried radio has an upright or flat state, upright by default. [How to switch it](RADIO-PROPAGATION.md#laying-the-antenna-flat).

- Tested offline with a real PRC-68 and PRC-77 at 800 m and 46 MHz: 12.1 dB less with either end flat, 24.2 dB with both. The state survived a change of antenna, and power and antenna codes stayed intact in 9,000 combinations. Not tested on a live call.
- One value applies in every direction. By calculation a flat whip is weaker still to its sides. The manual calls the sides the better direction, which suits open space more than two low antennas over soil.
- Nothing hides the player yet. Neither the model nor AI spotting changes.

**Facing is left out on purpose.** ACRE2 models each whip as [one plain vertical wire](https://raw.githubusercontent.com/IDI-Systems/acre2/master/extras/antennas/Thales_100cm_Whip.inp), so turning an upright one changes nothing. A rough offline wave calculation of a soldier with each set, at 46 MHz on a 10 cm grid, gave these differences between facing the other radio and facing away:

| Set | Front compared with back | Handbook |
| --- | ---: | --- |
| PRC-77 on the back | 3.7 dB better | Better to the front |
| PRC-68 held to the face | 4.8 dB worse | No clear answer |
| PRC-68 in a chest pocket | 9.7 dB better | Better over the back |

- The best direction flips with how the set is carried, and one of the two cases the handbook covers disagrees with it. A finer grid was not finished. Published patterns found so far are near 150 MHz.
- One fixed number would therefore be wrong for some sets, and a player sees no reason for a call fading as they look around.

### Two-player check of vehicles, stance and nearby radios

25 December 2026, Workbench 1.9.0.42, SliderDistance and one Peer Tool client. Two PRC-68s at 46 MHz, 253 m apart. The client did the talking through its real talk handler and crossed the network. The host read what it received. From the third trial on, the host also got a steady stand-in for the audio event, because the engine sends nothing while the microphone delivers no voice packets.

| Case | Body loss | Received |
|---|---:|---:|
| Standing, either player talking | 0 dB | −78.0 dBm |
| Lying down | 0 dB | −78.9 dBm |
| Lying down, antenna flat | 0 dB | −91.0 dBm |
| Standing, antenna raised mid-call | 0 dB | −90.1 to −78.0 dBm |
| BTR-70 commander, hatches shut | 67 dB | −145.6 dBm, silent |
| Same call after turning out | 0 dB | −78.6 dBm |
| Ducked back in, hatch left open | 9 dB | −87.6 dBm |
| Standing on the BTR-70 | 0 dB | −77.1 dBm |
| BTR-70 passenger | 67 dB | −145.0 dBm, silent |
| LAV-25 driver, own PRC-68 | 67 dB | −145.9 dBm, silent |
| LAV-25 driver, vehicle rack | 0 dB | −65.4 dBm |

**Fixed: a sealed hull leaked at the start of a call.** The first 64 rays were judged as if they were the whole look, so loss began at 49 dB and took about a second to reach 67. It now reads 67 dB from the first sample at 0.25 s.

**Fixed: ducking back in kept a stale answer.** The look was taken with the head still in the hatch and held for 30 seconds, giving 6 dB. A new answer is now checked again after 2 seconds. The kept value then matched a fresh look, 9 dB. The BTR hatch stays open after ducking and 24 of 256 rays escape through it.

**Nearby radio** — `RadioCrowding` on, a simulated weak call from 1,002 m at 0.85, and the host keyed 100 kHz away. At 4 m the call fell to 0.06. At 31 m it was 0.74. With the option off it stayed at 0.85.

**Audio gaps** — In some calls the engine's own receive event stopped while the talker still held the key and nobody moved. The mod did not drop those. A quiet microphone is the likely cause but was not proven. When events arrived they came at about 65 per second in both directions.

These figures use full hull loss, the current [default](RADIO-PROPAGATION.md#vehicle-loss-setting). Set `RealisticVehicleLoss` to false for a softer curve.

Not covered: a person speaking and listening, more than two players, two handhelds inside one vehicle, and a dedicated server.

### Call load

25 December 2026. Headless server on this PC, Everon, four callers at once at 0.4 to 2.5 km, 46 MHz, 2,000 control ticks of 25 ms per row, one link refreshed per tick. The two passes ran in opposite order, the second release at the same time as another test.

| Four callers | Time per 25 ms tick |
| --- | ---: |
| Standing still | 0.009 to 0.011 ms |
| Walking | 0.043 to 0.048 ms |
| Cars, 20 m/s | 0.052 to 0.060 ms |
| Aircraft, 70 m/s | 0.049 to 0.056 ms |
| Walking inside buildings | 0.049 to 0.058 ms |
| Walking, path only, no flutter, weather or noise | 0.027 to 0.032 ms |

No tick took more than 1 ms, the resolution of the clock. A completely new path took 0.03 ms at 300 m and 0.12 ms at 3 to 6 km. Trees did not load in this server run. Mountain bounces were off. Audio, networking and frame rate with real players were not measured.

### Radios side by side

A strong transmitter nearby can drown a weak call even on another channel. Each receiver holds it off by its filter close in and by its overload limit further out. The [ETSI EN 300 086-1](https://www.etsi.org/deliver/etsi_en/300001_300099/30008601/01.02.01_60/en_30008601v010201p.pdf) minimums are 70 dB on the next channel and 84 dB beyond 1 MHz, on a scale where a same-channel signal 8 dB weaker does equal harm. The filter slope is the PRC-77's: [32 kHz wide at 6 dB and 100 kHz at 60 dB](https://rigreference.com/rigs/5080-military-anprc-770).

Calculated quality of a PRC-68 call while a 2 W set talks over 1 MHz away in frequency:

| Distance to the other set | Call 3 dB over squelch | 10 dB over | 20 dB over |
| --- | ---: | ---: | ---: |
| 2 m | 0.00 | 0.09 | 0.43 |
| 5 m | 0.13 | 0.37 | 0.69 |
| 10 m | 0.34 | 0.57 | 0.90 |
| 20 m | 0.52 | 0.78 | 1.00 |
| 50 m | 0.67 | 1.00 | 1.00 |
| 100 m | 0.70 | 1.00 | 1.00 |

The ETSI limits describe modern land mobile sets. No figures for these military sets were found. A [1967 procurement decision](https://www.gao.gov/products/b-161031) says the PRC-77 was redesigned to resist this better than the PRC-25. Vehicle racks and your own second radio are not covered.

`RadioCrowding` is now on by default. See the [two-player check](#two-player-check-of-vehicles-stance-and-nearby-radios) for a 100 kHz offset. Setting the key to false skips this nearby scan. A populated-server comparison is still needed.

### Weather and lightning

Earth curvature, weather, lightning and background noise are on by default in Site and Three ridges. Each can be turned off under **GameCode → Radio propagation → Realism**. The Realism panel shows what each one is doing. All of it reads the game's own weather, so no map needs setup. The original Hybrid model stays flat.

| Effect | What it does | Basis |
| --- | --- | --- |
| Earth curvature | Raises the ground between two radios by 0.4 m at 5 km, 1.5 m at 10 km and 5.9 m at 20 km, plus the extra loss of a smooth round Earth. | [ITU-R P.526](https://www.itu.int/rec/R-REC-P.526/en) equations 14, 17b and 21 |
| Air | Bends signals further round the Earth on clear calm nights and in fog, and slightly less on hot afternoons. | The usual 4/3 factor is standard. The spread around it is a guess. |
| Wet ground and woods | Soaked soil helps low antennas a little. Wet leaves absorb up to a fifth more. | Ground formula from the [water model](RADIO-PROPAGATION.md#water). Both amounts are guesses. |
| Lightning | Crackles over the call as the game's own lightning flashes. While a storm is about, more strikes 8 to 60 km out are added, about one every ten seconds. | A Nagoya survey at 48 MHz measured about 70 dBµV/m at 50 km, falling with distance. The rate is a guess. |
| Rain static | Raises the noise by about 1 dB on foot and more in fast aircraft. | Known effect. Both amounts are guesses. |

FM ignores pulses well below the signal, so lightning spoils weak calls and leaves strong ones alone. A strike cannot open or close the squelch.

Clients read the game's weather and lightning. Added storm strikes use the shared server clock. The listener now applies refraction, wet terrain, local noise and crackle on both replicated and [predicted paths](RADIO-PROPAGATION.md#distant-listeners).

**Left out on purpose**

- **Rain, cloud and fog as signal loss.** They only absorb signals at far higher frequencies. At 46 MHz the loss is practically zero.
- **Solar bursts, meteor trails and sky skip.** Real at these frequencies ([ITU-R P.844](https://www.itu.int/rec/R-REC-P.844/en)) but too rare for a match.
- **Engines and power lines.** An unsuppressed car gave 29.5 dB of noise 3 m away at 47 MHz ([NTIA 80-54](https://its.ntia.gov/publications/details.aspx?pub=2095)). By our estimate that fades out within about 10 m, and in play it would seem like a fault.
- **Random interference.** It had no cause to model.

**Checks**

- On a smooth Earth between two 1.5 m antennas, curvature costs 0.19 dB at 5 km, 0.52 dB at 10 km and 1.56 dB at 20 km. P.526 gives 0.19, 0.52 and 1.40. Aircraft at 500 m lose nothing.
- On 300 random links of 0.5 to 10 km per map, curvature averaged 0.04 dB on Everon and 0.06 dB on Kunar, at most 0.7 dB. Swapping the two ends changed loss by under 0.002 dB.
- Setting rain and wetness on the server changed what the radio saw. A lightning strike spawned 3 km away was picked up at -48 dBm, as the formula predicts. That part ran on Everon only.
- With weather, lightning and background noise off, 600 links had no added effect. With them on, the parts add up to the total.
- One simulated storm hour gave 1,131 strokes in about 350 strikes, 8 to 60 km out.
- Open: the panel, the preview and the sound of it have not been checked in Workbench. Cost has not been timed.

**Try it:** set **Test sky** to Thunderstorm, or play **Signal lab → Preview input → Thunderstorm**. Test sky changes only what your own radio hears.

### Realism prototypes

Four effects on top of the terrain model, each with its own switch under **GameCode → Radio propagation → Realism**. The [current defaults](RADIO-PHYSICS.md#server-defaults-and-assists) enable full flutter, background noise and aircraft ground reflection. Mountain bounces remain experimental. All apply to analog and digital. With all four off, the earlier test found identical received level and quality on 150 links per map.

| Switch | What it does | Measured | Weak point |
| --- | --- | --- | --- |
| Signal flutter | A wave pattern fixed in the world. Moving crosses dips a few metres apart. Standing still holds the level. Open links ripple by a few dB. Links behind hills, woods and walls dip by 20 dB or more. | Typical level stays within 0.3 dB of the terrain model. Dips past 10 dB fill 6% of ground behind hills, against 7% in Rayleigh theory. Reversing a link changes it by 0.02 dB. Patterns 1 MHz apart are unrelated. | How fast a blocked path becomes choppy is a guess. |
| Mountain bounces | Finds slopes both antennas can see, up to 4 km from the nearer end, and adds their reflection ([P.1406-2 eq. 8](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1406-2-201507-I!!PDF-E.pdf)). Bare slopes return 20% and wooded slopes 5%. | Over 3 dB on 3 of 150 Everon links and 69 of 150 on Kunar. It opened 18 of 79 closed Kunar links at 1 W and none of 87 on Everon. Reversal agrees within 0.001 dB. | The return shares decide the result and come from no measurement at 46 MHz. Single links scatter by 10 to 15 dB against a finer search. |
| Aircraft ground bounce | Adds the wave reflected off water or flat ground below a clear path. | Matches exact two-path geometry over sea within 0.01 dB from 1.5 to 400 m. With both ends 80 m up, over 3 dB on 57 of 400 Everon pairs and 133 of 400 on Kunar. None lost the call. | Ground roughness uses 10 m or coarser terrain points. |
| Town radio noise | Raises squelch where towns are noisy and lowers it in the wild, from [ITU-R P.372-7](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.372-7-200102-S!!PDF-E.pdf) medians. | From 2.2 dB quieter to 6.4 dB noisier than ordinary countryside. | Which town density counts as which noise level is a guess, as is the 14 dB lost in a short whip. |

- **Compare alone:** set **Source → Pin here**, **Panel → Realism**, then walk or drive away. The panel shows the size of all four, even when off. Gold is the signal without them and green is with the switched-on ones. A blue line marks the strongest slope.
- **Flutter by speed:** 12 straight 10 s runs each at 46 MHz, with a typical level of −104 dBm, 9 dB above squelch. Behind cover (steady and scattered signal equal) the call fell silent 8.3% of the time walking at 1.5 m/s, 7.5% at 15 m/s and 8.1% at 65 m/s, with 0.2, 1.9 and 3.2 dropouts a second. Rayleigh theory gives 8.4%. An open path never dropped. Standing still never changed.
- **Hear flutter alone:** **Panel → Signal lab**, **Preview input → Driving behind a hill**, then **Play signal**.
- **Cost:** a bounce search takes 45 control ticks at about 0.4 ms each and repeats after 25 m of movement. Performance is a later slice.
- **Limits.** The listener models the effects on delivered calls, including predicted positions for distant senders. The server estimates anonymous interference with a cheaper path. It omits the instantaneous flutter and aircraft reflection. The Workbench selectors can override the host policy locally.

### Modded maps

Fourteen Workshop maps and Everon ran on a headless 1.9.0.42 server with no per-map setup. Every map loaded, and 1,000 random links per map gave no invalid powers. The sample column is engine density divided by counted density over the same land points.

| Map | Woods, map / counted | Town, map / counted | Counting used |
| --- | --- | --- | --- |
| Everon | 79 / 71 | 5.0 / 3.8 | No |
| Bad Orb | 334 / 290 | 2.8 / 5.9 | No |
| Belleau Wood | 239 / 207 | 7.4 / 8.9 | No |
| Bystrany | 131 / 121 | 2.2 / 1.4 | No |
| Kunar | 23 / 24 | 3.2 / 2.6 | No |
| Longmoor | 191 / 179 | 9.4 / 6.9 | No |
| Mogadishu | 21 / 27 | 13.9 / 14.0 | No |
| Ruha | 178 / 129 | 7.8 / 13.1 | No |
| Snake Island | 0 / 0 | 7.0 / 2.6 | No |
| Takistan | 0 / 0 | 2.0 / 1.1 | No |
| Zarichne | 181 / 201 | 27.4 / 19.8 | No |
| Chernarus | 0 / 38 | 6.0 / 3.5 | Woods |
| Al Hadra | 3.9 / 10.6 | 17.8 / 13.5 | Woods |
| Anizay | 0.4 / 2.2 | 25.1 / 13.9 | Woods |
| Arghandab | 0 / 1.4 | 0 / 1.3 | Woods and town |

- **Fit:** density against full-size trees within 25 m, from 9,758 points on Everon, Ruha, Zarichne and Mogadishu. The engine map starts near 20 trees and is almost full by 52. Town density is a looser fit to building footprint.
- **Chernarus:** 30 links of up to about 2.8 km went from 0 to 2.9 dB mean woods loss. A joining client matched the server's total power, woods and town exactly. 947 cells took between 4 and 11 seconds at 30 fps, because all 30 links started at once.
- **Everon:** 500 links gave the same total power, woods and town as the previous commit, at the same cost.
- **Destruction:** levelling about 20 to 35 buildings cut town loss from 6.0 to 0.3 dB on Longmoor, 3.9 to 1.7 on Kunar and 5.3 to 4.3 on Arghandab. The remainder comes from buildings elsewhere on the path.
- **Fixed:** the fallen-building grid folded negative coordinates into its first cell. Longmoor, Kunar and Arghandab extend below zero. A sweep of 1,444 positions now maps correctly.

Limits: sparse trees below the threshold add no loss, as on Everon. If part of a counted town falls before a cell there is first counted, its loss can drop too far. No listening test has run on a modded map, and only Chernarus was checked with a client.

### Water

Terrain height alone is the seabed, 120–148 m down in the Everon open sea test, so two handhelds at sea counted as standing on tall towers. Same 1 W, 46 MHz pair at 1.5 m over open sea:

| Distance | Seabed as ground | Now |
| --- | --- | --- |
| 500 m | −38 dBm | −69 dBm |
| 2 km | −52 dBm | −82 dBm |
| 4 km | −63 dBm | −88 dBm |
| 8 km | −76 dBm | −94 dBm |

Squelch is −113 dBm, so open sea links still work across the map. That is expected from theory: over flat sea, Norton's surface wave removes about 43 dB of the 4 km loss over land at 46 MHz, and fresh water about 13 dB.

**Against theory.** The effective-height formula was compared with our own calculation of Norton's space and surface waves (vertical antennas, textbook ground constants: land 15 and 0.005 S/m, fresh 80 and 0.01, sea 70 and 5) at 32, 46 and 76 MHz, 0.5–8 km, one end 1.5–100 m high. Mean error 0.5 dB over fresh water and 3.3 dB over sea, where it understates the gain. Mixed land and sea paths against Millington's method: mean 2.1 dB, worst 9.1 dB on 60 paths. This checks the formula, not real radios. No field measurements were found.

**In the engine**, on a headless server: both directions agreed within 0.00001 dB, and ground heights matched a separate water lookup at every point of 300 paths. A real client swimming at sea moved its antenna between −0.39 and +0.37 m of still water. That now changes a 2 km link by 1 dB. At 0.7 m down the same link closes. Boats have not been tested.

**Cost.** Links across the whole map went from about 58 to 70 µs, mostly the inland water check at each point. Links entirely over sea take 17 µs.

### Single-pass Site model

25 December 2026, Everon, 46 MHz. Same 700 links for every column, 4,200 runs per timing. The previous version is commit `763deb1`. Live calls now walk the terrain once and skip the comparison models, which only the panels need. Woods and town density is read every 30 m, close to the size of its map cells.

| Segments | Previous path | Single pass | Mean / 95% / worst difference from 1,024 segments | Open or closed changed |
|---|---:|---:|---:|---:|
| 64 | 56 µs | 27 µs | 0.60 / 2.87 / 15.4 dB | 0.57% |
| 96 | 77 µs | 37 µs | 0.35 / 1.34 / 12.4 dB | 0.57% |
| 128 (default) | 95 µs | 42 µs | 0.25 / 0.99 / 10.5 dB | 0% |
| 256 | 149 µs | 56 µs | not in this run | not in this run |

The reference is the previous version at 1,024 segments. The previous version at 128 scored 0.23 / 0.95 / 10.5 dB, so accuracy is effectively unchanged. At 128 the two versions differ by 0.04 dB on average and 1.7 dB at worst. The whole link calculation, including power and ground terms, takes about 53 µs for Site and 46 µs for Hybrid. A link where nobody moves costs 0.7 µs.

**Kept 128 segments.** Going to 64 saves 15 µs but adds error and changes some links between open and closed.

**Rejected: rescan less often when far from squelch.** Raising the movement step from 2 to 4 m above a 10 dB margin saved about 25% of scans on foot and none at 20 m/s. Readings more than 1 dB off rose from 1.2% to 3.7% walking and from 3.1% to 6.8% running. The saving is a few microseconds per second.

### Site model and map-wide delivery

25 December 2026, Reforger 1.9.0.42, Everon, 46 MHz, 1 W, 1.5 m antennas. Headless server unless noted.

**Agreement with ITU.** An independent Python version of P.1812 terrain loss was tied to our model at one point, 3.25 km on flat ground. Bias is modeled minus ITU loss. Both use the Bullington method, so this shows agreement with a published method. It is not field validation.

| Links, bare terrain | Hybrid bias / open | Site bias / open | ITU open |
|---|---:|---:|---:|
| Random 1–2 km | +13.9 dB / 33% | −2.9 dB / 81% | 77% |
| Random 2–4 km | +18.9 dB / 8% | −3.2 dB / 62% | 49% |
| Random 4–9 km | +25.6 dB / 0% | −2.4 dB / 40% | 27% |
| Hilltops 4–9 km | +32.4 dB / 0% | −0.4 dB / 96% | 95% |
| Hilltops over 9 km | +37.2 dB / 0% | −0.5 dB / 92% | 89% |

**With woods and towns**, 700 random links:

| Distance | Hybrid open | Site, bare terrain | Site | Mean woods + town loss |
|---|---:|---:|---:|---:|
| Under 1 km | 94% | 98% | 94% | 3.1 dB |
| 1–2 km | 34% | 82% | 69% | 5.2 dB |
| 2–3 km | 13% | 63% | 45% | 6.8 dB |
| 3–5 km | 1% | 54% | 27% | 9.7 dB |
| 5–9 km | 0% | 38% | 11% | 10.7 dB |

**Checks.** Script and Python agreed to 0.03 dB on average, 0.58 dB at worst. Reversed links differed by at most 0.004 dB. The panel matched gameplay in 4,200 cases, and in 900 more in Workbench Play. 128 segments matched 1,024 to 0.24 dB on average, 10.1 dB at worst, and changed open or closed on 0.1% of links.

**Cost of a completely new path**, before the [single-pass version](#single-pass-site-model)

| Segments | Hybrid | Site |
|---|---:|---:|
| 64 | 34 µs | 71 µs |
| 128 | 57 µs | 131 µs |
| 256 | 112 µs | 265 µs |

**Delivery cost.** 128 powered PRC-68s over 9 × 9 km, 16 of them sending a scripted message every frame at 30 fps.

| Range | Send, 64 channels | Send, one channel | Deliveries per send, one channel |
|---|---:|---:|---:|
| 1,300 m | 6 µs | 3 µs | 16 |
| 2,000 m | 7 µs | 10 µs | 34 |
| 10,000 m | 30 µs | 37 µs | 253 |
| 18,828 m | 30 µs | 40 µs | 254 |

The worst server frame stayed at 34 ms throughout. Send times come from a 1 ms clock and are approximate. Live voice traffic, bandwidth and connected players were not measured. The extra traffic is real only where many people share one channel across the map.

**Engine notes.** The native voice search grows its result list as needed (`1405cc660` in the server build). `RadioManagerEntity.GetTransceiversInRange` crashed the diagnostic server in all three script runs that called it, including at 200 m with no radio in range. No stock script calls it. Do not use it. `SetRange` during init on a radio spawned in play logs an unregistered RPC error, so it runs one frame later.

### Separation results on the research branch

In two-player Peer Tool checks using real inventory radios and silent scripted messages, the same path at 46 MHz produced +5.441 dB from PRC-68 to PRC-77 transmit power. A second matched pair using R-148 and R-107M transmitters produced +6.990 dB twice. At 3150 m the listener received a hardware report despite lacking the remote body. With a temporary 5 km TX limit the server supplied −136.543 dBm within 66–68 ms of that report in two queued trials. The field calculation closed squelch. These trials verify model inputs and the response to missing geometry. They do not test live voice at that distance.

At 3150 m three 100-path moving batches per detail setting cost a median 30, 60 and 110 µs per path for caps of 64, 128 and 256 respectively, excluding messaging and audio. Repeating the last pose 1,000 times after each batch produced zero additional terrain scans in all nine runs. At 32 MHz the idealized 1 W threshold to a 100 m antenna changed from 44.07 km to 17.99 km. Equal 1.5 m links are unchanged. A 108-case Workbench sweep over synthetic heights from 1.5 to 500 m including directly overhead paths had a maximum forward/reverse difference of 0.000027 dB. These are model checks. Actual moving aircraft, antenna patterns, radio horizon and transport still require validation.

A controlled 27-event Workbench test swept native Q from 0.070 to 0.960 with the same bank speech. Broadband variation without carrier was 11.002 dB in the original graph and 0.003 dB in the modeled graph. With carrier fixed at 0.48 it was 10.860 and 0.024 dB. The new graph was about 3.9 dB louder at high Q. Check peak headroom before release.

Exclude the original x=850 test site. Its ground was 32.4 m below sea level. On dry land at x=1850 and x=2850, z=5400, 1,001.97 m apart, the four 46 MHz calls used TX limits of 1300, 5000, 2000 and 1300 m. Native Q spanned 0.406–0.960. The pre-calibration receiver held Q at 0.777605 on all four fresh 0.8 s samples.

### Paired live microphone and Workbench output

On 24 December two PRC-68s on dry ground at x=1850 and x=1600, z=5400, 252.564 m apart, exchanged eight 46 MHz calls using Gameplay FM. Both dials were restored to 1300 m and checked after completion. The range readbacks below are from the host.

| TX limit (m) | RX limit (m) | Calls | Native Q | Modeled Q |
|---:|---:|---:|---:|---:|
| 260 | 1300 | 2 | 0.056382 | 0.541969 |
| 330 | 1300 | 2 | 0.414246 | 0.541969 |
| 1300 | 330 | 1 | 0.962255 | 0.541969 |
| 1300 | 1300 | 2 | 0.962255 | 0.541969 |
| 1300 | 5000 | 1 | 0.962255 | 0.541969 |

All 68 ready samples aged under 70 ms between 200 and 1200 ms after each key request had the same −81.1461 dBm, voice gain 1 and noise control 0.708031. Seven calls had matching microphone and received speech in the 1.2–3.3 kHz band, including both 260 m calls. The first call was too quiet for speech comparison. The input varied by call. The paired recordings establish live speech delivery near the cap and independent receiver controls. Identical codec input is still needed to bound residual native gain and filtering.

The strongest post-release sound fell in the 100–150 ms bin on all eight calls. The first sampled zero carrier after release occurred within 191 ms at roughly 100 ms sampling intervals. Received band level from 350–650 ms after release was below −72 dBFS on every call. Repeat with a weak **modeled** signal, moving endpoints and overlapping senders. A low native Q alone does not exercise those cases.

A scripted 46 MHz Workbench sweep used 1,301 distances on Everon. At 650 m the earlier curve gave 0.37 outdoors and 0.002 indoors. The new power model gave −56.6 dBm outdoors (0.90), 0.70 with one endpoint indoors and 0.61 with both indoors. At 1,299 m it still predicted 0.75 outdoors. Reforger's native delivery gain was already 0.00154 there. These are model outputs, not word recognition scores. The earlier motion test used one stationary terrain scan, six additional scans at 4 m/s and 27 additional scans at 65 m/s over 3.2 s of scripted movement.

Earlier release test with the previous quality curve. In a separate local Peer Tool test the client keyed an AN/PRC-68 for 1.2 seconds at 1,153 m. Workbench logged the release message and last native receive callback in the same frame at 53,720.7 ms. FM quality was 0.131. The first observed zero on the noise control was 110 ms later. The display fade and hardware output latency were not timed.

Four paired Workbench playbacks used a stock phrase and a deliberately lingering noise generator. Reopening noise after the phrase gave about −68 dBFS in the 1.5–3.2 kHz band from 2.47 to 2.80 seconds after onset. Keeping noise muted lowered that band by 8.2–10.7 dB, near ambient. This comparison isolates the drain period from microphone and network timing.

### Voice processing comparison

**Signal lab → Mic compression** offers Off, Half and Full wet mix on the voice branch before the radio masking stage. This approximates transmitter processing locally. It never accesses the sender's microphone. The existing hard clipper provides limiting and saturation. **Degradation → Adaptive** changes the speech and noise curves and switches the digital loss model to 50 ms blocks with partial concealment. **FM squelch noise** adds a brief attack and noise tail to the existing carrier while the event is alive. It cannot extend a terminated VON stream. **CSV contents → Signal lab** now saves the extended summary to `RadioTreatment.csv` to keep older exports readable.

A controlled stereo Workbench capture compared 21 substitutions of the same stock phrase inside copies of the full graph. Mild compression (−26 dB threshold, 2.5 ratio, 6 ms attack, 90 ms release) reduced normal speech by 1.91 dB. Heavy compression (−32 dB, 5 ratio, 3/65 ms) reduced it by 6.88 dB. Mixed direct and radio channel balance shifted by 1.05 and 4.17 dB respectively. Direct-only RMS differences stayed under 0.02 dB, and muted runs stayed near ambience. Keep compression off for now. Use Half for further live comparisons.

Three more Workbench runs compared 36 treatments using the same phrase. Each ran original and adaptive FM and digital at all three mic mixes. The fast FM trial improved weak RMS by 1.60 dB but made 233 writes per uncompressed take. Refreshing the fluctuation at 10 Hz reduced that to 80. The weak FM STOI change ranged from +.026 in the first run to −.025 in the slower run. Background levels varied. Treat clarity as unresolved. With compression off, weak digital lost 550 ms instead of 800 ms and improved STOI from .697 to .808 in the first run and .696 to .787 in the second. Two programmed fades held the FM gate closed for 350 ms and digital for 400 ms in both versions. Adaptive digital reduced additional impaired time from 300 to 175 ms. Partial concealment counts as impaired time. These are scripted input tests and do not measure codec performance or real word accuracy.

Six paired Workbench recordings isolated the FM squelch setting during the same two fades. Relative to edges off, median level rose by 2.11 dB over 1.225–1.325 s and 2.33 dB over 1.650–1.725 s. Five pairs out of six increased at each edge. In the 1.9–3.6 kHz band the median differences were +3.60 and +2.98 dB. This measures gate transitions within a continuing call. It does not test a PTT release.

### Field replay on Everon

A replay used 80 receiver locations across the same 1,106 m east-west transect, three frequencies and five conditions. Native Q was fixed at 0.96 to isolate the additional model. These are controlled inputs, including simulated posture and cover. A Q threshold of 0.30 is only a reporting threshold. It does not represent word recognition.

| Locations at or above Q 0.30 | Standing | Prone TX | Room | Vehicle roof | Extended RX |
|---|---:|---:|---:|---:|---:|
| 38 MHz | 58 | 43 | 31 | 39 | 75 |
| 46 MHz | 49 | 39 | 31 | 35 | 61 |
| 54 MHz | 44 | 36 | 31 | 33 | 53 |

The sweep took 17 ms including 1,200 CSV rows and 80 new terrain profiles. A thousand stationary evaluations took 1–2 ms with one terrain profile. Timings are whole milliseconds on the test machine. The first extended preset with a 6 dB quieter floor passed all 80 locations at 46 MHz. Reducing that advantage to 2 dB (−112 dBm floor, −106 dBm sensitivity) kept 61 above threshold. The table shows the revised run.

A local Peer Tool handheld at 46 MHz and 252.6 m provided the receiving dial and native delivery check. Scripted observations then drove the gameplay handler with the diagnostic panel off. For a Q 0.962 call, equal estimated levels produced Q 0.154 and a 15 dB lead retained Q 0.962. A missing body and overflow beyond four active links each restored original controls. Original HP 1200 Hz, speech, clip and noise at unity, and mic mix zero returned after ending. All recorded parameter writes succeeded. A second trial alternated which signal was stronger. Across 45 observations, the distant peer's stored mix fell from 100 to 50 with a 6 dB disadvantage and to zero at 15 dB, then recovered to 100. Direct-audible and muted control inputs remained at 137 and zero. The first uncalibrated synthetic competitor had no threshold and was excluded. The repeated trial initialized both paths before switching the lead. These are control checks. Additional senders and received strengths were injected. Live two-microphone listening, actual release sound after carrier loss, physical stance transitions, distant replication and full audio thread cost remain open.

### Four-way tone comparison

**Sound** selects the preset for **Play preview**. Toggle **Compare all** to hear Stock EQ, Lab, Field FM and Patrol, about 2.75 seconds apart. The sequence copies the chosen rule, gains, phrase and predicted quality once. **Last preview** names the take. **Selected** is the single-preview setting. Another preview, a panel change or switching source cancels the sequence.

To compare a real caller, choose **Last receive**, **Receiver lab** and release **Hold path**. Use a normal handheld on a private channel. **Live filter → Match sound** applies only the selected EQ on this listener's shared radio effects path. **Cycle calls** starts on Stock EQ. Transmit the same short sentence four times with two seconds between transmissions. The panel shows **On air** while receiving, then **Next**. A call needs at least 300 ms of eligible callbacks and a 1 s gap to count. Short taps repeat the preset. Longer interruptions can split a call. Overlapping callers share the filter and count together. After four calls, or when leaving the panel, holding or switching source, the original EQ returns. **Start** is the filter at the selected receive observation. The diagnostic writes numeric `ToneCall` markers during this cycle. Recording requires an external local recorder.

| Order | Preset | HP / LP in Hz | HP / LP Q | AI trim | Purpose |
|---|---|---|---|---|---|
| 1 | Stock EQ | 1200 / 3600 | 2 / 1.8 | 0.192 | Original live passband |
| 2 | Lab | 750 / 4000 | 0.97 / 2 | 0.224 | ACRE-inspired band |
| 3 | Field FM | 350 / 3200 | 0.75 / 0.8 | 0.213 | More low speech energy |
| 4 | Patrol | 500 / 3350 | 0.95 / 1.2 | 0.196 | Intermediate emphasis |

Only the existing high-pass and low-pass controls change on live speech. A live Stock EQ call and a Stock EQ preview still have different sources, noise, gain and clipping. Native per-stream quality, channel selection, eligibility and direct speech processing remain with the game and existing mixer. The lab's fade, rival, mask and terrain results drive the AI preview only. The scripts do not create per-speaker filter chains. The manual recording helper lives outside the addon.

### Tone measurements

A local Everon Play run captured 24 AI events through the Workbench output with the same gain, two stock phrases, four filters and three quality inputs. Clear levels spanned 0.59 dB per phrase. Mean short-time objective intelligibility (STOI) against the corresponding clean phrase is exploratory. The two phrases have different delivery and the weakest events are close to ambient noise.

| Tone | Clear Q 1 | Q 0.30 | Q 0.10 | Clear energy from 300 to 750 Hz, move / cover |
|---|---:|---:|---:|---:|
| Stock EQ | .817 | .708 | .508 | 6% / 2% |
| Lab | .876 | .762 | .508 | 39% / 15% |
| Field FM | .943 | .806 | .512 | 69% / 38% |
| Patrol | .919 | .758 | .567 | 65% / 33% |

The [Utah VHF Society analog FM comparison](https://utahvhfs.org/dstar_codec_behavior.html) has more low-frequency voice energy than Stock EQ. [25th Infantry Division recordings](https://www.25thida.org/audio/) also include field noise and recording artifacts. Different microphones, words and playback hardware preclude a single target curve. Start with Patrol for a balance of voice body and consonant detail. Try Field FM first when intelligibility is the priority. Keep the original live EQ until caller tests justify a change.

To reproduce the earlier lab comparison, use Auto frequency, Hybrid with 128 cached intervals, 1.5 m handhelds, 1 W, flat antenna response and the 86 dB graded fade under the native ceiling. Gameplay FM uses the [power model](RADIO-PROPAGATION.md#distance) independently of that ceiling. Use Solo without a competitor. For a paired preview compare Capture over a 0–12 dB advantage against Both voices. Keep additional losses and ground reflection off for this control. Only change one setting at a time. In embedded Play 400 direct filter assignments took 1 ms total with no failed writes. This measures control updates at millisecond timer resolution. It excludes audio processing and network cost. The 4 Hz panel skips writes for unchanged settings.

### Signal lab measurements on Everon

The diagnostic starts with **Patrol and Analog FM**, with live effects off. Keep this combination as a listening baseline. Compare Modern for clarity and Classic for a constrained speaker. The presets need more listeners and microphones before becoming equipment defaults.

A Workbench output capture used the same stock voice phrase across 24 cases, with one common listening gain. Every case logged 85 observations from 0 to 2,100 ms with 25 ms spacing. The audio recorder reported zero discontinuities. Scores below are STOI on one short utterance. They measure similarity to the input under these test conditions. They cannot establish realism.

| Input | Classic | Patrol | Modern | Observed behavior |
|---|---:|---:|---:|---|
| Clear FM | .878 | .896 | .922 | RMS spread 0.14 dB |
| Clear digital | .886 | .886 | .925 | No erased blocks |
| Weak FM | .746 | .774 | .791 | Mean level 13.0 dB below clear FM |
| Weak digital | .716 | .722 | .731 | 10 gaps totaling 800 ms |
| Two dips FM | .611 | .622 | .649 | One closure lasting 350 ms, then recovery |
| Two dips digital | .685 | .656 | .734 | 400 ms closed plus 300 ms across four gaps |
| Fringe, either mode | — | — | — | No sample launched, only ambience recorded |

The earlier ACRE-inspired Lab EQ scored .882 clear and .798 weak on the same phrase in another session. That reference approximates the ACRE2 band within Reforger. It is distinct from actual ACRE2 output. At full signal, Patrol had 64.3% of measured 90–8,000 Hz energy in the 300–750 Hz band against 39.0% for Lab. This moves voice body toward the analog listening references. Words, speakers and microphones matter. The earlier real caller retained more upper detail through Patrol than Field FM. Modern had the highest clear score here, which alone does not identify the most authentic handheld.

A separate set of 22 recordings substituted a fixed voice source at the input of copies of the original and revised VON graphs. With modulation at unity, changes in whole-phrase RMS were below 0.04 dB for clear, weak, direct, nearby combined, unmarked, spectator-marker and foreign-language cases. Muted runs stayed near −74 dBFS ambience. Changing hiss from zero to ×3 raised a deliberately quiet weak case by 12.81 dB. Full clip mix changed level by 0.17 dB. Closing the radio branch changed direct-only output by 0.013 dB. These are graph controls. Real voice transport beyond replication, transitions to spectator and simultaneous independent microphone streams still need a new end-to-end check.

With Workbench and one local Peer Tool client on the AN/PRC-68, the native delivery check measured Q 0.9623 at 46 MHz and 252.6 m. Timed synthetic observations used the real receiving dial without keying a microphone. The automatic profile selected Patrol. At Q 0.30, live controls read 0.462 speech, 1.394 hiss and 0.97 clip mix. During a 16-call stress test they returned to 1, 1 and 1. The original caller recovered after the other 15 stopped. Two digital callers also triggered bypass. Hold restored the original 1,200 Hz high pass and unity controls during the Modern test. The panel retains the last envelope after disarm.

* The 24-case run recorded 665 successful parameter writes, 4,123 skipped changes, zero failures and zero missed control ticks. EQ writes and restores count toward writes. Repeated values and small ramp changes are suppressed. Idle controls do not require new writes.
* The listener's observed frame interval averaged 2.98 ms with 4 ms p95 in the solo run. The peer session averaged 7.21 ms with 9 ms p95 at the second CSV save. These are different workloads. The p95 histogram saturates at 100 ms and maximum frame time is uncapped. Peak time in a single Signal lab update was 1 ms at whole-millisecond resolution. This excludes terrain, rendering, audio DSP and other engine work. No incremental FPS cost has been established.
* A separate script loop took 20 ms for 60,000 control steps. The gate sweep passed 96,960 checks. The hardware sweep passed all 320 combinations of four powers, four efficiencies, four sensitivities and five noise floors. Neither sweep predicts audio thread cost.

Next, compare lighter FM masking and a milder digital loss curve on the same words. Weak FM may be too quiet in combat. Dropping 800 ms from a 2.1 s digital example is deliberately severe. Test word recovery before adding more hardware profiles.

### Why these voices sound different

The [ACRE2 signal guide](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) distinguishes terrain, antenna response, collision and duplex settings. Its [debugging guide](https://acre2.idi-systems.com/wiki/frameworks/radio-signal-debugging) shows how to inspect incoming power and map coverage. [Speaker updates](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/updateSpeakingData.h) pass quality to a per-channel radio effect. The [filter](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterRadio.cpp) boosts speech, optionally mixes pink and white noise, adds [modulation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/AcreDsp.h), [repeats samples](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/AcreDsp.cpp) and limits the band to about 750–4,000 Hz. At 48 kHz the hold spans 5 samples at full quality, 7 at 0.25 and 20 at 0.10. Zero quality clears the samples. This explains the rough, progressively less detailed weak signal one would expect from that code.

Reforger's existing listening test keeps its original 1,200–3,600 Hz graph for comparison. Our new preview references two stock English calls. It uses the wider band, a gentler clipper, native quality-driven bit crushing, pink noise and separate speech gains before the noise mix. It approximates the effect without ACRE's sample hold or modulation. The event skips playback at closure. It never writes live voice quality, speaker markers, native mute or the shared stereo bus. This does not establish per-stream DSP access in live multiplayer.

## Measurements

Embedded Play on Everon in GraySliderIntegration with VoiceVolumeSliderDev, no GC or ACE dependencies. Two powered stock AN/PRC-68s exchanged ScriptedRadioMessage instances. Each row tested 38, 46, 46.2 and 54 MHz. A separate 54 MHz transmit / 38 MHz receive control never delivered. Quality was read from OnDelivery, not captured voice.

| Separation | Native Q at all four settings |
| ---: | ---: |
| 100 m | 0.994083 |
| 650 m | 0.750000 |
| 1,000 m | 0.408284 |
| 1,250 m | 0.075444 |
| 1,300 m | 0, delivered |
| 1,350 m | No delivery |

At x = 1600 and 2600, z = 5400, both antennas at y = 96.1875 m, the selected ridge rose 17.80 m above the ray. The endpoints were 82.06 and 3.00 m above ground. Raising both by 247 m cleared the ridge. Two low, two high and two more low trials all returned Q = 0.408284 at every matched frequency. An earlier altitude sweep with uncertain ground clearance was excluded.

| MHz | Clear loss in dB | Ridge loss including free space in dB |
| ---: | ---: | ---: |
| 38 | 64.04 | 75.16 |
| 46 | 65.70 | 77.28 |
| 46.2 | 65.74 | 77.33 |
| 54 | 67.10 | 79.09 |

The loss columns are Enforce model outputs at the test coordinates. Moving one channel changed the prediction by about 0.05 dB on the obstructed path. Moving above the ridge recovered 11.58 dB at 46 MHz. Large channel-to-channel penalties would misrepresent this model.

## Comparing models

[ACRE2's C++ implementation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Arma/signal/models/los_simple.cpp) combines free-space attenuation, antenna gains, internal losses and terrain diffraction. Its [default multipath mode](https://acre2.idi-systems.com/wiki/user/radio-signal-loss) also considers reflected paths and combines their amplitudes by phase. ACRE2's debug tools are described in [Radio Signal Debugging](https://acre2.idi-systems.com/wiki/frameworks/radio-signal-debugging).

All five rows start with [ITU-R P.525](https://www.itu.int/rec/R-REC-P.525/en) free-space loss. Single edge adds the dominant [P.526](https://www.itu.int/rec/R-REC-P.526/en) knife edge selected by normalized obstruction. Hybrid borrows the idea of [independent terminal horizons](https://github.com/NTIA/itm/blob/master/src/FindHorizons.cpp) and [terrain spread](https://github.com/NTIA/itm/blob/master/src/ComputeDeltaH.cpp) from NTIA. It is a game approximation with no ITM dependency or claim of physical calibration.

* The first knife-edge loss ramps from zero to full weight as the maximum relief above the line connecting ground endpoints grows from 0 to 3 m. Taking profile-wide relief avoids a jump when two almost equal obstructions trade places.
* For each sample, consider the highest obstruction above the ray on each side. Separation is the smaller of those two heights minus the trough height, with negative heights clipped to zero. Use the largest separation along the link. This distinguishes separated hills from a continuous plateau. A single pass tracks the highest crest and the lowest point after it. Once a higher crest has been reached, none of the earlier troughs can produce a greater separation.
* The second contribution approximates two equal crests at one-quarter and three-quarters of the span. For separation H, horizontal span D and wavelength λ in metres, the equivalent knife parameter is H × √(16 / (3 D λ)). Half the knife loss is capped at 8 dB and ramped from zero to full over 1–5 m of separation. The marker shows a sampled crest on the other side of the selected valley. The terminal horizons remain available for inspection and the Bullington comparison.

**Alternative terrain calculations.** The [Deygout comparison](https://www.xirio-online.com/web/help/en/deygout.htm) adds at most one positive obstruction on each side of the principal edge, with no recursive search beyond that. The [Bullington comparison](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=31) intersects the two terminal horizons for a blocked ray, uses the dominant normalized obstruction otherwise, then applies the §4.5.1 correction. It assumes a planar path and omits the delta-Bullington smooth-earth calculation. Both are bounded comparisons.

**Controlled tests.** Enforce in embedded Play, 2 km at 46 MHz, both antennas 1.5 m above level ground, 128 intervals. The isolated test fixture supplied a flat profile, a triangular crest 30 m above the ray at 500 m, two such crests at 500 and 1,500 m, or a plateau joining them. These are extra terrain losses in dB.

| Profile | Single edge | Hybrid | Deygout | Bullington |
| --- | ---: | ---: | ---: | ---: |
| Flat | 5.71 | 0.00 | 5.71 | 11.88 |
| Single ridge | 12.98 | 12.98 | 12.98 | 21.86 |
| Two ridges | 12.98 | 18.54 | 24.11 | 26.14 |
| Plateau | 12.98 | 12.98 | 24.00 | 26.01 |

Hybrid distinguishes the separated crests from a broad plateau by 5.57 dB before rounding. Single edge misses the second ridge. The two new alternatives differ by less than 0.15 dB between those cases and both penalize the flat low-antenna link. That makes them useful stress tests. Keep Hybrid as the current gameplay candidate.

**Earlier Everon sampling experiment (commit `bd1a201`).** The same five-model evaluator ran at 46 MHz on four lines running east from the indicated X and Z. Each terminal uses terrain plus 1.5 m. All four terrain columns are extra losses in dB at 128 intervals. Timings cover 250 full evaluations per batch including native terrain reads, sorting, geometry, tuning and the receiver calculation.

| Start X, Z | Length | Single | Hybrid | Deygout | Bullington | Batch ms, 64 / 128 / 256 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1600, 5400 | 5 km | 20.18 | 26.00 | 31.81 | 36.02 | 10 / 19 / 39 |
| 4000, 8400 | 5 km | 19.05 | 24.01 | 50.19 | 38.63 | 10 / 18 / 42 |
| 4500, 6000 | 2 km | 11.20 | 11.20 | 24.20 | 19.83 | 8 / 15 / 22 |
| 5900, 4600 | 3.5 km | 22.70 | 29.90 | 45.44 | 34.44 | 8 / 16 / 33 |

Keep 128 as the starting cap. Hybrid changed by at most 0.46 dB when moving from 128 to 256 on these paths. Deygout changed by almost 10 dB going from 64 to 128 on the last route. More samples do not guarantee truth. The 2 km path stops at 200 intervals even with a cap of 256.

On the first 5 km route, 20,000 cached retunes with receiver evaluation took 25 ms, 100 complete 181-channel sweeps took 26 ms and one 1 km half-width coverage grid took 34 ms in a tight test loop. The live grid splits that work over frames. The test batches are warm repeats measured with a millisecond clock on one Workbench machine. They do not measure rendering, export I/O, microphone processing or multiplayer fan-out.

### Earlier receiver and frequency checks (commit `bd1a201`)

* Held 5 km Everon ridge, 1.5 m offsets, 82 dB, 1 W, Hybrid. Margin at 32, 46, 46.2 and 68 MHz was −18.51, −23.23, −23.28 and −28.32 dB. Adjacent channels differed by 0.056 dB. The band spanned 9.81 dB. In a 1 km half-width grid centered on the same TX, the percentage at or above +3 dB was 100% for Free space, 91.0% for Single edge, 85.3% for Hybrid, 62.5% for Deygout and 53.5% for Bullington. This is a sensitivity comparison at one site, independent of native range and delivery.
* Same path, 102 dB, 25 W out and 1 W back, 54 MHz antenna match. Peak margin moved to 48.8 MHz. At 54 MHz the forward margin was +8.67 dB, the return −5.31 dB. Introducing a −55 dBm rival at RX took the forward margin to −14.33 dB. Removing it and keying the receiver preserved +8.67 dB potential but closed the gate.
* Flat 250 m fixture at 46 MHz. Strong reflection produced −10.45 dB at 1.5 m and −5.08 dB at 30 m. Raising TX from 1 to 25 W added 13.98 dB with zero return change. Raising the noise floor from −110 to −90 dBm cost 20 dB. A margin sequence of 2.9, 3, 0, −0.1, 1 and 4 dB returned closed, open, open, closed, closed and open. After 150 samples, the history retained the newest 120 in chronological order.

**Live controls.** On the 3.5 km pin path with a 102 dB budget, the 46 MHz margin was −4.4 dB with handheld offsets. Holding the link and raising both offsets to 30 m changed it to −0.4 dB. Retuning to 32 MHz gave +4.5 dB and simulated open squelch. The scan counter stayed at two. These readings used the actual body origins at the pin and destination, so the endpoint heights differed slightly from the synthetic offsets in the table. The fixture drove native menu values in Play. The rendered plot, compact, hidden, waiting and Off states were checked. See the live radio check below for the later peer measurements. Manual menu navigation remains unverified.

## Motion and load trials

These results supersede the earlier Hybrid estimates above. The baseline was `bd1a201`. The temporary test addon used the real path and receiver classes in embedded Play on Everon. Each route has 481 receiver positions one metre apart, with both antennas at sampled ground + 1.5 m, 46 MHz, 1 W, no additional conditions. Every route ran with 64, 128 and 256 interval caps for 11,544 evaluations per implementation. The physical receiver positions were calculated, without driving a character across the island.

For A–E, start with the stated eastward offset and vary receiver Z from −240 to +240 m relative to TX. For F–H, vary the eastward offset itself by −240 to +240 m. The first four routes use a 92 dB budget and the others 82 dB. Table values use the 128 cap. Start each route with fresh squelch.

| Route | TX X, Z | East offset | Earlier max step | Revised max step |
| --- | --- | ---: | ---: | ---: |
| A | 1600, 5400 | 5000 m | 1.47 | 0.01 |
| B | 4000, 8400 | 5000 m | 3.51 | 0.02 |
| C | 4500, 6000 | 2000 m | 3.20 | 0.29 |
| D | 5900, 4600 | 3500 m | 3.06 | 0.58 |
| E | 2200, 5400 | 1000 m | 1.53 | 1.05 |
| F | 3680, 7350 | 1200 m | 1.19 | 0.33 |
| G | 5890, 7100 | 1000 m | 3.83 | 0.21 |
| H | 6260, 4100 | 850 m | 1.51 | 1.15 |

At 128 intervals the earlier second-edge calculation produced seven steps above 3 dB and 23 above 1 dB in 3,840 adjacent pairs. The revised calculation produced zero above 3 dB and three above 1 dB. The 99th percentile fell from 0.588 to 0.346 dB. The largest 128 versus 256 discrepancy fell from 3.80 to 1.45 dB. The one-pass calculation matched a two-pass implementation on all exported Hybrid losses and gate decisions. It preserves the 5.57 dB twin-crest distinction without time filtering or movement lag.

The price is a change to some individual paths. Mean absolute difference was 0.82 dB, with 30 different gate states in 3,848 readings. On F the gate closed 20 m later, on G 10 m earlier. Both had one closure in each version. The earlier model’s discontinuities did not produce extra gate chatter in these particular runs. Deygout exceeded 3 dB on 122 steps. Single edge and Bullington had no steps above 1 dB but still miss the twin-crest distinction.

### Multiple senders

One virtual listener and up to 128 distinct transmitters. A golden-angle pattern distributed paths of roughly 0.5–4.7 km. Each moving batch shifted the listener 2 m and retuned all senders. The cached blocks held the listener fixed. Each run used 1,200 consecutive frame callbacks, two 100-frame blocks per condition in opposite orders. Excluded the first five and last frame per block to compare steady-state cost and the following interval. Times are measured with the millisecond system clock, so individual sub-millisecond results are quantized. Means below cover 188 frames per row.

| Paths updated that frame | Full profile mean | Full p95 | Full max | Without spread mean |
| --- | ---: | ---: | ---: | ---: |
| 4 | 0.23 ms | 1 ms | 1 ms | 0.20 ms |
| 16 | 1.03 ms | 1 ms | 2 ms | 0.81 ms |
| 64 | 4.14 ms | 5 ms | 5 ms | 3.17 ms |
| 128 | 8.22 ms | 9 ms | 10 ms | 6.43 ms |
| 128 cached | 0.22 ms | 1 ms | 1 ms | 0.22 ms |

Coverage now skips sorting terrain residuals when reflection is off. The profile retains the measurement. The active listener still tracks just one selected link. These tests isolate geometry and receiver cost and exclude audio routing, replication and UI. They are not a multiplayer capacity claim.

**Burst versus distributed refresh.** A separate 1,800-frame run used 20 cycles per strategy and link count. Each cycle refreshed every link once, either on one frame or as evenly as possible across 15 frames. The script recorded and the analysis checked each actual frame’s scan count. Both strategies skipped the optional terrain spread calculation. These are simulated update schedules. Fifteen frames is 250 ms only at 60 fps.

| Links | Scans per strategy | Peak jobs, burst / split | Peak ms, burst / split | Total ms, burst / split |
| ---: | ---: | ---: | ---: | ---: |
| 16 | 320 | 16 / 2 | 1 / 1 | 19 / 14 |
| 64 | 1,280 | 64 / 5 | 5 / 1 | 74 / 78 |
| 128 | 2,560 | 128 / 9 | 13 / 1 | 156 / 157 |

Favor a time-based refresh queue for any future multi-link listener. Prioritize a newly audible sender, distribute subsequent refreshes, and measure the age of the oldest queued geometry. Splitting work reduces peaks at the cost of stale samples. Current diagnostics do not add a per-player queue or scan all players.

### Receiver cover evidence

The stock FarmHouse_E_1L01, LAV-25 and open M151A2 were temporarily spawned in the isolated test world. The farmhouse was elevated to separate interior geometry from terrain. Three passes compared the native audio callback with a 14 m upward trace. The two perpendicular 25-point lines were sampled at 1.6 m above the house origin. The upper control line was at 10 m. Positions include repeated points and boundaries.

| Sample | Readings | Overhead hits | Nonzero native interior |
| --- | ---: | ---: | ---: |
| Two farmhouse lines | 150 | 87 | 75 |
| Above roof | 75 | 0 | 0 |
| LAV seats | 27 | 27 | 0 |
| 8 m beside seats | 27 | 0 | 0 |

All 279 callbacks returned. A roof and an acoustic room describe different things. Neither measures radio absorption. In Play the same held farmhouse path showed +1.40 dB with Auto RX and +15.40 dB with obstruction disabled. The M151A2 passenger seat received no cabin penalty, the LAV seat received 8 dB and dismount cleared it. An unavailable held receiver produced no snapshot row. Comparing the full grid with Auto RX and None changed zero cells, with 344 out of 624 virtual receivers reaching +3 dB in both cases. The local link's header did change, as intended.

### Live radio check on Everon

In an isolated local test, two clients carried matched radios. The receiver stayed at X 1600, Z 5400. The transmitter moved east. A silent control sent scripted messages. Then seven 850 ms microphone pulses used the same route and tuning. The transmitter reported successful release after every pulse. The server logged the stock offline backend identity error at join. Both local players spawned and completed the route. No audio was saved.

| Measured m | MHz | Radio range m | Scripted and live Q | Radio callbacks | Hybrid Q | Margin dB |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 101 | 46 | 1300 | 0.994 | 47 | 1.000 | +29.56 |
| 658 | 38 | 1300 | 0.744 | 49 | 0.480 | +8.64 |
| 658 | 54 | 1300 | 0.744 | 48 | 0.250 | +4.49 |
| 1003 | 46 | 1300 | 0.405 | 48 | 0.000 | −2.77 |
| 1254 | 46 | 1300 | 0.070 | 49 | No body | — |
| 1354 | 46 | 1300 | No delivery | 0 | — | — |
| 3100 | 46 | 5000 | 0.616 | 48 | No body | — |

The last row used an explicit test range override. All six delivered links matched scripted Q at the precision logged. The two frequencies on the same path differed by 4.15 dB in Hybrid but had identical native Q. These are default 82 dB predictions on one route. The closed prediction at 1 km is a reason to listen before enabling any additional gate. The lack of a sender body on this route is not a fixed distance cutoff.

The independent callback counter matched all 289 radio callbacks in the 24 exported rows. It also counted one direct callback, excluded from the table. The recorder paired 192 radio callbacks and kept 97 without geometry. For the four paired transmissions, first callback to first diagnostic tick took 18, 133, 184 and 51 ms respectively. These counts depend on frame cadence and disclose neither packet loss nor speech intelligibility. No extra terrain scans were needed in the interleaved synthetic test. That test also exercised a 120-row wrap and 18 links in one tick, of which 16 were retained.

### Repeat the check in Workbench

Use **World Editor → Game → Play Game Options → Server localhost**. Start Play, then launch one client with **Peer Tool** and leave the listener in Workbench. The diagnostic client here already defined `ENABLE_DIAG`. An explicitly added script define produced a source mismatch during the first connection attempt. The client joined with its default script settings. Keep validation on and match both addon lists. Check the actual player count before tuning radios.

With the same route at 54 MHz and 657.63 m, the Peer Tool sender keyed for 0.85 s. Workbench showed 54 eligible callbacks in four rows (16, 18, 17, 3). All four exported the same native Q of 0.744094 and Hybrid clarity of 0.249649 at +4.49 dB. The first row took 234 ms to reach the panel. Keep this delay separate from audio latency. The 4 Hz display is too slow to gate the start of a syllable. For a future listening test, measure a new speaker immediately and queue refreshes after that.

### Independent sound events

In a separate Workbench test two simultaneous local events used the same stock breath sample, the base VoN quality signal and independent output meters. Ten pairs ran with both markers at 100% except the last two mute controls. Each mean covers 42 meter samples. With both channels clear, both averaged 0.0375. At Q 0.25 one averaged 0.0596 and the other 0.0382. Swapping the weak input gave 0.0384 and 0.0594. Q 0 still averaged 0.0774. Setting either player gain to zero silenced just that output.

Quality changes the noise and filtering as well as level. Never use Q 0 as a mute, infer clarity from meter strength or multiply two distance fades blindly. This calibration graph establishes separate local event inputs only. It does not demonstrate a supported per-stream quality setter for live VoN. Keep native reception unchanged where the body is unavailable.

### Workbench listener with two simultaneous peers

Two local Peer Tool clients keyed at 54 MHz for 850 ms, with the listener in Workbench at X 1600, Z 5400 on Everon. Both reported release. Each contributed 48 eligible callbacks, with both present in four consecutive Reception windows. The ordinary profile followed the most recent caller and paired only 48 of the 96 callbacks. The Listening test captured both starts, with no queue drops. Neither the new panel nor the test samples affect remote listeners.

| Link | Path loss | Native Q | Raw A / B | Preview A / B | First wait | Ordinary tick |
| --- | ---: | ---: | --- | --- | ---: | ---: |
| 657.63 m | 77.51 dB | 0.744 | 0.250 / 0.805 | 0.250 / 0.744 | 4.08 ms | 213.02 ms |
| 101.09 m | 53.92 dB | 0.994 | 1 / 1 | 0.994 / 0.994 | 7.06 ms | 213.02 ms |

This earlier run grouped starts by sender and frequency with a 1.5 s gap. The receiver lab revision also checks the dial and splits starts after 150 ms. It does no terrain work in the voice callback. Processing is FIFO with one additional path per listener frame and at most 16 pending starts. Ticks still refresh the normal link independently. This bounds new work but a long queue can be slower than the next tick. A synthetic same-frame burst of 18 unresolved senders retained 16, reported two skipped and took about 60 ms to reach the last one. The next tick took only 10 ms in that burst. A separate 48-start sequence retained the last 32. These are single-machine script timings. The elapsed scan cost rounded below 1 ms for both real links. The first wait excludes network latency, sound startup and the frame on which the table repaints.

The local reference event produced peak readings of 0.0955, 0.1338, 0.1338 and 0.1509 for A, B, Native and Clear on the longer link. The meter remained active while `IsSoundPlayed` returned false, including after two seconds. Both sources are finite and the preview releases its handle at 2.5 s at the latest during normal updates. A separate held path with 8 dB cover gave +0.61 dB and silence for A, +10.61 dB and Q 0.589 for B. Early preference entry was rejected. Scripted preferences tested data flow only. There are no human listening scores yet.

### Budget replay and interference

On 16 eastward paths with 181 channels each, comparing both margins from one profile matched independent receiver evaluations in all 17,376 cases across six rival and duplex settings. In the 2,896 quiet cases, raising the budget opened 154 additional links. This checks consistency of the implementation. It does not calibrate receivers against physical radios.

Replay of the revised routes E–H used 1,924 measured Hybrid losses at 46 MHz with 128 as the interval cap. Distance was recovered from the free-space term. The direct handheld approximation excluded 150 positions beyond 1,300 m. Each remaining position made a fresh gate decision with the native quality ceiling.

| Budget | Closed | Open with lower quality | Unchanged at native ceiling |
| ---: | ---: | ---: | ---: |
| 82 | 382 | 340 | 1,052 |
| 84 | 280 | 85 | 1,409 |
| 86 | 168 | 70 | 1,536 |
| 92 | 0 | 0 | 1,774 |

These results depend on terrain and native range. At 92 dB this set loses all added terrain response. At 82 dB the response is concentrated near the range boundary. Keep both as listening controls. Next compare a gradual terrain penalty on otherwise usable links with an intermediate budget before selecting a default.

[ACRE2's signal interface](https://github.com/IDI-Systems/acre2/blob/master/docs/wiki/frameworks/custom-signal-processing.md) separates signal percentage from received power. Its [PRC-152 receiver](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_prc152/radio/fnc_handleMultipleTransmissions.sqf) ranks transmissions, reduces the strongest by competing signals and applies radio-specific squelch. A sensitivity experiment on the simultaneous pair illustrates why the choice of scale matters. With our normalized clarity as input, subtracting the weak signal leaves 0.750 at 82 dB and only 0.195 at 92 dB. Applying the existing 6 dB carrier advantage rule to the same 23.59 dB power gap leaves 0.977 in both cases. These are simplified offline comparisons, before the native ceiling. Neither rule takes control of live speech.

### Receiver lab measurements

The aim is useful terrain feedback before the native range limit, an understandable collision rule and weak speech that loses words. All results below are local experiments.

| Fresh setting | Closed | Open more than 0.05 below native Q | Largest adjacent change |
| --- | ---: | ---: | ---: |
| Previous 82 dB | 382 | 165 | 0.1685 |
| Gradual 82 dB | 252 | 950 | 0.0354 |
| Gradual 86 dB | 131 | 848 | 0.0355 |
| Gradual 92 dB | 48 | 196 | 0.0359 |

Same 1,774 in-range positions on E–H, with 1,770 adjacent one-metre steps. The middle column is a subset of open positions. The gradual 86 dB curve is a useful first listening test. It spreads the fade over more of the route, which can also make edge traffic harder to hear for longer. At 92 dB the earlier fresh gate changed no in-range samples. This replay uses a range approximation. It cannot measure how often players would miss calls.

Replaying the earlier 54 MHz near/far observations with a synthetic 90 ms overlap gave a 23.59 dB lead. The 86 dB near preview was 0.994 solo, 0.977 with the strict gate, 0.508 with quality subtraction and 0.994 with capture. Compare this to the held 46 MHz test link at 251 m. With a +6 dB synthetic lead the solo result was 1.000, the strict and subtraction rules closed and capture gave 0.500. Try capture first. Subtraction can punish a strong voice even at a very large power advantage. Compare both voices to assess how much information is lost when neither wins.

In Workbench, 48,960 receiver checks covered idle and keyed operation, all five rules, both speech settings, rival inputs and margin sweeps. The previous 17,376 A/B comparisons also passed. A controlled fixture used two real local dials and synthetic callbacks. It excluded mismatched frequency, other dial, missing body, settings, cover, terrain cap and a transmission inside a 1.17 s pause. No microphone was used for these tests.

| Measured start workload | Mean per link | Range of batch means |
| --- | ---: | ---: |
| 660 m, 66 segments | 32 µs | 28–33 µs |
| 2,600 m, 64 segments | 33 µs | 28–39 µs |
| 2,600 m, 128 segments | 57 µs | 50–61 µs |
| 2,600 m, 256 segments | 104 µs | 100–111 µs |

Seven batches of 180 uncached paths per row in embedded Play. Each iteration included ground positions, path sampling, analysis, tuning, trial comparison and one receiver decision. The timer resolves whole milliseconds per batch. No rendering, network, player lookup or audio cost is included. Retain 128 as the general cap pending a larger test. At one start per frame, a simultaneous batch of 16 needs roughly 250–267 ms for the last start at 60 Hz, or 500–533 ms at 30 Hz. This is a queue estimate. A single diagnostic start per frame is unsuitable for deciding whether to play the first syllable of a busy live channel.

### Speech measurements

Workbench rendered stock English AI phrases at Q 1.00, 0.75, 0.50, 0.25, 0.10, 0.02 and zero. Repeated 0.25, 0.75 and 1.00 served as controls. Windows [process loopback](https://learn.microsoft.com/en-us/windows/win32/api/audioclientactivationparams/ne-audioclientactivationparams-process_loopback_mode) captured Workbench output only. In-world ambience remains in the measurement. The 44.1 kHz stereo recordings reported no discontinuities. Aligning the mono mix against each stock PCM file with band-limited cross-correlation gave the following first-pass results.

| Quality | Previous phrase 1 | Lab phrase 1 | Lab phrase 2 |
| --- | ---: | ---: | ---: |
| 1.00 | 0.799 | 0.874 | 0.841 |
| 0.50 | 0.776 | 0.779 | 0.780 |
| 0.25 | 0.747 | 0.745 | 0.724 |
| 0.10 | 0.699 | 0.545 | 0.544 |
| 0 | 0.659 | Closed | Closed |

These are [STOI](https://github.com/mpariente/pystoi) scores against the unprocessed phrase. Short utterances, varying ambience and different talker levels limit them to exploratory comparisons. They do not report the percentage of words understood. Closed or poorly aligned events have no score. The earlier control used the raw native-quality preview, which remains audible at Q zero. Its A/B gates already skip playback on closure. The receiver lab closed both 0.02 and zero.

At full quality, the old and new first phrases measured −55.80 and −55.62 dBFS RMS. A second phrase initially measured −49.65 dBFS. A 0.47 input trim ahead of the clipper brought it to −55.38 dBFS. At Q 0.10 the first phrase went from −66.36 to −74.25 dBFS. The lower speech level and ambient noise both contribute to the drop in readability. Compare with Full level before deciding how much low-quality masking to keep.

For a human check, use unfamiliar short calls and have listeners write down call sign, grid and action before seeing the text. Randomize condition order. Compare intelligibility with preference. Capture the same link and swap the two speakers in a collision. Use the Peer Tool with Workbench as the receiver for live inputs. Playback is always a local reference phrase, so a human sender tests native delivery and the predictions only.

### Limits and next tests

The local link is tracked at up to 4 Hz. A one-metre horizontal movement or a segment limit change triggers a terrain scan. Height changes over 0.1 m rebuild geometry from cached terrain. Retuning reuses both. With a 39 m step at 5 km, narrow ridges can be missed. Conversely, a small dip in a broad slope can count as a second crest. On the earlier 5 km look-ahead example the revised model found an extra 3.3 dB shoulder. Profile markers are sampled locations, not a reconstructed wave path.

1. Collect listener choices on held clear, ridge and covered paths. Alternate which sample plays first. Separate clarity, willingness to accept a closure and ease of understanding the words.
2. Repeat with more closely matched senders and a real relay. Test power-based capture against both voices remaining audible. Verify separate live speaker control upstream of the shared bus before enabling effects. Preserve native reach and leave missing-body traffic alone.
3. Test material-specific differences, moving vehicles, windows and doors before changing any default. Auto RX ignores individual walls, vehicle materials, foliage and transmitter cover. It does not attempt to detect a rack’s external antenna. Keep reflection optional. Curvature, weather and lightning are now [active](#weather-and-lightning).
4. Repeat start latency and frame-time measurements at lower frame rates with more speakers. Check the age of the oldest queued link before setting a general work budget.

## PRC-343

Solo Workbench, GraySliderIntegration, SliderDistance. An external probe equipped the production [PRC-343](PRC343.md) and used panel commands and native radio components. Cycling 16 blocks by 16 positions yielded 256 distinct key and carrier pairs. The closed pack rejected block changes. The speaker matching path accepted a second set on the same pair and rejected a different block on the same carrier.

Projected clicks on the screw released the pack with the radio on or off. Native power stayed off during selector adjustment and reseating. Clicking the loose pack or the empty threaded insert returned the pack and restored the previous power state. A first-person recording covered release, two block changes, refitting and the return to the dials after stowing and re-equipping. The stock gadget grip detached during one live mesh reimport. A fresh Play start and subsequent re-equip restored the expected hand-to-prop transform. Check production grips in a fresh Play session after rebuilding the mesh.

A PRC-148 JEM and standard PRC-152 matched at 30, 32.025, 49, 155.125, 225, 450 and 512 MHz. A 25 kHz mismatch failed, as did cross-band PRR reception. This checks receiver selection. Multiplayer audio, sensitivity, terrain range and processing cost remain unmeasured.

Repeated volume turns stopped at off and full with mixer settings of 10, 40, 70 and 100 percent. Removing and refitting the stub changed the installed gain. Checked carry, inspection, top controls, side release, selector and refitting in first person. Additional gloves, third person and remote observers still need coverage.

## Motovola Talkalong FR50

The [FR50 operating guide](FR50.md) describes the controls and channel plan. The release check used a private Workbench project with only the base game, Slider and the test fixture. The fixture called production panel, VON and radio handlers. No helper ships with the radio.

**Panel and grip.** The stock AN/PRC-68 grip with a corrected thumb position left the display clear. Lowering the existing inspection offset 30 mm put the LCD centre within 5 pixels on each axis of the centre of a 790 × 632 review frame. Front and left projections selected all 528 sampled points on the visible key surfaces. MON and CHAN had 96 each, CALL 78, up 69, down 84 and PTT 105. Right view selected all 423 visible points and excluded the hidden PTT. The dial had a separate focus and rotation check. Front and rear distance checks covered six sets from 0.38 to 10.4 m. They show the silhouettes at those distances. The renderer did not report its active LOD.

**Operation.** The native dial returned the expected rounded carrier for every channel. Panel and wheel checks covered 14 to 1 and back, draft confirmation, automatic save after five seconds, invalid selections, power, monitor, CALL and stow / re-equip. The PTT test was still keyed at 59 seconds and had cut out by 62. The test drove the input handlers and sampled the native transmit state. Physical keyboard hold, microphone quality, other gloves and other FOVs remain unverified.

**Reach.** A second physical FR50 received a native CALL delivery at 3,218 m and none at 3,220 m. A receiver 30 m away on a different channel or powered down received none. Native delivery alone does not establish audible reception.

The terrain check used the live Everon surface and `GRAY_FieldLink.Evaluate` with matching 500 mW, channel 14 sets at 1.5 m outdoors. For each horizontal distance, seeds 50325 through 50334 contributed 100 paths each. The sample excluded endpoints below 2 m elevation, crossings with sampled water, incomplete paths and separations beyond the 3,219 m cap. Counts use positive link quality rounded to thousandths, without time fading or a speech source.

| Distance in metres | 250 | 500 | 800 | 1,000 | 1,200 | 1,600 | 2,000 | 2,400 | 3,000 | 3,200 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Open links per 1,000 | 999 | 927 | 752 | 619 | 496 | 343 | 275 | 207 | 139 | 132 |

At 3,200 m all 49 paths with clear terrain registered a signal. Only 42 of the 895 paths with terrain more than 10 m above the direct ray did. These are map-specific simulation results. A controlled comparison to the original hardware is still open.

**Call audio.** A dedicated server and two clients exercised sender, tuned receiver and off-channel bystander roles. A held sender and a held receiver could each emit a nearby alert. A tuned listener prioritised their own alert. A stowed receiver played privately. A powered-down receiver did not open, although its wearer could hear a nearby caller. A stale speaker request produced no relay. Disabling `RadioSpeakers` retained private calls and suppressed proximity at 1 m. Re-enabling it restored the nearby route.

| Dial | Nearby event started | No nearby event |
| --- | --- | --- |
| 1 | 1.1 m | 5 m |
| 5 | 4.9 m | 11 m |
| 10 | 3.9, 11.0 and 14.0 m | 17 m |

The CALL bank is 12 dB quieter than the initial mix. At normal volume the louder channel fell from 0.266 at 3.9 m to 0.052 at 11 m and 0.0038 at 14 m. The dominant channel reversed during a crossing. The background clients reported zero output volume. These checks cover delivery, live handles and gain variables only. Final listening with active output, intelligibility and simultaneous-caller load remain ungraded.
