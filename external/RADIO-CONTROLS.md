# Radio controls across handhelds, manpacks and mounts

The [AN/PRC-148 JEM](PRC148-MENUS.md#using-the-radio-in-slider), [AN/PRC-152](PRC152-MENUS.md#using-the-radio-in-slider), [PRC-343](PRC343.md) and [Motovola Talkalong FR50](FR50.md) share pointing and control events. Each device supplies its own menus, tuning rules and hardware actions.

## Equipment reference

The [RT-1523F prototype](RT1523.md) uses the shared aiming controls in hand and on the ground. A fitted rack has a **Lean in to radio** action that moves only the local view. The keys and toggles follow the animated hardware in three dimensions.

| Equipment | Physical interaction | What varies by profile |
| --- | --- | --- |
| [Motovola Talkalong FR50](FR50.md) | Turn the power and volume dial. Hold MON to open squelch. Press CHAN and use the rocker, then confirm with CHAN or PTT. | The 14 fixed FRS channels wrap. CALL sends one tone. In-hand alerts use the handset speaker when the host allows it. |
| [AN/PRC-148 JEM][jem] | Turn the 16-position selector, change groups with GR, or hold ALT with another key. | Each group maps switch positions to stored channels. The same position can select a different channel after a group change. |
| [AN/PRC-152 student guide, controls and VULOS][152] | The rotary switch mixes OFF, five quick presets, Scan and front-panel mode. Use PRE +/− to browse presets 01–99 in front-panel mode. Volume, monitor and PTT are separate controls. | A numbered key can enter a digit or open a menu. OPT changes operating options. PGM takes this set offline for programming. The antenna threads on, while the battery has a sliding latch and twist fitting. |
| [AN/PRC-152A, L3Harris specifications, p. 2][152a] | Five quick selections coexist with Scan and front-panel control. The manufacturer also lists remote and software keypad/display units. | There are 99 programmable presets. A remote panel can address the same radio. Check the variant before reusing exact key assignments or page layouts. |
| [AN/PRC-117F student manual, net programming and scanning][117f] | A keypad/display unit (KDU) has separate PRE and VOL pairs. During scan, CLR switches between automatic and manual scanning. In manual scan PRE steps through the scan list. | The ordinary preset numbers run from 00 to 99. A separate service-specific bank uses 0–9. Zero is a valid selection. |
| [AN/PRC-117G front panel][117keys] and [basic operation][117g] | Select preset 1–99 with PRE or focus the number, type digits and press ENT. Left/right shifts fields. NEXT cycles information pages. | Keypad lock still permits NEXT and volume. A function key such as SQL depends on the current operating mode. A remote KDU connects to the manpack. |

## Presets and frequencies

The [Marine Corps PRC-152 exercise, pp. 107–108][usmc152] selects a channel number before entering its frequency. The [152 VULOS lesson][152] distinguishes receive-only, transmit linked to receive, and independent transmit tuning. Represent these choices explicitly.

- Resolve **device → bank or group → position or preset → stored settings**. Some sets skip the group or position. Keep display labels and leading zeros. Never derive MHz from a knob index or preset number.
- Use integer kHz for the Reforger dial. For a future set with finer steps, retain integer Hz inside that profile until conversion. Check tuning limits and grid alignment. The 148 implements linked RX and TX. A split-capable profile would preserve its independent TX, and receive-only operation would require a transmit gate.
- Keep the selected home preset separate from the channel currently heard during scan. When a feature has no backing game behavior, show it as unavailable. This includes unsupported split operation, secure functions and additional network modes.

## Vehicle panels

The [USMC equipment guide, p. 18][usmcrack] shows two removable handhelds in the VRC-110. The [Harris VRC-110 data sheet][110] describes charging, powered removal and automatic antenna-port selection on each amplifier. The [RF-300W-TV][trimline] is a single-channel vehicle amplifier for sets including the 152A.

For a future removable mount, resolve the player's station, the bay, the installed radio and the touched control separately. Turning the left set should leave the right set unchanged. Detaching a supported handheld should preserve its settings and end access through its old panel. Existing fixed [vehicle endpoints](RADIO-HARDWARE.md) stay with the vehicle. Keep personal listening controls separate from shared tuning.

## Aiming and operating a panel

- Hold the normal inspection action (**R** by default). The mouse and right stick retain native free look. Aim the fixed center dot at a control to see a faint off-white highlight. Left click, Return or Xbox A activates it. The [input bindings](../configs/System/chimeraInputCommon.conf) require no separate look or point action.
- Use the keyboard arrows or D-pad to step focus between physical controls. The next free-look movement restores center aiming. Over a knob, left-click or scroll up to advance and right-click or scroll down to reverse. Xbox A advances and X reverses. Right-click releases a held key or operates the opposite arrow or rocker half. Both bumpers retain their native bindings. D-pad navigation visits both halves of a rocker.
- Keep **R** held. Hold **middle mouse** and drag horizontally to turn or vertically to tilt. The radio starts at its visible angle, including during a preset transition. Let go of middle mouse to keep the angle and resume free look. A quick tap without dragging cycles front, side and top. V or Xbox LT with the right stick also works. The dot hides during rotation. The top view exposes the knob caps and antenna fitting. You can click along the installed whip to unscrew it. With the whip removed, aim at the socket to fit a replacement.
- The [PRC-148 panel](../scripts/game/Radio/Handheld/GRAY_PRC148Component.c) registers keys, knobs and an antenna fitting. Its LCD is **read-only**. The selected row and edit cursor come from the radio menu. The glass has no hover, click, scroll or drag target.

The local handheld filters weapon input in `OnPrepareControls` because the native character can consume aim and fire before the gadget update. The filter applies while inspecting a supported handset and finishes mouse clicks held through release. The panel samples the signed wheel there and consumes it once in `PostFrame`, after the camera and hand update. The dot and hit test use screen coordinates. The highlight uses a local render child attached to the control bone, handset or removable whip. It has a 10% translucent fill. The child has no replication component. Nearby observers receive the existing radio pose and physical control state independently.

## Building a panel

1. Create one [target](../scripts/game/Radio/Handheld/GRAY_PanelTarget.c) for each addressable device or control head. A fixed panel supplies its own entity. The handheld adapter uses the stock inspect owner. Pass the primary target to [GRAY_RadioPanel](../scripts/game/Radio/Handheld/GRAY_RadioPanel.c), and call `UseTarget` before adding another bay. Control IDs only need to be unique within one target.
2. Register each [control](../scripts/game/Radio/Handheld/GRAY_PanelControl.c) with its center, right and down half-axes in model metres, a corner radius, visible face and optional animated bone. For a shaped dial, call `Profile` with its base, axis and rings measured as height and radius. Use `CaseLip` for an occluding front edge, ordered from screen left to right. Call `Navigation(first, back, alt)` per target. Keep an inactive module's controls disabled. Release the panel when its controlling player or permission changes.
3. Handle `PanelEvent(id, phase, uv, delta)` on the addressed target. A key sends press, optional repeat and release. A single rocker uses `Direction(uv)` and its `Axis` to distinguish the two halves. A knob supplies signed detents for clicks, drags, the wheel and controller buttons. The device resolves each detent as a mode, preset or value. `SetAngle` animates the shaft. A handle receives local drag coordinates. `SetStroke` accepts bone translation, normalized travel, rotation and optional hit-plane travel in model space. Its grab origin stays fixed while held. A fitting can request a timed inventory operation. On cancellation, release the captured control and clear any uncommitted gesture.
4. Draw a display through [GRAY_RadioSurface](../scripts/game/Radio/Handheld/GRAY_RadioLCD.c) on an entity render target. The 80 × 32 character module is one example. Rendering creates no interactive region. **Only a device with an actual touchscreen should register `GRAY_EPanelPart.SCREEN`** through `Add`. That control receives normalized local coordinates. Its target supplies the hover rectangle through `FocusScreen` and interprets press, drag, release and cancel. Keep hover distinct from the selected menu field and offer equivalent controller commands.
5. Resolve authority on the device. The [handheld operator](../scripts/game/Radio/Handheld/GRAY_HandheldOperator.c) sends commands through the owning player. The server validates the held radio, life state, inventory and arguments. A mounted device would instead need the vehicle's seat and power checks. Native voice, intercom and radio inventory rules continue to apply.

### Keeping panel updates correct

- A direction key ranks visible, enabled controls using the current projection. Test the best target against the housing and controls before selecting it. On obstruction, exclude that control and half only. Continue to test potential winners, including a wrap or the other half of the rocker. Preserve registration order for ties.
- During a hidden wrist turn, keep camera calibration and the retained focus live. A captured input, choice menu or highlight guide requires the full projection. Other control positions can be stale until the first frame after the turn. Project them **before** taking any input on that frame. Verify press cancellation locally and on a second viewer. See the [wrist-turn checks](RADIO-EXPERIMENTS.md#wrist-turn-checks).
- Bind controls through `Add`. Use `Press`, `SetAngle` and `SetStroke` for motion. These schedule the part through the end of its travel, including a held press and spring return. Registration order must stay fixed. A crew box advances its own dials outside inspection. An externally driven joint still follows its rig.
- Call `Begin` with the live camera before projecting. `ControlRay` can reuse one ray at exactly the same pixel on the same parent within that pass. A new pass or a change of parent clears it. Keep visibility, moving joints, input, permissions and obstruction tests live.
- The last argument of `Project` defaults to false. Opt in to deferred axes only when the caller uses `Coordinates` for pointer offsets. Reading `U` or `V` directly on a deferred control can return the previous projection. Rockers, shafts, screens and flat controls still get both axes immediately.
- A new socket attachment starts without a profile. Always report both plug presence and handset type to `Fitted`. The target reuses its rings only while those inputs and the control stay the same.
- Reuse a previously accepted display only for a stateless format check on that radio. Never use equality to skip a key release, a viewer refresh, an authorization check or an expiry. See the [panel replays](RADIO-EXPERIMENTS.md#31-december-panel-and-switch-costs).

## Prototype scope

The [private Workbench fixtures](RADIO-EXPERIMENTS.md#interactive-radio-panels) include a synthetic two-bay rack with a detachable control head, latch and explicitly registered touchscreen. It exercises independent control targets, separate handles and disconnect during drag. The rack and manpacks remain reference designs. The [PRC-148](PRC148-MENUS.md) and [PRC-152](PRC152-MENUS.md) each have a production prefab, read-only display and device-specific keypad.

[jem]: https://studylib.net/doc/27413356/an-prc-148-jem-student-guide-v10-1-.01.06
[152]: https://studylib.net/doc/26288460/prc-152-manual
[152a]: https://www.l3harris.com/sites/default/files/2020-07/cs_tc_datasheet_falcon-iii-an-prc-152a-wideband-networking-handheld-radio.pdf#page=2
[117f]: https://manualzz.com/doc/57115510/harris-an-prc-117f-student-manual
[117keys]: https://www.radiomanual.info/schemi/Surplus_NATO/AN-PRC-117G_Harris_user_2014.pdf#page=18
[117g]: https://www.radiomanual.info/schemi/Surplus_NATO/AN-PRC-117G_Harris_user_2014.pdf#page=24
[usmc152]: https://www.trngcmd.marines.mil/Portals/207/Docs/TBS/THULS.pdf#page=108
[usmcrack]: https://www.trngcmd.marines.mil/Portals/207/Docs/TBS/W150001XQ-W250001XQ%20Comm_Equip_I%20and%20II.pdf?ver=2016-01-26-105016-047#page=18
[110]: https://w2hx.com/ForSale/Harris%20VRC-110%20Repeater/AN_VRC-110%20-%20Harris%20RF%20Communications%20-%20Harris%20Corporation.pdf#page=1
[trimline]: https://www.l3harris.com/sites/default/files/2020-12/cs-tcom-rf-300w-tv-wideband-vehicular-amplifier-spec-sheet.pdf#page=1
