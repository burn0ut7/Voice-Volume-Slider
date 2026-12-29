# Milky Way field computer

Give a player [Phone_MilkyWay.et](../prefabs/Items/Equipment/Phones/Phone_MilkyWay.et) through a scenario loadout or place it as an inventory item. Equip the phone and hold **Inspect** (R or Y by default). To unlock, aim at the padlock and click, or press on the glass and drag upward. Release Inspect to lower the phone. Existing radio presets and loadouts stay unchanged.

## Handheld controls

| Task | Control |
| --- | --- |
| Aim | Look with the mouse or right stick. A rim shows the control under the centre dot. |
| Press | Left click, Return or A. The arrows or D-pad can move focus between controls. |
| Drag | Hold left click on the glass and move the mouse. The aiming dot stays fixed while the content moves. Right click during the drag cancels it. |
| Scroll | Drag a list vertically, use the wheel or pull the scrollbar. Tap the lower chevron to advance or **Back to top** at the end. |
| Roll the phone | Keep **R** held. Hold **Ctrl + middle mouse** and drag left toward landscape or right toward portrait. The turn stops at each end. Either Ctrl key works. Vertical movement is ignored. Release the mouse button to keep the angle. |
| Cycle views | Start upright. Tap middle mouse once for landscape with the camera on the left. Tap again to show the volume and power keys on the right edge. The next tap returns to upright. |
| Turn the wrist | Hold middle mouse and drag in either direction. V and LT also work outside text entry. A drag leaves the phone at the chosen angle. |
| Type | When the phone keypad opens, type on your keyboard or tap the glass. Enter confirms the field. Escape cancels it. Backspace edits the text. |
| Show navigation | Tap the white handle at the bottom or swipe up from it. Back, Home, Recents and Rotate appear for 3.5 seconds. Tap the small down arrow in the middle to dismiss them early. |
| Change orientation | Tap the blue Rotate icon to switch between portrait and landscape, or drag it horizontally for fine adjustment. |
| Go back | Use the back arrow or B. Tap the circle or X for Home. Outside text entry, Backspace goes back and Left Ctrl alone goes Home. |
| Switch apps | Open navigation and tap the three bars. Tap a card to resume, swipe sideways or tap × to close. |
| Lock or wake | Press the physical side key. A tap on the sleeping glass also wakes it. |
| Adjust sound | Press either half of the volume rocker. The pop-up slider adjusts local touch feedback. |

Swipe down from the top edge for brightness, touch sounds, location, night light, Settings and lock. Swipe up or tap below the panel to close it. Scroll **Settings** for 12/24-hour time, seconds, screen timeout, callsign, **Keep ATAK awake**, **Track up**, **Show controls** and **Chest mount**. Show controls outlines available touch targets. The clock uses scenario time where available.

## Launcher and storage

The four built-in apps are ATAK, Compass, Notes and Settings. Swipe horizontally across Home or tap a page dot. Open the drawer for the full list. Hold an app and drag it to another slot or over a neighbour to swap. Hold at an edge to change pages or create another one. Each page holds 12 apps. The four dock slots stay visible on every page.

Home positions, edited quick replies and the chest mount preference live in `$profile:VoiceSliderMilkyWay.json` on the player's machine. A missing mod keeps its reserved slot when changing servers. See the [app extension guide](MILKY-WAY-APPS.md) to add an application from a separate addon.

The keypad takes keyboard focus automatically while the phone is raised and unlocked. You can switch between keys and the glass during an edit. Hold Backspace on the glass to clear an entry. In a grid field, press Enter to accept the proposed position or start typing digits to replace it. In ATAK chat, Enter updates the draft. Tap **Send** to transmit.

The counter measures UTF-8 bytes. Callsigns and point names allow 14, notes allow 72 and ATAK messages allow 120. Some letters take more than one byte. **Notes** holds up to 24 entries. Notes stay local to the holder and the current item session. Stowing and re-equipping the same item retains this session. A new holder or a fresh game session starts over.

## Orientation and hands-free use

Hold Inspect while turning. The phone stays between upright portrait and landscape with the front camera on the left. The layout changes at 50° on the way to landscape and 40° on the way back. This keeps menus stable near a diagonal. Release within 4° of either end to straighten the phone, or anywhere between to keep a tilt.

The navigation handle stays on the bottom edge in both orientations. In landscape the app dock moves to the right on Home. The app grid keeps each icon in its saved slot. Lists scroll beside their controls and the keyboard sits beside the text. Aim at the glass again after turning the phone. Touch follows the screen even at an angle. Start a drag on the map to pan or on the rotate icon to roll. Moving over the other control keeps the original gesture.

Compass, the self arrow and track-up read the orientation of the handset or chest display. Turning your wrist left or right changes the heading. Rolling the screen or looking away leaves the heading alone. Compass still works with Location off. Coordinates, speed and route guidance require Location.

Leave the phone unlocked, stow it and look down in first person. The chest display opens in landscape. **Settings → Chest mount** also offers **Freelook** for the game's free-look action and **Off** to keep it stowed. Compass or a supported add-on can show a read-only view. Otherwise an active ATAK session supplies the map, heading, network and counts. The tray stays folded without a supported view. Aiming down sights clears the display. Raising the handset again starts in portrait and preserves the current app and draft.

See [MPU5 and chest mount](MILKY-WAY-RADIO.md) for equipment, radio programming, link checks and limitations.

## ATAK map

See [ATAK communications and tracking](MILKY-WAY-ATAK.md) for Blue Force Tracking, GeoChat, group permissions, quick replies, sharing map objects, tracks and alerts. The top buttons run left to right.

| Button | Behavior |
| --- | --- |
| Tools | Scroll through map tools and shortcuts to Compass and Notes. |
| Range and bearing | Tap two positions to measure horizontal distance and bearing from the first to the second. |
| Quick mark | Place an X at the map centre. |
| Point dropper | Choose an affiliation, then tap a position. Tap a point or its label to view details, rename it, move it, navigate to it or confirm deletion. |
| Routes | Add up to 32 positions. Undo removes the last one, Cancel discards the draft and Save route replaces the saved route. |
| Layers | Toggle authored imagery, grid, place names, roads, points, route, measurement and Blue Force Tracking. With imagery disabled or unavailable the phone samples local elevation. |
| Overlay manager | Start route guidance, clear the saved route or measurement, and browse up to 48 local points. |

Drag the map to stop following your position. Tap the crosshair to follow again. The compass switches between north-up and track-up. Use +/−, the wheel or a double tap to zoom. Hold on open map space to hide or restore the toolbar. Tap the blue arrow or the lower-right readout for location and callsign settings. Guidance uses straight segments and advances to the next route point within 12 m. The × on its banner stops guidance.

Coordinates use Reforger world metres. The grid comes from the game map. Map labels use geographic descriptors, and roads depend on the world's road network. Disabling location hides the live position and pauses navigation. Map changes stay on the phone and leave the player's main map alone.

## Scope and reference

The [public ATAK 5.3 manual](https://static1.squarespace.com/static/5404b7d2e4b0feb6e5d9636b/t/6756e0a435922f074199ba09/1733746857539/ATAK%205.3%20Software%20User%20Manual.pdf) informed the toolbar, self marker, radial interaction, layers, points and route workflow. The portrait and landscape views use the game's terrain and local player. Position reports, chat and alerts travel between eligible players in the current mission. The handset uses Slider's inspect controls with an unpowered radio base, no transceivers and no voice channel. The volume keys adjust phone feedback only.

See the [editable model and re-export notes](ArtSource/MilkyWay/README.md), [device component](../scripts/game/MilkyWay/GRAY_MilkyWayComponent.c) and [touch controller](../scripts/game/MilkyWay/GRAY_MWPanel.c).
