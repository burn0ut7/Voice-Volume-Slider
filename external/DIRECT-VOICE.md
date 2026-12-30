# Direct voice around vehicles

**Prototype · Reforger 1.9.0.42 · 30 December 2026**

**Start at Normal.** Stand beside the driver’s window of a Humvee and give a short order. Through the closed door the driver should hear your voice but lose some of the consonants. Ask the driver to repeat the order back. Try a different order at Yell. Shoot out the side pane, then open the door. The voice should get easier to understand at each step. Closing the door cannot put the glass back.

**Find the doorway by ear.** Leave the driver’s door open. Have the driver repeat an order while you walk around the Humvee at roughly 3 m. On the far side listen for the low sound of speech through glass. As you reach the door frame, consonants should start coming back. Face the opening for a clear reply, then retrace your steps. If you cannot move to the door, raise your voice for more reach or use the intercom for clarity.

Try the same shout beside the closed driver’s station of a BTR-70. Listen for a faint murmur at 10 m on Yell. Move right up to the open side door to hear a clearer reply. Try the driver’s hatch and the low side door separately. Walk around to the opposite side while the door stays open. On a LAV-25, lift the hatch, then turn out to bring the driver’s head above the rim. With the hatch shut, use the exterior intercom at the rear. Only the person on the handset has that wired path.

## Try it with two people

Use matching `VoiceVolumeSliderDev` builds, ID `647C19ACB69E7915`, on the host and both clients. Load only one edition of Slider. Reforger is the only dependency. Start with Normal and 100% player and direct volume. Put both players on the same language if Babel is enabled.

1. On foot, face a listener five metres away and repeat a short order while looking back over the opposite shoulder. Turning the listener's camera should change spatial placement without changing the talker's projection.
2. Repeat the M1025 walk above with **T**. Step back from the glass to 5 m at Normal. Switch to Yell and step back to 15, 20 and 25 m. Listen for a muffled voice fading away. With a clear path through an open door, consonants should return. Try the armed M1025 beside a standard one with the doors shut and windows intact. Have the driver reply. Turn off the driver's headset to isolate proximity speech. Repeat a continuous sentence as the door closes and opens.
3. Seat both players up front. Compare engine off, idling and moving. Turn both headsets on, match intercom channels, then switch one off. **T** uses an available powered headset. **Caps Lock** uses the selected transmitter. The direct copy follows its own path throughout. See [vehicle controls](VOICE-ROUTING.md#vehicle-communications).
4. Try the LAV hatch seated, turned out and seated again. Connect the rear handset on the same channel. Step beyond the three-metre cable and check that the call drops. Keep the hatch shut for this part.
5. Try a covered and uncovered M998 side by side. Try the M997 driver and medic, then the two front seats of a UH-1H while the rotor spins up and coasts down. On the next run, use an unrelated nearby radio call to check that voice still returns after a silence.
6. Try the same words in the yard, from inside a farmhouse with the listener outside, then together in the room. Keep the distance and orientation similar. Listen for softer consonants at the room boundary and a clear reply after joining the speaker. Buildings use Reforger’s own room filter.

**Comparison switch.** Set `"DirectVoiceAcoustics": false` in the host's existing `$profile:VoiceSliderServer.json` and restart the mission for the previous distance-only behavior. The default on this branch is true, including for a missing key. Disabling `CustomVoiceProcessing` also disables this layer and switches to the fixed voice curve. No listener preference or new binding is required.

## What changes at the ear

These are sampled **direct mixer settings** relative to the dry Normal reference, rounded to Slider’s available steps. Unless noted, the speaker selected Normal. A setting of 20% does not mean a voice sounds one fifth as loud. Reforger’s room and vehicle filters, the listener’s controls, limiting and any separate wired return also shape what players hear.

| Situation | Direct setting | What the player can do |
| --- | ---: | --- |
| On foot at 5 m, facing the listener / looking away | 100% / 45% | Turn to address someone |
| M1025, intact side glass at 2.3 m, Normal / Yell | 20% / 30%, strongly muffled | Talk at Normal beside the window |
| Same glass at 5 m, Normal / Yell | 12.5% / 20%, strongly muffled | Close the distance or raise your voice |
| Same glass at 15 / 20 / 25 m, Yell | 3% / 1.8% / 0.18%, strongly muffled | Listen for the tail of the shout |
| M1025, driver’s pane destroyed / door open / shut again at 2.3 m | 45% muffled / 45–60% clear / 45% muffled | Speak into the opening |
| M1025, by the window post with the pane gone | 30%, muffled | Move a little forward to speak through the gap |
| M1025, outside the opposite side at 3.5 m with the driver’s door open | 20%, strongly muffled | Move to the open side |
| M1025 with M2HB, open gun ring, windows and doors shut at 2.3 m | 30%, muffled | The opening in the roof helps even from below |
| M1025, exposed gunner to a bystander | 100%, clear | The gunner’s head is above the roof |
| BTR-70 or LAV-25 driver, shut in at 2.3 m, Normal / Yell | 1% / 3%, strongly muffled | Use intercom for an intelligible order |
| BTR-70 or LAV-25 driver, closed at 10 / 12 / 15 m, Yell | 1% / 0.3% / 0.018%, strongly muffled | Listen for a faint voice around 10 m |
| BTR-70, beside the open low door, outside to driver / driver to outside | 8% / 5%, clear | Stand at the opening. A path around the hull stays muffled |
| M1025 front seats parked / 650 RPM / stopped again | 100% / 60% / 100% | Use crew intercom over the engine |
| LAV driver shut in / open hatch but seated / turned out | 1% strongly muffled / 12.5% muffled / 100% clear | Rise through the hatch |
| LAV exterior intercom connected with the hull shut | Faint direct speech depends on position | The wired route remains available |
| M998 covered / uncovered at about 2.3 m | 30%, muffled / 100% | Stand by an open side or door |
| M997 driver to medic, driver door shut or open | 12.5%, strongly muffled | The partition still separates them |
| UH-1H front seats parked / 324 RPM / spun down | 100% / 20% / 100% | Use the headset during flight |

The glass, roof, canvas and window-post settings come from Workbench. The distance sweep used head separation with the seven stock profile settings. The current range retest used Workbench and a dedicated server with scripted sources. Two-client results predate the range change. The M997 and UH-1H used character pairs in Workbench. Head movement and animation can change the gain step. See [measurements, controls and outstanding tests](RADIO-EXPERIMENTS.md#direct-voice-and-vehicle-openings).

## Research and constraints

**Stock Reforger.** In the installed data, `Prefabs/Characters/Core/Character_Base.et` binds `SCR_VoNComponent` to `{B4C3941EC8B2AD20}Sounds/VON/von.acp`. The direct branch has native spatial positioning, character occlusion, air absorption and reverb. The character occlusion signal uses interior, room size, player control and vehicle information. The voice shader overrides directivity off. Its amplitude parent has a 1 m inner and 68 m outer radius. Those are shader settings. Network delivery has its own range check.

**Previous Slider behavior.** The custom shader stays flat through 125 m and retains engine spatial effects. The listener already calculated distance curves for [seven speaking levels](VOICE-ROUTING.md#direct-speech), including a 1 m whisper gap and 100 m yell. A character could speak locally while transmitting on the crew or radio circuit. Local gain had no test for a real opening between a pair of heads. A separate metal-body survey models radio propagation. Treating glass and canvas as transparent to radio is useful there and misleading for speech.

**ACRE2.** [Direct speech](https://acre2.idi-systems.com/wiki/user/direct-speech) combines selectable voice levels with direction and obstruction. [Vehicle attenuation](https://acre2.idi-systems.com/wiki/frameworks/vehicle-attenuation) describes configured compartment and turret relationships. [Intercom](https://acre2.idi-systems.com/wiki/user/vehicle-intercom) gives the crew and an external telephone a separate way to talk. Its [speaker processing](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_core/fnc_processDirectSpeaker.sqf), [vehicle calculation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_attenuate/fnc_getVehicleAttenuation.sqf) and [occlusion filter](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterOcclusion.cpp) span game script and the TeamSpeak plugin. The useful idea here is to separate air, solid panels and the wire. This implementation uses Enfusion's own seats, collision and audio graph. It requires no external voice client or per-vehicle attenuation catalogue.

**Acoustic references.** [Monson, Hunter and Story](https://pmc.ncbi.nlm.nih.gov/articles/PMC3407162/) measured how speech projects differently across angles and frequency bands. [Passenger-car measurements, table 8](https://acoustics.asn.au/conference_proceedings/AAS2012/papers/p52.pdf#page=4) found 38 dB outside-to-inside reduction at 1 kHz with closed windows and 18 dB with the driver's window open. At 2 kHz the values were 44 and 9 dB. Those results inform the emphasis on openings and consonants. They provide no calibration for a military hull. The cutoffs, motor trim, rear gain and filter choices are gameplay choices.

### Native boundary

The [public VoN interface](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceVoNComponent.html) exposes capture and transmission selection. It offers no general per-talker PCM effect or listener gain setter. The following observations came from read-only Ghidra 12.1.4 analysis of the installed Windows 1.9.0.42 game and server. Function roles are inferences, and addresses are build-specific. No binary patch or native hook ships.

| Image and address | Observation | Design consequence |
| --- | --- | --- |
| Game `1407edb10` and `1407ee780` | Binds direct, radio and raw VoN events. Reads character signals including `IsInPlayerVehicle` and updates `VONAmplitude`. | Reuse the established body marker. An arbitrary new script signal has no demonstrated path to the native stream. |
| Game `1402a2ad0`, `1407ee060`, `1402a42a0` | The receive path can return before script notification. Character state is already sampled by then. | Prepare gains independently of packet callbacks. Keep measuring silent paths so opening a door can bring back the next words. |
| Server `140282780` and `1402821b0` | A squared-distance comparison precedes recipient dispatch. | A listener can reduce a delivered voice. Raising local gain cannot restore packets outside the server's delivery range. |

## Implementation notes

[DirectVoice](../scripts/game/GRAY_DirectVoice.c) evaluates the path from the speaking character's head to the listener's eyes. The [mixer](../scripts/game/GRAY_VoiceSlider.c) samples the listener once per 75 ms pass. Outside the selected distance curve it skips the remote geometry. Two people on foot need no hull traces. The existing incoming display checks the same sampled level and the graph's zero slot.

- **Projection.** For head-direction cosine `d`, the full factor is `1 − 0.48 × ((1 − d) / 2)²`. It eases in from 0.5 to 3 m. At full strength the front, side and back factors are 1, 0.88 and 0.52 before gain rounding. Facing changes level only.
- **Enclosure.** Start with native occupant and turnout state. A proxy can lag the raised occupant flag. An open turnout hatch or a turret station with sky visible and at least four clear horizontal directions also counts as outside. A seated head below an open hatch still hears a bend around the rim. A fake door that always reports open cannot itself create a path.
- **Geometry.** A seat survey checks eight horizontal directions and the roof. [Hull filtering](../scripts/game/GRAY_VehicleHull.c) accepts only this vehicle and its attached parts, ignoring people and their equipment. Three head-width traces toward the other person need two clear paths. A narrow exit must also face that person. This rejects seams and the false clear path behind a covered M998.
- **Buildings.** Keep the direct shader’s stock `Character_Occlusion.sig`. It uses the source and listener interior values and compares room sizes. A difference can lower the frequency cutoff without muting the talker. It does not identify every wall or doorway. There is no extra building trace, voice gate or per-house setup.
- **Windows.** One ordinary side pane permits a muffled conversation even on an armored truck. The glass factor through 3.5 m is 0.20 at Normal or below and rises to 0.28 at Yell. It then falls with inverse distance. The extra fade uses 5 m plus 20% of the selected radius as its reference, or 13 m at Normal and 25 m at Yell. Destroying a pane changes the collision surface. The next survey finds air without damage messages or a vehicle-name lookup.
- **Armor and other barriers.** In a sealed cabin without ordinary glass or soft panels, an armored roof or two side hits on armor or armored glass select the weakest path. It starts at 0.012 through Normal, rising to 0.030 at Yell. It falls with inverse distance beyond 5 m and fades around 3 m plus 9% of the radius. An unidentified panel uses 0.08 with the glass fade. Both use the strong filter, as does a blocked partition within a vehicle.
- **Distance.** A reduced path retains full strength up to three quarters of its reference distance. At the reference distance a quarter of that factor remains, then it falls away quickly. The underlying voice profile and mixer steps still limit audibility. No extra minimum gain overrides a whisper, an explicit mute or quiet speech in the distance.
- **Openings.** An open physical exit for the seat and at least two clear rays toward the opening remove this cabin’s filtering. An unobstructed broken pane alone keeps the lighter sound. Around a corner, compare the sound arriving from the opening with the sound through the panel. Keep the stronger path’s level and tone. A closed panel wins ties. Its strength depends on how many rays clear the opening. A narrow gap also helps beside a window post. The fade reference is 75% of the profile radius with a 4 m minimum. Broad exposure can carry the dry voice. An offset gun ring helps only with clear air from the driver to a nearby turret in the same section and out through its roof. That route and a soft roof or two soft side hits use a 0.30 factor with a reference of 5 m plus 22% of the radius.
- **Low side doors.** If the roof and all horizontal rays are blocked, consider the seat’s open, physical exits. Check for air from the head to a point 0.7 m above the entry, either directly or via the nearest same-section passenger seat. Only an opening that passes this collision check can carry sound. Estimate travel as head to entry plus entry to the other head, using vehicle-local coordinates. Gain starts at 0.18, falls past 2 m and uses 20% of the profile radius for the extra fade. Use the strongest path. If the door wins and the outside head is within 2 m of the sampled entry, remove this cabin’s filtering. Farther around the hull the voice stays muffled.
- **Inside.** Shared crew pay the motor cost once. Different native compartment sections get a single muffled penalty only if vehicle geometry blocks the head-to-head line. Between two vehicles, apply the greater loss in full and half the other loss in decibels. This keeps a murmur between adjacent cabins while respecting both barriers. Either end can still apply the strong filter. A running wheeled vehicle applies 0.8 at rest down to 0.52 at 20 m/s. Rotor speed reduces the factor continuously to 0.24, including spin-down. Native noise remains in the soundscape.
- **Cost.** Reuse the listener’s cabin survey across talkers. Reuse the seat survey for up to 900 ms with staggered refresh. A new seat, changed door mask or 20 cm of local head motion invalidates it. During a swing each seat uses a staggered 150 ms interval for 1.8 s. The short moving fan stays live. If its first two rays hit the vehicle, the third cannot establish a clear path and is skipped. The radio solver keeps its own 256-ray material model and cache.
- **Audio.** On the first direct distance stage, [Slider](../sounds/VON/GRAY_Slider.acp) uses a 1,350 Hz low-pass at Q 0.707 for a partial opening. Closed glass, armor, an unidentified solid panel or a blocked internal partition also engages a 650 Hz low-pass at Q 0.8. A dominant panel at either end is sufficient. The filters run once per voice. Raw, radio, spectator and wired returns bypass the extra processing.
- **Encoding.** [SpeakerGain](../scripts/game/GRAY_SpeakerGain.c) preserves all 26 gain slots, language banks and player percentages. Express the slot remainder in half steps. For positive percentage `p`, clear speech uses `512 + 2p`, a cabin opening uses `511 + 2p`, and a solid panel uses `8 + p`. Mute stays at 512. [PlayerLevel](../sounds/VON/GRAY_PlayerLevel.sig) detects 9–508, converts that range to the cabin code with `2x + 495` and restores the level and filter flags. The gain, language and return tables include the extra range. Headset ear intervals admit the first fraction of each active dial slot. Ship these resources and scripts together.
- **Isolation.** Acoustic routing introduces no new voice stream, transmission permission, radio equipment, character replacement or gameplay mute. Spectators retain existing routing. Existing FM sharing can use the individual level for capture only when direct is already silent. The shared return still limits control of callers without a replicated body.

### Intercom and PTT integration

Keep the mouth, wire and rack separate. A PTT press can carry the speaker’s own voice on the crew circuit and leave an acoustic copy for a bystander. Preserve that copy for a passenger who unplugged the headset. Never use the talker’s jack state as the listener’s mute switch.

- **At the listener**, `Gray_VoiceSlider.RefreshMix` prepares the local head. `RefreshSpeakers` calls `GRAY_SpeakerGain.SampleDirect` once per body. It combines the speaking profile with the air path, engine and facing. Reuse the sampled `Gain`, `Muffled` and `ThroughPanel` through the existing marker and direct graph. Decode the panel range before reading the low bit. Leave independent feed levels and filters alone.
- **At receive time**, keep the direct callback to `GRAY_DirectPacket(sender)` in `GRAY_RelayRadio`. It can restore a marker during intercom use. The direct row uses `GRAY_CanHear(id, null, 0)`. Leave geometry work on the mixer cadence, including while the route is silent.
- **For wired or radio delivery**, keep the real receiver and frequency, the endpoint's access checks and the existing hardware and relay rules. An exterior handset can return a clear call to its operator while the same talker’s mouth is inaudible outside the hull. A loudspeaker has its own sound source. None of these returns should inherit the mouth’s acoustic multiplier.

## Real server test

Keep `CustomVoiceProcessing` and `DirectVoiceAcoustics` enabled and `RadioBenchmarkSeconds` at `10` in the host’s `$profile:VoiceSliderServer.json`. These are the defaults on this branch. Check existing profiles for an explicit opt-out. Restart the mission after editing.

Look for `[VoiceSlider] server direct_acoustics=1 benchmark_seconds=10` at startup, then `[VoiceSlider] server wrote DirectVoiceV1.csv` once the first listener batch reaches disk. Collect **one** matching set of `RadioServerV6.csv`, `RadioClientsV4.csv` and `DirectVoiceV1.csv` from the host log folder or profile archive. Keep the session number and times of the door, window and convoy tests. [The recorder guide](RADIO-PROPAGATION.md#live-server-benchmark) explains the columns, coverage and failure messages. No microphone audio is logged.

Use the [PowerShell example](RADIO-PROPAGATION.md#live-server-benchmark) to match `peak_direct_ms` and `peak_traces` with the same listener’s `slow_mod_frames`. Check the server’s FPS in that interval. Direct time is included in mix time. Avoid adding those two numbers. A silent listener can still be sampling bodies. Use a spoken order to assess intelligibility.

## Where to listen critically

Collision proxies can differ from the visible model. Small firing ports, modded materials and cabin partitions need listening checks. A purely visual crack leaves the acoustic path intact until the collider changes. The prototype does not infer a hole from vehicle health. Opening door 0 on the tested Mi-8 left the pilot’s side path obstructed. Door state and proxy animation can lag. The mixer still has 26 volume steps and three direct timbres. Real speech around an obstruction is more gradual.

The first listening test should use short orders spoken continuously while someone opens the near door, crosses the hull and shuts it. Record which words survive, how long recovery takes and whether the listener can identify the opening without watching. Repeat with live intercom and radio, including an unconnected bystander, then with Babel, spectator changes and a distant caller returning to replication. Keep the control take, headset level, engine state and voice profile fixed. Match-level cost and final-device intelligibility remain open.
