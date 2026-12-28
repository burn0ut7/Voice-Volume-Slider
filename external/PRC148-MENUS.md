# AN/PRC-148 controls and menus

For game controls and current limitations, see [Using the radio in Slider](#using-the-radio-in-slider). For differences across handhelds, manpacks and mounts, see [Radio controls](RADIO-CONTROLS.md).

The equipment reference below uses the [Thales JEM student guide][jem]. The [earlier MBITR manual][mb] fills gaps in the interaction details. The final section describes the game code separately from the equipment.

## Handset and display

The [JEM controls diagrams, tab 1, pp. 9–16][jem] show a combined power and volume knob, a separate 16-position channel selector and a threaded TNC antenna connection. Give each its own interaction. The two side function buttons are programmable. Group cycling and backlight are examples of possible assignments. Holding PTT while using the arrows changes power. A tap of the squelch button toggles monitoring. A sustained press opens the current channel's threshold adjustment.

The JEM has a **read-only 80 × 32 pixel LCD and seven physical keys**. The [JEM BASIC operational screen][jem] shows group and channel names, battery, modulation and a mode indicator such as `PT`. Show lock, audio, squelch and alert symbols only when applicable. **ENT** from home brings up the frequency and tone details from BASIC page 2. **ESC** returns home. The [MBITR activity screens][activity] distinguish incoming signal strength, outgoing power and squelch adjustment.

## Keypad navigation

The [JEM keypad guide, tab 1, pp. 13–16][jem] assigns these actions to the handset. **ALT** here means the radio key. The [MBITR mode screen][mode] outlines the selected field and inverts the value during editing. Arrows browse, **ENT** starts an edit, arrows change the value and **ENT** accepts. **ALT + arrows** moves between digits. **ESC** cancels or backs out.

| Input | Result |
| --- | --- |
| MODE | Choose an audio path, beacon, traffic type, cloning, situational awareness transmit or receive, or software update. |
| GR | Browse groups with the arrows and confirm with ENT. Keep the knob at its current position. |
| ALT + MODE | Open the main menu. The radio can restrict access independently of keypad lock. |
| ALT + GR | Open Scan. |
| ALT + ESC | Toggle keypad lock. A crossed box appears at lower right while locked. |
| ALT + ENT | Toggle the lamp. |

Under **MODE**, audio can use the internal speaker or a top or side accessory, each accessory with optional sidetone. Traffic choices are voice, data and retransmission. The beacon's activation screen offers two presets or a programmed frequency. Setup lives under **PROGRAM → EMERGENCY**. See [JEM keypad functions and emergency programming][jem].

## Main menu

The [JEM initial operation chapter, tab 2, pp. 3–12][jem] lists **ZEROIZE**, **KEY FILL**, **PROGRAM**, **STATUS** and **MAINTENANCE**, in that order. Reserve the first two as unavailable labels. Unsupported accessories, software updates and secure features should never signal successful operation in the game.

| Path | Fields and behavior |
| --- | --- |
| PROGRAM → GLOBAL | Transmit timeout (30, 60, 90, 120 seconds or unlimited), lamp timeout (10, 20, 30, 40 seconds or unlimited), clock, microphone sensitivity, side connector, tone volume (0–7), brightness and contrast. PC password changes are out of scope. |
| PROGRAM → CHANNEL | Select the channel and operating mode. See the three BASIC pages below. |
| PROGRAM → EMERGENCY | Set up the AM beacon, its timing and situational awareness. MODE controls activation. |
| PROGRAM → GROUP | Name a group, assign a channel to the physical switch position and enable or disable that position. The channel name comes from CHANNEL. |
| STATUS | GPS TX and GPS RX depend on available data. Clock and Julian day are read-only here. Reserve KEY DATABASE as unavailable. |
| MAINTENANCE | BIT runs diagnostics. Elapsed time separates transmit, receive and standby hours and minutes. Options lists installed capabilities. |

**Group mapping matters.** On the [JEM, tab 2, pp. 11–12][jem], any position in groups 01–16 can reference channel 001–256. Turn the selector to choose the position being assigned. A group has a three-character label and a channel has a seven-character label. Computing the channel from contiguous blocks loses custom mappings. The [older MBITR, §2.2.1][groups] has ten groups and channels 00–99.

### PROGRAM → CHANNEL → BASIC

The [JEM Basic Programming lesson, pp. 3–7][jem] separates these pages from the home readout.

1. **Channel identity and power.** Select a channel by number or turn the selector within the current group. Show the mode indicator, label, power and operating mode. AM offers 1 or 5 W. FM offers 0.1, 0.5, 1, 3 or 5 W.
2. **Frequency and modulation.** Editing RX also updates TX. Show both frequencies, separate receive and transmit tones, modulation, traffic rate and an unavailable key field. BASIC covers 30–512 MHz with AM, FM or narrow FM. Tone controls apply to plain FM and narrow FM. Use the game's actual tuning limits.
3. **Signal settings.** The fields cover repeater delay, fade bridge, synchronization and squelch. The squelch scale runs from 0 to 7 and defaults to 3.

## Scan

The [JEM keypad and View/Edit Scan Plan sections][jem] confirm the shortcut, named plans, priorities and switch assignments. The following detailed flow comes from **MBITR**. Treat it as a reference where the JEM guide leaves the keypad sequence unspecified.

- [Scan menu and priority, §2.2.4.2][scan] — **SCAN** starts monitoring. **PRI** assigns and enables up to two priority channels from the selected plan. **ESC** or **ALT + GR** exits active scanning.
- [Plan selection and configuration][plans] — **SPLAN** selects a plan. **CONFIG** edits its label and maps each knob position to a channel with an include or exclude setting. Keep this separate from the operating group.
- [Monitoring behavior, §2.2.4.1][monitor] — Start on the selected home channel. Check priority channels between ordinary entries. Show the receiving channel while traffic is present and hold it for about two seconds afterward. PTT during that window replies there. Only offer active monitoring if the game can actually receive those channels.

## Using the radio in Slider

Mission authors can [set named memories and the starting channel](RADIO-PRESETS.md) on a faction, group or character.

Equip the radio and hold the normal inspect action (**R** or **Y** by default). Look around normally with the mouse or right stick. Aim the **fixed center dot** at a physical control until its faint outline appears. Release inspect to leave the panel. The [input configuration](../configs/System/chimeraInputCommon.conf) and [panel code](../scripts/game/Radio/Handheld/GRAY_RadioPanel.c) define the bindings below. See [Workbench checks](#workbench-checks) for test status.

With the radio in your hand and **R released**, press middle mouse or the melee binding to swing the handset. While inspecting, middle mouse only rotates the set.

| Action while inspecting | Mouse and keyboard | Xbox |
| --- | --- | --- |
| Free look and aim the center dot | Move the mouse | Move the right stick |
| Step focus between physical controls | Keyboard arrows | D-pad |
| Press the focused control | Left click or Return | A |
| Press the handset's ESC or ALT key | Backspace or left Ctrl | B or X with a keypad control focused |
| Turn a knob down or up | Wheel, − or =. Right click steps down. | X or A while aimed at the knob |
| Show the side or empty antenna socket, then return to the front | Tap middle mouse or V | Tap LT |
| Rotate the set freely | Hold middle mouse or V and move the mouse | Hold LT and move the right stick |

**The LCD is read-only.** A displayed selection shows which field the keys control. The glass has no focus target and accepts no clicks, wheel turns or drags. Use the handset's physical arrows to browse or change a value. Hold an arrow to repeat. Keyboard arrows and the D-pad are optional shortcuts for focusing a physical control.

Tap the handset's ALT once, then press the second key. Pressing ALT again clears it. **ENT** starts or accepts an edit. **ESC** discards a draft or returns one page. During a name or frequency edit, press ALT followed by a handset arrow to move between characters.

### Switch, preset and manual tuning

The [issued radio](../Prefabs/Items/Equipment/Radios/Radio_PRC148.et) has one transceiver. **SW** is the knob position. **CH** is the saved memory a group assigns to that position. The MHz readout shows the dial's actual frequency. The issued plan starts at 32 MHz with 200 kHz between memories. Its programming grid is 25 kHz from 30 to 512 MHz.

- **Recall** — Turn the selector or press ALT then an arrow at home. GR selects another group and ENT recalls its corresponding enabled position. Disabled positions are skipped.
- **Program** — ALT then MODE → PROGRAM → CHANNEL. Editing the CH number chooses a memory to work on. It does not recall that memory. Use the bottom row to advance through BASIC. Editing the frequency of the preset currently being heard retunes the dial. Other memories can be edited without leaving the current frequency.
- **Tune temporarily** — A direct tune via the voice menu leaves the saved memory intact. The label becomes **MANUAL** when the live frequency differs from the selected preset. Recall a position to return to its saved frequency and power.

### Display adjustment

Open **ALT then MODE → PROGRAM → GLOBAL → SET DISPLAY**, just below TONE VOLUME. Pick brightness or contrast, press ENT and use the radio arrows. ENT saves the change and ESC cancels it. Both settings start at 3 on a five-level game scale. The [JEM guide, tab 2, p. 9][jem] names the two adjustments without specifying a scale. ALT then ENT independently switches the lamp on or off. BL TIMEOUT controls how long it stays on.

### Changing the antenna

1. Leave room in your inventory, then click the base of the fitted whip. The radio tips to expose the socket while the whip unscrews and lifts out. The original item moves into inventory.
2. If you raise the radio again with the socket empty, tap middle mouse or V to show it. To adjust the angle yourself, hold either control and drag down toward you.
3. Click the empty seat to install the longest compatible loose whip. Right click or turn one step down for the shortest. The radio returns to the front when the whip is fitted.

### Coverage and gaps

This table describes the [console](../scripts/game/Radio/Handheld/GRAY_JEMConsole.c), [memory](../scripts/game/Radio/Handheld/GRAY_PresetRadioComponent.c), [panel](../scripts/game/Radio/Handheld/GRAY_PRC148Component.c), [socket](../scripts/game/Radio/Handheld/GRAY_RadioSocketComponent.c) and [transmit timer](../scripts/game/GRAY_VoiceTransmission.c). “Implemented” means a game action exists. Test results follow the table.

| Area | Coverage in this build |
| --- | --- |
| Home and keys | **Implemented.** ENT shows linked RX/TX. ALT then ESC locks or unlocks the keypad. ALT then ENT or side F1 toggles the lamp. The volume knob also controls power. Home arrows change listening volume. Nearby viewers see both the volume knob angle and the temporary percentage. A picked-up radio starts at 100% listening volume. The battery graphic shows a powered set. Slider does not simulate battery depletion. |
| MODE | **Partial.** Internal, top and side select speaker, handset and headset listening profiles. An explicit listening override takes priority. Sidetone variants, beacon, data, retransmission, cloning, situational awareness and updates are unavailable. |
| GLOBAL | **Partial.** Native PTT, numbered shortcuts and side PTT share one transmit timer. It reads the limit once when the game accepts a press on this handheld's active dial. The lamp timer, display settings and side connector toggle are present. Clock setting, microphone sensitivity, tone volume and PC access are unavailable. |
| CHANNEL and GROUP | **Implemented for plain FM.** The server checks preset names, power, frequency, group labels and assignments. Use the physical selector inside PROGRAM → GROUP to choose a position to edit. Disabling it preserves its assigned channel for later recall. A group must retain one enabled position. |
| BASIC | **Partial.** RX and TX share a frequency. Each memory stores its own power and squelch threshold. Tap the side squelch key to monitor or hold it for about 1.3 seconds to edit the threshold. Split frequencies, AM, narrow FM, tones, repeater delay, fade and synchronization are unavailable. |
| Scan | **Partial.** ALT then GR opens Scan. Side F2 toggles normal scan. SPLAN chooses SP0–SP7. CONFIG toggles positions in the current group's scan mask. PRI revisits the starting position. The single receiver steps roughly every 0.9 seconds and pauses on traffic for a further two seconds. Transmit returns to the home frequency. Lowering the radio stops scan. |
| STATUS and MAINTENANCE | **Partial.** The clock uses world time and day of year. BIT checks the tuning grid, power and antenna. Time counters cover powered use in hand. Options describes this game profile. GPS, key information and real circuit diagnostics are unavailable. |
| Antenna | **Implemented.** The turn and lift take about 1.46 seconds. A bare socket has severe signal loss. Removing the whip leaves the dial powered. |
| Other branches | **Unavailable.** Emergency programming, ZEROIZE, KEY FILL and secure operations have no simulated effect. |

### Workbench checks

All 48 menu sequences passed in Reforger Workbench 1.9.0.42 using the seven physical keys. They covered navigation, lock, scan, BASIC pages, timers, display edits and maintenance. A private test supplied character look angles during native inspection. The dot stayed centered while aiming at each key, both knobs, the side lamp, the whip and the empty socket. Pressing over the LCD found no target and left the menu unchanged. Standing and crouched inspection both reached the bottom ALT key.

Local Play checks used the real prefab with simulated panel events. Re-enabling a position recalled its assignment and two memories retained different squelch thresholds. A manual tune of 150.125 MHz survived preset edits until recall. The antenna came off into inventory and another whip fitted the socket. The LCD showed **030S** for the transmit timeout. Both canceled timers remained silent past their deadlines. The fixture kept the microphone idle. See [interactive radio panels](RADIO-EXPERIMENTS.md#interactive-radio-panels).

The shared [panel target](../scripts/game/Radio/Handheld/GRAY_PanelTarget.c) represents one physical module. Its `PanelEvent` receives a control ID, event phase, local coordinates and direction or step count. A single [rocker control](../scripts/game/Radio/Handheld/GRAY_PanelControl.c) uses `Direction(uv)` to distinguish its two halves. The current radio stores integer kHz and displays MHz. The framework reserves `SCREEN` for touchscreen devices. The PRC-148 uses physical controls only. The [PRC-152](PRC152-MENUS.md) uses the same panel with its own keypad, two rockers and a different display. Manpacks and vehicle racks remain [design references](RADIO-CONTROLS.md).

**Remaining live checks**

- Use a physical Xbox controller and mouse to check inspection, free look, rotation, lowering, camera movement and Alt-Tab. Inspect the new socket angle, return to front, LCD brightness and contrast under different lighting.
- On a live voice link, verify timeout and release for side, native and numbered PTT, including loss of focus. Confirm the home frequency is restored before transmitting during a scan hold.
- Check removal with a full inventory and several compatible spares. Repeat with high network latency and loss.

[jem]: https://studylib.net/doc/27413356/an-prc-148-jem-student-guide-v10-1-.01.06
[mb]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html
[groups]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html?page=27
[activity]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html?page=30
[mode]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html?page=31
[monitor]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html?page=50
[scan]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html?page=51
[plans]: https://www.manualslib.com/manual/3003969/Thales-An-Prc-148.html?page=52
