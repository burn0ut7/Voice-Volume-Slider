# Voice Volume Slider • Release review

**Controlled playtest only.** Start with three humans on the same build. A and B transmit in turn. C listens independently and writes down what arrived. Rotate roles and swap hardware before scoring a failure. Stop immediately on unauthorized audio, stuck transmission, repeatable loss of a normal call or recurring hitches.

## New features to test on dev

Compare against [dev before consolidation](https://github.com/burn0ut7/Voice-Volume-Slider/tree/d388f2d). The full [run sheet](Playtest.csv) also covers regression tests for older voice, accessibility and spectator features.

| World | Feature | Test |
|---|---|---|
| MP Test | Direct voice obstruction | Speak at the same distance with vehicle doors open and closed. Check recovery after exit. |
| MP Test | Stock radio hardware | Compare PRC-68, PRC-77, R-148, R-107M and RF-10 power and antenna options on matched pairs. |
| MP Test | FR50 and PRC-343 | Change channels and volume. Remove and reseat the 343 switch pack during a call. |
| MP Test | PRC-148 and PRC-152 | Program presets, swap antennas and try the 152 GPS. Confirm actual reception at the other set. |
| MP Test | RT-1523F and ASIP racks | Test removable sets, panel controls, whisper, squelch, power loss and control handoff. |
| MP Test | Headsets, handsets and cables | Connect CT3 and H161. Change grip angle, turn with the PRC-148, wrap a cord around a post and pull to breakaway. |
| MP Test | Crew panels and loudspeakers | Compare crew, passenger and exterior access. Check independent rack and intercom levels, LS-671 and bystander audio. |
| MP Test | Interference and duplex | Key two transmitters on one net, reverse order and try adjacent channels. Check capture and recovery. |
| MP Test | RC-292 and field retransmission | Test 46 to 58 MHz and reverse. Break one link. Isolate the other site first. |
| MP Test | Milky Way and ATAK | Rotate the device, type, share a marker and verify it on another device. |
| MP Test | V60 phone services | Call another SIM, join dispatch 200 and listen on 210. Verify the post stays receive-only. |
| Both | MPU5 mesh | Match network settings, separate talk groups and switch a ridge relay off and on. |
| Everon | Terrain and antenna effects | Repeat a call on a crest, reverse slope, shoreline and inside a vehicle. Compare handheld, mast and rack. |
| Everon | Mobile coverage | Drive out of coverage and return. Check reacquisition, first words and call cleanup. |
| Both | Diagnostics and load | Compare delivered speech, path readouts, frame spikes and host reports in the same time window. |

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

Use **Playtest.csv** as a blank run sheet. Duplicate rows for each direction and configuration. Mark Pass, Fail, Blocked or Not run. Record exact build, host policy, client count, radio and antenna, frequency, speaker, listener, location, first word, intelligibility, unexpected listeners, time and evidence. A technician should compare the same interval across RadioServerV7.csv, RadioClientsV4.csv and, where applicable, RadioMeshV2.csv and RadioServicesV1.csv. Older branch guides can mention different recorder versions. Keep player data and recordings private.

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
