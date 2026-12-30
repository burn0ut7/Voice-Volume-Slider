# Private calls, dispatch and radio monitoring

[Radio architecture](RADIO-ARCHITECTURE.md) tracks release status. [Service trials](RADIO-EXPERIMENTS.md#private-services-and-remote-reception) describes the evidence and its limits.

## For a mission maker

Players dial on the existing V60. Ordinary seven-digit numbers ring the other handset. A private room connects approved callers immediately. A listening post takes the output of a specific field set to the phone earpiece. The player's tactical dial, its key, the speaker switch and the crew intercom remain independent.

1. Issue the [V60](../prefabs/Items/Equipment/Phones/Phone_V60.et) and give it a unique preferred number if the mission uses a list of approved SIMs. Check the actual number on the handset. A duplicate gets a different number.
2. Place [PrivateDispatch](../prefabs/Services/PrivateDispatch.et) for a conference. Its default number is **200**. Set its faction key to `US` for a US dispatch net, or fill in the SIM list. Enter **200** and press Call on each approved handset. Only the joined phones share the call. Hang up to leave. Operators may mute themselves. Public speaker output is disabled for private services.
3. Place [ListeningPost](../prefabs/Services/ListeningPost.et) where the receiving antenna should be. Its default number is **210**. Set access explicitly. The built-in receiver starts at 46.000 MHz with the prefab's authored key. Match the intended field network. To listen to an existing set, give that stationary radio an entity name, set the service's radio field to the same name and choose its one-based dial. Dial **210**. Lift the phone as for a normal call. The microphone stays off on that connection.
4. Place [CellSite](../prefabs/Services/CellSite.et) at ground level if phone coverage should depend on infrastructure. The height is measured up from the entity origin. One site enables coverage rules for the rest of the mission. A world that has never registered a site keeps the previous map-wide V60 behavior. A world that loses its last site goes offline.
5. Keep the service and site entities in the server's world. They are logic entities and bring no new models. Use existing props for buildings, towers and power equipment. Give supply and radio entities stable names and load them with the service. Move the physical field receiver for a new listening point. Cellular tower coordinates are read when the site registers.

| Editor field | Effect |
| --- | --- |
| Service number and label | Use a unique one to six digit number. Preserve leading zeros. The V60 label is limited to 16 characters. Reserve the number across the mission, including preferred phone numbers. Ambiguous service destinations refuse the call. |
| Faction and SIM list | A comma-separated list identifies the physical phones. If both fields are present, the holder must meet both conditions. Both empty means no access without an explicit server grant. A number alone never grants access. |
| Capacity | Defaults to 8 concurrent members. The supported range is 1 to 128. This is a connected-member limit per service. Choose the number of people who need that room. |
| Service power | Switching the service off ends its calls. Switching the monitored field radio off also ends that feed. Retuning silences the old frequency immediately and follows the new setting on the next check. A selected field set must stay out of inventory. |
| Site supply | An optional exact world name. A missing or deleted source, a destroyed damage component or an offline site prevents attachment. An electrical switch can drive `SetOnline` on the server. |
| Height, transmit EIRP, receive gain and reserve | Defaults are 30 m, 43 dBm, 9 dBi and 10 dB. The last three are editable installation assumptions. Raising base transmit power can only help the downlink. |

The authoring defaults intentionally leave new services closed until access has been configured. Neither a site nor a dispatch room is required to use ordinary calls. Services are dialled by number. The phonebook and SMS remain person-to-person and existing group messaging.

## Server integration

Use server-owned mission actions to approve a holder. For example, after the mission has resolved the player controller and authenticated the role, use the actual service entity.

```c
void UpdateDispatchMembership(IEntity room, SCR_PlayerController pc, bool admitted)
{
    if (!Replication.IsServer() || !room || !pc)
        return;
    GRAY_PhoneService service = GRAY_PhoneService.Cast(room.FindComponent(GRAY_PhoneService));
    if (service)
        service.SetMember(pc, admitted);
}
```

An explicit grant or denial overrides the roster fields for that controller and body. A denial drops only that operator. A replacement body or controller needs a fresh decision. Use a closed room and issue explicit grants when access must follow a role. A SIM-only rule follows the item on transfer. The current session still ends if that handset leaves the operator's hand.

The server owns `GRAY_PhoneService.SetOnline(bool)` and `GRAY_CellSite.SetOnline(bool)`. A caller cannot submit a key, audience, listening position or transmitter identity. A dispatch member gets an individual call token and a common active-room bearer. A stale hang-up cannot end another call. Individual calls allocate a distinct bearer before ringing and turn both native transceivers on only when the call is answered. The pool contains 1,000 channels. A reused frequency has a different session key. These are game routing controls and do not provide cryptographic confidentiality.

The V60 prefab lists 100 km. [RadioReach](../scripts/game/Radio/GRAY_RadioReach.c) replaces that value at runtime. The normal server value `RadioDeliveryMetres = 0` covers the map diagonal with 1,000 m of altitude allowance, clamped to 5,000–65,504 m. A lower explicit cap can leave two covered phones connected but unable to hear each other across that cap. Check this before authoring a cross-map service. Cell sites perform no audio forwarding. A change of serving cell leaves the current call and talk controls alone. The listening post must itself receive the field transmission.

## Coverage model

The server evaluates the weaker direction of a GSM 900 link using 902.5 MHz up and 947.5 MHz down. The mobile transmits at 33 dBm. Small-mobile and normal base-station reference sensitivities are −102 and −104 dBm. See the [GSM 05.05 power table](https://www.etsi.org/deliver/etsi_en/300900_300999/300910/07.01.01_60/en_300910v070101p.pdf#page=10) and [receiver sensitivity table](https://www.etsi.org/deliver/etsi_en/300900_300999/300910/07.01.01_60/en_300910v070101p.pdf#page=28).

[CellSite](../scripts/game/Phone/GRAY_CellSite.c) uses the [small and medium city Hata median loss model](https://help.altair.com/winprop/topics/winprop/user_guide/proman/propagation_models/proman_prop_model_hata.htm) with a nominal 1.5 m mobile antenna, a 30–200 m base and a 1–20 km distance interval. For closer players the curve joins continuously at one kilometre using a 20 dB per decade slope. The 20 km model limit, site reserve, near-distance rule and dominant ridge correction are simulation choices. This does not simulate GSM signalling, individual buildings, tower time slots or a measured terrain-specific coverage map.

The server shares the list of powered towers across phones surveyed at the same time. Each phone independently rejects candidates whose unobstructed margin cannot win. For competitive links it samples up to 31 interior terrain points and reuses the tactical knife-edge loss calculation, including partial Fresnel clearance below the sight line. Stay on a usable cell until another wins by at least 3 dB. A failed serving cell can be replaced without this preference. Reuse a survey for less than one second and less than four metres of movement between checks. Adding, deleting or switching a site invalidates the survey. Idle phones do no periodic terrain work.

Dial, answer and message operations check coverage. During a call the existing 150 ms exchange tick checks both ends. On detected loss the audio path powers down. The call stays eligible to reconnect for 1.8 seconds. A sustained outage ends the call. A disconnected dispatch member leaves independently. No public speaker is reopened automatically after coverage loss.

## GC Lobby spectators

During a match select an eligible player in the spectator context menu. Under **RADIOS - LISTEN ONLY**, choose **All radios** or a physical field set. Use **Stop listening** to leave. A specific radio follows its dials. All radios follows eligible inventory changes even outside local inventory replication. The server allows up to 16 watched dials per spectator and suppresses duplicate traffic on the same frequency and key. A viewer may monitor one target at a time. The 16-dial watch limit is separate from the number of phone service members and the number of simultaneous radio talkers.

GC Lobby owns match phase, viewer and target eligibility, identity, body, faction restrictions, selection and deafen. It rechecks an active watch every 500 ms. The server ends a stale watch when eligibility is lost. Phones, computer devices, helper receivers, spectator chat and wired crew channels are excluded. The existing spectator transmit channel stays independent. Slider supplies the private receiver, measured position, hardware, enclosure and half-duplex inhibition. The observer hears a simulation at the equipment, with their own audio preferences. It is not a recording of the target's final mix.

Install both the matching Lobby and Slider changes for physical monitoring. Updated Lobby retains its previous native listening receiver when run against a Slider build without the monitor interface. An attachment failure on a build advertising the interface closes the subscription. Slider itself has no Lobby dependency.

## Operations and diagnostics

Use `RadioBenchmarkSeconds` in `$profile:VoiceSliderServer.json`. The default is 10 seconds and zero disables the recorder. During active work the server adds `RadioServicesV1.csv` alongside `RadioServerV6.csv`. Match `session_utc` and the end of each recording window. No phone numbers, listener identities, frequencies or locations appear in this service file. There is no additional polling timer or default overlay.

| Columns | Interpretation |
| --- | --- |
| `phone_ticks`, `peak_call_records`, `phone_ms`, `peak_phone_ms` | Exchange work for call records, including active dispatch and posts. A normal pair uses one record. A service member uses one. Excludes unrelated alarms and charge links. |
| `watch_updates`, `watch_ms`, `peak_watch_ms` | Slider follow operations per watched dial. The enclosing GC roster and inventory checks take additional time. |
| `surveys`, `candidates`, `terrain_profiles`, `handovers`, `outages` | Coverage refreshes, other powered towers evaluated, actual ridge profiles including the serving site, cell changes and losses. A survey can occur at admission outside a phone tick. |
| `post_updates`, `endpoint_changes` | Attempted post updates and changed endpoint snapshots across attached monitors. Counts are not audio packet counts. |

Timers resolve whole milliseconds. A zero can mean work below timer resolution. Compare peak times with server frame spikes and client voice statistics. Check native traffic and speech with actual headsets before increasing large room limits. A script benchmark cannot establish audio-thread cost, bitrate or end-to-end intelligibility.
