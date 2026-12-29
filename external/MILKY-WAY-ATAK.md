# ATAK on the Milky Way

Open **ATAK** on an equipped [Milky Way](MILKY-WAY.md). The map, contacts, GeoChat, tracks and alerts belong to one app. The phone draws on its own display. It leaves the player's full-size game map and voice channel available.

For the measured Android layout and full Tools inventory, see the [ATAK-CIV reference survey](MILKY-WAY-ATAK-SURVEY.md).

## Get oriented

- Tap the north indicator to switch between north-up and track-up. The arrow follows the handset or deployed chest display. Turning your head alone does not steer it. Coordinates come from the character. The sensor compensates for screen roll and holds its last stable heading if the reference axis points nearly straight up or down. Dragging the map holds the bearing until release.
- While inspecting, hold Ctrl and middle mouse and drag sideways to rotate the phone. In landscape the map tools stay across the top. Opening a tool sheet keeps the map focus in view beside it. Dragging on the map keeps panning even when the pointer crosses the rotate icon.
- Tap the crosshair to follow your position. Tap the arrow or bottom-right readout for your location, callsign and profile. Coordinates use game world metres.
- Open the menu at top left for the full tool list. Scroll, drag the thumb, or tap the chevron to reach the bottom. The toolbar also has direct shortcuts for measurements, quick marks, points, routes, layers and the overlay list.
- The route editor accepts 2 to 32 points. A single saved route can be followed one leg at a time. A waypoint advances within 12 metres. This is straight-line guidance and does not calculate a road route.

## Blue Force Tracking

Tap the blue rectangle with a cross near the top right or choose **Tools → Blue Force Tracker** for positions, distance, bearing and age. The **Show on map** switch only changes the local layer. Tap a row to open the contact. The radio mast opens [Radio Controls](MILKY-WAY-RADIO.md). Find it on the left in portrait and on the top bar in landscape.

Open the people icon to see contacts. The green connection dot indicates a live session. Each participant must open ATAK at least once with a usable device. **My profile** controls callsign, team colour, role, network participation, location and the tracking layer. Team and role are presentation and chat filters. They cannot grant access to another faction.

The map identifies friendly users by callsign, colour and direction. Tap a marker for distance, bearing, speed, position age, chat, tracking and contact controls. Choose from a list if several objects overlap. Contacts supports search, sorting, favourites, hidden contacts and bulk actions.

| Choice | Effect |
| --- | --- |
| Turn off the Blue Force Tracking layer | Hide others' tracks and markers on this screen. Your outgoing location preference stays the same. |
| Turn off Location | Stop publishing new coordinates and disarm your location alert. Messaging remains available. |
| Turn off the ATAK network or close ATAK in Recents | Sign out. Home, display lock and stowing the same item keep an established session while it remains eligible. |
| Open Track history | Start or stop your trail, inspect saved samples, show or hide a trail, delete it, or convert a trail to a route. Start a teammate's trail from their contact card. |

The game server checks the controlled character, life state, faction and item ownership. A transfer, death or change of side invalidates membership. The phone discards the prior side's conversations, team tracks and imported objects on a side change. Position updates are periodic. A late contact turns stale after 8 seconds. Positions older than 45 seconds disappear. A departure marks the last fix stale. Turning off location clears the position on the next report. A new session from the same player replaces the old map marker, even if other people use the same callsign. A new session cannot inherit the old session's private chats or group membership.

## GeoChat

Use the speech bubble to resume conversations. Use **Contacts** to start one. The chat icon on a row opens the thread directly. Tap a contact's name for details. Open **All Chat Rooms** for the faction room, the game squad, your selected team, available role and custom groups. A squad requires actual game group membership. Group owners can edit membership, add one level of subgroups and delete their own groups.

- Tap the composer, use the touch keyboard and confirm. Tap **Send** to post. A failed direct send leaves the draft available. A server echo records acceptance. Direct-message delivery and read receipts come from the recipient. A group recipient count is not a read receipt.
- Tap a quick message to send it. The bank selector cycles through eight sets of four buttons. Hold a button to change its short label and phrase. These edits persist with your home layout.
- Use the attachment button to include a location, saved point or route. On the receiving phone, tap the message attachment to inspect it. Pan to it or add it to the map. Replacing a saved route asks for confirmation.
- Tap an incoming banner to open that conversation or swipe it up to dismiss. Search the chat summaries for a conversation. Unread counts remain until the conversation is opened.

## Alerts

Open **Tools → Alert**. Pick the type and set both **Arm alert** and **Broadcast location** with location enabled. The page indicates pending changes until the game server confirms them. Switch either control off to stop. Incoming alerts are listed separately. This is a game mechanic and cannot contact emergency services.

## Session limits

The phone keeps up to 240 messages of 120 characters each, 48 points and 12 trails of up to 128 samples. Self trails sample while the phone is active. Stowing it can leave a gap in the trail. A route made from a long trail samples up to 32 points including the endpoints. A player can own up to 16 custom groups with 32 members each including the owner. These are gameplay limits.

The launcher layout, custom quick replies and chest mount preference follow the player across servers. Chat, contacts, trail history, map objects and local notes are session data. No real TAK server, device administration, credentials, APK or external messaging service is involved.

## Evidence and items to revisit

The [ATAK 5.3 Software User Manual](https://static1.squarespace.com/static/5404b7d2e4b0feb6e5d9636b/t/6756e0a435922f074199ba09/1733746857539/ATAK%205.3%20Software%20User%20Manual.pdf) illustrates the map and tools on pages 5, 9, 12, 16–21 and 25–26, communications on pages 35–38, and additional field tools on pages 51 and 60. The [Army Nett Warrior overview](https://cpeground.army.mil/Equipment/Equipment-Portfolio/PM-SWAR-Portfolio/Nett-Warrior/) and the [Army Communicator field account](https://www.lineofdeparture.army.mil/Journals/Army-Communicator/Archive/Spring-2025/ITN-Equipment-in-the-LSB/) inform the carried device, position reports and chat. The panels adapt those functions to a moving in-world screen in either orientation.

- Verify the exact ATAK-MIL build, plugins, unit roles, symbols, message banks and alert timing against an authorized example before claiming a one-to-one match. The presets and timing here are game choices.
- Actual unit permissions, offline delivery through TAK Server, external data formats and cross-network forwarding are outside the game session. The host uses actual player inventory, factions and groups for game access.
- Check gamepad ergonomics, high population, packet loss and a sustained player session separately. Two local clients cover the core data flows. They cannot establish real-world network capacity.
