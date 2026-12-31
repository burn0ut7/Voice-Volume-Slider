# ATAK on the Milky Way

Open **ATAK** on an equipped [Milky Way](MILKY-WAY.md). The map, contacts, GeoChat, tracks and alerts belong to one app. The phone draws on its own display. It leaves the player's full-size game map and voice channel available.

For the measured Android layout and full Tools inventory, see the [ATAK-CIV reference survey](MILKY-WAY-ATAK-SURVEY.md).

## Map controls

Start on the current Reforger terrain. At minimum zoom the handset fits the playable map on screen. In landscape the compass, location lock and zoom buttons sit above the camera in the upper left. Tap the crosshair to follow your position and return from the overview. Zoom with **+**, **−**, the wheel or a double tap. Panning stops follow. Dragging the exposed map keeps moving the map even if the pointer ends over the drawer. A drag that starts in a scrollable list stays with that list.

The map follows the orientation of the handset or deployed chest display. Looking around alone does not steer the compass. Tap the compass to switch between North Up and Track Up, or hold it to choose a mode. Screen roll is compensated and the last stable bearing is held near vertical. While inspecting, hold Ctrl and middle mouse and drag left to turn the phone to camera-left landscape. Drag right to return to upright portrait. Tap or swipe up from the white handle along the bottom for Back, Home, Recents and Rotate. The keys replace the handle for 3.5 seconds. Tap the down arrow to hide them sooner. Wide screens keep the tool pane on the right. Portrait uses the lower half of the display.

The lower right readout shows your callsign, game grid, altitude, heading, speed and follow state. Tap the readout to open your position. The player arrow opens a separate wheel with callsign, profile, orientation, position, tracks, sharing, Quick Nav and range from the current fix. Tap its center for position details. The five-digit east and north values are local terrain metres. The phone does not invent an MGRS zone or a GPS uncertainty for a game world.

| Top control, left to right | In-game action |
|---|---|
| Contacts | Open All Chat Rooms, Groups and the contact filters. |
| Overlay Manager | Show or hide markers, routes, measurements, team positions and drawing objects. Open Markers for separate affiliation folders. |
| Maps | Choose the terrain imagery or elevation relief. Mobile controls grid, place names and roads. Favs stores up to 24 named views for the session. Tap a row to recall the location and scale. Use the pencil to rename it or the bin to request deletion. |
| Point Dropper | Choose an affiliation and tap open ground to place each point. Tap an existing marker for its wheel. Hold on open ground for grid entry. Use the clock for Recently Added Points and tap a row’s chevrons for Send, Rename and Del. |
| Red X | Tap to arm, then tap open ground to place or move a temporary fix. Tap the X on the map or its upper-right readout for the wheel. Tap the toolbar X again to lock or unlock placement. Hold the toolbar X to hide the fix or recall its position. |
| Bloodhound | Pick a point or an active Red X and confirm. The map displays a green line, distance and bearing. Tap the hound again to stop. |
| Tools | Scroll the grid or switch to a list. Tap the pencil, select two tools to swap, then tap the checkmark to save. Close an unfinished edit to discard it. The gear opens Toolbars and can restore the default order. |

## Marker wheels

Tap a marker for its radial menu. Tap a yellow arrow or hold its icon to reveal more choices. Release to leave the choices open or slide onto one and release to choose it. Back closes the outer choices first. Overlapping targets open **Select Item**. Tap the row to open the item or the crosshair to zoom to it while keeping the list open.

The Red X wheel starts at the top and runs clockwise.

| Control | In-game behavior |
| --- | --- |
| Fine Adjust | Zoom in and tap a new location. The arrow also offers typed game-grid entry. Holding the X itself starts fine adjustment. |
| Range & Bearing | Start a line at the X. Tap open ground for a fixed endpoint or a marker to link the line to it. If several markers overlap, pick the endpoint in **Select Item**. The line follows later moves of either linked endpoint. |
| Bloodhound | Start or stop guidance to the X. Guidance starts from your position. |
| Place Marker | Create a separate unknown marker at the fix. The arrow lets you choose friendly, neutral, hostile or unknown. The new marker has its own wheel. |
| Delete | Forget the temporary fix and its linked measurements and guidance. Saved markers remain in place. Quitting ATAK also forgets the X. |
| Polar Coordinates | Choose bearing in degrees or mils clockwise from grid north, range in metres or kilometres and inclination in degrees. Apply creates a point, a line or both. |
| Pair to Self | Toggle a live bearing and distance from your position. The arrow also offers a bullseye and compass overlay. |
| Compass Overlay | Toggle a compass centered on the fix. Its north follows the map orientation. |

Tap the center of a saved marker’s wheel for details. Tap its name, grid, elevation or remarks to edit. Elevation uses the current altitude unit. Moving a marker to a new grid or map position resamples terrain height. Remarks stay on the local point. Send opens the existing recipient picker. Holding Move, Details or the measuring icon opens their additional controls.

Recenter and zooming out to the whole island close the wheel. If you pan the map while editing a marker, returning to its wheel centers the map on that marker again.

By default, holding blank map space hides the controls. The menu button brings them back. Hold a blank part of the map while using the Point Dropper or Quick Nav for grid entry.

## Planning and map tools

- **Routes** stores one local route of 2 to 32 vertices. Choose **+ → Manual Entry**. Tap for a vertex, hold to mark a checkpoint or enable Draw and drag. Undo removes the last vertex. End saves the line and opens the route card. Tap the title, style controls, remarks or a leg to edit or inspect it. GO follows the route in straight lines and advances within 12 metres of each point. Reversing a route stops any active leg.
- **Quick Nav** guides you to a temporary location. **GoTo** centers the map on a local grid. **Elevation** samples the terrain under the reticle.
- **Range Tools** opens four icons. From left to right they create a circle, a line with draggable endpoints, a fixed line or a bullseye. Tap twice for the origin and edge or destination. The active icon has a gold underline. A circle joins Drawing Tools. A new line or bullseye replaces the current measurement. The bullseye uses three rings and a 10 m minimum radius in the game.
- **Drawing Tools** stores up to 16 circles, rectangles, closed shapes or freehand lines. Tap a circle center, a shape edge or a row to inspect, move, rename or hide the drawing. Closed shapes can monitor the phone holder’s own fix for entry, exit or both. **Geofence** lists active boundaries. The handset reports the last event and count inside the app.
- **Lasso Select** uses a closed drag to select visible local points, drawing anchors, route vertices or range endpoints. Review the checkboxes before deleting. A single selected point or route can be attached to a chat. Live contacts stay outside the selection.
- **CASEVAC** places a friendly medical marker. It makes no request. **Data Packages** shows the map attachments in game conversations and can prepare a point or route for a recipient. The player chooses when to send.
- **Clear Content** applies only to local map objects. Select Items narrows the scope. Lock both switches and press Clear to confirm. Chat history, live players and the terrain remain available.
- **Settings** opens ATAK preferences for device identity, network participation, tools, display and control options. Display Preferences includes the scale, zoom keys, center reticle and unit selectors. The initial readout uses feet above mean sea level, MPH and degrees. Control Preferences offers four blank-map hold actions. It can toggle the toolbar, drop a point, place a locked Red X or do nothing. The profile remembers these choices and the tile order and presentation. **Quit** asks before closing the app and ending its active session.

## Blue Force Tracking

Choose **Tools → Blue Force Tracker** or tap the Blue Force Tracker row in **Overlay Manager** for positions, distance, bearing and age. Its visibility switch only affects your local map. Tap a contact for details. **Tools → [Radio Controls](MILKY-WAY-RADIO.md)** opens the in-game Wave Relay integration.

Open the people icon to see contacts. Each participant must open ATAK at least once with a usable device. **My profile** controls callsign, team colour, role, network participation, location and the tracking layer. Team and role are presentation and chat filters. They cannot grant access to another faction.

The map identifies friendly users by callsign, colour and direction. Tap a marker for distance, bearing, speed, position age, chat, tracking and contact controls. Choose from a list if several objects overlap. In Contacts the star opens Favorites. Use the green plus or red minus to select players to add or remove, then confirm. Back returns to the full list. The checkbox on Contacts opens bulk selection for favorites, hiding or showing contacts. Search and the bottom filters also apply to the selection list.

| Choice | Effect |
| --- | --- |
| Turn off the Blue Force Tracking layer | Hide others' tracks and markers on this screen. Your outgoing location preference stays the same. |
| Turn off Location | Stop publishing new coordinates and disarm your location alert. Messaging remains available. |
| Turn off the ATAK network or close ATAK in Recents | Sign out. Home, display lock and stowing the same item keep an established session while it remains eligible. |
| Open Track history | Start or stop your trail, inspect saved samples, show or hide a trail, delete it, or convert a trail to a route. Start a teammate's trail from their contact card. |

The game server checks the controlled character, life state, faction and item ownership. A transfer, death or change of side invalidates membership. The phone discards the prior side's conversations, team tracks and imported objects on a side change. Position updates are periodic. A late contact turns stale after 8 seconds. Positions older than 45 seconds disappear. A departure marks the last fix stale. Turning off location clears the position on the next report. A new session from the same player replaces the old map marker, even if other people use the same callsign. A new session cannot inherit the old session's private chats or group membership.

## GeoChat

Choose **Tools → Chat** to resume a conversation or open **Contacts** to start one. **All Chat Rooms** opens the faction conversation. **Groups → Teams & roles** leads to your game squad, selected team and role. Squad chat requires actual game group membership. Group owners can edit membership, add one level of subgroups and delete their own groups.

- Tap the composer and type on your keyboard or tap the glass. Press Enter or tap **Done** to update the draft. Escape or **Cancel** keeps the previous draft. Tap **Send** to post. A failed direct send leaves the draft available. A server echo records acceptance. Direct-message delivery and read receipts come from the recipient. A group recipient count is not a read receipt.
- Tap a quick reply to put its text in the composer. Send is a separate action. The bank button cycles through eight sets of four slots. The final JM2 slot starts empty. Hold any slot to edit the short label and phrase. Custom replies stay in the same named banks after an update.
- The paperclip beside Send is a game shortcut for attaching a location, saved point or route. On the receiving phone, tap the message attachment to inspect it. Pan to it or add it to the map. Replacing a saved route asks for confirmation.
- Tap an incoming banner to open that conversation or swipe it up to dismiss. Search the chat summaries for a conversation. Unread counts remain until the conversation is opened.

## Alerts

Open **Tools → Alert**. Pick the type and set both **Arm alert** and **Broadcast location** with location enabled. The page indicates pending changes until the game server confirms them. Switch either control off to stop. Incoming alerts are listed separately. This is a game mechanic and cannot contact emergency services.

## Session limits

The phone keeps up to 240 messages of 120 characters each, 48 points and 12 trails of up to 128 samples. Self trails sample while the phone is active. Stowing it can leave a gap in the trail. A route made from a long trail samples up to 32 points including the endpoints. A player can own up to 16 custom groups with 32 members each including the owner. These are gameplay limits.

The launcher layout, custom quick replies and chest mount preference follow the player across servers. Chat, contacts, trail history, map objects and local notes are session data. No real TAK server, device administration, credentials, APK or external messaging service is involved.

## Scope of the adaptation

The drawer has 20 counterparts to the 29 Android entries, plus Blue Force Tracker, My Profile, Point Dropper, Maps and Overlay Manager shortcuts. Several counterparts intentionally cover a subset. Radio Controls opens the game radio. Digital Pointer and drawings stay local. Data Packages uses session attachments. Route GO and the 12 m advance threshold implement game guidance. The emulator showed the GO button without demonstrating that advancement rule.

First Person, Gallery, Import, Link EUD, Plugins, Quick Pic, Resection, Rubber Sheet and Video remain deferred. The handheld uses the current terrain and omits Android account provisioning, the developer watermark and tutorial pop-ups.

## Evidence and items to revisit

The [ATAK 5.3 Software User Manual](https://static1.squarespace.com/static/5404b7d2e4b0feb6e5d9636b/t/6756e0a435922f074199ba09/1733746857539/ATAK%205.3%20Software%20User%20Manual.pdf) illustrates the map and tools on pages 5, 9, 12, 16–21 and 25–26, communications on pages 35–38, and additional field tools on pages 51 and 60. The [Army Nett Warrior overview](https://cpeground.army.mil/Equipment/Equipment-Portfolio/PM-SWAR-Portfolio/Nett-Warrior/) and the [Army Communicator field account](https://www.lineofdeparture.army.mil/Journals/Army-Communicator/Archive/Spring-2025/ITN-Equipment-in-the-LSB/) inform the carried device, position reports and chat. The panels adapt those functions to a moving in-world screen in either orientation.

- Verify the exact ATAK-MIL build, plugins, unit roles, symbols, message banks and alert timing against an authorized example before claiming a one-to-one match. The initial quick replies come from the observed CIV app. Timing and delivery are game rules.
- Actual unit permissions, offline delivery through TAK Server, external data formats and cross-network forwarding are outside the game session. The host uses actual player inventory, factions and groups for game access.
- Check gamepad ergonomics, high population, packet loss and a sustained player session separately. One Workbench player and six synthetic position reports exercised selection, adding and removing favorites, hidden contacts, session replacement and stale fixes. A two-point route advanced on reaching the first point and ended at the second. Multiplayer delivery, reconnects between real clients and receipt of shared objects still need a multi-client pass.
