# ATAK-CIV reference for Milky Way

This is the reference survey for the [in-game phone](MILKY-WAY-ATAK.md). A menu listed here is a feature to compare against the mod. The game does not run the Android package.

## Capture setup

The reference is [ATAK-CIV 5.5.1.8](https://github.com/TAK-Product-Center/atak-civ/releases/tag/5.5.1.8), revision 7f381e4d, Android 14, 420 dpi, 2160 × 1080 landscape or 1080 × 2160 portrait. Four visible Android Virtual Devices isolated the map and toolbar, two groups of Tools, and settings. The SDK viewport captures and Android view trees live outside the addon. The 34 action definitions in the distribution do not correspond one for one to the 29 default drawer entries. Several actions live on the toolbar.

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

## Verification boundaries

The positions above are Android view bounds. Map graphics can be rendered without native views. A matching button name alone does not verify its behavior. Inspect short taps and stationary holds separately, suppress the release tap after a drag, and compare both orientations on the real in-game surface. The survey avoids live alert transmission, external accounts, device pairing, imports, content deletion and accepting destructive confirmations. Real service interoperability remains outside this simulation.
