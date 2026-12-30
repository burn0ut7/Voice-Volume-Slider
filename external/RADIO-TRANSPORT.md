# Who receives a radio call?

**Keep the current delivery range for field radios.** Use a small number of stations where terrain, power or a radio objective should matter. Give private services their own server-controlled channels. In the main test, a dense grid of repeaters required more work to reach the same listeners.

The [paired field station](RADIO-RETRANSMISSION.md) is implemented in the prototype. The alternative routes below are research. This pass changed no gameplay, settings, live microphone handling or player controls.

## What controls the audience?

A native radio routes on network, frequency, power and reachability. A player cannot tune an ordinary dial to a particular tower ID. When two sources use the same network and frequency, a matching tower can carry both. Moving one shared dial from 46 to 58 MHz moves that service for everyone. A separate physical dial can handle the other channel at the same time.

On a server with one talker and 127 other players, all 127 could be eligible for the same transmission. A map-wide range does **not** automatically make all 127 eligible. Someone nearby can also receive direct speech independently of radio tuning.

| One sender and 127 ordinary receiving radios | Direct, wide reach | One tuned site | 16 overlapping sites |
| --- | ---: | ---: | ---: |
| All matching | 127 | 127 | 127 |
| Only 16 matching the frequency | 16 | 16 | 16 |
| Only 16 matching the game network | 16 | 16 | 16 |
| Just one matching frequency or just one matching network | 1 | 1 | 1 |
| Only one powered | 1 | 1 | 1 |
| All match, 126 muted | 1 | 127 | 127 |

These are unique **script delivery callbacks** at ordinary radios. The relay cases used short source range and full end coverage. All 40 combinations, including controls outside this table, agreed on a second run in reverse order. A muted receiver can still get a callback through a relay. This says nothing about audible leakage. A server should remove membership or power down a private return on revocation, and independently check mute at playback. A volume slider cannot save a packet already sent.

## What the engine does

1. **World visibility.** The [replication scheduler](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/Page_Replication_Overview.html) decides when a client receives world entities. A large radio radius does not request the whole map on every client.
2. **Native coverage.** [BaseTransceiver](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseTransceiver.html) exposes a server-owned transmit radius, clamped to 1–65,535 m in this build. Each outgoing leg uses its own radius. Circles that merely overlap can leave their two centres out of range of one another. A bare relay keeps the original network and channel. Any-frequency reception relaxes the intermediate tuning requirement.
3. **Native voice recipients.** On a full route build, the ordinary radio branch and script messages share a radio traversal. VoN resolves a delivered radio through its inventory hierarchy to a receiving voice component. Matching dials can update the same destination entry. The final send walks those destination entries subject to further checks. Multiple dials on one player need not create multiple streams. Which dial supplies the final context matters for ears, UI and recorded levels.
4. **Playback.** The client checks the received dial and mute state. Slider then applies route validity, half duplex, loss, interference, capture and listener controls. A field radio can therefore be a network destination while sounding closed. Listeners on the same channel can hear different winners. Selecting one server-wide winner would change that behavior.

This interpretation comes from the installed 1.9.0.42 scripts, [Bohemia's VoN documentation](https://community.bistudio.com/wiki/Arma_Reforger%3AAudio%3A_Voice_over_Network), read-only Ghidra analysis of the matching server and the isolated tests. Native types and some indirect calls are inferred. The server can reuse route state between voice packets. The test sends below deliberately exercise fresh scripted dispatch. They cannot establish the network bitrate, codec cost, number of wire packets, FPS or the exact instant an active microphone switches.

### Which decisions can the server make?

| Control | Granularity | Consequence |
| --- | --- | --- |
| SetFrequency | One dial | Moves all users of that shared dial. Separate dials can coexist. |
| SetEncryptionKey, SetPower | [BaseRadioComponent](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceBaseRadioComponent.html) | Shared by dials on that component. Independent private services need separate equipment or logical endpoints. A game network identifier alone is no substitute for authorization. |
| SetRange | Transmitting dial | Changes which paths can exist. A weak return path can still fail. |
| BeginTransmissionFreq | Individual **script** message | In five trials a 46 MHz source selected a 58 MHz destination but its callback reported 46 MHz. Validate the actual dial and session. Never infer a live human frequency conversion from this method. |
| SetTransmitRadio, SetCommMethod | Current voice transmission | [VoNComponent](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceVoNComponent.html) selects the transmitting dial and method. No supported per-packet recipient array or live encoded voice injection was found. OnReceive is downstream of delivery. |
| Server action and owner RPC | Scripted event per approved player | Appropriate for call state, ringing, route indications, gunshot IDs and mission responses. [RelayRadio](../scripts/game/Radio/GRAY_RelayRadio.c) already checks power, mute, sender, controller, prior delivery and a budget before delivering effects. |

The engine's [broadcast manager](https://community.bistudio.com/wiki/Arma_Reforger%3AAudio%3A_Radio_Broadcast_Manager) handles programmed audio. SoundEventPriority takes an event name and parameters. Neither provides live player samples to a script.

## Dynamic membership experiment

Three senders used independent scripted calls in order. A and C started on the same net at 46 MHz. B used 58 MHz. Each had 1.3 km of reach. Sites were about 900 m away, with 12 km output. The 127 test receivers were about 10–11 km from the sources. Three extra control receivers checked the direct path and two different networks. The same objects stayed in place while their state changed.

| Change | A destinations | B destinations | C destinations |
| --- | ---: | ---: | ---: |
| Single tuned relay at 46 | 16 | 0 | 16 |
| Retune that relay to 58 | 0 | 8 | 0 |
| Change members and run two tuned dials | 17 | 8 | 17 |
| Move a listener, revoke another, add a new one | 16 | 9 | 16 |
| Move C to a different network | 16 | 9 | 0 |
| Move the 46 MHz site to C's network and grant it to one receiver | 0 | 9 | 1 |
| One any-frequency relay set to 51 MHz on A's original network | 15 | 9 | 0 |
| Power all relays down | 0 | 0 | 0 |
| Extend A's own reach, sites still off | 15 | 0 | 0 |
| Separate network on A, site and receiver 73 | 1 | 0 | 0 |
| Revoke 73 and grant receivers 44 and 117 | 2 | 0 | 0 |
| Revoke both | 0 | 0 | 0 |

All 14 states agreed immediately, on a subsequent invocation and in a fresh repeat, including the receiver identities. Radio numbers here are zero-based test indexes. The nearby control still received matching direct radio traffic while the sites were off. The far control on the original network was excluded in the separate-network cases. The messages were interleaved. Simultaneous human voices and cached live-call changes still need a listening test.

**Design implication.** A site can select a channel. Per-person selection comes from controlling the endpoints that participate. For a private service, assign the sender and the approved receivers to an isolated call channel on separate equipment. Leave field tuning alone. A receiver-only change cannot make the sender's original public transmission private.

## What the radios cost

The test world measured 12.8 km on each side. One transmitter sat at the southwest corner of an 11.2 km square of 64 locations. There were two ordinary receiving radios at each location, **128 receiver radios in addition to the source**. The longest direct path was 15.84 km. In the split population, 112 radios were on a different channel. Measurements include native radio discovery and a counting script callback per delivered transceiver, including relays. Spawn, tuning, identity checks and cleanup ran outside the clock.

| Equal end coverage | Source reach | All 128 tuned | 16 tuned out of 128 |
| --- | ---: | ---: | ---: |
| Wide source | 17.60 km | 11.72 µs | 7.81 µs |
| One any-frequency site | 1.92 km | 9.28 µs | 4.88 µs |
| Four sites in a line | 5.76 km | 12.70 µs | 8.30 µs |
| Four sites in a square | 3.84 km | 12.21 µs | 7.32 µs |
| 16 any-frequency sites | 1.92 km | 20.18 µs | 14.97 µs |
| 16 frequency-specific sites | 1.92 km | 20.18 µs | 5.86 µs |
| 64 any-frequency sites | 0.96 km | 60.27 µs | 53.57 µs |
| 64 frequency-specific sites | 0.96 km | 60.27 µs | 35.71 µs |

Each cell is the median of nine batches in shuffled order. Batches used 448–4,096 sends and a 1 ms timer. A local-only 1.92 km source reached six of 128 in the all-matched case. Eight sites on the west side reached 80, including 16 on the east side. Neither provided equivalent coverage. The tested grids had a path from this transmitter to every test location. They do not establish continuous service for arbitrary senders between sites.

A second, seven-batch comparison changed the radius while holding the receivers still. At 17.6, 55 and 65.504 km the all-matched medians were 11.72, 11.72 and 11.72 µs. With 16 tuned they were 7.16, 7.16 and 7.49 µs. In the same comparison one tuned site with 17.6 km output and a short uplink measured 8.79 and 1.95 µs. All tests used the same endpoint counts. No listener bandwidth saving follows from that difference.

This makes a **sparse, tuned site** worth considering for a dedicated service with a known access point. It does not justify building a grid as a general speedup. The single-site test gave the transmitting user good access to a nearby tower. Another player far from the tower might hear but be unable to reply. A fair live trial needs short and held calls, moving transmitters, equal speaker coverage in both directions, identical codecs, comparable server load and actual outbound bytes. Measure clients heard, server and client frame distributions and missed words. A quiet network because users lost coverage is a failed trial.

## The 55 km example

A separate empty world put two radios 55,000 m apart. These checks measured transmission routing alone. There was no terrain solver or microphone in this experiment.

| Setup | Outward | Reply |
| --- | --- | --- |
| Both endpoints at 1.3 km, no sites | No | No |
| First endpoint at 55 km, other at 1.3 km | Yes, native quality zero at the boundary | No |
| One tuned or broadband site 900 m from the first endpoint, 55 km output | Yes | No |
| Second 55 km site 900 m from the far endpoint | Yes | Yes |
| Eleven 5.1 km sites spaced 5 km apart, first site 900 m away | Yes | No |
| Add a twelfth near the far endpoint | Yes | Yes |
| Middle site unpowered in the eleven-site chain | No | No |

A receiver halfway along the path also got the matching message through the long-range site. Another dial at the far end on the wrong frequency got none. Direct reach of 54,999 m missed by a metre. With a 1,300 m uplink the first tower at 1,301 m was unreachable. All 19 cases repeated identically. In the single-site case the native quality was 0.03246. With near-end towers on both sides it became 0.99973, even though the path was still 55 km. A native last-leg score cannot replace the two-leg signal model.

A passive mast changes gain, cable loss, height and pattern. A powered transmitter supplies watts. [RadioKit](../scripts/game/Radio/GRAY_RadioKit.c) accepts 1–1,000,000 mW, up to **1 kW**. A 500 kW entry exceeds its hardware limit and falls back to model power. The existing packed field has 20 power bits. A genuine broadcast transmitter would need its own equipment definition and compatibility plan. No such change was made.

As a scale check, [ITU-R P.525](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.525-5-202411-I%21%21PDF-E.pdf#page=5) gives about 100.5 dB free-space loss at 46 MHz over 55 km. With the [ITU-R P.526](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=5) fallback effective Earth radius of 8,500 km, the smooth-Earth tangent distance from a 150 m site to a 1.5 m handset is about 55.5 km. That is a geometry illustration. Terrain, partial obstruction, weather, interference and receiver sensitivity can all change the result. Increasing the site's transmitter power leaves the handset's transmit power unchanged.

## Can we shorten the game's delivery range?

[RadioReach](../scripts/game/Radio/GRAY_RadioReach.c) ordinarily uses the horizontal world diagonal plus 1 km of altitude allowance, bounded to 5–65.504 km. A positive server cap overrides that default. World installations, special endpoints and shorter authored racks may differ. A single low cap can erase a useful hilltop or airborne path before the RF simulation sees it.

The field station has three requirements today. The site must receive the source on A, the real receiving dial must qualify on B, and the listener's [private return](../scripts/game/Radio/GRAY_RetransmissionController.c) must receive the original A media. Reforger does not turn a scripted message into fresh human audio on B. The [return receiver](../scripts/game/Radio/GRAY_RepeaterReceiver.c) binds the approved speaker to the real B receiver. This preserves the original identity and avoids inventing another speaker.

The most promising experiment used the **existing player-owned private receiver**. Moving its radio origin 66 m away switched reception from the local test source to the distant one. Both sources had 10 m range. The owner, storage slot and character ancestry stayed valid. The first send immediately after a move could miss both. By the following invocation the expected source was present. Power, mute and retuning behaved correctly in that isolated direct-leg test. This was a solo ownership check. A remote subscriber must still be tested on a real network with a moving body, call cache, JIP, rejoin and loss of relevance.

For that experiment, place the private A listening point at the **input antenna** only after the server validates the output receiver. Treat the move as pending until delivery is confirmed. Revoke on source change, retune, loss of power or loss of authorization. Keep the physical B endpoint as the listener's only user control. Check contacts on the same A frequency, extra speaker routes, and a listener already monitoring A directly. The engine can merge these into a shared destination. Avoid any duplicated or stale audio.

### How much could a different media path recover?

A geometric replay of 501 previously sampled dry Everon paths found 63 open direct paths and 132 open two-leg paths. The sets overlap. Of the latter, 82 had no direct alternative. The table retains the modeled RF results and applies radius checks using the sampled positions. It assumes no other native relays. The bridge column removes only the original sender-to-listener media constraint. It is an upper bound for these points.

| Source and site radii | Direct of 63 | Current route of 132 | With ideal media route | Additional relay paths |
| --- | ---: | ---: | ---: | ---: |
| 1.3 and 1.3 km | 49 | 56 | 65 | 9 |
| 1.3 and 3 km | 49 | 59 | 100 | 41 |
| 2 and 2 km | 60 | 115 | 123 | 8 |
| 3 and 3 km | 63 | 131 | 131 | 0 |
| 4 and 4 km | 63 | 132 | 132 | 0 |

At 1.3 and 3 km, 39 of the 41 recoverable paths lacked a direct alternative. The other 32 missing relay paths fail at the uplink or downlink. Six samples lie within 20 m of a cutoff, where the native radio origin and surveyed antenna positions may disagree. This sample cannot establish a universal 4 km safe cap.

## Where to reuse this

| Service | Recommended boundary | Protect or verify |
| --- | --- | --- |
| Normal tactical FM | Keep the existing native envelope, receiver-specific RF, local capture, squelch and half duplex. | An eligible listener may still hear static or nothing. A private subscription must never make an incompatible signal intelligible. |
| Field station | Use the implemented paired relay for frequency translation, separate antenna paths, upstream recovered noise and site loss. Treat the native tower as a different same-channel coverage option. | Native coverage alone cannot make Slider model a new RF leg. Avoid feedback and double reception. Do not bypass one-way direction. |
| Cell phone | Retain the server exchange and its occupied call channels. If service areas are desired, use tower availability to admit or end a call. Keep the actual voice route isolated. | Check both ends, ownership transfer, hang-up, busy channel reuse, phone speaker and a third player in the same area. No public radio should inherit a call. |
| GC Lobby and admin | Keep room, faction and admin membership with Lobby. Existing native dials already separate groups. | Preserve phase, active speaker priority, deafening and admin permissions. A destroyed tower must not break briefing or admin voice. Lowering a voice locally does not reduce traffic. |
| Spectator follow | Follow an authorized target's real receiver state. Lobby already uses a receive-only radio at the watched equipment. | Verify that off-channel, closed, private, self and disallowed calls remain inaudible. Limit to the target's permitted field radios and drop subscriptions on identity, phase or body changes. Reproduce target reception rather than camera position. |
| Direct speech and intercom | Preserve native proximity and the existing wired crew boundaries. | Do not grant an incidental cross-map route to local speech or the wired crew channel. |
| Dispatch, alerts and objectives | Use an explicit server-approved group, a limited event or an owner-targeted cue as appropriate. | A busy lamp can use carrier changes. Proof that someone heard a call needs an acknowledgment. |

### Integration notes

- The V60 development snapshot used `GRAY_PhoneExchange` to reserve an unused call slot among 1,000 and routed the two devices on answer. `GRAY_V60Component.Route` uses an isolated network and 25 kHz channel spacing. It powers down on reset. This is already close to the useful backend idea. Never retune a player's normal radio to join a telephone call.
- In GC Lobby `08988553`, `GC_LobbyRadio`, `GC_LobbyVoiceState` and `GC_LobbyPlayerController` own room dials and priority. `GC_SpectatorRadioController` validates the match, observer body, target identity and permission, updates the listening point and rechecks every 500 ms. The limit of 16 here is watched radio dials for one spectator. It does not cap server talkers.
- **Review before combining with phones.** `GC_SpectatorRadio.GetRadios` excludes the Lobby transport and Slider speaker helpers, which include the private repeater return. I found no explicit V60 exclusion there. The separate phone prototype has a native radio component. Verify the desired spectator policy before combining these builds. No live leak was demonstrated. Prefer an explicit field-radio eligibility check on the server and in the selection UI.
- `GC_MissionRadioCallComponent.OnRadioCall` is the existing mission opt-in after phase and requester validation. Pair it with the server's [carrier and cable events](RADIO-RETRANSMISSION.md#mission-backend) for a radio-check, restoration objective or dispatch acknowledgment. Mission and Lobby rules stay outside Slider.

### Decision for the next feature

If a private dispatch group is needed, start with the V60-style channel allocator and the existing private receiver lifecycle. Let the server validate the speaker, membership and physical access. Allocate once per active group, attach only authorized endpoints, and explicitly power down before recycling a channel. A late callback must still match the original call generation. Use existing native voice permissions. Reserve scripted owner messages for state and effects.

Before deploying, verify with a speaking client, an authorized recipient and an excluded observer. Change membership during continuous speech and test a same-channel interloper, direct proximity, independent simultaneous groups, dropped gear, relay loss and reconnect. Confirm the correct frequency, first and last word, no duplicated audio and no surviving private receiver after revocation. Collect server bytes and recipient-side voice callbacks alongside the RF and performance logs. Current evidence supports a prototype of this control if requested. It does not justify changing the default network.

## Evidence limits

The isolated test fixtures ran in Workbench 1.9.0.42 with a clean Slider compatibility copy based on `de6e7c7` and the field prototype from `eff2b61`. The separate V60 working files at the shared `8af7d83` checkout were read for design context. No phone, GC Lobby or live mission implementation changed. Ghidra 12.1.4 reported partial global analysis of the server. The inspected routing functions decompiled, and behavior was checked against script messages. Server code may change on updates.

The separate routing evidence includes exact receiver lists, batches and timing ranges, the 55 km tests, terrain replay, source digests, test-only scripts and a verifier. Excluded runs include a failed out-of-bounds test, an empty-world auto-spawn error and an editor bounds assertion. Accepted coverage tests used a valid synthetic world with no respawn or terrain. The player-owned listener ran on the normal small MP test world. These checks establish routing possibilities. Human voice, congestion and multi-client authorization remain live validation items.
