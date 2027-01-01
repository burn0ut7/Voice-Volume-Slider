# Integrated Voice Volume Slider

For signal propagation, equipment profiles and received voice processing, start with [Radio architecture](RADIO-ARCHITECTURE.md). This guide covers routing, listener controls and integration.

## Server feature switches

The host creates `$profile:VoiceSliderServer.json` on first mission start. Edit the host's copy and restart the mission. The game mode replicates the switch mask, terrain share, path detail and recorder interval to clients, including late joiners. Use matching builds. Clients keep their own `VoiceSlider.json` preferences. Disabled controls ignore their saved values without deleting them.

`Babel`, `RadioFullDuplex`, `RadioSquelchAssist` and `ModdedVehicleProfiles` default to false in this table. Existing explicit values take priority. Missing options use the default. An unreadable file produces a rate-limited warning and uses defaults. Enabling a feature does not issue spectator radios, add languages or install vehicle equipment. See [server defaults and assists](RADIO-PHYSICS.md#server-defaults-and-assists) for JSON examples and upgrades.

| Switch | Behavior when false |
| --- | --- |
| `RadioBackgroundSounds` | Stops pickup, server forwarding and playback of environmental events. Voice still works. The installed audio projects and static meter definitions remain. |
| `RadioConfirmationTones` | Suppresses native and Slider transmission tones and hides their selector. Ear routing feedback has its own switch. |
| `RadioSpeakers` | Disables the [loudspeaker control](#radio-loudspeakers) and nearby receivers. Wired exterior connections keep their own switches. |
| `RadioFullDuplex` | Default. Keying a radio closes reception on that physical set, including its other dials. An independent set, intercom and direct speech stay available. |
| `RadioCrowding` | Skips nearby off-channel interference on inventory radios. Same-channel callers still compete if interference is enabled. |
| `RealisticRadioFading` | Reduces position-dependent peaks and dips. Terrain, height, shielding and ordinary signal loss remain active. |
| `RadioSquelchAssist` | Default. Squelched FM can hold an acquired signal 3 dB below opening. True widens this to 6 dB without changing the release timer. |
| `RadioGroundReflection` | Skips the reflected ray on elevated clear links. The normal near-ground loss model still runs. |
| `RadioInterference` | Stops anonymous interference reports and disables modeled competition between authorized callers on the same receiver. PTT and the receiver's ordinary noise floor still apply. |
| `CustomVoiceProcessing` | Disables selectable voice profiles and direct acoustics. Uses one fixed inverse-distance curve for ordinary direct speech, approximating the stock range with a 68 m cutoff. The shared audio graph stays installed for radio, isolation and the other independent settings. |
| `DirectVoiceAcoustics` | Disables the [prototype](DIRECT-VOICE.md) for head direction, vehicle openings, partitions and engine noise. Keeps the selected profile and its distance curve. |
| `VolumeControls` | Disables the six volume controls below together. Native game settings and mute remain available. |
| `SpeakingLevels` | Locks speech to Normal on the standard prefab when custom processing is enabled. |
| `TransceiverVolume` | Uses full dial level. |
| `PlayerVolume` | Hides individual controls, skips the identity roster and uses 100% per speaker. |
| `DirectMasterVolume` / `RadioMasterVolume` / `SpectatorMasterVolume` | Hides the respective Audio slider and uses 100%. |
| `EarRouting` | Uses both ears and disables confirmation tones. |
| `EarConfirmation` | Silences the ear-switch tone and local radio selection cue. |
| `Babel` | Bypasses language selection and scrambling. |
| `ModdedVehicleProfiles` | Skip optional third-party vehicle matching. Explicit components and inherited stock stations keep working. |
| `VehicleIntercom` / `VehicleRacks` | Disables the respective equipment, including exterior access. |
| `ExternalIntercom` / `ExternalRacks` | Disables exterior access only. |
| `HUD` | Hides Slider's adjustment display. |
| `RealisticVehicleLoss` | Softens the calculated cabin loss for handhelds. The default uses the full enclosure estimate. See [vehicle loss setting](RADIO-PROPAGATION.md#vehicle-loss-setting). |

`RadioHardwareReportsPerSecond` sets the host's sustained equipment update budget **per listener** across receiving dials. It defaults to 48, including when omitted, and clamps to 16–48. An initial press can use saved credit. Leave it at 48 unless live network measurements justify fewer updates. This setting affects [distant motion and first reports](RADIO-PROPAGATION.md#distant-listeners). It sets no voice count and leaves half duplex and co-channel capture unchanged.

`RadioBackgroundBatchesPerSecond` is a server-only integer, default 64, clamped to 16–256. It limits relay dispatches across **all** channels before native radio delivery. Use `RadioBackgroundSounds: false` to disable them. Existing JSON files do not get new keys automatically. Missing keys use defaults.

`RadioDeliveryMetres` is a server-only cap on radio delivery distance. Zero (default) covers the map. See [delivery coverage](RADIO-PROPAGATION.md#delivery-coverage-check).

`RadioPathDetail` sets terrain sampling for every receiver on the mission. Use 0 for Economy, 1 for Balanced (default) or 2 for High. Invalid values use Balanced. Check [movement and terrain sampling](RADIO-PROPAGATION.md) before trading fidelity for frame time.

For simultaneous transmit and receive, set `"RadioFullDuplex": true` on the host. Leave `"RadioInterference": true` to keep [co-channel capture](RADIO-PHYSICS.md#multiple-transmitters). This lets the listener use any packets Reforger delivers during PTT. The mod cannot recover speech the engine withheld. Full duplex adds no sidetone, repeater, extra frequency or second transmit key. The two switches are independent. A server that previously disabled only foreign reports with `RadioInterference` also opts out of local collision modeling in this build.

`RadioTerrainLoss` runs from 0 to 1, default 1. Lower values ease what hills, woods and towns take. See [terrain loss setting](RADIO-PROPAGATION.md#terrain-loss-setting).

`RadioBenchmarkSeconds` defaults to `10`. The [live recorder](RADIO-PROPAGATION.md#live-server-benchmark) collects server and client timing in the host profile. It requires no debug menu, player action or local configuration. An existing explicit `0` keeps it off. Check older server files before the match.

Spectator support remains opt-in through the game mode. To leave only ear controls enabled among the radio adjustment controls, set `TransceiverVolume` to false and leave `EarRouting` enabled. To disable all Slider volume and ear adjustments, set both `VolumeControls` and `EarRouting` to false.

## Troubleshooting

Search the affected machine's console.log for `[VoiceSlider]` around the incident time. Check the server for delivery and radio setup issues and the affected client for audio or preferences. A listen host uses the server label for both. Normal operation produces no periodic status messages.

| Warning | What to check |
| --- | --- |
| `speaker.resource` / `speaker.insert` | Check the listener connection, mounted Slider version, resource database and `Radio_VoiceListener.et`. A failed private receiver is never replaced by a broadcast. |
| `relay.meters` | Some effect meters failed to resolve on three consecutive retry checks. Verify EventMeters.conf and optional audio packs on the transmitting client. |
| `relay.playback` | Three playback attempts on one receiving route returned invalid handles without an intervening success. Quiet requests below 0.01 power do not count. Check the last event and index against the loaded sound project and audio voice limits. |
| `relay.catalog` | Optional pack event IDs do not extend the local catalog in order. Verify matching pack versions and load order. |
| `relay.capacity` | The shared dispatch budget dropped background effects. Compare with server frame times before increasing the limit. |
| `relay.busy` | At least 2,048 recipient deliveries of effect batches in one game-second window across all senders. Compare server frame time and outbound traffic. This is a load indicator, not a packet count or a delivery cap. |
| `relay.limited` / `relay.invalid` | Server dropped background effects at the per-sender budget or rejected malformed event codes. Check versions on both ends. These warnings do not indicate dropped voice. |
| `spectator.gaps` | Four receive gaps of 250–900 ms in one 10-second window on the same dial, tuning and sender. `marked` reports whether a speaker marker was available and `pastMix` whether the previous hold expired. Compare with [local counters](RADIO-PROPAGATION.md#live-server-benchmark) and the reported cutout time. Natural pauses can also trigger this warning. |
| `radio.log` | One CSV destination could not be written. Check the other copy and storage permissions. |
| `radio.route` / `radio.gain` | The clean path or stereo gains differed from the selected mix. Check the observed values and whether the engine accepted the repair. |
| Other `vehicle.*` / `spectator.*` | Check the named prefab and the failing stage, including components, radio type, attachment or inventory support. |
| `voice.signal` / `audio.*` | Check the character signals, loaded mixer graph or ear confirmation resource. Direct master warnings require 14 consecutive failed updates to allow for startup. |
| `settings.*` | Check the local VoiceSlider.json file, format and write access. |

Each issue prints at most once per 60 seconds per process. A later recurrence includes the number suppressed since the last line. Counts combine all players for that issue. The optional slot is the current session player number for the displayed occurrence. The logger sends no network messages and records no voice, radio keys, names or account IDs.

## Vehicle communications

Add **GRAY_VehicleComms** to the root of a replicated vehicle with native compartments. An explicit component takes priority over automatic profiles. Unmatched vehicles keep their normal voice behavior. The server attaches radio components to eligible characters and removes them when access ends. These devices have no inventory item, mesh, pickup action or equipment slot. The local controller adds the transceivers directly to G and skips the stock empty segment on vehicle menus. Personal radios keep normal inventory behavior.

Start with [vehicle crew communications](VEHICLE-INTERCOM.md) for the seat map, switches, handset pickup, speaker behavior and manuals.

| Component setting | Default | Effect |
| --- | --- | --- |
| Intercom / Rack | Both on | Enable each service independently |
| AdditionalCrewSeats | Empty | Exact, case-sensitive prefab compartment names counted as crew for both services |
| PassengerIntercom / PassengerRack | Both on | Give passengers manual access to fitted services. The driver, pilots, turret crew and named operators connect once on entry. |
| IntercomSet | Generic | All variants have six selectable channels per headset. Driver intercom only reserves the rack for crew other than the driver. |
| IntercomRadio / InitialChannel | VoiceIntercom / 1 | One native dial. The starting channel applies when issuing a headset. |
| IntercomRange | 0 | Use the prefab range (60 m) or specify a positive override in metres |
| RackRadio | VoiceRack | Hidden control endpoint. Use USSet or EastSet for one bounded dial, ANPRC68 or R148 for two. The generic endpoint supports custom channel plans. |
| SecondRackRadio | Empty | Optional separate set with its own switch, output, tuning, speaker and transmitter. Both sets inherit the vehicle installation unless an endpoint kit overrides it. |
| RackRange | 0 | Follow host delivery. A positive value can shorten it on this custom rack. RF power and squelch stay unchanged. |
| RackInstallation / RackAntenna | Endpoint / Standard | Select a [radio and external antenna](RADIO-HARDWARE.md#installed-radios) per vehicle. An explicit kit on the endpoint overrides both. |
| RackMountCm | 260 | Height of the rack antenna base above the vehicle origin in cm, 1–1000. See [radio hardware](RADIO-PROPAGATION.md#changing-hardware). |
| RackFrequency / RackSecondFrequency | 0 / 0 | Initial tuning in kHz. The first uses the faction net by default. The second seeds dial 2 of the primary if present and dial 1 of the second set. Zero requests a distinct preset. Out-of-band values fall back to the model preset. |
| ExternalIntercom / ExternalRack | Both off | Permit the matching action outside the vehicle |
| CableLength | 3 m | Total flexible length from the installed plug. The Humvee uses 3.65 m. [Cable checks](RADIO-CORDS.md#length-and-release) run at the existing 250 ms seat interval. |
| Outlets | Empty | Optional [headset and rack sockets](RADIO-CORDS.md#placing-equipment) by service and exact compartment name. One entry with an empty name can serve several seats. |
| CrewBox / MasterControl / CommanderSeat | Generic / off / Commander | Fit a crew station, optional AM-1780 and the correct commander. See [vehicle authoring](VEHICLE-INTERCOM.md#authoring-a-vehicle). |
| SpeakerPTT / SpeakerReach | Off / 2.25 m | Start the public LS-671 at 10/20. Use channel PTT to borrow the rack handset within reach instead of plugging in on entry. |
| ExclusiveRackHandset | On | One handset borrower. Turn off on the vehicle component to allow concurrent handset users on the primary set. |
| RackHandset / LS671 / LSHandset | Off | Opt in to the physical handset, LS-671 control panel and the handset amplifier at its J2 connector. |
| CrewControlSeats / RackHandsetSeats | Empty | Optional lists of compartment names with a full crew box or physical access to the rack phone. Other seats retain their configured listening and transmit services. |
| OpenHandsetBays | Off | Permit a placeholder door only when it represents an open side on this model. |

### Base-game equipment

All stock racks follow the server's delivery ceiling. The [installation](RADIO-HARDWARE.md#installed-radios) sets RF output, antenna and receiver. The US plan uses the game’s AN/PRC-68 channels at 32–68 MHz. The eastern plan uses R-148 channels at 38–54 MHz. Both tune in 200 kHz steps. These two control plans allow operation with stock handsets. Two dials share one transmitter. Each command truck has two independent single-dial sets. Stock command relays stay in place.

| Vehicle | Sets and dials | Rack | Intercom | Extra crew beyond drivers, pilots and turrets | Exterior |
| --- | --- | --- | --- | --- | --- |
| M998 utility variants, unarmed M1025 | 1 US | Switchable low, 5 W | None | Front right | Reach through an open doorway |
| M997 maxi ambulance | 1 US | Switchable low, 5 W | None | Front right and medic | Front doors only |
| Armed M1025 | 2 US dials | Switchable low, 5 W | None | Front right | Same shared handset |
| M151A2 | 1 US | Switchable low, 5 W | None | Front right | None |
| Military UAZ-469 | 1 eastern | Mobile, 5 W | None | Front right | None |
| LAV-25 | 2 US dials | Switchable high, 35 W | C-2298 and AM-1780 | Commander | None |
| BTR-70 and BRDM-2 | 1 eastern | Ground, 20 W | R-124 with driver A-4 | None | None |
| Military UH-1H | 2 US dials | Air FM, 10 W, whip | Aircraft | Gunner seats | None |
| Military Mi-8MT | 2 eastern dials | Air FM, 10 W, blade | Aircraft | Center crew seat where fitted | None |
| M923A1 command | 2 US sets | Switchable high, 35 W each | None | Center and right cab | None |
| Ural-4320 command | 2 eastern sets | Ground, 20 W each | None | Center and right cab | None |

The [vehicle guide](VEHICLE-INTERCOM.md#which-vehicle-has-what) distinguishes documented hardware, modernized fits and gameplay access. Passenger eligibility is independent of automatic hookup. The A-4 is an intercom-only station. Direct access to a separate rack jack is configurable. The host can disable exterior service independently of cabin equipment.

### Optional vehicle packs

Automatic profiles for third-party vehicles are off by default. Set `"ModdedVehicleProfiles": true` on the host to enable them. A previously saved `true` stays enabled. Set it to `false` on existing hosts for stock-only operation. `VehicleIntercom` and `VehicleRacks` still apply. Explicit components and equipment inherited from stock prefabs work independently of this option.

When enabled, Slider checks the occupied vehicle's loaded prefab and its ancestors against exact paths in GRAY_VehicleProfiles.c. The first match wins. The result, including a miss, is cached on that vehicle. No external prefab is loaded by name. Installing Slider does not require or install the vehicles.

| Preset | Examples | Equipment |
| --- | --- | --- |
| Armor | Abrams, Bradley, Stryker, M113, BMP, T-72, T-90, K-17 | Crew intercom and dual-dial rack |
| Helicopter | H-60, AH-6, AH-64, OH-58D, Chinook, Mi-24 | Crew intercom and dual-dial rack |
| Period armor | Panzer IV J | Crew intercom only |
| Protected vehicle | JLTV, M-ATV, Tigr, K-4386 | Crew intercom and single-dial rack |
| Utility | Military Series III, RHIB, BM-21 | Single-dial rack |

These are gameplay presets. Crew access follows the provider's compartment types and named operator seats. Automatic profiles never add exterior connections. Those require verified interaction points on a dedicated prefab. A provider changing paths or seat names may need a new mapping. Manually equipped prefabs can opt out by clearing both service checkboxes.

### Operating the equipment

The vehicle replication ID determines the intercom key. Matching channel numbers on different vehicles do not link them. The rack uses the vehicle faction, falling back to the first operator's affiliation on unassigned vehicles. The server keeps one control state per installed radio. Crew members receive native endpoints for audio and selection. Stock faction transmission restrictions and the [duplex setting](#server-feature-switches) apply.

**Shared controls.** Tuning, power on or off, RF output and the loudspeaker apply to everyone using that installation. A crew change, even with an empty vehicle in between, preserves the settings on the same network. Press `-` to step the output where supported. The switchable rack starts at the preset low or high position and alternates between 5 and 35 W. Vehicle antennas stay fitted. An independent second set can keep receiving while the first is transmitting.

**Personal controls.** Transmit selection, headset power, wired channel, mute, per-dial gain and ear routing belong to the listener. A physical station keeps its volume, selector and stable mode for the next occupant. A removed plug and a held override belong to the departing operator. The AM-1780 and public speaker are shared.

**Handset selection.** The connection is shown when you pick up the H-250. A radio handset initially selects its rack. A C-2298 handset takes the free jack. An FFCS handset follows WORK. The wheel identifies the two dials as A and B, marks listen-only lines RX and shows a dash on disconnected lines. Return the borrowed phone to restore a still-usable previous selection. See [choosing the circuit](VEHICLE-INTERCOM.md#i-have-the-handset-who-gets-my-voice) for switching between radio and crew audio.

| With G held | Left Ctrl + wheel changes |
| --- | --- |
| Highlight the rack dial marked `SPK` | The shared speaker level on the numbered rack |
| Highlight a different rack dial | Your headset level on that dial |
| Leave the wheel centred with a rack dial active | Your headset level, even when that dial shows `SPK` |

The level display identifies the rack number and output. Ear selection always affects your own headset. An open wheel follows another crew member's tuning, power and speaker changes on the next local update after replication.

**Controls.** In the G menu highlight Intercom and use Q/E or the tuning wheel to cycle CH 1 through CH 6. Matching headsets share one vehicle circuit. An override can temporarily recall an operator from another channel. Hold T for crew speech when the circuit permits it. Caps Lock keys the selected entry and takes precedence during overlap. With no crew speech path, T remains available for direct speech. LIVE permits a deliberate double tap of T. Boarding and knob changes never start capture. Direct speech remains subject to the normal range, level and mute settings when someone speaks on a radio or intercom.

**Controls.** Open the normal G menu. Highlight Intercom and use Q/E or the tuning wheel to cycle CH 1 through CH 6. The ends wrap around. Only matching headsets on the same vehicle hear the wired feed. Incoming intercom rows show the channel that carried the call. T uses a powered headset, including when the selected radio is a handheld or rack. Caps Lock transmits on the selected entry. The engine uses one transmitter at a time. During intercom and radio transmissions, nearby players can hear proximity speech when range, vehicle openings, facing and listener settings allow it. Switching the headset off leaves T on proximity alone. Entry alone never opens the mic. The default rack uses 100 kHz fine adjustments. The two stock models use their native 200 kHz steps. Intercom uses momentary T even on a double tap. Caps Lock takes priority on overlap. Release Caps Lock while holding T to return to intercom.

**Headset reception.** The operator can have one private intercom return and one return per authorized rack dial, up to four rack dials. Each uses a disabled, zero-weight receive slot outside the ordinary loadout. Only the physical endpoints appear as transmit choices. Loss of a route powers down or removes its return. Leaving the station removes the temporary equipment. See [crew station checks](RADIO-EXPERIMENTS.md#vehicle-crew-stations-and-door-pickup).

For **RackRadio** and **SecondRackRadio**, choose `Radio_VoiceRack.et`, a single-dial `Radio_VoiceUSSet.et` or `Radio_VoiceEastSet.et`, a stock `Radio_ANPRC68.et` or `Radio_R148.et`, or a compatible custom rack. Stock selections map to radio-only prefabs with corresponding tuning limits and range. Custom endpoints require replication and hierarchy components and no `InventoryItemComponent`. Derive from a matching Voice Slider radio and retain `GRAY_VehicleEndpoint`. Intercom requires one transceiver with 710000–710005 kHz at 1 kHz steps. These internal frequencies carry the wired service and bypass the RF model.

### Exterior actions

For an installed receiver use **GRAY_CabinHandsetAction** on the existing action manager. The [authoring table](VEHICLE-INTERCOM.md#authoring-a-vehicle) lists the equipment flags, door indices and measured plug location. An open doorway can provide a reach action. Giving a door a generic connection action cannot make it a plug. A separate exterior socket or dedicated infantry telephone requires a corresponding physical installation.

The server checks the current body, service, access, supply, reach and availability. The user must be on foot and within the pickup range for an exterior grab. The Humvee checks the native door or open bay and an unobstructed reach. In use, the handset draws its length from the boot at the actual plug. Its take and return actions use the same opening. Closing the door, walking out of range or losing the station ends the call.

Design references include the ACRE2 [vehicle intercom](https://acre2.idi-systems.com/wiki/user/vehicle-intercom) and [vehicle racks](https://acre2.idi-systems.com/wiki/user/vehicle-racks). This implementation uses Reforger inventory, seat events and native VoN.

## Radio loudspeakers

The speaker knob changes received radio audio only. Nearby speech follows the talker’s voice profile and the listener’s direct volume. In half-duplex mode, a portable’s external speaker goes silent while that physical set transmits, even if the speaker and transmitter use different dials. The speaker resumes at its saved level after release. A separate radio tuned to the call can still play it alongside the person’s voice.

Hold **G**, highlight a powered radio dial and press **L** to switch its speaker on or off. An unmuted portable can play in your hand, in your personal inventory or on the ground. Nearby players can listen without carrying a radio, including opponents. They gain no transmit controls. Portable speakers start private. A fitted panel follows its switch. The host allows speakers by default. Rebind **Toggle radio speaker** under Voice Volume Slider.

| Set | Audible radius | What moves the sound |
| --- | ---: | --- |
| Portable | Up to 25 m | The held radio, the carrier when stowed, or the dropped set |
| Rack | Up to 25 m before hull attenuation | The installed loudspeaker, including while empty |
| Intercom | 6 m | The vehicle, on the operator's current channel |

A portable starts its speaker at the selected dial’s level, or 100% if the headset is silent. With **G** open, highlight the active speaker dial and use **Left Ctrl + wheel** to adjust public volume. Leave the wheel centered to adjust your own active headset. A new carrier never inherits private volume or ear routing. Switching the public level to zero releases listeners until the knob is turned up. A rack has its own shared knob marked `SPK`. A muted crew headset can still operate it. Disabling per-dial volume fixes speaker level at 100%.

At 100%, a nearby speaker directly ahead plays at half the amplitude of a 100% headset dial. At 200% it matches that dial. Portable and rack reach is 2 m at 10%, 10 m at 50%, 15 m at 100% and 25 m at 200%. These are silence boundaries. The second half of each range fades smoothly. At 200% a speaker directly ahead at 20 m gives about 2.6% of a normal private dial’s amplitude. Listener master volume does not change public reach.

One dial per physical set can play aloud. Switching dials replaces the old choice. Retuning follows the selected dial. The rack speaker stays on when its operator exits or mutes a headset. It goes silent when that set transmits in half-duplex mode. Power loss or a change of network closes the speaker. A portable or individual intercom speaker also closes on server-detected dial mute, loss of access, disconnect or loss of character control. Dropping an enabled portable leaves it playing. Putting it into vehicle or crate cargo switches it off. When another live player picks up the powered portable, the same dial, tuning and public volume follow the item. Intercom stays with its authorized operator. Spectator channels and spectator listeners are excluded.

For a fitted LS-671 the front seats share the primary receiver’s loudspeaker and push-pull volume control. Speaker volume starts at 10/20 on the Humvee family and other SpeakerPTT installations. Other fits start at zero. The public and handset amplifiers have independent settings. [Cabin transmission](VEHICLE-INTERCOM.md#who-hears-the-loudspeaker) changes the distance cutoff and gain used by both the server and local mixer. Both the source and listener compartments count. A closed armored hull can stop sound in either direction. A carried speaker follows its operator's seat. The listener's private return bypasses the public sound path.

The operator of a carried set and anyone already tuned to that key and frequency normally keep their own mix, including a muted dial. Dropping a radio makes its former operator eligible to listen beside it. Other listeners get the nearest eligible speaker. Reception starts just inside the fade, at 97% of the listed radius, and stops at the full radius. This avoids repeated connections when someone stands near the edge. A small preference for the current speaker reduces switching. Between vehicles, an idle nearer set can win. At the same vehicle, an in-use panel takes priority over an idle panel. A validated start of transmission on the matching channel and key supplies the hint. A press on either dial of the panel's own set cannot supply it. When both nets are active the listener keeps the current choice. Only one speaker can feed a nearby listener at once. The listener's Radio Volume, player controls, native blocks and applicable language effects still apply. The speaker does not add an incoming name or frequency row.

**Listening status.** A player heard remote speech from the dropped set after the [receiver ownership repair](RADIO-EXPERIMENTS.md#receiver-ownership-after-insertion). Transmitting on a second handheld or rack on that net can temporarily override the tuned-radio exclusion. Hearing yourself still requires the engine to deliver your voice to the separate nearby receiver. One radio cannot play its own microphone. This exception excludes intercom transmissions. [Nearby reception, self-return and the new volume curve](RADIO-EXPERIMENTS.md#speaker-volume-and-call-starts) still need isolated listening checks.

The server allows up to **16 active loudspeakers** and **24 nearby listener connections** across the mission. Up to four listeners can join per 200 ms pass. At capacity an idle removable rack can yield a slot. The same pass checks up to four waiting panels for returning listeners. Expect a delay in large fleets. A full pool of nearby sources can keep a panel waiting. Private headsets use neither pool. [Equipment reports](RADIO-ROLLOUT.md) have a separate default of 48 per second per receiving player across dials.

The prototype approximates position with stereo gains after the radio filters. Turning changes the balance. Distance includes height, with a smooth fade at the edge. It does not model acoustic walls or provide independent surround emitters. When a speaker and a live private receiver duplicate the same frequency and key, the headset keeps its level and ear routing. A headset caller with a body marker bypasses the loudspeaker balance. An unmarked headset and an unrelated speaker can still share the quieter level and the headset direction. Radio background effects use the speaker balance at sample start. See [delivery and limits](RADIO-EXPERIMENTS.md#external-radio-speakers).

## Spectator radio for integrating modes

Nothing opts in automatically. A mode owns eligibility, the controlled character, movement and transitions. Use the character's existing SCR_VoNComponent. The server calls the following after inventory is ready.

```c
SCR_VoNComponent voice = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
if (!voice || !voice.GRAY_EnableSpectator(body))
    return; // Do not enter spectator play if equipment failed.
voice.GRAY_TuneSpectator(1, 4200000); // Optional, second channel in kHz
```

* Before releasing or reusing the body, call `voice.GRAY_DisableSpectator()` on the server. Enable separately on a replacement. Repeated enable keeps the original device. If it leaves inventory, the server removes it and keeps speech locked until explicit disable. Disable and enable again to replace it.
* `GRAY_IsSpectator()` is replicated with the body. `GRAY_SpectatorRadio()` resolves the issued radio when available. Normal radio PTT works after selecting its entry. For custom input, call `GRAY_BeginSpectatorTransmission(index)` on the local SCR_VONController on press and `GRAY_EndSpectatorTransmission()` on release. Begin returns false if unavailable. The addon adds no spectator keybind.
* Channel indices start at zero. Defaults are 1000000, 2000000 and 3000000 kHz, each tunable from 1 through 999999999 kHz in 1 kHz steps. Range is 65504 m. Pass a derived Radio_VoiceSpectator.et prefab as the second enable argument for additional transceivers or different defaults. Reserve the GRAY_SPECTATOR radio key for this group. All spectators share it, so tuning is for organization, not access control.
* Spectators can transmit only on their issued radio. The controller uses the server-issued group during activation without changing server settings or faction membership. The listener mix silences their proximity copy and bypasses Babel between spectators. Spectators hear living speech with distance and player levels, always without Babel. Normal equipment stays in place, including reception. Spectator PTT does not forward combat sounds.
* Spectator speech has its own microphone processing. A 78 Hz high-pass and 9 kHz low-pass reduce rumble and sharp transients. A 2.5:1 compressor above −24 dB narrows level differences between microphones with 4 ms attack and 180 ms release. It adds no noise gate. Player gain, priority, master volume and mute follow the compressor. Living voices and monitored sets stay outside this treatment. Spectators hear no start or stop tones. Leaving spectator restores the selected tone mode.
* This is gameplay routing on matching clients. The native engine can still send proximity packets. Outside body replication, isolation relies on dedicated radio equipment and its key. Do not use this as a confidentiality guarantee.

## Listener volume

* In **Players**, use Voice beside another player's name for a linked direct, radio and spectator level. The slider runs from 0% to 200% in steps of five. Type a whole percentage in the value field and press Enter or leave the field to apply it. The maximum is 500%. The slider stays at the right edge above 200%. Invalid input restores the previous value. At 100% the saved override is removed. High boosts can clip loud speech.
* **Audio → Radio Confirmation Tones** saves one listener preference. **Reforger** keeps the native roger beep. **Off** silences it. **Voice Volume Slider** (default for unset profiles) replaces it with the bundled ACRE2 high beep on the first transceiver, low beep on other transceivers and release click (see `sounds/VON/RadioTones/NOTICE.txt`), using the selected radio's volume and ear routing. Adjusting volume, selecting a dial, direct speech, intercom and spectator speech do not trigger Slider cues. Ear routing has its own confirmation setting.
* Slider has no ACE dependency. In the GC pack, Core detects Slider and suppresses ACE Radio's separate channel and click-off sounds in the controller cache. The player's ACE preferences remain saved. Without Core, ACE controls its own independent sounds.
* In **Settings → Audio**, **Voice chat volume** goes up to 200%. Through 100% it uses the engine setting. Above 100% the engine stays at its maximum and Slider stores the extra multiplier in `$profile:VoiceSlider.json` as `extraGain`. On first use, Slider imports an existing boost from the old game settings module and clears that value only after saving the profile. Reducing the native level disables the boost. Microphone sensitivity, confirmation tones and background effects receive no extra speech boost.
* **Direct Volume**, **Radio Volume** and **Spectator Volume** default to 100% and run from 0% to 200% in 5% steps. Spectator Volume at 100% plays at the previous 60% level. At 50% it plays at the previous 30% level. The earlier saved default of 60% becomes 100% once. Other values keep their displayed percentage, including mute. New choices of 60% stay at 60%. Only speech sent through the spectator system gets that calibration. Listening to a living player while spectating still uses Direct Volume or Radio Volume. Radio Volume also scales combat sounds relayed through the radio. Frequency levels and ear choices still apply separately. Native mute and block remain available.
* The local profile saves VoiceSlider.json with master levels and player overrides. After successful player audit the server derives a lookup key from the two halves of the Bohemia identity and replicates the roster on the game mode. This allows the same client profile to recall the speaker on another server running this addon. Keys are pseudonymous and linkable. A missing identity or Peer Tool name-based substitute only gets a session setting. No listener preferences are transmitted.
* With a replicated character, the vehicle marker carries direct gain, filter state, language and listener volume. Positive percentage `p` uses `256 + p` in each 1,024-unit slot for clear speech, `255.5 + p` for the cabin filter and `4 + p/2` for a solid panel. Mute stays at 256. [PlayerLevel](../sounds/VON/GRAY_PlayerLevel.sig) restores the percentage before direct and radio master gains. Only the direct branch consumes the two filter controls. Update the script, project and signal tables together on all peers. No per-frame preference RPCs are needed.
* Beyond body replication, one or more callers can share the unmarked radio return. If all open callers on it have the same player level, that level applies before the marked returns join the mix. This includes zero. The receive window is 250 ms in play and 500 ms while observing. If levels differ, the listener master alone applies to these voices until the conflict ends. A distant player at 0% can then be audible. Use native mute for a player block. The listener logs `voice.shared-level` on a conflict and reports unresolved frames. Independently marked callers retain their own level. Direct range, occlusion, ear routing and native privacy rules still apply.

## Player controls

* Double-tap **Caps Lock** to advance through available radio dials in VoN entry order, including accessible racks. Each native double-tap event switches immediately with no cooldown or bottom volume popup. The stock selection hint remains. Muted, powered-off, unavailable and receive-only entries are skipped. Intercom remains on T. The stock `UI_Radio_Switch.wav` plays locally through the destination ears at the dial and listener radio levels. With no other eligible dial there is no switch or confirmation. PTT inherits the stock VONChannel timing on all devices. Slider adds no delay to distinguish a double-tap.
* Incapacitation ends active speech, clears direct toggle and releases intercom, radio, panel and numbered holds. Presses during unconsciousness or the get-up transition cannot restart capture. This local transmit rule also applies when the game mode allows unconscious proximity chat. It leaves receiving and the selected radio alone.
* Hold T and scroll to select Whisper, Quiet, Low, Normal, Raised, Loud or Yell. Both volume shortcuts move one step per input batch with no repeat delay. Wheel magnitude and duplicate callbacks in a batch cannot multiply the step. Very fast notches delivered together count as one.
* Radios automatically claim the slot matching their channel number when available (CH1 → PTT 1, CH2 → PTT 2). Additional sets use the first free slot if that number is taken. After five, use ordinary selection or assign a slot manually. Wired intercom requires manual assignment. Existing slots stay put when equipment changes.
* The numbered slots are shortcuts. They do not replace Radio communication. Caps Lock follows the selected radio, double-tap cycles it and Ctrl+Caps Lock toggles long-range mode where available. All three respect existing bindings. Optional hold keys under **Settings > Controls > Voice Volume Slider > Radio PTT 1–5** start unbound. Open **G**, point at a transceiver and hold **Ctrl** while tapping **1–5**. Two assigned dials swap slots. Repeating the same assignment clears it. Assignment cancels unfinished frequency entry and never retunes the dial.
* Hold the assigned key with the menu closed to talk on that dial. Release to stop. The selected radio, ordinary Caps Lock binding, Ctrl+Caps Lock long-range toggle and T remain separate. The first active transmission keeps control. A disabled or unavailable target does not fall back to direct speech. The key binding is saved in Controls. The assignment follows the menu entry across retunes and clears when that entry is removed. It does not transfer to another player.
* Rebind controls in Settings > Controls > Voice Volume Slider. Direct volume uses T + wheel. Radio Volume Up and Down are separate actions. The binding preset on each input combination must match the menu entry, with a gamepad: prefix for controller inputs. A missing preset can leave a working shortcut displayed as unassigned.
* In the VoN menu, highlight a radio entry and use left Ctrl and the wheel or left shoulder with D-pad up/down to adjust the volume from 0% to 200% in 10% steps. With no radio highlighted the active entry is used. Highlighting a rack dial marked `SPK` selects the [shared speaker knob](#operating-the-equipment). Each transceiver keeps its own volume and ear setting across frequency changes. Two dials tuned to the same frequency retain separate settings. A replacement radio or a new character starts at 100% in both ears. Only a volume or ear adjustment opens the radio HUD. For 2.2 seconds it follows retuning on that transceiver, including the saved volume and ear selection. Hovering leaves the preview alone.
* To tune a powered radio, open **G** and point at its channel. Type **42** or **51** for whole MHz. The dial accepts two digits after a 0.75 s pause. Press **Enter** or **keypad Enter** to confirm immediately. For 46.2 MHz, type **46.2** or **462** without pausing after 46. Both the number row and keypad work. Backspace edits a partial entry. Reaching the dial's precision or closing the wheel also confirms the value. Other partial entries wait 1.3 s. Moving off the dial, scrolling or an external retune cancels the draft. Invalid values leave the dial unchanged. Intercom and spectator channels are excluded.
* In **G**, point at a radio dial and press **Q** to step from faction through the available squad frequencies in ascending order. **E** reverses the order. Both directions wrap. A shared frequency is one stop, even if the list names several groups. The wheel skips frequencies the dial cannot tune. Cycling cancels partial digits and leaves the other dials and the selected transmitter alone.
* In the same menu press T or the right shoulder button to cycle Both → Left → Right → Both. Single-ear playback adds 3.01 dB on the selected side to maintain total stereo power. The HUD highlights the active L and R indicators on each routing or volume change. Changing ears plays a short local radio beep in the selected ear or both ears. It uses a separate stereo event so changing a silent dial does not redirect another transmission. The key can be rebound under Cycle radio ear. Direct speech keeps its positional sound.
Bind **Cycle spoken language** under Settings > Controls > Voice Volume Slider when using Babel. The action starts unassigned so Left Shift and T remain available for sprinting while talking. If you previously saved a Shift + T binding, clear it or choose another key. To opt in, set `"Babel": true` in VoiceSliderServer.json and restart the mission. In the Faction Manager add language names to each SCR_Faction under Voice Slider - Babel. On a character's GRAY_BabelComponent, a nonempty list replaces faction languages by default. Check **Add to faction languages** to extend them instead. A character adding German to an English faction starts in English and understands both. Duplicate entries are ignored. Spectators bypass Babel for both sending and listening. The first nonempty name is the default. Exact spelling matters. Empty unit lists inherit the faction. Unconfigured listeners or speakers stay clear. The server computes the next valid language. Changing language or direct volume previews the spoken language between the mode and range for 2.2 seconds. Speaking alone leaves the HUD hidden. Listening always uses every known language. A disabled Babel component or an empty effective language list leaves the middle blank. Radio adjustments temporarily use this space for L and R.

## Incoming speech indicators

When a keyed radio carries background sounds during a speech pause, a successful effect start or continuing engine loop refreshes the sender's normal frequency row. Speech and effects share one row. An empty press, a stop command, failed playback and an overheard loudspeaker do not open a row. The receiving dial, tuning, duplex policy, mute and volume checks still apply. This is a local display update and adds no network traffic.

The incoming VoN overlay checks the local mix before allocating a row or adding to the overflow count. Direct speech checks the same sampled path and zero-gain cutoff as the audio graph. With acoustics off, it checks the speaker's selected profile and current separation. Radio follows the actual receiving transceiver and can appear without a replicated character. The spectator key selects Spectator Volume. A spectator's direct copy never gets a row.

Logical IDs 1–4 would round to zero on the stock MHz display. They show as **CH 1** through **CH 4** and keep their exact IDs for routing and overflow promotion. Intercom and outgoing preset labels take precedence. A muted private headset hides its own row without hiding unrelated calls. During spectator pauses, the shared mix keeps the last shared dial's level and ear while that tuning remains valid. Independently marked headsets retain their own controls.

Visible incoming rows are rechecked every 75 ms during speech and fade-out. The check runs locally. Native server UI restrictions and other mods can suppress additional rows. Outgoing capture and editor announcements retain their native behavior. This uses routing and gain state, not a microphone level or ambient noise threshold.

## Direct speech

On the [direct voice prototype](DIRECT-VOICE.md) these profiles set the maximum reach. At a Humvee window, start at Normal. The nearby driver should hear a distinctly muffled voice through the glass. Yell carries farther. Shot-out glass, an open gun ring or an open door let more consonants through. Unknown sealed surfaces pass a quiet murmur. A closed BTR can still block a shout at arm’s length. Headsets and radio use independent routes. In houses, Reforger’s room filter softens speech without an extra Slider gate.

| Mode | Cutoff | Full level through | Close mixer power |
| --- | ---: | ---: | ---: |
| Whisper | 1 m gap | 0.65 m gap | 0.125 |
| Quiet | 5 m | 1.50 m | 0.30 |
| Low | 20 m | 3.33 m | 0.60 |
| Normal (default) | 40 m | 5.83 m | 1.00 |
| Raised | 60 m | 7.50 m | 1.05 |
| Loud | 80 m | 9.17 m | 1.15 |
| Yell | 100 m | 10.83 m | 1.25 |

The reference is ACRE2 [selectable B](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_core/XEH_preInit.sqf#L72), its [distance table](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/extensions/src/ACRE2Core/FilterPosition.cpp#L18) and [slider scale](https://github.com/IDI-Systems/acre2/blob/549822ee5675bcb056beb0bc54207cd2969d4d78/addons/sys_gui/fnc_setVoiceCurveLevel.sqf). The table follows a capped inverse square with a reference distance of 8.33 m before scaling, then ends at 150 units. We use the midpoint scale of 0.7 for Normal and 1.3 for Yell. The character prefab specifies the other near distances to keep short-range speech usable. The seven HUD cutoffs take precedence over ACRE2's longer tail.

Only the local controller runs a mixer. Body or ownership changes bind and release the input actions. A change to an ear, a level, the active set or a route wakes it. Repeated packets on the same unchanged route still extend its lifetime. The mixer can reuse the gain decision made earlier in that frame. Different dials and changed permissions are checked immediately.

A quiet listener without marked speakers wakes at the distance-sampling interval. A local key, active receiver, live diagnostic trace or requested benchmark needs faster updates. A marked character also needs a check each frame because native voice can sample the character signal before the next receive callback. The marker check is independent of the slower distance and equipment checks. See [listener timings](RADIO-EXPERIMENTS.md#stock-radios-and-listener-load).

The listener samples every 75 ms. Beyond the full-level radius, Quiet through Yell use inverse distance in amplitude (exponent 1). The earlier inverse-square prototype made Yell hard to hear by 40–50 m. The last 10% of the range adds a smooth fade to zero. The direct shader stays flat through 125 m. Spatial positioning, occlusion and the server delivery radius still apply. Whisper keeps an empty HUD bar.

Whisper alone estimates the gap between characters by subtracting a fixed 0.5 m from the distance between their origins. It keeps its close level through 1.15 m between origins, then fades smoothly to silence at 1.50 m. This approximates body depth without tracking head poses. The 1 m HUD label describes the estimated gap. A positive m_fBodyAllowance opts a profile into this single fade instead of the distance exponent and end taper.

The marker has 26 direct levels with extra resolution at low volumes. Each of the two gain stages uses the square root of the encoded value. These are mixer settings. Perceived volume and final output also depend on Reforger’s filters, the listener’s controls and the playback device. Keep the signal, script and graph together. A single stage measured zero at 35 m on Normal and 75 m on Yell. Rounding can still silence the final fraction before the cutoff.

Workbench measured peak amplitude relative to Normal at 1 m with a stock speech sample and simulated distances. All seven modes measured zero at their cutoffs. These checks isolate the audio stages. They cannot establish perceived loudness or network delivery.

| Voice and distance | Inverse square (Range138) | Current (Range140) |
| --- | ---: | ---: |
| Normal 10 m | 35.6% | 54.8% |
| Normal 25 m | 5.5% | 22.4% |
| Normal 40 m | 0.0% | 0.0% |
| Yell 25 m | 22.2% | 44.7% |
| Yell 50 m | 5.4% | 22.4% |
| Yell 75 m | 2.4% | 17.3% |
| Yell 95 m | 0.8% | 5.5% |
| Yell 100 m | 0.0% | 0.0% |

One per-character marker carries gain, language and the direct filter selection in either vehicle state. The ten Babel filters operate on the voice stream before direct and radio volume. A listener who knows the spoken language hears the dry language path. For unknown speech the native chain selects upper speech frequencies, applies fixed 3640 Hz amplitude modulation, retains the lower sideband and restores level. The previous sweeping flangers, rhythmic gating and delay taps are removed. Babel requires the sender's replicated character. It cannot reliably identify an out-of-replication speaker. This is a gameplay effect and provides no confidentiality.

## Babel listening test

ACRE2 [routes unknown speech](https://github.com/IDI-Systems/acre2/blob/master/extensions/src/ACRE2Core/updateSpeakingData.h) through [BabbelEffect](https://github.com/IDI-Systems/acre2/blob/master/extensions/src/ACRE2Core/BabbelEffect.h). Its fixed carrier works out to 3640 Hz. The Reforger approximation uses a native tremolo with that fixed frequency. It also needs extra input rejection because the native effect passes part of the original signal. Four high-pass sections at 2600 Hz and four low-pass sections at 1390 Hz suppress that component. The shelf compensates for level loss. The Audio Editor's tremolo control only advertises up to 100 Hz. Retain the authored value and check the saved graph after editing.

The integration addon assigns player 1 English and player 2 German in the test world only. The production addon retains faction and character settings. Babel99 compared two stock spoken lines, including dry references and controls with the modulator absent. Projects 63 and 69 match the selected filter chain. The language control uses signal node 112653. The earlier node 92401 gave dry output even when unknown was set. Meters show signal levels, not word recognition.

## Radio and nearby events

All dials on a keyed handheld or shared vehicle rack follow the [duplex policy](../scripts/game/Radio/GRAY_RadioDuplex.c). The first valid key reserves a physical rack transmitter for one operator. Another crew member can key a second installed set or use the wired circuit. Full duplex allows reception on the busy set while preserving the single transmitter. Release, leaving, switching sets and expiry clear the claim. The client releases a conflicting key when the server’s busy update arrives. A native stream may start before that update.

For a replicated speaker whose RF must be silent, slots 96–121 and 124–149 reproduce the direct-gain and language banks 80 slots higher, mirrored about 8191 in a vehicle. Both radio gates and the unmarked return reject that marker. With [FM capture](RADIO-PHYSICS.md#multiple-transmitters) a marked voice can use a fraction of its usual gain only when direct speech is already silent. The same restriction protects the strongest voice when gain is shared. A second eligible route from the same speaker takes priority. Several unmarked voices share one return, so an allowed voice can also let a blocked one through. The [diagnostic view](RADIO-PHYSICS.md#duplex-and-capture) flags this case.

Each living headset caller with a usable body marker gets the ear and level of the receiving dial before voices are summed. The best non-inhibited route wins if the same person reaches several receivers. The mixer refreshes that choice on packets, retunes, volume and ear changes. An expired call releases its headset assignment. Slot 80 still identifies spectator speech. Living voices keep radio processing through overlaps and callback gaps, including at equal master levels.

The first audio block can precede the receive callback. On spectator entry and after radio inventory changes, the listener primes the fallback for clean chat or for a separate field receiver. Private loudspeaker and headset returns are excluded. Streams without a usable marker then share the most recent unmarked receive key through pauses. Two overlapping unmarked routes cannot be separated. The listener checks the fallback and stereo controls once a second while observing. See the [spectator replay](RADIO-EXPERIMENTS.md#spectator-speech-and-monitored-radios) for limits on dropout suppression.

Each headset bank holds 64 slots. Its start is 192 plus 64 times the direct gain index, with 26 added to the index for unknown speech. A vehicle uses 8128 minus that start. Offsets 1 to 20 select both ears, 21 to 40 select right and 41 to 60 select left. Zero dial volume uses the RF-closed bank. Each slot preserves player volume across all three direct filter states. The headset reads the dial and ear separately. The headset gate excludes the common return. Only the selected side gets the single-ear gain of sqrt(2). The direct path still follows distance, acoustics and language, so a nearby person can also be audible in the world.

The common return follows the receiving transceiver for one caller without a body marker, including alongside an independently routed headset. When two callers both need that common return, the lowest active level wins and conflicting ears play in both ears. Native mute, power, encryption and proximity settings are unchanged. Combat and motor returns have independent stereo buses. Each folds its source down to mono and sends it to the receiving dial's selected ear, with the same single-ear gain compensation as voice. A change of ear stops old transient tails and restarts an active motor for the remainder of its original lease. External speaker returns use the box's balance at sample start.

### Vehicle background audio

Only a keyed radio runs the local pickup. A seated transmitter uses their vehicle in any seat. Coverage from the game adjusts the level. The strongest running source wins. Outside motors retain full pickup through 5 m. Source strength before cabin loss sets a smooth 30–50 m fade radius using simulation state and, for engines, a small shared engine meter correction. While seated, outside sources are reduced to 55%. The receiver tapers idle compensation below step 36 so a weak signal can fade to silence. A client registry of local vehicle sound components supplies candidates every 400 ms during transmission. Dedicated servers never run this search. No voice audio, position or filename travels in the effect packet.

The vehicle sound component's Filenames property selects the bank. Thirteen stock engine projects and two rotor projects map to their own recordings. Variants that share a project inherit its profile. Unmapped vehicles with native simulation use a generic light, heavy, tracked or rotor bank. Fixed-wing engines use a generic engine scaled by throttle. Fully custom simulations and vehicles outside replication without a local source may be silent. Rotor speed, RPM, load, seat coverage and the shared engine meter approximate microphone level. For remote helicopters use the native MainRotorRPM and MainRotorRPMScaled signals alongside physics. A UH-1H proxy reported zero physical RPM while the audio signal read 324. Vertical velocity changes trigger suspension sounds for occupants and for a transmitter on foot within 12 m of the selected running ground vehicle. The meter is shared and cannot isolate individual seats. No random impacts are scheduled.

A sustained motor reserves one low-priority slot and allows one outgoing sound to overlap during a transition. The sender puts motion in bits 22-27 of the existing command. Zero is reserved for the radio stop. Values 1-63 describe engine revs with throttle, load and brake corrections, or rotor speed and flight speed. The server validates these bits only on motors. Use matching versions across peers. The existing 400 ms update interval and relay budgets still apply.

The receiver overlaps adjacent RPM banks using a 500 ms bank attack and a 300 ms outgoing fade on acceleration or 450 ms on deceleration. The fade API takes milliseconds. The same bank uses a 360 ms outgoing fade during variation. A sustained note gets a new randomized offset, pitch and level on the first update after a 1.7-3.4 s timer. The approved microphone chain remains shared with combat audio. Engine shutdown requests an 800 ms fade. Releasing PTT cuts the outgoing layer and requests a 45 ms fade on the active sound. The server sends the stop through the last admitted transceiver on release, subject to ordinary radio checks and the listener budget. A 950 ms lease covers a lost stop or interrupted session.

Jolt events have a 340 ms cooldown. Native crash and destruction meters take precedence. A sharp rise on Vehicles_Impacts or a sudden loss of chassis speed can supply a fallback collision after a 110 ms delay. The speed check requires a loss of at least 3.2 m/s and at least 32 m/s² over a sample of 75–160 ms. Native impacts suppress the pending fallback. Explosions_SubMix provides a similar fallback for blasts.

### Combat audio

The combat relay monitors 147 event IDs across 90 project pairs. These cover gunfire, explosions, projectile flybys, cracks, strikes, crash impacts, small, medium and large vehicle water impacts, and building destruction. Meter levels include native game attenuation. Return graphs use original game resources through the VON input. Vehicle destruction and crash impacts get a 1.75x amplitude boost before the peak cap. Hard contact approximates the unknown surface. Encoded level selects the body damage layer for each stock vehicle class.

### Shared radio microphone

Private **Both** playback of built-in events uses the native mono-to-stereo filter at the end of the receiver chain. The 6 ms delay and 23% wet control approximate the subtle B audition. Left, Right and public speakers explicitly reset the wet control to zero at event start. A speaker remains directional even when its gains happen to match. Each event uses one playback handle. This stage leaves live speech and the network payload unchanged. Verify the stereo spread, mono fold-down and silent ear in a fresh client before release.

All 91 local return projects share the 215 Hz microphone input, pressure-driven clipper and fast compressor in [Relay/Microphone](../Relay/Microphone). Overload reaches full drive at step 32. Each sample keeps the existing 88–100% overload and ±8% amplitude variation. The [receiver filters](../Relay/Receiver) follow the voice graph's microphone, limiter, digital damage, speech band, de-emphasis and output stages. [Receiver controls](../scripts/game/Radio/GRAY_RelayReceiver.c) select the same transmitter and receiver response as speech. The live carrier already supplies noise, so a burst adds no extra hiss generator.

A matching call supplies its current gate, capture share, equipment and filter settings. During silent PTT the listener samples a separate propagation path only on delivery of a batch. It can use an existing hardware report when the sender is outside replication. An unlocated sender gets the receiving set's response without an invented distance. Playback can refresh the [incoming frequency row](#incoming-speech-indicators) without creating a voice callback or opening the voice bus. A native sample holds its controls until a new play or motor refresh. See the [verification scope](RADIO-EXPERIMENTS.md#radio-event-returns).

Most transient effects start at 0.70 times the sender level, with a 0.96 ceiling after variation and blast emphasis. All background effects get a 25% amplitude boost (+1.94 dB) after that ceiling, including engines, motion, gunshots, impacts and explosions. The listener multiplies that amplitude by the dial, radio, player, ear and receiver gains. The event bus takes linear amplitude. Actual loudness relative to speech depends on the sample and the speaker's microphone. Each event has its own dynamics, so a blast does not duck live speech. These are gameplay settings informed by the [H-250A/U handset](https://products.electrovoice.com/binary/H-250%20AU%20EDS.pdf) and the [GE transmit limiter and post-filter](https://www.repeater-builder.com/ge/lbi-library/lbi-38546a.pdf). They omit world reverb. The meter conveys loudness and event type, without the actual source direction or microphone waveform. They do not tag themselves for pickup. Sample variation and representative surface and velocity parameters can make the replay differ from the source. No bystander microphone audio is forwarded.

The AK-74, AKS-74U, M16A2 and M16A2 carbine have separate normal and suppressed shot projects. The game selects the event and the sender measures its attenuated peak. The same pickup threshold and gain curve apply to both. A suppressed muzzle never generates a distance-only replacement if its sound is below threshold. Other barrel attachments follow changes audible in the metered project. The relay does not infer a new sample from the attachment name.

Custom projects inheriting stock shot or explosion SoundClass configurations also inherit a meter unless they override it. An inherited meter retains the measured level but uses a representative sample. A suppressed weapon without a compatible meter needs separate integration. For unmetered unsuppressed fire the scripted muzzle callbacks can supply the shared M16A2 return after 95 ms. A fresh native explosion peak can supply a generic blast after 100 ms. A recent matched attack of that class suppresses the fallback. Overlaps can coalesce. Optional pack audio can extend the catalog at build time. Pack projects retain their original signal contract and need matching graph changes to use the receiver filters. Return sound nodes clear inherited meters to prevent pickup loops.

The transmitting client samples at a 16 ms target interval while the local controller has an active channel or long-range radio press, including microphone silence. Direct speech, intercom and spectator transmissions do not start pickup. Each press has a serial that the server checks before forwarding effects. The server validates ownership, power, rack access and budgets but cannot independently verify a physical keypress. The native radio message identifies the receiving radio and dial on delivery, so background effects do not require a recent voice callback. Speech mixing still follows actual VoN reception. Shot detection uses a dip and renewed rise in the game meter, so a burst can retrigger before its tail falls silent. Sounds sharing one meter can merge. Crash pickup starts at 0.075 and uses impact level to drive the replay force. Native events follow the attenuated game meter with a smooth ramp above onset. Explosions start at 0.065 and have no additional distance cap. Shared explosion pickup holds the highest level during the 100 ms detection window. Only fallback muzzle callbacks use a geometric fade to 50 m (18 m suppressed). Local suspension jolts fade to 12 m.

Batches carry at most four events. The client and server separately limit a sender to 16 batches and 32 events in a rolling second. The authority also limits native dispatches with an eight-batch burst and a rolling one-second cap. Under contention the next 100 ms favors senders that have waited longer. No effects queue for later. Before forwarding, the server caps each listener across all transmitters at 24 batches and 48 effects per rolling second. Both ends pace bursts and drop excess cues rather than queuing them. These caps affect combat effects only. Native radio delivery and eligibility checks happen after the shared dispatch limit and before the listener limit. Separate frequencies share this budget. A dropped engine stop falls back to the receiver timeout (950 ms from the last accepted motor update). The receiver checks the current native radio route, applies its own transceiver gain on playback and releases sounds on mute, power loss or retuning. Already delivered one-shots can finish after release. Nonzero slider changes affect the next transient. Keep the same build on all peers. Other mods overriding the same source audio projects can interfere with pickup. Do not load the old SliderPeerChecks diagnostic addon alongside this build.

## Verification on Reforger 1.9.0.42

**31 December.** The [mixer and cabin checks](RADIO-EXPERIMENTS.md#31-december-script-cost-and-delivery) used live Workbench dials and character signals. A receiving transceiver can reuse its master and headset code during one caller loop. Clear both on each pass and recheck the chosen dial, terminal and caller permissions. Keep the body marker, gain, mute, language, capture and spectator decision per caller. Compare alternate routes during monitor and volume changes. The two-owner run also checked shared rack access and separate intercom rights. These tests leave audible parity open.

Motor147 and Motor148 used a peer as transmitter and Workbench as receiver on Everon, over 13 km apart. The fixture drove radio press state and the pickup poll directly. It measured LAV25 idle and UH-1H rotor returns with the remote body outside replication. The explicit stop released the loop and a subsequent single unrefreshed motor command expired after 957 ms. An injected firing candidate and blast level produced one fallback each, and matched attacks suppressed both in the control. Synthetic test inputs do not verify every mod's callback behavior. No live microphone comparison or large-server benchmark was performed.

The baseline is 065a68e. Restorable archives contain a SHA-256 manifest, the separate fixtures, logs and source. GraySliderIntegration is a test-only addon. Its automatic tests are disabled by default. The stored peer test uses two local TTTPeer clients, microphone capture for 12 seconds and the dedicated SliderDistance test world. Run it only in that isolated environment.

* Slider-Integration.txt and the HUD capture cover graph initialization for all 144 entries, overlap gain 0.5 → 0 → 0.5 → 1, language selection and an actual projectile crack and hit. This run predates the final close-range tuning and profile labels.
* Slider-Integrated-Network.txt records one radio transmission that began 1 m away. The listener saw English change to German while near. Direct gain was 1 and radio gain 0.5. After teleport, the sender logged its new location about 13.1 km away and the listener lost the body. The immediate server read still showed the old position. Four samples showed zero radio gain before recovery to 0.5. Seven filtered playback handles were valid. This run predates the six-level tuning. These readings measure control state, not captured microphone audio. The local server reported missing BI backend identity during connection. Both clients completed the test.
* Slider-Gain77.txt measures the earlier three-level tuning with a fixed stock breath sample in place of the microphone in a copy of the direct graph. The test fed simulated distances through the production profile code. At 1 m the post-gain peaks were 0.02490, 0.02878 and 0.03211. Quiet at 3 m measured 0.02488. Quiet at 5 m measured 0.02034. Off and all three cutoff distances measured zero. Slider-Static.py checks all 104 gain and language marker combinations plus unowned values.
* Slider-Gain78.txt covers the six settings before the Off position was removed. The default was 40 m. At 1 m the measured peaks rose from 0.02491 through 0.02730, 0.02872, 0.02938 and 0.03085 to 0.03225. Quiet measured 0.02490 at 3 m and 0.01701 at 4 m. Off and every configured cutoff measured zero. Slider-Yell-100m.png records the six-segment HUD.
* Ear-Results.txt records two passes through 32 MHz left at 80%, 41 MHz right at 50%, 32 MHz left at 80%, then both ears at 80%. The test used a fixed sample and combat replays. It checked native mixer input variables. Ear-HUD-right.png shows the right ear highlighted. Physical headphone separation and live simultaneous radio inputs still need a listening check.
* Still for listening tests are subjective intelligibility, different live frequencies overlapping, unreplicated Babel, release transients, repeated respawn and performance on a populated server. The native per-stream limitation remains.

---

# Historical routing investigation

The following records the earlier prototype and superseded settings.


Reforger 1.9.0.42. Standalone prototype. The original slider is preserved at tag `slider-pre-routing-20261222` (9423e2f). No Lobby changes are needed for this experiment.

## What the player controls

* T + wheel selects Direct off, 10 m, 50 m (default), or 100 m. These are playback limits. The server must already be delivering speech. At or beyond the selected range the direct gain is exactly zero.
* In the VON menu use left Ctrl + wheel or left shoulder + D-pad up/down for received radio volume, 0–100% in tens. This affects every radio on this listener together. The listener controls the radio voice and noise branch after filtering. Zero sets this branch to digital silence while leaving the direct branch and native radio settings alone. The separate roger beep and raw event are outside this control.
* Direct off leaves radio transmission available. Neither control stops microphone capture or guarantees that other clients never receive packets. For silence across both paths both must be closed. Already queued audio, replication latency and the 100 ms local refresh can delay transitions.

## Why zero could get stuck

The old OnReceive wrote a single WCS_VonRange for all talkers. A distant speaker could zero the mix for everyone. The next packet needed to reach the same callback to undo it. Missing remote bodies skipped both the update and inherited callback. Increasing the level also called ResetVON.

In the local game Ghidra analysis, 0x1402A2AD0 checks the sender record and packet count. It optionally updates position from the character, then calls 0x1407EE060 before dispatching the script event via 0x1402A42A0. A false return skips the callback. A muted receiver can take a separate path to the event without playback. Counting callbacks cannot establish audibility.

0x1407EE060 samples source inputs via 0x1407EE780 and appends data. With its +0x71 flag clear, it can return false when the audio handle query at 0x14090A450 falls below a threshold. 0x140143680 initializes that threshold to pow(10, -3). The query reaches a cached audio calculation at 0x140E78CC0. This supports a callback feedback failure. It does not prove that one specific mixer gain always drives that query. The prototype never uses 0.001 as an audible floor.

The controller now updates remote player gains from the player registry independently of callback delivery. It releases owned markers when a body changes or leaves. The direct speech branch defaults to zero. A separate stock 50 ms silence sample is connected in parallel to the direct shader at startup. It does not carry microphone audio or loop. Muted and out-of-range players have their owned markers released. The controller reapplies markers each frame because native vehicle updates can clear them. Two sets of 21 small offsets near the endpoints of IsInPlayerVehicle encode gain per character. These values are control data only. They preserve the nearest boolean endpoint and avoid Babel's marker pair. The radio slider writes a separate shared variable on input, after the voice and noise mix. There is no social mute, capture reset or OnReceive override.

## Audience limits

The dedicated server registers Rpc_SendVoiceData at 0x140280610. Its handler 0x140282780 iterates other players, compares squared distance to a component radius squared, and adds nearby VoN components. Eligible radio modes additionally construct a radio message and use spatial routing before dispatching the resulting entries via 0x1402821B0. Those addresses are build-specific static analysis, with no binary modifications.

The generated VoNComponent API exposes capture, communication method, transmit radio and notification callbacks. No recipient list, packet veto, decoded samples or per-stream playback handle was found. BaseTransceiver and BaseRadioComponent expose native frequency, range, power, key and mute controls. RadioSpatialSystem documents the server spatial cache. A missing replicated character can remove the signal source even when the receiver still has a sender record and radio path. Native stream inputs may retain previous values on source loss. Unmarked inputs now select silence. A stale value cached by the engine after losing a body remains a risk. Treat this as an audio effect only.

For actual group delivery, use dedicated tuned transceivers for each audience and enforce membership where the server controls radio configuration. Preserve native power, range and key checks. Keep the direct path in the design even during radio transmission. Frequency separation alone is not access control. A universal frequency plus a client mixer cannot guarantee selective delivery or reliable individual filtering beyond character replication. Do not force every character to replicate just for voice.

Babel and this slider both need the character VoN Filename and the same carrier signal. Keep them separate during evaluation. For integration use one graph and one owner encoding gain and language together. Test vehicle transitions and any competing signal writers first. An engine-provided per-stream input keyed by sender ID or a server recipient filter would remove the main limitations.

## Listener checks

**26 December 2026.** The [player converter](../sounds/VON/GRAY_PlayerLevel.sig) and [listener controls](../scripts/game/GRAY_VoiceSlider.c) use linear amplitude. 50% means half the sample amplitude (−6.02 dB). It says nothing about perceived loudness. A 50% player combined with a 50% radio control yields 25% before any additional gain or limiting. The 0–500% settings, mute, ear selection and the packed marker format stay the same.

For each run, 26 timed events used identical recorded speech through a copy of the VON graph in Workbench. We isolated the host process, stopped the local peer, aligned each phrase with its full-scale control on the same route and measured the sample ratio in the 400–3,500 Hz band. Both runs had zero discontinuities. No microphone or system mix was recorded.

| Player setting | Old radio | Revised radio | Old direct | Revised direct |
| --- | ---: | ---: | ---: | ---: |
| 25% | −24.09 dB | −12.11 dB | −24.31 dB | −12.14 dB |
| 50% | −12.06 dB | −6.04 dB | −12.08 dB | −6.10 dB |
| 150% | +7.03 dB | +3.50 dB | +7.01 dB | +3.47 dB |
| 200% | +11.97 dB | +5.95 dB | +12.02 dB | +5.96 dB |

The first comparison changed only the individual converter. In the second, 0.5 at the radio master, direct master and stereo inputs gave −6.09, −6.04 and −6.09 dB. The two-stage direct marker path also reproduced its encoded values. This measured the graph inputs independently. Direct distance tuning, related feedback sounds and live codec behavior need separate checks. All 104,208 ordinary and blocked markers, 1,002 spectator markers and seven boundary or foreign inputs passed the decoder checks.

The earlier Mix90 and Meter87 figures below are historical meter readings. Use the sample measurements above for transfer gain.

The listener snapshot includes meter logs and disabled fixtures. Mix90 used a stock voice sample in the same audio buses with manual marker inputs. Both paths measured zero at 0%, approximately half at 50%, twice at 200% and five times at 500%. Direct and Radio each muted only their own path. Pair93 played simultaneous radio samples with independent meters and then exercised the shared fallback with a simulated missing sender. Roster91 used a test identity in the live Players menu and reloaded a separate test file. A 375% preference followed that identity from player 2 to 72 while a replacement in slot 2 received 100%. Audio94 exercised native slider events and persisted 75% and 35%. Offline validation checked all 52,104 combinations of distance level, language flag, vehicle state and listener setting. Live account migration between authenticated servers and simultaneous distant microphone streams remain unverified.

## Peer Tool stereo checks

Dial109 retuned two native transceivers to the same frequency and verified distinct settings of 40% left and 70% right. Retuning after muting kept the volume at zero. The local confirmation event measured 0.033 for each single ear, 0.047 for both and zero with both outputs disabled. The meter combines both channels, so physical orientation still needs headphones.

Meter87 used a stock voice sample in a copy of the radio graph with direct playback disconnected. The variable, bus and shader sections matched production. The test used the production controls and supplied receive frequencies in script. On the Workbench host and connected peer, the 50% setting measured 51.1% and 48.8% of full amplitude. Mute measured zero on both. Switching from 32 MHz at 100% in both ears to 41 MHz at 10% in the left ear and back restored each setting. The amplitude meter combines both channels. A live microphone and headphones are still needed to verify physical left and right orientation.

## Current HUD checks

* Both volume indicators use the stock `ALWAYS_TOP` layer and end 180 layout units above bottom center. In a 1812 × 1455 Workbench viewport, raising them by 50 units moved their bottom edge from 28 px below the top of CSI's bearing box to 19 px above it. Both indicators stayed visible with the RHS PVS-14 mask enabled and disabled. The original panel overlapped the bearing, but this mask alone did not reproduce complete concealment.
* On the same build, the game’s voice up and down actions moved Normal → Raised → Normal. Whisper and Yell also kept the same bounds as the radio volume panel. In the G menu the speaker action switched on a PRC-68 stored in BDU trousers. A radio-less test character at 3 m qualified in storage, in hand and back in storage. At 22 m the character was ineligible and both speaker gains were zero. Switching off stopped the scheduler. This was a server selection and gain check without live speech.
* Optional radio PTT slots passed two Workbench runs of 20 checks. On each slot the test assigned a dial, replaced it with the second, verified transmitter selection and release ownership, then cleared it. The test intercepted capture before the microphone opened and used the production transmitter setter. Primary selection and tuning stayed unchanged. With the pause menu disabling VoN, neither dial qualified. Physical remapping, G-menu input and on-air reception remain manual checks.
* A stock AN/PRC-68 accepted 42 and 51 MHz after 749 and 752 ms. The native confirm action committed 51 MHz immediately. The wheel exposed both Enter bindings. Decimal and compact input, Backspace, invalid entries, hover loss, scrolling, retuning elsewhere, close and reopen passed. The private fixture used game actions and handlers without physical key presses.

* Language-Minimum-Verified.txt records simulated transmission in Workbench. English and German appeared while speaking. Idle, disabled and unconfigured cases cleared the field. The six profile cutoffs measured zero and scrolling below Quiet stayed at 5 m.
* Language-Radio-HUD.txt records passive frequency changes with the preview closed, a volume adjustment opening it, and updates to 32.025 MHz at 100% and 32.000 MHz at 70%. The preview expired on schedule despite a refresh after 1.5 seconds. These checks supplied frequencies directly to the HUD tracking code.

## Earlier evidence and multiplayer acceptance

Workbench loaded the slider test world in edit mode, reloaded scripts and resolved the controller component, audio project and all four profile distances. Reload also logged an unrelated reference to the unloaded Babel world and a PacejkaPlotTool leak. Offline checks covered all 42 signal intervals in float32, six unmarked/foreign inputs, audio connections and the distance recovery model. Subsequent two-client testing used a separate local addon and a direct-output amplitude meter on the receiving client.

### Starting the stream with zero voice gain

Ghidra shows 0x140E78CC0 caching an audio estimate, with 0x140E76250 recursively accumulating child contributions. The branch cutoff at 0x14229DEB0 is initialized to approximately 0.001012 by 0x1401435C0. The separate callback cutoff is 0.001. The stream code checks the existing handle at 0x14090B110 and reuses a matching mode and stream ID. Changing mode can cause a new sound to be opened. The signal setter at 0x140A40F50 ultimately reaches 0x140A21630 which flags changed input values. These observations support the startup hypothesis. There is no native patch or radio reset in this implementation.

On the same local pair, defaulting the direct bus to silence gave no receive callbacks or mouth signal even with the sender at 50 m and the receiver one metre away. An intermediate trial initialized the converter at unity and explicitly wrote zero for mute. This restored reception and recovery but allowed a brief burst on PTT release. That trial was rejected. A distinct GRAY_Slider.acp path avoids shadowing the stock resource. Open the slider as the active Workbench project to rebuild its resource database after moving audio files. Restarting a project that merely depends on it left a stale path during testing.

In the intermediate unity trial, the sender began muted, selected 50 m, muted for eight seconds, then returned to 50 m. Receiver output peaked near 0.156 before and 0.160 after. Seven full one-second windows during mute measured 0 across 210 samples. Transition windows can include buffered output. A shorter run had five additional nonzero samples in the first full window after switching off. Sampled amplitude is not a bitwise recording. The VONAmplitude signal drives facial animation upstream of the direct gain bus and can remain active at zero output. Use a post-gain meter for mute tests.

With the silent branch and zero default, the next run started muted, enabled speech, muted again, released and re-keyed PTT while muted, then enabled speech. Eight consecutive full one-second receiver windows (240 readings) were zero across release and re-key. Speech returned without using the radio. This was an instrumented copy of the production graph with a VON_DIRECT amplitude variable, using two Workbench clients on the same PC. The meter samples at about 30 Hz. Sub-frame transients and listener-perceived quality require separate checks.

A second run left direct capture on across a 12.3 second mute, using the final controller that releases markers at zero. All 12 full meter windows (360 readings) showed zero, and the meter rose again after unmute. The server logged intermittent gaps in incoming voice during that run, including at the first unmute, so this does not establish a precise wake-up latency. No test used radio to reset direct voice. That run used a silence sample on the direct shader only. Separate radio-only recovery needs a dedicated test.

### Superseded native mute experiment

In a two-client check at 150 m on 32 MHz, the listener changed the slider from 100% to zero and back during one held transmission. The listener reported normal speech, silence and normal speech again. The instrumented VON_RADIO event showed 7 active samples in the transition window, then 60 consecutive zero readings in the two full muted windows and 29 active readings in the first restored window. This checks the slider method and receiver, without testing wheel bindings.

At 2 m the listener lost nearby speech as well. Two complete windows of the combined event measured zero. Native mute bypasses the shared stream before the direct and radio branches split, so this approach was removed.

### Beyond character replication with native mute

On Everon the server measured 13,111.8 m separation and reported 50,000 m radio range on both radios. Each client reported 49,984 m. The listener still had the sender body at the first one-second reading, then had no sender body before, throughout and after the mute. With the body absent the meter recorded 30 active samples immediately before mute, 60 zero samples across two complete muted windows after buffer drain, and 29 active readings in the first restored window. The listener confirmed the sequence. This verifies recovery after losing the body during speech. Starting a fresh transmission with the body already absent remains untested.

### Separate radio gain

The older a38168b receive hook wrote a shared ChannelVolume on every event. Its lookup returned unity for a null receiver. A direct event could therefore reset an ongoing radio mix. Only listener controls and lifecycle cleanup write the new shared radio gain. This is a single listener setting across channels.

In embedded Play a generated steady source through the radio processing chain stayed at unity with variable node 92175 despite correct script readback. Node 93214 tracked the requested changes on the same bus. This result applied to the earlier mono bus. The current stereo bus uses live inputs 2 and 3 with variable nodes 104478 and 105502. The legacy GRAY_RadioGain variable remains available for old meter projects and does not control stereo playback. The engine reason for the difference is unknown. Both shaders have a parallel silent startup sample so zero does not require shutting off reception.

With a copy of the slider variable config and test-only meters, the isolated radio branch measured zero on startup, 0.054-0.057 at half gain, zero again and 0.079-0.083 at full gain. A second mix with a parallel unattenuated voice path stayed around 0.055 during both zero windows, matching the unchanged reference. These are engine meter readings, not linear PCM samples. The two-client overlap retest placed players about 2 m apart. During one radio transmission the listener heard both paths, then nearby speech alone, then both again. The receiver reported gain zero and native mute off during the middle interval. Combined output stayed active for all 90 readings in the three windows ending during mute. This confirms continued voice alongside the listening report. The combined meter cannot independently quantify radio leakage. In the approach test the receiver started logging before placement completed. The first two readings were at 1 m. The remaining distances went from 150 m to 2 m and back to 150 m. Radio gain read 0.5 throughout those changes and reached 1 only at the scheduled nine-second change. The listener heard the increase but could not distinguish the direct contribution. The meter covers the combined output, so this confirms control stability only.

### Overlap during abrupt replication loss

In the first Everon run using the revised mixer, the transmission started during spawn. The receiver had the speaker for three successive readings and the server measured 1 m separation shortly after the mute began. The receiver then lost the remote body during the same transmission. At radio gain zero, the last two complete windows each had 30 active readings with peaks of 0.103 and 0.097. The listener heard direct speech. The server first confirmed 13.1 km after the mute ended. This is a failed abrupt-transition check and does not establish the behavior of a transmission started at long range. A stale direct marker is a possible cause.

### Long-range radio-only retest (8C)

The server logged 13,113.2 m separation before capture began. Both radios had 50,000 m server range. The receiver reported no remote body throughout the timed check. Gain changed from 1 to 0 and back to 1 while native mute stayed off. After six active samples in the transition window, two full windows measured zero across 60 readings. The next window had 21 active samples and a peak of 0.261 before the speaker stopped. The listener confirmed silence and recovery during one transmission. This passes the settled long-range case. It leaves the abrupt loss during nearby speech above unresolved.

### Further checks

Use three clients on a dedicated server with the slider alone. Record isolated voice output or meter it before ambient mix. Require zero signal for the muted path after buffers drain, including push-to-talk release. A quiet residual fails.

1. Hold direct continuously and cycle 50 → 10 → off → 10 → 50 at 5 m. Verify recovery without releasing PTT. Walk out and back at each range.
2. Overlap a muted and audible speaker. Reverse packet order and swap profiles. The audible voice must remain unchanged.
3. Separate the radio sender beyond direct range. Cycle radio 100 → 0 → 100 during one transmission. Repeat beyond character replication, then return, respawn and change vehicles.
4. At close range mute each path separately and then both. Test held speech and release. Repeat with different radio frequencies, power off and a user-muted player. Compare with vanilla.
5. Check frame cost at mission population. Reject deployment on stale audio, gain flutter, marker interference with vehicle sounds or cross-speaker leakage.
