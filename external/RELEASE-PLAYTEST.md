# Voice Volume Slider release playtest

Record results in the [51-case run sheet](Playtest/Playtest.csv). See [the two range guides](Playtest/README.md) for bench locations and the wider equipment checks. Rows 30–51 cover the release-specific scenarios. Duplicate a row when changing vehicles, listener roles or configuration.

Use this sheet with the exact build you intend to deploy. Record the map, host hardware, build, stack, player count, settings and UTC time for each run. Mark **pass**, **fail** or **not equipped** on each applicable line. Save the first failure time and what each person heard. Run sections 1–5 before inviting the full group. Use section 6 to make the release decision.

## 1. Prepare the server and establish a baseline

- [ ] Keep the previous working package, server configuration and matching client version available for rollback. Try the restore on a private instance.
- [ ] Check the package contents. Keep `external`, Git data, private helpers, source artwork, temporary test scenarios, profiles and logs out of the release. Keep the tone notices, required sets and gameplay resources. Use the project's matching resource database for a loose source test. Let Workbench build the resource index for the packaged addon.
- [ ] On a clean install without development files, join and spawn a stock M1025. Confirm the installed radio, station and G menu in a front seat. A successful script compile alone does not prove the vehicle overrides loaded. Stop if the station is missing.
- [ ] Check the addon ID on host and clients. Dev ends in **7915**, Workshop in **7914**. Never load both. Test Slider with Reforger alone first, then repeat on the actual deployment stack.
- [ ] On the same machine, map, frame cap and population, capture several minutes of a known-good mission for comparison. Record server FPS, CPU, memory, bandwidth and packet loss at idle, during speech and during vehicle movement.
- [ ] Back up the host's `VoiceSliderServer.json`. Confirm `RadioBenchmarkSeconds` is **10** for testing. An existing explicit zero prevents measurement. Review existing rack, intercom, external access, speaker, transmission and language policies. Restart after settings changes.
- [ ] Find `[VoiceSlider] server` in the session's `console.log`. Check the printed interval, acoustics, vehicle and speaker settings. Spawn living characters. After two full intervals check for this mission's rows in **RadioServerV8.csv**, **RadioClientsV4.csv** and **DirectVoiceV1.csv**. Check the session directory and host profile. Compare `session_utc` and player coverage. Verify direct acoustic passes when enabled.
- [ ] Use three people with headphones and open microphones only during a test call. A and B speak distinct numbers, C repeats what they heard. Swap roles. Have a fourth person join late if available. Start at safe playback levels and use quiet test speech for boosted volume.

## 2. Prove that routine speech works

- [ ] Start on foot with **T**. Walk past each direct range in both directions. Scroll through Whisper, Quiet, Low, Normal, Raised, Loud and Yell. Check the HUD, direction, walls, vehicle doors and normal speech after releasing the key.
- [ ] Use the Players control on one talker at **0, 50, 100, 200 and typed 500%**. Verify direct and radio, an unaffected second talker and recovery from zero without another radio call. Check invalid input, reconnect and saved identity on a real authenticated server. Keep the high-level check brief.
- [ ] Check Direct, Radio and Spectator masters independently at zero and normal. Change voice boost and return it to normal. Confirm native mute and unmute across direct, radio and death. A player level of zero cannot guarantee silence during conflicting distant calls. Use the game's mute control when someone must be blocked.
- [ ] On **G**, change a dial's own volume and cycle ears with **T** or the right shoulder button. Confirm both, left and right, mute, retune and restore. Check a second dial, another listener and a dropped or transferred set. A listener's private gain must never change the physical set.
- [ ] Use **Caps Lock** for selected PTT. Double-tap to cycle, assign and clear numbered PTT shortcuts and try overlapping holds. Check gamepad bindings, custom binds, switching feedback, call signs, ear indications and optional PTT tones. A knob, menu, volume change or boarding must never open a microphone.
- [ ] Use typed frequency entry, confirm, cancel, out-of-range values and Q/E cycling. Verify the other dial remains unchanged. On the deployment stack check that a single press produces one intended cue.
- [ ] Talk nearby on direct and radio together, then move beyond body replication. Check the start and end of each word, sustained voice, release in noise, rapid re-key, silence between phrases, retuning during a call and the return to direct-only speech.
- [ ] Have A and B call together on the same net and on different monitored dials. Try equal strength, a stronger caller, reverse the leader, adjacent channels and a different encryption key. Repeat nearby and with both bodies out of replication. Wrong-key speech must stay unintelligible.
- [ ] On C, try two distant voices at 50/50, 0/0, 0/100 and 50/125. Repeat with one visible body. Matching levels should hold. Different preferences on one unmarked return use the listener master until the overlap clears. Check recovery for the remaining caller, native mute and the `voice.shared-level` warning on C. Record any blocked voice that breaks through.
- [ ] Start a press, go unconscious, get up, die, respawn, disconnect while keyed, reconnect and change missions. Test direct toggle, assigned PTT, rack and intercom. Verify immediate release, no stuck recording and no ghost listener or dead microphone.

## 3. Exercise the vehicle fits

For every row in the release, start the vehicle empty. Check the driver or pilot, gunner, commander, additional eligible seats and one ordinary passenger. Change seats, leave, re-enter and hand over to a late joiner. Check the [equipment table](VOICE-ROUTING.md#base-game-equipment) and [crew controls](VEHICLE-INTERCOM.md) for the actual fit. A second dial on one set shares its transmitter. Two independent sets have separate transmitters.

| Done | Vehicle | Check in addition to the common steps |
| --- | --- | --- |
| [ ] | M998, M1025 unarmed and armed, M997 ambulance | Front passenger, medic where fitted, one versus two dials, correct physical rack, valid door openings and ambulance front-only access. |
| [ ] | M151A2, ASIP, VRC-64, VRC-103 and MX-12275 variants included in the package | Correct item, display, power, speaker, mount and front passenger access. A logical rack can lack a physical panel. |
| [ ] | LAV-25 | Driver, gunner, commander and rear station. C-2298 jacks, AM-1780 permissions and two dials. |
| [ ] | BTR-70 and BRDM-2 | R-124, intercom-only A-4 driver position, gunner radio and any separately authorized rack connection. |
| [ ] | Military UAZ-469 | Single eastern set, front passenger and ordinary cargo seat. |
| [ ] | M923A1 command and Ural-4320 command | Two real sets, both cab operators, simultaneous independent calls. |
| [ ] | UH-1H and Mi-8MT military variants | Pilot, gunners and center crew where fitted. Dual watch and intercom on the ground and in flight. |
| [ ] | Ordinary cargo trucks, civilian vehicles and a vehicle without a radio | No invented crew channel, phantom rack, passenger hookup or general armor-door phone. |
| [ ] | Vehicles from the deployment mod pack | Verify only the intended inherited, explicitly fitted or host-matched installations. Confirm stock-only operation without those addons. |

- [ ] Match CH 1–6 on the same vehicle, split the crew between channels, change the selector, disconnect and reconnect a passenger. Two vehicles on the same channel must stay isolated. Check the incoming channel label, manual disconnect and direct fallback.
- [ ] Carry a compatible headset in vehicles that do not supply one. On the BTR-70 repeat with and without the headset. Verify the equipped driver gets intercom only on A-4, the commander and gunner can change WORK to the radio, and a cargo passenger stays disconnected until actively plugged in.
- [ ] Check WORK, monitor, override, push-to-talk and live or VOX positions where fitted. Confirm **T** and **Caps Lock** routing, precedence and release. The driver should still have a local voice and an independent handheld. Monitor-only paths must never grant transmit authority.
- [ ] Check shared tuning, low/high power where fitted, panel level, selector and amplifier with both users watching. Confirm private headset ears and volume stay private. Empty the vehicle, return and check the shared state on the same net.
- [ ] Press together on the same transmitter, try a second dial, then another physical set and the intercom. Only one operator owns each transmitter. Verify release after switching, leaving, power loss, death and disconnect. Exercise full duplex separately if deployed.
- [ ] Remove supply or deplete the battery, restore power, repair, wreck, delete and replace the vehicle. Repeat during a call. Look for stale dials, held keys, duplicates, an orphan panel, hanging leads or a listener still hearing the old vehicle.
- [ ] Wreck a vehicle during PTT. After respawn first board a matching vehicle and key again, then try a captured vehicle with a removable radio on another network. Check that it refuses the mismatched installation and never silently converts the set to the new faction. Recheck an eligible vehicle.

## 4. Check physical racks, speakers and reception

- [ ] Hold **R** in a seat for private inspection and **F** at an eligible panel to lean in. Use the mouse, wheel and controller. Check camera movement, focus, cancel, zoom, switching panels, seat change, leaving range, passive observers and a late joiner. Close inspection without capturing voice.
- [ ] Try the Humvee's accessible doors and roof opening. Grab and return the receiver with **F**, try a competing user, close the opening, walk away, raise a weapon, reload, select a gadget, die and disconnect. A reachable physical knob can be public. It must never grant a private crew circuit by itself.
- [ ] With no headset connected, try the Humvee transmitter before and after grabbing the receiver. It should reject an unconnected key and admit the authorized handheld or speaker PTT path. Return it and verify release.
- [ ] Check J2, J802 RAD and J803 INT where fitted. From behind the LAV's open left rear door try INT ONLY, ALL and A, commander permission denied and granted, then close the door. Verify plug ownership, a second borrower, headset swap and return, a full inventory and the wrong device type.
- [ ] For every removable set, change a control with a second observer, remove the actual radio, carry it, hand it off, reinstall it and move it to another compatible mount. Confirm one item, retained tuning, correct panel and endpoints, and no audio on an empty mount. Try incompatible gear, a bag containing the set, an occupied bay, a full inventory and two simultaneous operators.
- [ ] On ASIP verify SQ ON and SQ OFF both ways, a stored frequency and power cycle. A no-tone sender should fail a tone-required receiver and pass an open receiver. Try RT-841 SQUELCH and ON, then Falcon tone, noise threshold, open monitor and AM versus FM where available. Check in a headset and at the public panel. Listen for actual speech and static.
- [ ] Test stock PRC-68, PRC-77, R-148, R-107M and RF-10 paths present in the mission, plus issued handhelds or deployed sets. Try a clear link, building, treeline, ridge, vehicle hull and open hatch, low coast and changing altitude. Move through a marginal path during one press. Confirm fade, breakup, squelch changes, antenna and power effects and recovery.
- [ ] Toggle a portable speaker with **G + L**. Change its public level with Ctrl + wheel, then the private headset. Try a listener without a radio, a listener on the same net, an opponent nearby, a muted dial, retuning, a second speaker, a dropped set, pickup, cargo and power loss. No unintended self-return or transmit permission.
- [ ] Check a rack speaker with the crew gone. Turn its physical level down and back up, change carrier and remove supply. Walk out of range, come back and turn around. Listen from inside and outside the hull. Check engines, movement, shots and explosions during held PTT including microphone silence. Release should end the relay.
- [ ] Park over 16 powered speaker vehicles away from everybody. Approach a later vehicle and start a portable. Check recovery as people move away and return. Try more than 16 audible sources and, at population, over 24 nearby listeners. Saturation can delay public pickup. Private headset and ordinary calls should continue. Clear the area and confirm recovery.

## 5. Repeat on the real game mode

- [ ] Repeat sections 2–4 for the actual mission equipment and mod stack. Include a fresh client, existing profiles, a late joiner, a reconnect and an unrelated game mode. Confirm the same server rules on every peer.
- [ ] In GC test lobby, briefing, match, death, spectator, respawn and after-action transitions in both directions. Living players must never hear spectator proximity. Check intended spectator channels, spectator master, living voice to observers, no spectator bleed through a physical speaker and no doubled ACE tones.
- [ ] If using languages, check shared and different languages, language changes, faction defaults, direct and radio, and spectator bypass. If using field retransmission, phones, mesh, alternate voice modes or other optional integrations, verify them both alone and alongside rack PTT, then disconnect or power down. No stale routing or lost direct return.

## 6. Run a busy match and make the call

- [ ] Build up to the intended population. Include normal traffic, many simultaneous key-downs, crowded and enemy nets, moving convoy, aircraft, many public speakers, combat sounds, joins, deaths and reconnects. Include a lower-frame-rate or higher-latency client. End with quiet recovery, normal mission change and rejoin.
- [ ] Compare equivalent loads with the known-good build. Watch FPS, responsiveness, CPU, memory after cleanup, network throughput, packet loss, audio dropouts and first words. Check regular host rows and player coverage throughout. A simulated queue run cannot establish voice encoding, bandwidth or full-server capacity.
- [ ] Collect the session's three CSVs, `console.log`, server statistics and relevant client logs. Record the time of each incident, role, vehicle, key state and who heard whom. Retain one copy of each interval. Do not combine duplicate profile and session files. Treat slot numbers as private.
- [ ] Run the [session report](Measure-SliderSession.ps1) on a copy of the host logs and compare it with the observed end time. Use the host's configured interval if different from 10 seconds.

```powershell
.\external\Measure-SliderSession.ps1 -Directory 'D:\SliderTest\session' -IntervalSeconds 10 | Format-List
```

The report chooses the last complete server row's session. Pass `-SessionUtc` for an older run. Check `KeyedFrames` and `RadioCallbacks` before treating a quiet run as evidence of radio traffic. A final partial row is normal at shutdown. A missing final flush after a crash can hide the incident. Retain server process and crash logs.

**Stop and restore the previous matching package and policy** on a crash, hang, repeated disconnects, unauthorized speech, loss of routine calls, stuck PTT, steadily growing backlog or memory after cleanup, or recurring severe frame stalls. Save evidence before restarting.

**Investigate** a frame of 250 ms or more, full intervals below 15 FPS, 25 ms of measured radio work in a frame or 10% across an interval, slow log writes, dropped or expired work and missing listener reports. Compare radio time on the same frame, subsequent windows and the baseline. One startup hitch with no measured radio work does not establish the cause. Fix blocking failures and repeat the affected cases before wider rollout. Record isolated small costs for follow-up.
