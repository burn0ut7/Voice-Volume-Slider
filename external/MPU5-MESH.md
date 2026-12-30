# MPU5 mesh radio

A squad can leave an issued, powered MPU5 on high ground, walk down opposite sides of the ridge and keep talking through it. The relay works with its phone disconnected and its own two voice buttons set to other groups. Switch it off and the two sides need another path. A player on the relay's group still needs an authorized receiving set to hear the call.

## Establish a network

1. Issue the [MPU5](../prefabs/Items/Equipment/Radios/Radio_MPU5.et). The radio joins when powered and may forward traffic while stowed or placed on the ground. Power-up and network changes trigger discovery. Once the mesh settles it waits for network traffic or another equipment change.
2. Use [Milky Way radio controls](MILKY-WAY-RADIO.md) to connect the end-user device and set the **same center and width** on the sets. The supplied set starts at 2,230 MHz, 10 MHz wide and 4 W on groups 1 and 2. The eight centers span 2,230 to 2,440 MHz. Width choices are 5, 10 and 20 MHz. Output is an individual setting. A high power setting on one side alone cannot fix the return link.
3. Check the mission radio key. On servers that restrict cross-faction VoN, the first eligible carrier issues a factory set to their game faction. A dropped set retains its program. Issue unattended radios before placing them or give them a matching mission radio key. A name is only a label.
4. Choose two different talk groups out of 16. Select a group to talk. Wait for confirmation before speaking. A busy signal means someone already holds that group on your part of the network. Other groups remain usable. On one radio, a call on the selected group takes precedence over a monitored call. The monitor can resume when the selected group clears.
5. Open the phone's radio status while connected to ATAK. **Direct** counts compatible radios with a usable link to this radio. **Total** includes those plus radios reached through relays. Neither count includes this radio. Two neighbors can belong to one player. The contact roster counts eligible people, so it can be shorter.

The phone is the programming and data terminal. A connected phone follows its actual radio. The same network can carry a message between people using different voice groups. Faction and recipient checks still apply to ATAK. Transit radios gain no right to read a private message. A phone with no radio link uses the existing separate faction service. A broken cable or a powered-down linked radio does not silently select that service.

## What is being simulated

The [MPU5 operator manual, Rev P, pp. 67–73](https://device.report/m/14ca4b08f43692a59d73e969c0049130a149dfb9f716c025d1b93e6b455f56a9.pdf#page=67) distinguishes direct neighbors from routes. Its [RF setup on p. 77](https://device.report/m/14ca4b08f43692a59d73e969c0049130a149dfb9f716c025d1b93e6b455f56a9.pdf#page=77) links center and bandwidth to membership and distinguishes per-chain power from total output. [Voice controls on pp. 122–125](https://device.report/m/14ca4b08f43692a59d73e969c0049130a149dfb9f716c025d1b93e6b455f56a9.pdf#page=122) explain channel monitoring, PTT confirmation and busy behavior. Persistent Systems describes [mobile, infrastructure-independent routing](https://persistentsystems.com/wave-relay-manet/) and [simultaneous voice groups](https://persistentsystems.com/mpu5-capabilities/). The [Army field evaluation](https://www.army.mil/article/222056/mpu5_radio_rakkasan_tested) puts the voice, terminal and position workflow in context.

| Responsibility | In-game behavior |
| --- | --- |
| Physical radio | The server registers each actual set once. Changing owners moves that endpoint. A speaker return, spectator monitor, second dial or phone never adds a relay. |
| Link | Two powered, compatible sets need a usable path in both directions. The model uses their actual RF center, antenna gains, configured power, height, terrain, immersion and endpoint cover. |
| Network | Any compatible node can forward. No elected master or frequency-changing repeater is required. Movement can split or reconnect a network. |
| Group | One caller at a time per connected group. Separate islands can talk independently. On reunion the earlier valid call keeps the group. Other FM radios retain their existing duplex and capture rules. |
| Data | The server uses the connected component for contacts, posts, receipts and position updates. It does not compute a separate path for every map marker. |
| Voice | The server selects a low-airtime route and reports its weakest leg. The listening radio uses the digital receiver. Additional hops cost airtime but do not stack analog hiss. |

## Link and routing model

The [S-band module specifications](https://steatite-communications.co.uk/mpu5-radio-specifications/) give a minimum of −98 dBm at 5 MHz with BPSK. The [manufacturer's specifications](https://persistentsystems.com/mpu5-specs/) cover multiple variants. The game retains the existing 0.25, 1 and 4 W aggregate choices and installed antenna. The model never multiplies those powers by three. These settings describe one simulation profile.

- [Mesh path](../scripts/game/Radio/GRAY_MeshPath.c) assumes a constant receiver noise figure. Sensitivity in dBm is `−98 + 10 log10(width MHz / 5)`. Doubling the bandwidth costs about 3 dB of margin. The link starts with the weaker end's transmit power minus sensitivity, adds both installed gains, then subtracts enclosure and path losses.
- Free space supplies a best case. Beyond `4 × h1 × h2 / wavelength` a near-ground path incurs another 20 dB per decade of distance. Terrain clearance can reduce that penalty across a valley. The breakpoint follows the line-of-sight model in [ITU-R P.1411, §4.1.2](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.1411-11-202109-S%21%21PDF-E.pdf#page=12). The free-space anchor and clearance blend are game approximations.
- The profile samples terrain and sea with the same effective Earth curvature as other radios. It applies the dominant [knife-edge loss](https://www.itu.int/dms_pubrec/itu-r/rec/p/R-REC-P.526-16-202511-I%21%21PDF-E.pdf#page=22) above the loss of a smooth reference plane. The nominal spacing is 10 m with up to 64 segments. Thin obstacles between samples can be missed. Endpoint enclosure checks cannot model every building between two users.
- A negative reserve removes the link. For an available link the relative cost is `1 / clamp(log2(1 + 10^(reserve dB / 10)), 1, 6)`. The endpoints correspond to one and six bits per symbol. Reserve estimates relative rate. Actual SNR remains unknown. [Routing](../scripts/game/Radio/GRAY_MeshNetwork.c) minimizes the sum across the path. Two strong links can beat a marginal direct link. The weakest reserve drives the existing digital intelligibility curve.
- This implementation leaves out proprietary route selection, individual RF chains, measured MIMO diversity, queueing of real IP packets, congestion, specific codecs, network provisioning, Flash Override and external gateways. The field radios in this model have no connection to real equipment.

## Delivery and diagnostics

Native VoN still has to transport the original stream. The two internal frequencies encode network, width and group. They are addresses and never enter the path calculation as the physical center. [Call handling](../scripts/game/Radio/GRAY_MeshVoice.c) uses a silent native radio message to discover eligible receiving dials. The server sends owner-only route updates on change, release and bounded renewal. [The listener](../scripts/game/Radio/GRAY_MeshReceiver.c) checks the sender, exact radio, dial, frequency, body, power, mute, key and expiry. This gates local game audio. It cannot create missing engine packets or guarantee that a packet never reached another client. Native range, voice restrictions and device replication remain relevant.

With diagnostics enabled, inspect the existing signal readout during a call. Compare the physical center, bandwidth, group, hop count and weakest reserve with the handset and phone. One hop is direct. Two hops means one intermediate radio. When two distant voices share the engine’s anonymous audio return, a denied mesh call may briefly mute both. A healthy mesh with no voice warrants a check of the group, floor, ear volume, mute and native VoN delivery before changing RF settings.

Discovery batches gear changes. During calls the server checks movement on the existing 250 ms radio clock. A survey processes up to 16 endpoint checks, 192 pairs and 1,024 interior terrain samples per frame. Coverage for moving sets can lag on a large or slow server. Power and network changes remove the old links immediately. Stationary links reuse their last profile. The call queue yields between transmitters after roughly 1 ms of work and cannot preempt a native message.

The server's existing performance recorder writes `RadioMeshV2.csv` in windows with mesh work. It contains aggregate counts and timings, without player identities, call contents, keys or positions. Look at `pairs`, `terrain_reads` and `split_slices` for motion, `source_trees` and `search_ms` for route searches, and `peak_frame_ms` with `deferred_calls` for contention. A deferred caller can count again on the next frame. Grants include renewals. Direct, relayed and unavailable checks count eligible receiver evaluations. A listener can appear more than once. Only interpret the minimum margin when a successful route exists.

See [MPU5 validation](RADIO-EXPERIMENTS.md#mpu5-mesh) for measurements and remaining coverage.
