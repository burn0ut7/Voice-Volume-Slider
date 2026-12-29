# Radio headsets and audio leads

## Use a connection

Hold **G** and point at the radio or intercom on the voice wheel. The prompts follow that selection. Closing the wheel returns the keys to their ordinary actions. The controls are rebindable.

| Default key | Default controller | While pointing at a set |
| --- | --- | --- |
| H | Y | Connect the headset. On a different set, move the existing connection there. On the connected set, unplug it. |
| J | LB + D-pad left | Disconnect or reconnect the inline push-to-talk switch. The headset stays connected for listening. |
| K | LB + D-pad right | Change between the field and crew headsets. The PTT setting stays as it was. |

You can also inspect a PRC-148, PRC-152, PRC-343, MPU5 or FR50 in hand and click its audio jack or the plug seated in it. Turn the set to expose the connector. The antenna, keypad, accessory jacks and audio connector have separate targets.

At the RT-1523 desk or a supported command truck, select **Plug in headset** at the rack action point. The operator keeps both hands free. **Grab handset** and **Share handset** operate the [physical handset](RADIO-CORDS.md) instead. Another operator cannot take over an occupied jack. The outside lead pays out around obstacles and pulls free at the station's reach limit. Moving between sets on the same rack preserves the amount of cable already wrapped around a post.

A crew seat with intercom connects a crew headset on entry if the wearer has a free lead. An explicit disconnect lasts through the station's routine checks. Moving the headset from the intercom to a portable frees the intercom connection. A crew helmet with built-in earphones keeps its cups in either mode.

## What changes in play

- Each wearer gets one connection. Dials on the same radio share it. Connecting or disconnecting leaves the radio's power, frequency and public loudspeaker controls alone.
- A connected private receiver uses the headset listening profile when the audio path is resolved. The speaker path keeps its own output. Removing PTT blocks the affected transmitter and releases a held key. Direct speech and other radio sets keep their own controls. Fully unplugging a portable returns it to its ordinary controls. Unplugging intercom leaves the crew circuit.
- The switch moves 2 mm on a local key press. The earcups follow the head joint, and the switch and pocket ride the chest. Nearby observers see the set in the pocket while it is stowed. Raising the radio moves the connection to the native in-hand radio. The upper lead and earcups hide inside the owner's first-person camera.
- Dropping the connected set, losing the relevant terminal or dying clears the associated connection. An inventory transfer within a single equip operation has a chance to finish before ownership is rechecked.

The headset, webbing, plug and switch are visual equipment attached to that connection. They do not consume inventory slots or spawn another working radio. A plug moves axially on supported portables. The player selects a socket through the panel, wheel or equipment action. There is no loose end to pick up from the ground. The simulation abstracts the electrical adapters and lets players try either headset style. A listen-only cable tucks through the webbing.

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

[Connection requests](../scripts/game/Radio/Leads/GRAY_PlugRequest.c) include the issuing body, selected device and previous connection. The server resolves the controller's current body and checks life state, ownership, station eligibility and conflicts again. It replicates the connected endpoint, a headset and PTT state, and the visible portable type. Nodes, transforms and transient bends stay on each client. A stale or rejected command does not detach the existing headset.

[Lead links](../scripts/game/Radio/Leads/GRAY_LeadLinks.c) schedule checks only for an active connection, vehicle terminal or mast. A dedicated server constructs no wearable. Clients create visuals within 12 m of the camera and remove them at 14 m. A long feed uses distance to the span. The outer check is every 480 ms and a nearby active hand, station or mast uses 90 ms. The stowed lower lead moves with the spine. A close insertion, key change or significant motion briefly wakes the solver. Separate hand and thumb supports run only for a raised set. Clothing changes refit the equipment through the loadout callback.

The 13-ring upper lead follows the animated ear socket with a cubic curve. A visible, nearby collar accepts 0.8 mm of movement before updating its joints. More distant collars sample roughly 15 times a second at most with a 4 mm tolerance. A hidden first-person collar has no continuous pose work. A 45-ring tube follows the short physical span. Its smoothed shape uses the same 12-link solver as the [other cords](RADIO-CORDS.md). The control points retain the slack. The joint transforms carry only the tube shape.

Clothing and limbs have simple contact surfaces. They do not inspect individual fabric triangles. Large third-party equipment, unusual animations and other equipment slung across the same space can still overlap. The [test record](RADIO-EXPERIMENTS.md#wearable-audio-connections) separates measured script timings, exercised controls and remaining checks.
