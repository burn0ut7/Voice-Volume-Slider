# Radio cords

See [Radio headsets and audio leads](RADIO-CONNECTIONS.md) for portable jacks, crew headsets, push-to-talk switches and listen-only operation.

The receiver, the two connectors and the flexible part of a lead are client visuals. Existing vehicle endpoints and the ground antenna connection own the radio link. A dedicated server checks reach and records turns around a post. It never builds a spring or drives a character's arm.

## Using a handset

Look at the RT-1523 and use **Grab handset** (default **F**). The operator stows a firearm, reaches for the handle and lifts the earpiece to the left ear. The mouthpiece stays beside the mouth. Select the rack and hold radio push-to-talk (default **Caps Lock**) to transmit. Raising the phone leaves the microphone closed. A grenade, gadget or other occupied hand can block the grab. Use **Return handset** to hang up.

**Share handset** connects another operator on a compatible radio network to the rack. Everyone nearby sees one physical handset. The keyed operator gets it first, then the selected exterior operator. A remaining user gets it back when the current holder returns it. The receiver rests on the case when the last person disconnects. The existing rack rules still decide who can transmit. See [Vehicle communications](VOICE-ROUTING.md).

The arm uses Slider's two-bone pose, with an elbow bias, a reach limit and finger curl. The contact target is the centre of the ear cap in head coordinates. During the lift the game attaches the receiver directly to the animated `LeftHand` bone with a fixed local transform. Once the arm has full weight, the cable reads the microphone socket from the wrist pose queued for rendering. Reading the previous animated wrist in `POSTFRAME` left a visible gap during the lift. At long interaction distances the phone travels part of the gap to the hand. The code never pulls the player forward. Picking another item lets the equipment animation take over. Automatic stowing belongs to the explicit desk action. A command truck with two sets gives the hand to the secondary set while it is keyed.

### Using a Humvee receiver

Open a fitted door and take the handset through the opening with the normal interaction. The handset comes off the rack. The door grants access, and closing it ends the loan. The whole 3.65 m flexible length starts at the connector. An open door has no extra jack or length allowance. Walk toward the hood or around the back to pull the spring along the door edge. Walk back to release the bend.

The pickup position initializes the motion when a viewer first sees the handoff. The running simulation keeps only its previous clear sections and current contacts. A new, unobstructed line to the hand cannot discard all the existing bends at once. If a contact search cannot finish, the last clear shape remains while the next update retries.

## Placing equipment

- Place [HandsetRack_RT1523.et](../prefabs/Items/Equipment/Radios/HandsetRack_RT1523.et) on a solid surface with the controls facing the operator. Keep the front jack clear of the edge and the surface clear of the radio housing. Its `handset` action point coincides with the audio jack.
- On a vehicle with `GRAY_VehicleComms`, use **Outlets** to author a **HEADSET**, **RACK** or **SECOND** connection. Match **Seat** to the exact compartment name or leave it empty for a common socket. A matching named seat wins. Author **Socket** with +Z pointing out of the plug. A bone-relative `PointInfo` can follow a moving panel.
- For an optional visual radio, use **Socket** as its mounting transform, **Receiver** as its model and **Supports** for brackets in the same axes. The jack then comes from the model's `i_audio` bone. Existing hardware takes priority. **Cradle** supplies the resting phone pose. **Slack** tunes the loose span in metres. Zero uses the service default. See [the HMMWV setup](../prefabs/Vehicles/Wheeled/M998/Humr_base.et).
- An antenna feed uses the mast's `i_cable` socket or the authored feed point. [The RC-292](../prefabs/Props/Military/Antennas/Antenna_RC292_Base.et) also defines clearance around its feed housing. Leave the existing cable length and mast height in the same units.

## Length and release

The desk cord releases at **2.4 m**. A fitted Humvee uses **3.65 m** including the run inside the cab. Other installations use their configured length or the **3 m** exterior default. A mast spends its configured height before the ground run, leaving **11 m** on the stock RC-292. A release disconnects the normal radio endpoint. A disconnected lead can be picked up or plugged in again.

The server checks reach on the existing 250 ms station tick. For a handset it estimates the exit near the cheek from eye position and body orientation. It keeps the normal station range guard. The extra check measures the tangent in, signed arc on the post and tangent out, including height change and any desk detour. Walking back unwinds the same turns. No lead pushes a player or pulls a vehicle.

A nearby client probes the moving span before drawing it and predicts the same turn between server samples. A compact turn hint lets a late observer recover complete turns. Bone transforms, contact points and individual spring turns stay local. A blocked line is a candidate for wrapping. It has to fit an upright round support and cross the tangent before it consumes winding length.

The model tracks **one wound post or mast at a time**. It can combine that wrap with the desk edge or local contact bends. [Vehicle cords](../scripts/game/Radio/Leads/GRAY_LeadSpan.c) can rest on up to ten contacts. Collisions depend on available physics shapes. Clothing and glass can have different shapes from their visible surfaces. There are no cable knots, friction between cables or forces pushing other players. The server and the rendered endpoint can disagree slightly while the operator changes stance or looks around.

## Motion, contact and stretch

1. [The path](../scripts/game/Radio/Leads/GRAY_LeadPath.c) advances 12 links in the mount's coordinate system. Each 60 Hz tick runs two short position-based steps. Gravity, damping, bend constraints and endpoint travel allow slack to swing. If normalized extension is `s`, the tension weight is `1 - 1/(1 + 4s + 8s²)`. The taut part follows its pins between solver steps.
2. [Contact probes](../scripts/game/Radio/Leads/GRAY_LeadContacts.c) cache up to three finite patches, plus the local radio case. [The ledge](../scripts/game/Radio/Leads/GRAY_LeadLedge.c) finds the support and apron below the case. A low hand makes the path slide around the upper and lower corners. The visible centreline between simulation points also gets clearance checks.
3. [The H-250 spring](../scripts/game/Radio/Leads/GRAY_LeadCoil.c) measures the whole routed centreline, including the part behind a post. The two straight tails stop growing at 95 mm apiece. All 46 turns share the remaining distance. A long vehicle lead has 92 turns and up to 36 mm of additional clearance at the plug. Both models use 106 moving guides. As pitch increases, the loop radius falls with `sqrt((2.24 / 46)² - pitch²) / (2π)`, clamped to a final curl of about 3.2 mm. The paired guides keep the wire jacket round as the turns open. The [mesh generator and rebuild instructions](ArtSource/RT1523/README.md) describe the five mesh levels and guide layout.

4. A ray checks the centre of a proposed vehicle span against the detailed collision layer, including windows. The solver also tests protruding moving collision boxes directly in their live physics pose when a world ray can miss the edge. A sphere checks the thickness if the ray clears. Tension projected along a support lets the cable slip. The renderer tests bowed sections and compensates where the chord between adjacent guides would cut inside a bend. A parked receiver needs a single pose and no ongoing solver.

## Performance

A disconnected character has no repeating cord update. Active characters and placed racks check camera range every 480 ms when far away. Within 12 m the local view starts and checks its connection every 90 ms. It is discarded past 14 m. A long feed measures distance to the span. Within 5 m the view tracks animation every frame. A quiet solver sleeps after 0.32 s with a 2.5 s settling cap. Endpoint changes over 2 mm, a changed load or contact state can wake it. No global entity search runs.

## Design references

[Epic's Cable Component](https://dev.epicgames.com/documentation/unreal-engine/cable-components-in-unreal-engine) separates a constrained particle chain from the rendered cable. [Small Steps in Physics Simulation](https://matthias-research.github.io/pages/publications/smallsteps.pdf) informed the short integration steps. [Valve's client rope](https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/client/c_rope.cpp#L1485) illustrates checking for motion before running another solve. Here the number of simulation points stays fixed while the rendered spring has hundreds of cross sections.

[North Star's rope system](https://github.com/oculus-samples/Unity-NorthStar/blob/main/Documentation/RopeSystem.md) treats routing around objects as a separate problem. [Obi's surface collision notes](https://obi.virtualmethodstudio.com/manual/6.1/surfacecollisions.html) explain why a thin obstacle can slip between particle contacts. These motivated the swept span test, tangent route and checks between guides. The pitch calculation uses the [length of a circular helix](https://mathworld.wolfram.com/CircularHelix.html).

For Reforger 1.9.0.42 the generated `PowerlineEntity` interface exposes no way to move two cable ends from script. The preview in `SCR_PowerLineJointEntity` belongs to Workbench. Local Ghidra inspection found a material-driven power line path and an animation cloth update job. Neither yielded a supported runtime interface for wrapping and paying out an arbitrary path. The implementation uses [entity hierarchy](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfaceIEntity.html) and [animation bones](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfaceAnimation.html). The [dynamic mesh](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfaceMeshObject.html) prototype needed substantially more script time. No native patch or development tool is required to play.

## Workbench checks

The private **Gray Cord Physics Lab** addon contains the scenarios and counters. It is outside Slider. These measurements are for the lab machine on PC, using Reforger 1.9.0.42.

| Check | Result and scope |
| --- | --- |
| Renderer comparison | An independent visual review preferred the skinned coil. The moving spring and contact test took 179, 209 and 182 ms for 1,200 iterations. The median was 0.152 ms per update. The earlier procedural mesh took 1,160 ms in the equivalent batch. These are script workload timings. GPU frame cost and large-server scaling remain unmeasured. |
| Rest and distance | A stationary 12,000-step run uploaded 104 changes and stopped. In the two-client run the observer 32 m away discarded the desk view while the nearby player kept it. The dedicated server built no views. |
| Fast crossings | 90 sweeps at simulated 12–144 Hz, both directions and sparse turn updates. No wrong-side or buried sample in 15,644 sampled frames. Reverse laps released the turns. This checks the collision centreline, with clearance for the visible coil. |
| Desk | Five prone positions, returning and grabbing again. No guide or sampled midpoint entered the table in the 5,707-sample repeat. Closest signed clearance in that run was 5.5 mm. Geometry with other collision proxies can give different results. |
| Pickup | With a rifle drawn the player slung it before taking the phone. With a grenade drawn the action stayed blocked. During a stance cycle the phone stayed within 0.005 mm of the wrist attachment over 1,990 samples. The rendered spring tip stayed within 3.1 mm of the microphone socket across 2,014 samples. The ear cap stayed within 2.2 mm of its target in that cycle and within 1.2 mm in four walking passes (2,563 samples). These distances measure alignment with the rig. Helmet shapes and individual character models vary. The M923A1 primary and second sets alternated on the same wrist. |
| Release | One desk run measured 2.396 m at 540° of player travel and disconnected by 566°. The release angle varies with the route. The RC-292 also disconnected on reaching its available feed length. |
| Networking | Two local clients and a dedicated server exercised the desk, shared transmitter claim, return, distance culling, vehicle intercom, post and release. Clients on incompatible networks cannot share an occupied neutral rack. These checks cover connection and presentation state. They do not assess received speech or voice mix. |

To repeat by hand, start **BenchMotion**, take the receiver, look up and down and change stance. Crawl underneath the table from each side. Stand, circle the white pole, reverse and walk back to the desk. Repeat without reversing to release the lead. Pick it up again. The dedicated **SharedCords** scenario runs its own two-player sequence. Check the faction labels in its log. Compatible users should transfer the handset on sharing, keying and return. Different networks should only get the set in turn after its previous operator has disconnected.
