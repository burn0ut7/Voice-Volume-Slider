# Voice Volume Slider • Release review

**Controlled playtest only.** Start with three humans on the same build. A and B transmit in turn. C listens independently and writes down what arrived. Rotate roles and swap hardware before scoring a failure. Stop immediately on unauthorized audio, stuck transmission, repeatable loss of a normal call or recurring hitches.

## Which build is which?

GitHub returned no Releases and no remote tags on 30 December 2026. The [public-source comparison](https://github.com/burn0ut7/Voice-Volume-Slider/tree/a38168b) is the tip of main, not a verified Workshop release. Its addon ends in 7914. [Dev](https://github.com/burn0ut7/Voice-Volume-Slider/tree/d388f2d) is 49 commits ahead of that main. The [feature branch](https://github.com/burn0ut7/Voice-Volume-Slider/tree/bc43bf7) plus local 1821b46 and saved changes is the integration base. Compared with dev, that local tip has 253 unique commits and dev has two. The spectator isolation patch has an equivalent commit on the feature line and the archive exclusions match. A blind merge from dev would not identify the newest build.

| Layer | Player-facing scope | First review |
|---|---|---|
| Public main | Original voice level control and HUD, per-transceiver ear routing, original VoN adjustments | Preserve bindings, default levels, transitions and ear direction. |
| Dev beyond main | Direct speech steps, tuning and ear controls, feedback sounds and indicators, player list volume, personal gain and masters, language rules, spectator integration, host feature switches | Old and fresh profiles, server overrides, mute and accessibility. |
| Dev beyond main | Vehicle crew voice, rack access, exterior radio actions, wired intercom, voice-keyed motor and combat ambience | Compare seat, exterior and bystander paths. Check quiet gaps with PTT held. |
| Feature equipment | PRC-68, PRC-77, R-148, R-107M and RF-10 hardware profiles. Carried, dropped, deployed and fitted endpoints. Power, height, orientation, antenna selection and RC-292 feeds | Compare the same two operators across radio families. Network keys still matter. |
| Feature acoustics | Terrain, ridges, buildings, foliage, water, weather, hulls, reflection and motion. Hardware sound, FM capture, squelch, digital paths, interference, shared transmit ownership, half duplex and speaker playback | Separate packet delivery from intelligibility, first word, competing calls and cutoff. |
| Feature controls | FR50, PRC-343, PRC-148, PRC-152, MPU5. Interactive controls, inspect poses, tuning, presets, removable antennas, GPS accessory and switch pack | Exercise the physical controls against the receiving player's result. |
| Crew equipment | CT3 and H161, portable sockets, RT-1523 desk handset, physical cords and breakaway, AM-1780, crew boxes, LS-671, hull phones, shared racks and external controls | Check permissions, cable motion, handover, handset return, panel volume, private ear and public output separately. |
| Field computer | Milky Way, touch input, rotation, keyboard, ATAK map, sharing, messaging and connected radio controls | Check a second device, stale state, disconnect and rejoin. |
| Saved work in progress | MPU5 forwarding and talk groups, V60 calls, SIMs, dispatch rooms, listening posts, coverage sites, mesh and service reports, revised pickup motion | Verify group isolation, relay loss, wrong-number handling and return from a call. |
| Direct voice branch e0951f1 | Direct acoustics through hulls and closed doors or panels | Same distance, same player, open versus closed. Check the first word and avoid double attenuation. |
| ASIP branch c6b4007 | RT-1523F removable set, carrier, AS-3683 and AS-4266, moving switches, shared panel, handset trim, rack power and fitted vehicles | Try simultaneous operators, take the set out and put it back, check volume and squelch. |
| Field branch 9cf8bcb | Paired retransmission, antenna ownership and placement checks, receiver gates, terrain versus hardware gain, audience diagnostics | Tune both directions and disconnect one leg. Confirm no loop or lingering return. |
| Diagnostics | Signal and path displays, receiver detail, server and client frame windows, mesh and service counters | Run a clean pass with diagnostics closed, then repeat the same traffic with the relevant display active. |

## What stays separate

* The range mounts Reforger, VoiceVolumeSliderDev (647C19ACB69E7915) and SliderReleaseRange. Never mount the public Slider or two Dev copies together. Extract [SliderReleaseRange.zip](SliderReleaseRange.zip) into the addons directory beside Voice-Volume-Slider. The two projects must be siblings. Verify the resolved root before testing.
* GraySliderIntegration and SliderPeerChecks supply earlier distance, routing and microphone tests. SliderPerfChecks, SliderPropagationLab, RadioAcousticsLab and RadioSpeakerChecks retain performance and signal evidence. GrayLeadLab, GrayFR50Integration and MilkyWayChecks retain specialist fixtures. Keep these out of the shipping mod.
* GCVoice27Checks, GCWire27Checks and GC-VoiceRoute-Checks belong to a second, integrated run. Current GC Lobby integrates Dev directly. Leave the legacy GC-Lobby-Voice-Slider bridge disabled. The standalone range does not exercise actual spectator eligibility.
* FR50, MPU5, PRC148, PRC152, PRC343, RT1523 and S23 review folders are reference and production workspaces. PRC126 has art assets but no playable item in this build. Preserve it. Treat the RF33 field/merge, ASIP QA and services workspaces as comparison material until differences are reconciled. Do not publish their duplicate projects.
* The stage snapshots the local feature files and the committed tips of the three named branches. It keeps the more recent feature U-229 plug model. Verify both connector fits. ASIP authoring exports are preserved under external/ArtSource/RT1523/ASIP. Runtime models retain the integrated versions.

## Run the ranges

Open **SliderReleaseRange/addon.gproj** in Workbench with its sibling **Voice-Volume-Slider** from dev. The server and all clients need identical versions. For a server scenario choose **Missions/SliderLocal.conf** or **Missions/SliderEveron.conf** from the test addon, or open the matching world directly in Workbench. Start with a fresh run after changing equipment policy. Both scenarios use US auto-spawn and the stock Plain mode. Restart to reset issued and damaged equipment. Do not load development probes alongside this kit.

### MP Test Range

Spawn near (38, 32). Walk toward increasing Z. Each row runs west to east. There are three examples of each portable or attachment and two fixed handset stations. Use Inspect to operate handheld equipment. Fit the accessories from the inventory. All coordinates below are X and Z in metres.

| Z | X 30 | X 34 | X 38 | X 42 | X 46 |
|---|---|---|---|---|---|
| 38 | PRC-68 | PRC-77 | R-148 | R-107M | RF-10 |
| 42 | FR50 | PRC-343 | PRC-148 | PRC-152 | RT-1523F |
| 46 | 343 antenna | 148 short | 148 whip | 152 whip | 152 GPS |
| 50 | ASIP carrier | AS-3683 | AS-4266 | CT3 | H161 |
| 54 | MPU5 | Milky Way | V60 | Desk A | Desk B |

* **Vehicle lane** along X 62. From Z 22 to 88 the order is M1025, M151A2 ASIP, M923 command, UAZ, BTR-70, Ural cargo and LAV-25. The UH-1H is at (87, 48). Treat the cargo truck as a control. Try the same seat and door with a different player before calling a missing rack a bug.
* **Radio sites** include a free RC-292 at (16, 44), a field box at (38, 76) with a mast 8 m to either side, and a prewired site at (38, 108). Start by switching the prewired site off to isolate ordinary traffic. Test one site at a time. Match the US key. A uses 46 MHz and B uses 58 MHz. Swap directions after PTT releases.
* **Phone services** use a local cell site and US-only dispatch 200 and listening post 210. Check private phone numbers on the handsets. Use a separate restricted-SIM or second-faction run for negative access tests. The default US roster alone cannot prove rejection.

### Everon Radio Trial

Odd server player IDs go south (10351.6, 361.6), even IDs north (5218.5, 12426.7). Confirm the actual spawn after reconnect. The two ends are about 13.1 km apart. Each has a mast, M1025, cellular site and six tables with PRC-68, PRC-77, RF-10, MPU5, Milky Way and V60. Handheld gear is issued by pickup. These are test locations from the earlier Everon integration world.

1. **Control.** Players 1 and 3 check at the south site. Use a clear US 46 MHz call. Say a random three-word phrase twice. Record first and last word separately, then reverse the call. Player 2 confirms north.
2. **Distance.** South calls north before and after changing one antenna. Make the same comparison in reverse. Check native delivery and the radio readout separately. A silent cross-island link by itself proves very little.
3. **Terrain.** Keep one operator fixed. Drive the rover toward the other site. Log map position at each contact change. Stop on a crest, descend below the skyline, return to the same crest, then repeat with one equipment change. Compare stationary and moving reception.
4. **Relay.** Bring all three operators to the same ridge. Establish an obstructed direct link before placing a third MPU5 on the crest. Match center and width. Power the relay off and back on. Check a monitored group and a disallowed group separately.
5. **Reset.** Drop and reacquire a set, respawn, rejoin, change scenario and repeat the control call. Retain both successful and failed samples.

## Evidence and release decisions

Use **Playtest.csv** as a blank run sheet. Duplicate rows for each direction and configuration. Mark Pass, Fail, Blocked or Not run. Record exact build, host policy, client count, radio and antenna, frequency, speaker, listener, location, first word, intelligibility, unexpected listeners, time and evidence. A technician should compare the same interval across RadioServerV7.csv, RadioClientsV4.csv and, where applicable, RadioMeshV2.csv and RadioServicesV1.csv. Older branch guides can mention different recorder versions. Keep player data and recordings private.

A script pass certifies compilation only. Older controlled tests in the technical notes inform the cases but do not score this combined build. Prioritize ordinary two-way speech, mute, access rejection and overlapping distant returns. Then test shared racks while retransmission, a listening post and mesh are active. Finally repeat with representative player load, a low-frame-rate client, loss and late joins. Compare first-word loss and dropped work alongside cost.

**Cleanup boundary.** Keep the test addon, evidence, worktrees, source artwork, external notes and generated resource databases out of the public package. Preserve shipped notices, content metadata and gameplay resources. Do not rename addon IDs or replace the Workshop build until its exact published revision, migration and rollback are confirmed. Compare the built manifest against a known working install. Preserve the previous server policy and matched client/server package.


## Candidate verification • 30 December 2026

These solo observations cover the original 7e7090a candidate. Dev also includes the later e896fc9 cable support fixes. Repeat the pickup and breakaway cases on dev.

| Check | Result and limit |
|---|---|
| PC and Workbench script checks | Both passed with 0 errors and 17 warnings apiece. Workbench initially failed after the ASIP merge. Using constant array references for the two font tables fixed compilation without changing their contents. |
| Range resource check | 187 references checked, no reported problems. Both worlds opened in Workbench and started in solo Play. Verified the mounted Slider root. |
| MP Test | Saw daylight, tables, equipment and vehicles from spawn. Inspected live entities for ASIP, MPU5, handset, headset, dispatch and field relay. Equipment usability and interactable surfaces need player tests. |
| Everon | Saw the south player spawn and tables after the terrain pass. Sampled both sites. Northern player spawn, vehicle clearance, simultaneous players and voice reception are unverified. |
| Slider resource check | Four findings remain. GRAY_EarRouting.sig.meta and GRAY_VON.conf.meta name older paths. Check whether these are intentional overrides before editing. The game catalogue contains gadget_metal.gamemat and fabric_1mm.gamemat but the checker could not confirm their GUIDs. Inspect mounted materials before publication. |
| Environment | Workbench reported Steam ticket and backend authentication errors and unrelated Rally and TrenchAssault resource diagnostics. A local Play start gives no assurance of authenticated joining or distribution. |
| Human acceptance | All 29 cases begin unscored. Dedicated server, native headset audio, remote clients, spectator integration, platform controls and load testing remain open. |

**Candidate-specific risks.** Verify that the new retransmission slot remains separate from the four crew slots and phone monitor. Test ASIP trim together with crew master and speech accent. Confirm that attaching a mast updates the physical cable and the radio path. Compare the first and last syllables across a speaker, direct listener and relay during a retune. Check that release of any one route leaves unrelated routes working. The merged branch notes preserve historical and sometimes conflicting test claims. Use the current run sheet to make the release decision.
