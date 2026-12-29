# MPU5 and the Milky Way

## Equip and connect

1. Give the same character a [Milky Way](../prefabs/Items/Equipment/Phones/Phone_MilkyWay.et) and an [MPU5](../prefabs/Items/Equipment/Radios/Radio_MPU5.et). Existing loadouts are unchanged. The phone also works alone on the mission faction network.
2. Equip the phone, hold Inspect, unlock and open **ATAK**. Tap the radio mast on the left edge in portrait or on the top bar in landscape. You can also open **Tools → Radio Controls**.
3. Choose the carried radio under **EUD cable** and confirm **Connect**. EUD means end-user device. The switch toggles the connection. **Refresh** scans the player's inventory again.
4. Tap the node name to edit it. The status page shows the data link, direct and reachable neighbors, phone grid, both push-to-talk groups and the earpiece setting.
5. In **Network**, choose a center frequency, bandwidth and output. In **Audio channels**, choose two of the 16 talk groups and a volume from 1 to 8. Selecting the other button's group swaps the two assignments. Tap the group name to edit the label.
6. Choose **Apply changes**. A change of network asks for confirmation. **Revert** restores the current program. If the knob or dial changed during editing, choose **Reload** to read the radio before trying again.

**A change of data path clears this phone's current chats, shared data and tracks.** Applying an audio change keeps the network session. Programs belong to the radio item in the running scenario. Launcher preferences stay in the user's profile.

The physical selector can be turned in Inspect using the radio controls. OFF removes the linked data path. Turning the knob up restores power. Levels 1–8 drive the two local Slider receiver levels. This is separate from the phone's touch sound volume.

## Check the connection

| What you see | What to check |
| --- | --- |
| No MPU5 found | Put a supported radio in your own inventory and tap **Refresh**. |
| Radio off | Inspect the radio and turn the selector past OFF. |
| Cable unplugged | Recover the linked item or explicitly disconnect it. Losing the item does not silently open a different network. |
| Connected with no neighbors | Check the other player's faction, active ATAK session, link, center frequency, bandwidth and range. A local link can be healthy while the player is alone. |
| Other contacts appear but no map marker | Check the other phone's Location setting, hidden contacts and **Show on map** in Blue Force Tracker. |
| Voice groups differ while messages work | Voice uses the selected talk groups. Data uses the matching network, regardless of those two choices. |

Tap the blue rectangle with a cross near the top right of the map, **Tools → Blue Force Tracker**, or **Blue Force Tracker** on the radio page. The roster gives age, distance, bearing and status. Tap any row for the contact page, direct chat and track controls. See [ATAK](MILKY-WAY-ATAK.md) for sharing, group chat and alerts.

## Use the folding carrier

Open ATAK and stow the unlocked phone to keep the map available. In first person look down toward your chest, or use free look while glancing down. **Settings → Chest mount** cycles through **Look down**, **Freelook** and **Off**. Freelook mode opens the tray with the game's free-look action alone. The setting follows your local profile between servers.

The carrier opens a read-only, landscape view of the same phone. It keeps your hands and game controls free and shows its own orientation, nearby fixes, route guidance, network, unread count and alerts. Compass and compatible apps can supply their own read-only view when stowed in the foreground. Raise the phone for touch editing at your last hand angle. Locking the phone keeps the tray closed. Closing ATAK removes the map until you launch it again. It folds out of the way when using another gadget, aiming down sights, entering a vehicle, opening menus or switching to third person. The carrier is an owner-only first-person visual. It does not add an inventory slot or attach a remote mesh to other players' vests.

Compass and track-up read the world transform of the display in use. The sensor compensates for the roll in your hand, then measures the horizontal bearing. A quarter turn or a full spin leaves the compass heading stable. A short filter takes the shorter arc through north. Turning the view alone cannot steer the compass. A map drag holds rotation until release. The location switch controls coordinates and position sharing independently of the compass.

## Simulation boundaries

The server validates the phone, held item, player, radio, revision, values and labels. It maintains a graph of powered, linked ATAK participants in the same faction on the same network. A link requires both nodes to be in range. A chain of intermediate nodes can carry position reports, messages, receipts and alerts. A relay does not receive someone else's direct chat. Unlinked phones stay in a separate faction-wide session.

Distances are game tuning. At 10 MHz the three output presets give nominal radii of 650, 1,300 and 2,600 game metres. At 5 MHz those radii multiply by 1.25 and at 20 MHz by 0.8. Data range uses straight-line separation with no terrain solver. The existing Slider hardware and voice systems carry the two native game transceivers. Their internal channel numbers encode the selected network, width and talk group. This implementation does not relay voice through the data graph. It does not use a real radio interface, external TAK server, device credentials or radio keys.

Only the linked player can program the radio through the phone. The network and channel screens share settings and any pending edits across both orientations. There is no claim of exact ATAK-MIL or manufacturer firmware behavior. A physical cable, remote vest animation, per-unit plugin configuration, network provisioning and real radio waveforms are outside this implementation.

## References and open checks

- [ATAK 5.3 Software User Manual, page 31](https://static1.squarespace.com/static/5404b7d2e4b0feb6e5d9636b/t/6756e0a435922f074199ba09/1733746857539/ATAK%205.3%20Software%20User%20Manual.pdf#page=31) illustrates Radio Controls for other hardware. [ATAK Civilian 4.0 changes, section 1.2.4](https://www.scribd.com/document/677285998/ATAK-Change-Log-CIV-4-0) describes Wave Relay access within ATAK.
- The [MPU5 Basic Operator Manual, Rev P](https://device.report/m/14ca4b08f43692a59d73e969c0049130a149dfb9f716c025d1b93e6b455f56a9.pdf) covers power on pages 32–33, node status on 67–73, location on 85–90 and audio on 116–123. [Persistent Systems](https://persistentsystems.com/mpu5-capabilities/) describes the two active voice groups.
- [U.S. Army MPU5 trial](https://www.army.mil/article/222056/mpu5_radio_rakkasan_tested) and [Nett Warrior](https://cpeground.army.mil/Equipment/Equipment-Portfolio/PM-SWAR-Portfolio/Nett-Warrior/) informed the dismounted position and communication workflow. [Armor mount](https://juggernautcase.com/products/armor-mount.html) and [case](https://juggernautcase.com/products/galaxy-s23-oprtr-case.html) informed the hinge, retention cord and protective corners.
- Revisit exact plugin panels and hardware variants if an authorized build becomes available. Validate held microphone audio with human listeners, field-of-view extremes, long sessions, high population and packet loss separately from the local functional tests.
