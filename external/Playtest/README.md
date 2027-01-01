# Voice Volume Slider • Release review

**Controlled playtest only.** Start with three humans on the same build. A and B transmit in turn. C listens independently and writes down what arrived. Rotate roles and swap hardware before scoring a failure. Stop immediately on unauthorized audio, stuck transmission, repeatable loss of a normal call or recurring hitches.

Use [the release playtest](../RELEASE-PLAYTEST.md) to choose the order and [Playtest.csv](Playtest.csv) to record results. Rows 30–51 cover the 1 January vehicle, mix, server and package checks. Repeat the applicable rows on each installation and on the actual mod stack. Include the latest [scripted results and limits](../RADIO-EXPERIMENTS.md#release-checks) when reviewing failures.

## Changes since Sunday, December 27, 2026 at 7 p.m. Eastern

[26b679a](https://github.com/burn0ut7/Voice-Volume-Slider/tree/26b679a) was the last commit before the cutoff. This list covers new or revised behavior through 1850c56 across merged branches. The [full regression sheet](Playtest.csv) also covers earlier features. Basic half duplex, FM capture and the original PRC-148 and PRC-152 were already present.

| Where | New or changed | What to test |
|---|---|---|
| MP Test | Simultaneous headset calls | Put two callers on opposite ears at different levels. Mute or retune one without changing the other. |
| MP Test | Voice boost and HUD | Restart above 100% voice volume. Check saved gain, active transmit channel, preset name and hidden muted rows. |
| MP Test | Held proximity PTT | Keep talking while disconnecting a headset or leaving intercom. Release and check for stuck speech. |
| MP Test | Direct speech and speakers | Compare open and closed doors. Put speaker and listener in separate vehicles and check both hulls. |
| MP Test | Handheld interaction | Rotate and inspect PRC-148 and PRC-152. Check control highlights, buttons, knob movement and melee swings. |
| MP Test | Issued presets and PRC-152 menus | Check named starting channels. Preview a preset, cancel it, recall by number and try manual tuning. |
| MP Test | PRC-343 | Change channel blocks, remove the switch pack and refit it. Confirm audio returns. |
| MP Test | FR50 | Test channel, volume, call tone, monitor and PTT with a second handset. |
| MP Test | RT-1523F ASIP | Operate a loose set and a fitted rack. Check shared controls, power, indicators, whisper and squelch. |
| MP Test | Headsets and plugs | Fit CT3 and H161. Unplug one radio and move the PRC-148 through inspection poses. Check plug alignment. |
| MP Test | Handsets and cords | Grab from different angles, pass and return. Walk around a post or moving door, then pull to breakaway. |
| MP Test | Crew stations | Compare US and Soviet seats, exterior access through doors, AM-1780, LS-671, handset versus headset trim and crew indicators. |
| MP Test | Field retransmission | Connect both RC-292 feeds. Call 46 to 58 MHz and back. Unplug one leg and check that forwarding stops. |
| MP Test | Milky Way and ATAK | Rotate, type, link a radio, send a message and verify map markers, drawings and team updates on another device. |
| MP Test | V60 handset | Call another SIM, reject and redial. Try contacts, alerts, camera, album and games. |
| MP Test | V60 services | Join dispatch 200. Dial listening post 210 and confirm speech cannot go back over the monitored radio. |
| Both | MPU5 mesh | Test selected and monitored groups. On Everon, switch an issued ridge relay off and back on between obstructed peers. |
| Everon | Moving signals and antenna positions | Repeat one route over a crest and along water. Compare fitted vehicle antennas with a carried radio. Watch for sudden dropouts. |
| Everon | Cell coverage | Leave coverage during a call, return and redial. Check for stuck or duplicate calls. |
| GC Lobby | Spectator routing | Check CH 1–4, overlapping calls, pauses and retained ear and volume settings. |
| Unit pack | Moved stock radios | Verify recognized radio profiles on relocated prefabs rather than a generic fallback. |
| Server | Diagnostics and performance | Compare first-word loss, signal display, mesh and service reports, and frame spikes during crew boarding and moving cables. |

## What stays separate

* Both worlds ship in VoiceVolumeSliderDev (647C19ACB69E7915) on dev. Load only Reforger and this addon. Disable the retired SliderReleaseRange project and the public Slider build.
* GraySliderIntegration and SliderPeerChecks supply earlier distance, routing and microphone tests. SliderPerfChecks, SliderPropagationLab, RadioAcousticsLab and RadioSpeakerChecks retain performance and signal evidence. GrayLeadLab, GrayFR50Integration and MilkyWayChecks retain specialist fixtures. Keep these out of the shipping mod.
* GCVoice27Checks, GCWire27Checks and GC-VoiceRoute-Checks belong to a second, integrated run. Current GC Lobby integrates Dev directly. Leave the legacy GC-Lobby-Voice-Slider bridge disabled. The standalone range does not exercise actual spectator eligibility.
* FR50, MPU5, PRC148, PRC152, PRC343, RT1523 and S23 review folders are reference and production workspaces. PRC126 has art assets but no playable item in this build. Preserve it. Treat the RF33 field/merge, ASIP QA and services workspaces as comparison material until differences are reconciled. Do not publish their duplicate projects.
* Dev combines the handheld, ASIP, direct voice and retransmission work. It keeps the newer U-229 plug model. Verify both connector fits. ASIP authoring exports are preserved under external/ArtSource/RT1523/ASIP. Runtime models retain the integrated versions.

## Run the ranges

Open [Voice Volume Slider Dev](../../addon.gproj) in Workbench. The server and all clients need identical versions. For a server scenario choose **Missions/SliderLocal.conf** or **Missions/SliderEveron.conf** from Slider Dev. For solo Play open [MP Test Range](../../worlds/SliderLocal.ent) or [Everon Radio Trial](../../worlds/SliderEveron.ent). Start with a fresh run after changing equipment policy. Both scenarios use US auto-spawn and the stock Plain mode. Restart to reset issued and damaged equipment. Do not load development probes alongside this kit.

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

Use **Playtest.csv** as a blank run sheet. Duplicate rows for each direction and configuration. Mark Pass, Fail, Blocked or Not run. Record exact build, host policy, client count, radio and antenna, frequency, speaker, listener, location, first word, intelligibility, unexpected listeners, time and evidence. Match the same interval across RadioServerV8.csv, RadioClientsV4.csv and DirectVoiceV1.csv. Include RadioMeshV2.csv and RadioServicesV1.csv where applicable. Use the [session report](../Measure-SliderSession.ps1) with one host directory. Keep player data and recordings private.

A script pass certifies compilation only. Older controlled tests in the technical notes inform the cases but do not score this combined build. Prioritize ordinary two-way speech, mute, access rejection and overlapping distant returns. Then test shared racks while retransmission, a listening post and mesh are active. Finally repeat with representative player load, a low-frame-rate client, loss and late joins. Compare first-word loss and dropped work alongside cost.

**Cleanup boundary.** Keep both playtest worlds, their mission headers and the Everon spawn logic together in Slider Dev. Keep evidence, worktrees, source artwork and external notes out of the public package. Preserve shipped notices, content metadata and gameplay resources. Do not rename addon IDs or replace the Workshop build until its exact published revision, migration and rollback are confirmed. Compare the built manifest against a known working install. Preserve the previous server policy and matched client/server package.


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
