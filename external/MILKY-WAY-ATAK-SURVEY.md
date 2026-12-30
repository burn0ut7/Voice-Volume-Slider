# ATAK-CIV reference for Milky Way

This is the reference survey for the [in-game phone](MILKY-WAY-ATAK.md). A menu listed here is a feature to compare against the mod. The game does not run the Android package.

## Capture setup

The reference is [ATAK-CIV 5.5.1.8](https://github.com/TAK-Product-Center/atak-civ/releases/tag/5.5.1.8), revision 7f381e4d, Android 14, 420 dpi, 2160 × 1080 landscape or 1080 × 2160 portrait. Four visible Android Virtual Devices isolated the map and toolbar, two groups of Tools, and settings. The SDK viewport captures and Android view trees live outside the addon. The offline survey includes 583 frames with 10,187 recorded view entries across frames. A repeated view is counted each time it appears. The 34 action definitions in the distribution do not correspond one for one to the 29 default drawer entries. Several actions live on the toolbar.

## Map proportions

Measure the usable map independently of the outer display. The app fills the space between 63 px system strips. The seven upper targets are 126 px squares at 137 px pitch and align to the right. The row starts at y 63. In portrait its first target starts at x 132. In landscape it starts at x 1212. The left rail remains 126 px wide.

| Control | Landscape center in pixels | Purpose |
|---|---|---|
| Compass | 63, 133.5 | Change orientation. Holding exposes additional rotation and 3D controls. |
| Center | 63, 267 | Recenter and lock to the user. |
| Zoom | 63, 393 and 63, 519 | Increase or decrease scale. |
| Contacts | 1275, 126 | Open All Chat Rooms, Groups, search, sorting and filters. |
| Overlay Manager | 1412, 126 | Inspect overlay categories, item counts, visibility and filters. |
| Maps | 1549, 126 | Select Imagery, Mobile or Favs. |
| Point Dropper | 1686, 126 | Select the symbol family, prefix, index and marker affiliation. |
| Red X | 1823, 126 | Temporary map designation. Keep press and hold distinct. |
| Bloodhound | 1960, 126 | Open a From and To picker. A missing destination disables OK. |
| Tools | 2097, 126 | Open the tool library. |

Landscape Tools and Point Dropper take the right third. Contacts takes 40 percent. Overlay Manager and Maps take half. The map origin moves to the center of the remaining space. The panel begins at y 189. Its border ends at y 194. The Tools header ends at y 310. In portrait the map occupies y 63–1080 and the pane y 1080–2097. Both regions remain independent touch surfaces.

Tools uses three columns with 240 × 210 px hit areas. List rows are 142 px tall. The bottom row can be partially visible. Show scroll position and clip input to the visible portion of each row. The header contains Edit, Grid/List, Toolbars and Close. The gear opens **Toolbars**. The Settings tile near the end of the list opens **My Preferences**.

Keep the cyan readout at the lower right of the exposed map. Its four lines are callsign, grid, altitude with heading, and speed with estimated accuracy. Use the game world grid and handset heading. A server without a real geographic projection cannot supply a trustworthy MGRS zone. Do not hard-code the emulator fix or the player's identifier. Leave out the red development watermark and tutorial dialogs. Keep explicit decisions such as the Quit confirmation.

## Default Tools grid

Read across each row. The final cell is empty.

| Left | Middle | Right |
|---|---|---|
| Alert | Brightness | CASEVAC |
| Chat | Clear Content | Data Packages |
| Digital Pointer | Drawing Tools | Elevation |
| First Person | Gallery | Geofence |
| GoTo | Import | Lasso Select |
| Link EUD | Orientation | Plugins |
| Quick Nav | Quick Pic | Radio Controls |
| Range Tools | Resection | Routes |
| Rubber Sheet | Track History | Video |
| Settings | Quit | |

## Behavior and game integration

- **Chat and contacts** share participants. The Messages pane has search and compose actions. The room view includes an entry field, message send action, quick replies and a preset bank. Local tests did not send messages to a real service.
- **Radio Controls** showed Harris SA and Rover on the clean CIV install with zero plugins loaded. [Wave Relay](MILKY-WAY-RADIO.md) belongs to the game integration. Link EUD attempted a TAK.gov connection and was canceled. Keep simulated connections inside the game.
- **Orientation** switches the phone layout. The tool library remains available after a turn. Use the same action IDs and stable selections across orientation changes.
- **Toolbars** includes a default layout and a library of tools and plugins. Editing provides add, remove, visibility, save and discard controls. A drag that moves a button must not launch that button.
- **Settings** exposes Callsign and Device, Network, Tool, Display, Control, Legacy, Accounts, Support and About. The Support command Reset Hints re-enables dismissed tips. It is not a global opt-out. Individual tips have a suppression checkbox.
- **Quit** presents a Yes or No dialog. No returns to the map. The test left the application running.

## Landscape checks with three local markers

On Android 14, emulator 5560, the follow-up exercised all seven upper-right controls. The displayed scales below are readings from the scale bar. They vary with the view. Imagery reported no local data for this area, so road detail and tile transitions remain unverified.

| Interaction | Observed result |
|---|---|
| Center, then zoom from globe to 13 m | The position arrow stayed roughly the same size while the accuracy ring grew. Dragging after zooming back out to 115 m moved the points together with the map. |
| Point Dropper | Select Friendly once and tap twice to place two points. Switching to Neutral and tapping adds a third. Last Point follows the newest point and exposes Send, edit and delete. |
| Rename and history | Back dismisses the keyboard before closing Rename. OK updates the label and footer. The clock opens Recently Added Points, newest first. A row tap centers that point. |
| Overlay Manager | The Markers eye hid and restored all three points together while preserving the player. Friendly and Neutral folders separated the points. Selecting the neutral row opened its radial menu. Closing the overlay restored the previous history pane. |
| Maps | Mobile, Imagery and Favs remained available with points present. Empty Favs offered Add Current View. |
| Tap versus hold | A marker tap opened its radial menu. Tapping empty space dismissed it. A stationary 740 ms hold on the marker exposed a move reticle. Tapping a new position kept the name and changed the grid and altitude. The tested duration is not a measured minimum. |
| Marker information | The radial information control opened an 810 px pane (37.5% of the screen). The coordinate header and lower actions stayed fixed when scrolling to author and remarks. |
| Overlap resolution | At a 2.37 km scale, tapping the stack opened Select Item in half the display with the three points and the player. The row focus icon zoomed to 4 m and preserved the list. The row body opened the radial menu. Give these separate touch targets. |
| Red X | Tap to arm. Two map taps repositioned a single X from 127 m to 82 m. A toolbar tap locked it against further placement and another unlocked it. Holding while active cleared it. Holding while inactive restored the last position. The earlier toolbar-collapse observation did not reproduce as a Red X command. |
| Contacts | Groups exposed add and remove controls. All Chat Rooms opened a conversation and changed the pane from 40% to 50% of the screen. Test the entire row even when its text view lacks a clickable flag. |
| Bloodhound | Selecting the named neutral point enabled OK. The green tracking line, range and bearing persisted after collapsing the pane and zooming. Tapping Bloodhound again stopped tracking. |
| Tools → CASEVAC | Entered point placement. Holding empty map space opened MGRS, DD, DM, DMS, UTM and ADDR tabs. Cancelled before placement or submission. |
| Tools → Import | After scrolling, tapping Import showed Local SD, Gallery, KML Link, HTTP URL and Choose App. Cancelled without selecting a source. |

All **29 default Tools entries** have an observed first action in the Android reference. Digital Pointer supported a movable crosshair and a fixed location. A Quick Pic tap resumed Android’s camera capture activity. The test stopped there without viewing the camera, taking a photo or granting permissions. The count measures entry behavior. Deeper menus, long presses and portrait behavior have separate evidence.

## Follow-up observations

| Area | What the emulator showed |
|---|---|
| GeoChat | RGR staged “Roger” without sending it. Cycling DFLT1, DFLT2, ASLT1, ASLT2, RECON1, RECON2, JM1 and JM2 exposed 31 phrases and a dim last slot. Its tap left the composer unchanged. |
| Manual route | Taps added vertices. A hold added a checkpoint. End opened a details panel with the start, VDO, total distance, leg lengths and remarks. Automatic planning was disabled on the lab device. The GO tap did not establish a visible change in the captured route, so advancement and arrival thresholds remain unverified. |
| Maps and drawings | Favs took a name and restored the saved center and zoom. Selecting the saved circle exposed its name, position, elevation and area. The boundary dialog offered Entry, monitoring and tracking controls. The test backed out before applying a fence. |
| Range and Quick Nav | Two locations defined a range and bearing line. Circle took a center and an edge. The Dynamic line offered endpoint movement. The Bullseye test rejected a very small radius. No minimum distance was established. Quick Nav placed a single destination with range and bearing. Back preserved the destination. |
| Selection | A lasso drag opened Select Items. Item checkboxes led to choices for export, deletion or sending. The test canceled before applying any action. |
| Clear Content | A warning contained two independent locks, a map and imagery option and Select Items. Back from item selection showed Overlay Manager. Neither lock was set. |
| Data Packages | The empty view had new package, changes, multiselect, search and filter actions. No external source, export or deletion was used. |
| CASEVAC and GoTo | CASEVAC enabled placement. Holding the map opened the coordinate form. GoTo also offered a point symbol. The game uses the terrain’s own grid. |
| Map controls | Plus and minus changed the scale by roughly a factor of two. Holding the compass exposed 3D. A highlighted button alone did not establish the resulting projection. Holding empty map space hid the controls. The player arrow opened a radial menu. Tapping the cyan readout alone did not give a clear response. |
| Unit display | Feet, MSL, MPH, numeric heading and degrees were selected. Speed also offered km/h, knots and m/s. Bearing offered mils and heading offered cardinal directions. |
| Touch preferences | The selected long press action was Toggle the Toolbar. The alternatives were Drop a Point, Place RedX and Do Nothing. The lab dialog was canceled. |

The [phone guide](MILKY-WAY-ATAK.md) describes the features available in Reforger. This survey describes the Android reference only.

## Verification boundaries

The positions above are Android view bounds. Map graphics can be rendered without native views. A matching button name alone does not verify its behavior. Inspect short taps and stationary holds separately, suppress the release tap after a drag, and compare both orientations on the real in-game surface. The survey avoids live alert transmission, external accounts, device pairing, imports, content deletion and accepting destructive confirmations. Real service interoperability remains outside this simulation.
