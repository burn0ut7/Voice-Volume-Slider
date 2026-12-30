# AN/PRC-152 controls and menus

## Using the radio in Slider

Mission authors can [set named memories and the starting channel](RADIO-PRESETS.md) on a faction, group or character. The [model and reference notes](ArtSource/PRC152/README.md) cover the handset, switch positions and export settings.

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

- **Browse without retuning.** In **F**, use **PRE +/−**. The inverted number marks a preview. The receiver stays on the current net until **ENT** or four seconds after the last step. **CLR** cancels. Lowering the set, switching positions, transmitting, or tuning elsewhere also cancels a pending preview. Handing over the radio never starts a timed recall.
- **Recall by number.** Press **ENT → 4 → 2 → ENT** for preset 42. The knob stays at F. Inside the number field **PRE +/−** scrolls the draft until you press **ENT**.
- **Tune temporarily.** From home in F, press either handset arrow **←/→**, enter **150125** and press **ENT** for 150.1250 MHz. Use **032025** for 32.0250 MHz. The optional fourth decimal must be zero and the radio still tunes in 25 kHz steps. The voice menu can also retune the receiver. **MANUAL** appears when the dial differs from the selected memory.
- **Compare and restore.** From an operating screen, press **6** or **9** to compare **MEM** with **NOW**. This is also **7/OPT → RADIO STATUS**. Press **CLR**, then **ENT → ENT** in F to recall the saved frequency. **CLR** cancels an unfinished entry.

## Operating screens

Press **0/NEXT** to cycle through four screens. Browsing and recalling a preset keeps the current screen. The online **7/OPT** lists retain the operating strip showing receive or transmit, battery, VULOS, noise squelch or monitor, and PT. The battery symbol stays full while powered. Moving VOL replaces it with a volume meter for four seconds.

| Screen | Readout |
| --- | --- |
| 1 | Preset number and name, line of sight, voice and FM. **CHAN** is a satellite channel field. CHAN and KEY show dashes in plain FM. |
| 2 | **R** shows the live receiver. **T** shows the transmit frequency or **RX ONLY**. During scan, T stays on the home frequency. |
| 3 | Voice, FM and 25 kHz bandwidth. **CLR** means clear voice here. Dashes mark unsupported coding fields. |
| 4 | Large preset number and name. Press **0** again to return to screen 1. |

## Keypad and programming

The [keypad](../scripts/game/Radio/Handheld/GRAY_PRC152Panel.c) uses **6/↑** and **9/↓** to browse rows or adjust choices. **←/→** page through long lists. **ENT** opens or accepts a field. **CLR** backs up one step. In number fields all ten keys enter digits and **←** erases one. For a name or description, tap a digit repeatedly to cycle its characters and use **←/→** to move the cursor. The first tap of **0** enters a space and **9** cycles through **Y, Z, ?, 9**.

| From home | Available actions |
| --- | --- |
| **2/LT** | Toggle backlight with ENT or select brightness or contrast, each from 1 to 5. |
| **3/MODE** | Return to normal operation. Beacon, cloning and OTAR are unavailable. |
| **7/OPT → LOCK KEYPAD** | Press ENT to lock. CLR unlocks. The side volume rocker and PTT remain available. |
| **7/OPT → RADIO OPTIONS** | AUDIO selects radio, handset or headset output. MONITOR toggles the receiver gate. |
| **7/OPT → VULOS CONFIG** | In F, select SQUELCH to change the active preset's threshold while staying online. COMSEC displays the fixed plain-text mode. |
| **7/OPT → RADIO STATUS** | Compare saved and live frequencies, power, squelch and GPS antenna status. |
| **8/PGM → RADIO CONFIG** | Set transmit timeout to off or 30, 60, 90 or 120 seconds. Adjust brightness and contrast. |
| **8/PGM → SYSTEM PRESETS → SYSTEM PRESET CONFIG** | Enter the memory number, press ENT, enter an optional description or press ENT to keep it, then select VULOS. |
| **8/PGM → SYSTEM PRESETS → SYSTEM SCAN CONFIG** | Use ENT to toggle each preset. Keep at least one checked. |

### Programming a VULOS preset

**Programming requires F and takes the radio offline.** The top line shows the memory being edited. Choose **EXIT** to return to SYSTEM PRESETS or press **8/PGM** from a programming list to resume operation.

| VULOS row | What ENT does |
| --- | --- |
| GENERAL CONFIG | Edit the 11-character preset name, then confirm **LOS** to save it. The optional description is separate from the operating name. |
| FREQUENCY | Enter RX frequency and choose **RECEIVE ONLY**. **YES** saves a receive-only preset. With **NO**, confirm **USE RX FREQ** and then the displayed TX frequency to save both fields together. Backing out before the last confirmation leaves both unchanged. |
| COMSEC | Review the fixed plain-text setting. |
| TRAFFIC | Step through the supported settings **VOICE → CLR → FM**. |
| TX POWER | Select **LOW** (0.25 W), **MEDIUM** (2 W), **HIGH** (5 W) or **USER**. USER allows 0–13 dB below full power in 1 dB steps. The radio stores the resulting milliwatts. Settings 00, 04 and 13 reopen as the corresponding named level. |
| SQUELCH | Set the noise threshold from 0 to 7. |
| EXIT | Return to SYSTEM PRESETS. |

To save 150.1250 MHz in preset 42, open SYSTEM PRESET CONFIG and enter **42 → ENT**. Press **ENT** to keep the description and **ENT** to select VULOS. Choose **FREQUENCY**, enter **1501250 → ENT**, then confirm **NO → USE RX FREQ → 150.1250 MHz** with **ENT** at each step. Editing another memory leaves the live dial alone. Editing the current memory retunes it only if the dial was still on the old saved frequency.

## Scan, voice and fittings

**S** scans presets 01–05 by default while raised. The single receiver steps about every 0.9 seconds and pauses for two seconds after traffic. Lowering stops scan. PTT returns to the home frequency before transmitting. An external retune supersedes the scan.

Hold side **PTT** to speak. Side **MON** toggles monitoring and the **VOL** rocker changes personal listening volume. Nearby viewers see the same VOL meter and temporary percentage as the operator. Each player controls their own audio. A picked-up radio starts at 100% listening volume.

With inventory space available, press the RF whip or GPS fitting to unscrew it. The handset tips toward its sockets. Press the empty socket to fit a compatible spare. Removing the RF whip severely reduces signal. GPS status reports the fitted part only.

## Reference and limits

The [AN/PRC-152 student guide][guide] covers the controls on pp. 24–29, programming and power levels on pp. 51–54, operating screens and four-second recall on pp. 55–59, and online options on p. 60. [USMC Communication Equipment I and II, Annex G, p. 48][annex] gives the order of the description, waveform, name, linked frequencies and traffic fields. The [USMC practical guide, p. 20][usmc] shows VULOS CONFIG in the third PGM slot where the student guide shows HAVEQUICK II CONFIG. Slider follows the student guide's order. The [L3Harris AN/PRC-152A data sheet, p. 2][sheet] cross-checks the shared selector positions and 99 presets.

The [game console](../scripts/game/Radio/Handheld/GRAY_PRC152Console.c) simplifies those menus for one plain FM receiver, 30–512 MHz in 25 kHz steps. The [radio component](../scripts/game/Radio/Handheld/GRAY_PRC152Component.c) keeps preset and live tuning separate.

Slider limits the description to 11 characters. Scan timing, the temporary tuning shortcut and the 0–7 noise threshold are game choices. Split RX/TX, tone/code squelch, other waveforms, data, secure modes and position fixes are unavailable. **1/CALL**, **4** and **5/ZERO** have no home action. **LD**, **CT** and **Z** inhibit transmission and leave presets intact.

[guide]: https://studylib.net/doc/26288460/prc-152-manual
[annex]: https://www.trngcmd.marines.mil/Portals/207/Docs/TBS/B180231XQ-B280385XQ%20Communications%20Equipment%20I%20and%20II.pdf#page=48
[usmc]: https://www.trngcmd.marines.mil/Portals/207/Docs/TBS/B180233%20-%20B230387%20Communications%20Equipment%20Practical%20Application%20I%20-%20%20II.pdf?ver=2015-10-30-101538-257#page=20
[sheet]: https://www.l3harris.com/sites/default/files/2020-07/cs_tc_datasheet_falcon-iii-an-prc-152a-wideband-networking-handheld-radio.pdf#page=2
