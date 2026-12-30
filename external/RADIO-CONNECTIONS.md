# Radio headsets and audio leads

## Connecting equipment

Equip a [field headset](../prefabs/Items/Equipment/Radios/Headset_CT3.et) or [crew headset](../prefabs/Items/Equipment/Radios/Headset_H161.et) in the Headset slot and carry a portable radio. A packed headset stays disconnected. The helmet slot remains free. Wearing a DH-132A or TSh-4 also supplies a crew kit. Each compatible portable uses the headset. The selected transmitter still determines where a call goes. Each physical radio has one audio socket even if it has several dials.

To open one connection, inspect the portable, rotate it until the plug is visible, then click the plug. Click the empty jack to restore it. The other radios stay connected. Moving an item between pockets leaves a deliberate disconnect alone. Dropping and picking it up again makes it eligible to pair.

Look at the upper audio jack on the desk RT-1523 and click it. The station takes over the lead. The plug lines up, presses into the socket and turns to lock. Click again to unlock and withdraw. The personal set reconnects when the station releases the lead. **Grab handset**, **Share handset** and **Return handset** are physical actions on the phone. Headset plugs have no action-list entry or dedicated key.

## Mounted controls

Look at a jack and use the same panel click as the radio controls. Choose the yellow INT or RAD socket on a C-2298, or J2 on the FFCS. A jack change withdraws the first plug before seating the next one. The server owns the active connection and transmit permissions. The control animation follows the accepted setting. The handset's own push-to-talk switch remains available when a personal switch is disconnected.

- The [C-2298](https://radionerds.com/images/6/69/TM_11-5830-340-12.pdf#page=19) has a monitor selector and volume on the underside. The LAV commander also has a fitted AM-1780 control face for power, circuit breaker, intercom accent and radio transmit privileges.
- The [FFCS](https://www.liberatedmanuals.com/TM-11-5830-263-10.pdf#page=35) has separate WORK, MONITOR, INTERCOM and VOLUME controls. Hold the override at VOX. Releasing it or looking away returns it to VOX. The equipped armed Humvee represents an upgraded installation.
- Use the normal handset interaction to pick up or return a receiver. A door reach action belongs to the handset. It supplies no target for inserting a headset.

[ACRE2's vehicle intercom guide](https://acre2.idi-systems.com/wiki/user/vehicle-intercom) offers a useful comparison for intercom seats, radio monitoring and external access. Slider uses the visible equipment in the seat and the existing radio interaction controls.

## Two nets on one headset

A squad leader can have separate squad and platoon nets. Their assignment depends on the unit and its communication plan. The [Marine Corps platoon manual](https://www.marines.mil/Portals/1/Publications/MCRP%203-10A.3%20%28SECURED%29.pdf#page=55) describes optional squad nets. Two nets can use one [two-channel radio](https://www.army.mil/article/216962/fury_from_the_sky_helps_army_diversify_its_network) or two sets with a [dual push-to-talk unit](https://teaheadsets.com/product/u94-dual-comm-tactical-ptt/). Saving several presets in a single-channel radio does not add a second receiver.

Slider simplifies connector and adapter compatibility. Two carried sets share one headset, one upper cable and two lower leads. Additional radios share the second input, keeping the visible rig bounded. The R-148 uses its own captive headset and switch when worn alone. A mixed harness represents an adapter. The existing radio controls still select the transmitting set. Plugging in leaves frequencies, power, public speakers and access rights alone.

## What changes in play

- A connected private receiver uses the headset listening profile when the audio path is resolved. The speaker path keeps its own output. Removing PTT blocks the affected transmitter and releases a held key. Direct speech and other radio sets keep their own controls. Fully unplugging a portable returns it to its ordinary controls. Unplugging intercom leaves the crew circuit.
- The switch moves 2 mm on a local key press. Personal earcups follow the Head slot pivot. Ordinary helmets tuck the band and integrated crew helmets supply their own cups. Only the wearer's first-person view hides the cups and tucks the upper cable.
- The server tries to place a handheld in an empty equipment slot on worn gear when a radio or gear is equipped. A slot must explicitly allow `RADIO` and accept the actual item. The gear supplies the pouch, fit and visibility. With no suitable slot the radio stays in its current storage. Manual moves are respected until the next gear change.
- Dropping the connected set, losing the relevant terminal or dying clears the associated connection. An inventory transfer within a single equip operation has a chance to finish before ownership is rechecked.

Personal sets are clothing items. A crew station automatically supplies a tethered set when needed and keeps it on departure. The loaned cups, switch, plugs and cables are local visuals. Direct use of a supported radio can supply a loaner kit. The [Marine training guide](https://www.tecom.marines.mil/portals/120/docs/student%20materials/crest%20manual/rp0506.pdf#page=6) describes pressing and turning a keyed audio plug. The in-game cam travel and angle are visual approximations. Friction plugs slide straight and a captive strain relief stays fixed.

## Equipment choices

Each entry represents a distinct operating role. The field headset and remote PTT represent a modern fit. The H-161 and the existing armored crew helmets serve the vehicle installations. Actual issue varied by unit and period.

| Role | Representation in Slider | Basis |
| --- | --- | --- |
| Field radio with hearing protection | CT-3 style single-lead headset, TP-120 plug and U-94 style PTT | [Army procurement described by 3M](https://www.3m.com/3M/en_US/worker-health-safety-us/all-stories/full-story-detail/?storyid=51889921-992d-4711-9e11-c5cde9899fa3), [Marine Corps fielding](https://www.marcorsyscom.marines.mil/News/Article/2722639/new-headset-protects-hearing-enhances-voice-communication-in-combat-zones/), [TEA switch](https://teaheadsets.com/product/u94-tactical-ptt/) |
| Wheeled vehicle or remote crew station | Olive H-161/U style headset and boom | [Army TM 11-5820-401-20-1](https://www.radionerds.com/images/2/25/TM_11-5820-401-20-1.pdf#page=39), [AN/VIC-1 applications](https://www.tacticomusa.com/products/audio-accessories/audio-accessories/H-161%28%29-U/) |
| US armored crew | Use the earphones and microphone on Reforger's DH-132A and attach to the modeled downlead | [M113A1 operator manual](https://www.military-references.com/wp-content/uploads/books/tracked_vehicles/usa/m113/M113A1_Operator_s_Manual_TM-9-2300-257-10_1978.pdf#page=93) |
| Soviet armored crew | Use both stock TSh-4 helmet variants. The covered earphone has no exposed socket, so the cable emerges through the lower seam. | [Helmet manufacturer](https://tynys.kz/products/tankovyj-shlemofon-tsh-3-tsh-4-zimnij-letnij/), [BMP-2 intercom manual](https://www.military-references.com/wp-content/uploads/books/ifv/ussr/bmp-2/%D0%91%D0%BE%D0%B5%D0%B2%D0%B0%D1%8F_%D0%BC%D0%B0%D1%88%D0%B8%D0%BD%D0%B0_%D0%BF%D0%B5%D1%85%D0%BE%D1%82%D1%8B_%D0%91%D0%9C%D0%9F-2_%D0%A2%D0%B5%D1%85%D0%BD%D0%B8%D1%87%D0%B5%D1%81%D0%BA%D0%BE%D0%B5_%D0%BE%D0%BF%D0%B8%D1%81%D0%B0%D0%BD%D0%B8%D0%B5_%D0%B8_%D0%B8%D0%BD%D1%81%D1%82%D1%80%D1%83%D0%BA%D1%86%D0%B8%D1%8F_%D0%BF%D0%BE_%D1%8D%D0%BA%D1%81%D0%BF%D0%BB%D1%83%D0%B0%D1%82%D0%B0%D1%86%D0%B8%D0%B8_%D0%A7%D0%B0%D1%81%D1%82%D1%8C_2_1987.pdf#page=152) |
| Soviet portable radio | R-148 left ear receiver, cheek mic, captive leads and inline selector. The radio's gland position is inferred from the plate on the stock case. | [R-148 equipment description](https://ogorin.ru/weapon/136-radio/511-army-radio-r148.html), [R-107M manual §6.2 for related field equipment](https://www.radiomanual.info/schemi/Surplus_EstEurope/R-107M_serv_1977.pdf#page=26) |
| Shared rack or field desk | Existing H-250 handset and coiled cable | [US Army signal tasks](https://rdl.train.army.mil/catalog-ws/view/100.ATSC/025000CB-0B51-48DA-88F4-E2B43092925D-1274405004999/stp11_25c13.pdf#page=97) |

The [editable art and import notes](ArtSource/CommsWear/STATUS.md) list the source meshes, PBR maps, five levels of detail, socket transforms, inferred details and provenance.

## Add a radio

1. Put an Audio block on the radio's existing `GRAY_RadioKit`. The [PRC-148](../prefabs/Items/Equipment/Radios/Radio_PRC148.et) and [MPU5](../prefabs/Items/Equipment/Radios/Radio_MPU5.et) illustrate top and side connections. Use the radio's model space in metres. Set `Offset` at the mating face and `Direction` along its outward normal, or specify a named `Joint` with its local +Z out.
2. Give the plug a +Z axis along the cable and an `i_cable` joint at the strain relief. Leave its mesh empty when the relief is integral. The [panel target](../scripts/game/Radio/Leads/GRAY_AudioTarget.c) uses the same socket data. Verify that a ray aimed at the empty jack, then at the seated plug, selects the audio control and leaves adjacent knobs alone.
3. Check the case with the set stowed, raised, rotated and returned. On a remote client, stowed inventory can be private. The viewer can display the exterior mesh and default antenna from the published prefab. An unrecognized case without a socket routes under the webbing. A visible carried set always takes precedence.
4. For installed sets use the existing vehicle [outlets](RADIO-CORDS.md#placing-equipment). A fitted receiver or authored socket takes priority. A stock seat with hidden equipment uses a probe at the inboard seat back. That position is an approximation. A world action requires an existing exterior station and its server range checks.

## Lifecycle and cost

[Connection requests](../scripts/game/Radio/Leads/GRAY_PlugRequest.c) include the issuing body, selected device and previous connection. The server resolves the controller's current body and checks life state, ownership, station eligibility and conflicts again. Only inventory events trigger pairing. The server replicates endpoint IDs, the headset and PTT state and at most two portable exterior types. Nodes, transforms and transient bends stay on each client. A stale or rejected command does not detach the existing headset.

[Lead links](../scripts/game/Radio/Leads/GRAY_LeadLinks.c) schedule checks only for an active connection, vehicle terminal or mast. The server tracks the equipped clothing and radios. Clients create cable visuals within 12 m of the camera and remove them at 14 m. A long feed uses distance to the span. The outer check is every 480 ms and a nearby active hand, station or mast uses 90 ms. The stowed lower lead moves with the spine. A close insertion, key change or significant motion briefly wakes the solver. Separate hand and thumb supports run only for a raised set. Clothing changes refit the equipment through the loadout callback.

The upper cord runs from the moving earcup to the chest switch. Its free links follow the same [cable solver](RADIO-CORDS.md#motion-contact-and-stretch) as the lower run. Both use the actual sleeve directions, including each lower jack of a dual switch. A captive R-148 gland stays on the set. A listen-only splice under the webbing has no imposed direction. The H-250 uses the position of `i_cable` and the sleeve along local −Y. The locator’s own rotation is neutral.

The upper cord switches to the 45-ring mesh at 5 m and keeps the collar’s original gauge. Moving away, it returns to 13 rings at 6 m. That margin prevents repeated swaps near the boundary. The same particles carry the motion across that change. A moving nearby collar samples at up to 60 Hz. A quiet one checks at up to 30 Hz and the distant view at about 15 Hz. First person tucks the hidden end under the strap and suspends updates to the ear. Stowed sets with no exposed socket also let their hidden run hang without a forced angle.

Clothing and limbs have simple contact surfaces. They do not inspect individual fabric triangles. Large third-party equipment, unusual animations and other equipment slung across the same space can still overlap. The [test record](RADIO-EXPERIMENTS.md#wearable-audio-connections) separates measured script timings, exercised controls and remaining checks.
