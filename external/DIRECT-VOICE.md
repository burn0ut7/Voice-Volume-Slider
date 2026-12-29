# Direct voice around vehicles

**Prototype · Reforger 1.9.0.42 · 29 December 2026**

Walk up to the driver's side of an M1025. With the door shut you can shout and the driver gets neither your direct voice nor your name on the incoming display. Open the door and talk through it. Now cross to the far side while the door stays open. A faint, dull voice can still get around the vehicle.

Try the LAV-25 next. A driver sitting below an open hatch hears little. Turning out puts their head in the conversation. With the hatch shut, use the exterior intercom at the rear. Someone beside the hull still needs an acoustic path to hear the crew unaided.

## Try it with two people

Use matching `VoiceVolumeSliderDev` builds, ID `647C19ACB69E7915`, on the host and both clients. Load only one edition of Slider. Reforger is the only dependency. Start with Normal and 100% player and direct volume. Put both players on the same language if Babel is enabled.

1. On foot, face a listener five metres away and repeat a short order while looking back over the opposite shoulder. Turning the listener's camera should change spatial placement without changing the talker's projection.
2. Repeat the M1025 walk above with **T**. Have the driver reply. Turn off the driver's headset to listen only to proximity. Listen for missed first words after closing and reopening the door while someone is still speaking.
3. Seat both players up front. Compare engine off, idling and moving. Turn both headsets on, match intercom channels, then switch one off. **T** uses an available powered headset. **Caps Lock** uses the selected transmitter. The direct copy follows its own path throughout. See [vehicle controls](VOICE-ROUTING.md#vehicle-communications).
4. Try the LAV hatch seated, turned out and seated again. Connect the rear handset on the same channel. Step beyond the three-metre cable and check that the call drops. Keep the hatch shut for this part.
5. Try a covered and uncovered M998 side by side. Try the M997 driver and medic, then the two front seats of a UH-1H while the rotor spins up and coasts down. On the next run, use an unrelated nearby radio call to check that voice still returns after a silence.

**Comparison switch.** Set `"DirectVoiceAcoustics": false` in the host's existing `$profile:VoiceSliderServer.json` and restart the mission for the previous distance-only behavior. The default on this branch is true, including for a missing key. Disabling `CustomVoiceProcessing` also disables this layer and switches to the fixed voice curve. No listener preference or new binding is required.

## What changes at the ear

These are measured **direct gain settings** in the prototype, relative to the dry Normal reference. They precede native spatial sound, listener controls, limiting and any wired return. Each pair used the same speech profile on both sides. The percentages describe amplitude multipliers. Perceived loudness depends on the listener and the game mix.

| Situation | Direct setting | What the player can do |
| --- | ---: | --- |
| On foot at 5 m, facing the listener / looking away | 100% / 45% | Turn to address someone |
| M1025 at about 2.3 m, driver door shut / open | 0% / 100% | Open the near door |
| Same open door, person on the opposite side at 2.8 m | 8%, muffled | Move into the opening |
| M1025 front seats parked / 650 RPM / stopped again | 100% / 60% / 100% | Use crew intercom over the engine |
| LAV driver shut in / open hatch but seated / turned out | 0% / 12.5%, muffled / 100% | Rise through the hatch |
| LAV exterior intercom connected with the hull shut | 0% direct | The wired route remains available |
| M998 covered / uncovered at about 2.3 m | 12.5%, muffled / 100% | Stand by an open side or door |
| M997 driver to medic, driver door shut or open | 12.5%, muffled | The partition still separates them |
| UH-1H front seats parked / 324 RPM / spun down | 100% / 20% / 100% | Use the headset during flight |

The first six rows come from two local clients on a dedicated server. The last three use pairs of characters in Workbench. Numbers describe those positions and vehicles. See [measurements, controls and outstanding tests](RADIO-EXPERIMENTS.md#direct-voice-and-vehicle-openings).

## Research and constraints

**Stock Reforger.** In the installed data, `Prefabs/Characters/Core/Character_Base.et` binds `SCR_VoNComponent` to `{B4C3941EC8B2AD20}Sounds/VON/von.acp`. The direct branch has native spatial positioning, character occlusion, air absorption and reverb. The character occlusion signal uses interior, room size, player control and vehicle information. The voice shader overrides directivity off. Its amplitude parent has a 1 m inner and 68 m outer radius. Those are shader settings. Network delivery has its own range check.

**Previous Slider behavior.** The custom shader stays flat through 125 m and retains engine spatial effects. The listener already calculated distance curves for [seven speaking levels](VOICE-ROUTING.md#direct-speech), including a 1 m whisper gap and 100 m yell. A character could speak locally while transmitting on the crew or radio circuit. Local gain had no test for a real opening between a pair of heads. A separate metal-body survey models radio propagation. Treating glass and canvas as transparent to radio is useful there and misleading for speech.

**ACRE2.** [Direct speech](https://acre2.idi-systems.com/wiki/user/direct-speech) combines selectable voice levels with direction and obstruction. [Vehicle attenuation](https://acre2.idi-systems.com/wiki/frameworks/vehicle-attenuation) describes configured compartment and turret relationships. [Intercom](https://acre2.idi-systems.com/wiki/user/vehicle-intercom) gives the crew and an external telephone a separate way to talk. Its [speaker processing](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_core/fnc_processDirectSpeaker.sqf), [vehicle calculation](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_attenuate/fnc_getVehicleAttenuation.sqf) and [occlusion filter](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterOcclusion.cpp) span game script and the TeamSpeak plugin. The useful idea here is to separate air, solid panels and the wire. This implementation uses Enfusion's own seats, collision and audio graph. It requires no external voice client or per-vehicle attenuation catalogue.

**Acoustic references.** [Monson, Hunter and Story](https://pmc.ncbi.nlm.nih.gov/articles/PMC3407162/) measured how speech projects differently across angles and frequency bands. [Passenger-car measurements, table 8](https://acoustics.asn.au/conference_proceedings/AAS2012/papers/p52.pdf#page=4) found 38 dB outside-to-inside reduction at 1 kHz with closed windows and 18 dB with the driver's window open. At 2 kHz the values were 44 and 9 dB. Those results inform the emphasis on openings and consonants. They provide no calibration for a military hull. The cutoffs, motor trim, rear gain and single filter are gameplay choices.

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
- **Enclosure.** Start with native occupant and turnout state. A proxy can lag the raised occupant flag. An open turnout hatch with sky visible and at least four clear horizontal directions also counts as outside. A seated head below an open hatch still hears a bend around the rim. A fake door that always reports open cannot itself create a path.
- **Geometry.** A seat survey checks eight horizontal directions and the roof. [Hull filtering](../scripts/game/GRAY_VehicleHull.c) accepts only this vehicle and its attached parts, ignoring people and their equipment. The game handles terrain and building occlusion. Three head-width traces toward the other person need two clear paths. A narrow exit must also face that person. This rejects seams and the false clear path behind a covered M998.
- **Reach.** Broad exposure can carry the full voice. A clean door path carries 0.8–0.9 of the pre-rounded gain through at most 75% of the profile radius. Speech bending around an opening loses both gain and reach. A soft roof or two soft hits allow 0.125 at up to 17.5% of the radius. Three ordinary glass hits allow 0.03 at up to 4.2%. Solid armor with no exit passes zero. Every reduced reach tapers through its final quarter.
- **Inside.** Shared crew pay the motor cost once. Different native compartment sections get a single muffled penalty only if vehicle geometry blocks the head-to-head line. Two distinct hulls each contribute their own path. A running wheeled vehicle applies 0.8 at rest down to 0.52 at 20 m/s. Rotor speed reduces the factor continuously to 0.24, including spin-down. Native noise remains in the soundscape.
- **Cost.** Reuse the seat survey for up to 900 ms with staggered refresh. A new seat, changed door mask or 20 cm of local head motion invalidates it. During a door swing the survey refreshes on the next sample after 100 ms for 1.8 s. The short moving fan stays live. The radio solver keeps its own 256-ray material model and cache.
- **Audio.** [SpeakerGain](../scripts/game/GRAY_SpeakerGain.c) preserves 26 gain slots and existing headset, language and radio banks. A muffled direct path subtracts 0.5 from a positive whole percentage in the marker payload. [PlayerLevel](../sounds/VON/GRAY_PlayerLevel.sig) doubles the marker scale before integer modulo, rounds the halved payload up and sends its low bit to a 1,350 Hz low-pass at Q 0.707 in [Slider](../sounds/VON/GRAY_Slider.acp). Zero remains exact. The filter is on direct distance stage one. Raw, radio and spectator returns bypass it. Keep script, signal and audio project together.
- **Isolation.** No new network stream, transmission permission, radio equipment, character replacement or gameplay mute. Spectators retain existing routing. Existing FM sharing can use the individual level for capture only when direct is already silent. The shared return still limits control of callers without a replicated body.

## Where to listen critically

Collision proxies can differ from the visible model. Small firing ports, damage, modded vehicle materials and cabin sections need listening checks. Opening door 0 on the tested Mi-8 left the pilot’s side path obstructed. A closed armored hull deliberately cuts off even a shout. Door state and proxy animation can lag. The mixer still has 26 volume steps and two timbres. Real speech around an obstruction is more gradual.

The first listening test should use short orders spoken continuously while someone opens the near door, crosses the hull and shuts it. Record which words survive, how long recovery takes and whether the listener can identify the opening without watching. Repeat with live intercom and radio, including an unconnected bystander, then with Babel, spectator changes and a distant caller returning to replication. Keep the control take, headset level, engine state and voice profile fixed. Match-level cost and final-device intelligibility remain open.
