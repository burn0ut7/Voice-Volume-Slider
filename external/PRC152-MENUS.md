# AN/PRC-152 controls and menus

## Using the radio in Slider

Mission authors can [set named memories and the starting channel](RADIO-PRESETS.md) on a faction, group or character.

Equip the [handset](../prefabs/Items/Equipment/Radios/Radio_PRC152.et) and hold inspect (**R** or Xbox **Y** by default). Use free look to aim the center dot. A faint outline marks the physical control under it. The four-line LCD is read-only. Release inspect to lower the radio.

With the radio in your hand and **R released**, press middle mouse or the melee binding to swing the handset. While inspecting, middle mouse only rotates the set.

| Action | Mouse and keyboard | Xbox |
| --- | --- | --- |
| Aim or step focus | Mouse or keyboard arrows | Right stick or D-pad |
| Press the focused control | Left click or Return | A |
| Step a knob or rocker down or up | Wheel or **−** and **=**. Right click steps down. | X or A on a knob. Focus the upper or lower rocker half and press A. |
| Press CLR or the 2/LT key | Backspace or left Ctrl | B or X with a keypad control focused |
| Cycle front → side → top → front | Tap middle mouse or V | Tap LT |
| Rotate freely | Hold middle mouse or V and move the mouse | Hold LT and move the right stick |

## Presets and temporary tuning

Leave the cipher switch at **PT**. The function knob selects **OFF**, quick presets **1–5**, **S** for scan, **F** for front-panel control, or **Z**. Returning to **F** recalls its last selection from **01–99**. The issued plan starts at 32 MHz with 200 kHz between presets. Two numbers can store the same frequency.

- **Recall a preset.** In **F**, use **PRE +/−** or press **ENT → 4 → 2 → ENT** for preset 42. The knob stays at F.
- **Tune temporarily.** From home in F, press either handset arrow **←/→**, enter **150125** and press **ENT** for 150.125 MHz. Use **032025** for 32.025 MHz. The voice menu can also retune the receiver. **MANUAL** appears when the dial differs from the selected memory.
- **Compare and restore.** From an operating screen, press **6** or **9** to compare **MEM** with **NOW**. This is also **7/OPT → RADIO STATUS**. Press **CLR**, then **ENT → ENT** in F to recall the saved frequency. **CLR** cancels an unfinished entry.

## Operating screens

Press **0/NEXT** to cycle through four screens. **PRE +/−** changes presets immediately and keeps the current screen. The top strip shows receive or transmit, battery, VULOS, noise squelch or monitor, and PT. The battery symbol stays full while powered. Moving VOL replaces it with a volume meter for four seconds.

| Screen | Readout |
| --- | --- |
| 1 | Preset number and name, line of sight, voice and FM. **CHAN** is a satellite channel field. CHAN and KEY show dashes in plain FM. |
| 2 | **R** shows the live receiver. **T** shows the transmit frequency or **RX ONLY**. During scan, T stays on the home frequency. |
| 3 | Voice, FM and 25 kHz bandwidth. **CLR** means clear voice here. Dashes mark unsupported coding fields. |
| 4 | Large preset number and name. Press **0** again to return to screen 1. |

## Keypad and programming

The [keypad](../scripts/game/Radio/Handheld/GRAY_PRC152Panel.c) uses **6/↑** and **9/↓** to browse rows or adjust choices. **←/→** page through long lists. **ENT** opens or accepts a field. **CLR** cancels or backs out one level. In number fields all ten keys enter digits and **←** erases one. In a name, tap a digit repeatedly to cycle characters and use **←/→** to move.

| From home | Available actions |
| --- | --- |
| **2/LT** | Toggle backlight with ENT or select brightness or contrast, each from 1 to 5. |
| **3/MODE** | Return to normal operation. Beacon, cloning and OTAR are unavailable. |
| **7/OPT → LOCK KEYPAD** | Press ENT to lock. CLR unlocks. The side volume rocker and PTT remain available. |
| **7/OPT → RADIO OPTIONS** | AUDIO selects radio, handset or headset output. MONITOR toggles the receiver gate. |
| **7/OPT → VULOS CONFIG** | In F, select SQUELCH to change the active preset's threshold while staying online. COMSEC is unavailable. |
| **7/OPT → RADIO STATUS** | Compare saved and live frequencies, power, squelch and GPS antenna status. |
| **8/PGM → RADIO CONFIG** | Set transmit timeout to off or 30, 60, 90 or 120 seconds. Adjust brightness and contrast. |
| **8/PGM → SYSTEM PRESETS → SYSTEM PRESET CONFIG** | Enter the memory number, press ENT and choose VULOS. GENERAL CONFIG edits the seven-character name. Other rows set linked RX/TX frequency, receive-only operation, power (0.25, 2 or 5 W) and squelch (0–7). |
| **8/PGM → SYSTEM PRESETS → SYSTEM SCAN CONFIG** | Use ENT to toggle each preset. Keep at least one checked. |

**Programming requires F and takes the radio offline.** To save 150.125 MHz in preset 42, open SYSTEM PRESET CONFIG, enter **42 → ENT**, choose **VULOS → FREQUENCY**, then enter **150125 → ENT**. Editing another memory leaves the live dial alone. Editing the memory currently heard retunes it. Press CLR repeatedly to leave programming.

## Scan, voice and fittings

**S** scans presets 01–05 by default while raised. The single receiver steps about every 0.9 seconds and pauses for two seconds after traffic. Lowering stops scan. PTT returns to the home frequency before transmitting. An external retune supersedes the scan.

Hold side **PTT** to speak. Side **MON** toggles monitoring and the **VOL** rocker changes personal listening volume. Nearby viewers see the same VOL meter and temporary percentage as the operator. Each player controls their own audio. A picked-up radio starts at 100% listening volume.

With inventory space available, press the RF whip or GPS fitting to unscrew it. The handset tips toward its sockets. Press the empty socket to fit a compatible spare. Removing the RF whip severely reduces signal. GPS status reports the fitted part only.

## Reference and limits

The [AN/PRC-152 student guide, pp. 24–29 and 51–60][guide] covers controls, programming, operating screens and the online squelch shortcut. Slider follows its p. 51 PGM order and p. 60 OPT order. The [USMC practical guide, p. 20][usmc] shows VULOS CONFIG in the third PGM slot where the student guide shows HAVEQUICK II CONFIG. Both use SYSTEM PRESETS for per-preset programming. The [L3Harris AN/PRC-152A data sheet, p. 2][sheet] confirms the shared selector positions and 99 presets.

The [game console](../scripts/game/Radio/Handheld/GRAY_PRC152Console.c) simplifies those menus for one plain FM receiver, 30–512 MHz in 25 kHz steps. The [radio component](../scripts/game/Radio/Handheld/GRAY_PRC152Component.c) keeps preset and live tuning separate.

Slider uses seven name characters where the guide allows eleven. Scan timing and the temporary tuning shortcut are game choices. Split RX/TX, other waveforms, data, secure modes and position fixes are unavailable. **1/CALL**, **4** and **5/ZERO** have no home action. **LD**, **CT** and **Z** inhibit transmission and leave presets intact.

[guide]: https://studylib.net/doc/26288460/prc-152-manual
[usmc]: https://www.trngcmd.marines.mil/Portals/207/Docs/TBS/B180233%20-%20B230387%20Communications%20Equipment%20Practical%20Application%20I%20-%20%20II.pdf?ver=2015-10-30-101538-257#page=20
[sheet]: https://www.l3harris.com/sites/default/files/2020-07/cs_tc_datasheet_falcon-iii-an-prc-152a-wideband-networking-handheld-radio.pdf#page=2
