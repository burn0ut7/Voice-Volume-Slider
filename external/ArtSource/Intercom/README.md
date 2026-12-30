# Vehicle intercom art

[Scale preview](Intercom.png) · [Packed scene](Intercom.blend) · [Rebuild](build.py)

The ten models are separate resources under `Assets/Items/Equipment/Radios/Intercom/`. Append `.xob` to the names below. The bounds include exposed controls, lugs, boots and mounting hardware. A case specification can be smaller. These are measured mesh sizes in millimetres, ordered by game X, Y and Z. All five levels are visual meshes. Each uses one material. This package contains no physics shapes, actions, scripts for the game, prefabs, helmets, handsets or loose leads.

| Model | Resource ID | Width × height × depth | Triangles from LOD0 to LOD4 |
| --- | --- | --- | --- |
| `Intercom_C2298` | `{B913DC70CC574789}` | 146.1 × 117.3 × 82.7 | 20,828 / 10,056 / 3,444 / 744 / 318 |
| `Intercom_C2298_Face` | `{FC6712C4E838402A}` | 105.1 × 111.5 × 42.5 | 3,520 / 1,808 / 936 / 292 / 198 |
| `Intercom_C12357` | `{E477FDA83F7148C4}` | 146.1 × 114.3 × 88.9 | 23,632 / 12,988 / 4,784 / 1,104 / 500 |
| `Plug_U329` | `{D01B9818001B494C}` | 21.2 × 20.8 × 79.2 | 8,026 / 3,166 / 1,116 / 162 / 88 |
| `PTT_Dual` | `{4DD20B2FD7F443E4}` | 40.5 × 98.5 × 44.0 | 10,970 / 3,680 / 1,492 / 524 / 400 |
| `Outlet_Audio` | `{50500B92F05D41F4}` | 46.0 × 40.0 × 18.9 | 6,580 / 2,802 / 732 / 224 / 100 |
| `Bracket_Slope` | `{F547632726834B2A}` | 208.0 × 96.0 × 90.9 | 1,788 / 780 / 316 / 172 / 28 |
| `Bracket_Drop` | `{B08D90ED879A9D7D}` | 208.0 × 250.8 × 139.0 | 3,436 / 1,740 / 592 / 324 / 164 |
| `Intercom_AM1780` | `{289B7180483B2CDF}` | 252.0 × 145.0 × 24.1 | 8,074 / 5,284 / 2,654 / 540 / 272 |
| `Speaker_LS671` | `{B806F60FC7C85D89}` | 230.7 × 170.4 × 172.4 | 14,476 / 6,100 / 2,128 / 508 / 396 |

## Using the art

Game units are metres. From the operating side, +X points left, +Y up and +Z toward the user. The Blender design tables use millimetres in X, depth and height order. The final FBX and rigs use metres. Control positions below are game-space metres. A socket's local +Z is outward. Joint transforms are relative to the unposed bind. For a positive rotation about local Z, send X′ = (cos θ, sin θ, 0) and Y′ = (−sin θ, cos θ, 0). This is clockwise seen from the front of a panel with these axes. The local X tilt uses Y′ = (0, cos θ, sin θ), Z′ = (0, −sin θ, cos θ). Keep the parent untilted for the values below.

| Model and joint | Position | Axis and action |
| --- | --- | --- |
| C-2298 `i_monitor` | (.0263, −.0205, .06514) | Z. ALL −60°, A −30°, INT ONLY 0°, B +30°, C +60° |
| C-2298 `i_volume` | (0, −.0492, .0553) | Downward. ±135° about local Z |
| C-2298 J802 `i_headset`, J803 `i_intercom` | (−.0365, −.06445, .0322), (.0365, −.06445, .0322) | Both down. Existing U-229 seated at the mouth |
| C-2298 `i_bus_l`, `i_bus_r` | (±.0671, .0024, .0367) | Outward ±X |
| FFCS `i_work`, `i_monitor` | (±.0206, .01145, .0666) | Z. INT or WK 0°, A–F +30° through +180°, monitor ALL +210° |
| FFCS `i_volume` | (.0206, −.01965, .0666) | Z. −90° to +210° |
| FFCS `i_intercom` | (−.0206, −.01965, .0666) | Z. PTT 0°, LIVE +30°, VOX +60°, O/R +90° |
| FFCS J2 `i_headset`, J3 `i_ptt` | (±.01905, −.0635, .0335) | Down. J2 receives Plug_U329 |
| FFCS `i_bus_l`, `i_bus_r` | (±.060325, −.02025, .0335) | Outward ±X |
| FFCS `i_address`, `i_cover` | (0, −.04938, .019), (0, −.05105, .019) | Down. Eight 45° address positions. Separate screw cover |
| Plug_U329 `i_headset`, `i_cable` | (0, 0, 0), (0, 0, .0736) | −Z into the socket, +Z toward cable. Seat model +Z on socket +Z |
| PTT_Dual `i_headset` | (.0075, .04696, 0) | Up. Use the existing TP-120 |
| PTT_Dual `i_radio`, `i_radio_b` | (.0111, −.0514, 0), (−.00305, −.0514, 0) | Down. Two separate boot ends |
| PTT_Dual `i_key`, `i_key_b` | (−.0206, ±.0136, 0) | Each travels +.002 on its own local Y, toward model +X |
| Outlet_Audio `i_audio` | (0, 0, .01762) | +Z from the seat |
| AM-1780 `i_power` | (.0745, .034, .005) | Z. OFF 0°, INT ONLY +45°, NORM +90° |
| AM-1780 `i_accent` | (.0045, .034, .005) | Z. OFF 0°, ON +40° |
| AM-1780 `i_transmit` | (−.0845, .034, .005) | Z. LISTENING SILENCE 0°, CDR ONLY +45°, CDR+CREW +90° |
| AM-1780 `i_breaker` | (.084, −.003, .0101) | X. OFF 0°, ON −60°. Installation selector fixed |
| LS-671 `i_ls_switch` | (.0705, −.188, .04555) | X. OFF 0°, ON −50° |
| LS-671 `i_ls_volume` | (−.01035, −.287, .04379) | Z. ±135°. Pull +.00330 on local Z for loudspeaker, push to 0 for handset |
| LS-671 `i_ls_lamp` | (−.007, −.178, .0543) | +.00128 Z uncovers a bright green insert. No emitted light |
| LS-671 J2 `i_headset` | (.074, −.287, .05525) | +Z. Existing U-229 at identity, six-contact face |
| LS-671 `i_handset` | (−.086, −.24467, .10694) | +Z. Existing H-250 at identity |
| LS-671 `i_cable` | (.052, −.315, .012) | Down from the lower J1 gland |

## Installation

- The two stations use the centre of their rear mounting face. The slope and drop brackets share the tray datum. Put FFCS at zero or C-2298 at (0, .00414, .00167) with the outlet at (.104, 0, 0). The bolt line is Y .00514. The slope tray spans X −.076 to .132 and Y ±.048. Its rear follows Z = .698Y − .042. The legacy drop support is unnecessary at the four built-in LAV stations. Its placement uses the moving seat reference. The AM-1780 is a 252 × 145 mm fitted face only. Its rear Z = 0 registers to the stock recessed lip.
- The LS-671 and handset holder are two independently bolted pieces in one visible resource. Parent them at the same datum as Shelf_ASIP_Humr, MX-12275 and RT-1523. The tested HMMWV local transform is (.060, 1.267, .289) at (0, 180, 0) without scaling. This puts the resting H-250 at (.146, 1.02233, .18206). The lower handset point is about .9264 m high, roughly 17 mm clear of the detailed .9089 m rib measurement. The coarse movement hull extends higher. The shelf has one visible hole for the two upper holder screws. The second screw represents a fitted mounting hole through solid shelf geometry. The three lower speaker tabs register to the original bores at shelf X / Z in mm of (−100, −54), (−47, −67) and (100, −54).
- The outlet and folded trays are installation adapters fitted to game geometry. They have no claimed service part number. Separate headset leads, placement, key mapping and player interaction belong to the consuming system. The handset assembly represents the documented interior fit.

## Source and checks

Use Blender MCP with Blender 5.3.1 in a clean background session. Set `source` to this folder, and choose an empty `output` folder outside the addon.

```python
from pathlib import Path
import runpy
api = runpy.run_path(str(Path(source) / "build.py"))
parts = api["rebuild"](output, preview=True)
```

Build the [LAV face](Intercom_C2298_Face.blend) separately with [c2298_face.py](c2298_face.py). It reuses IC_C2298 and the full station detents. Match the origin to the centre of the stock front guard rim. In game metres, i_monitor sits at (.024, −.017, .0012) pointing out and i_volume at (0, −.044, −.019) pointing down. Leave the stock housing in place.

The main build generates nine FBXs in `Reforger/`, six source TIFFs in `Reforger/Data/`, the packed scene and the optional preview. Each mesh retains named parts as face attributes. Work on a copy for hand edits. To export those edits open the copy, call `parts = api["modules"](output)`, then `parts["unpose"](bpy.context.scene)` and `parts["export_model"]("Intercom_C2298")` with the chosen collection name. The studio parents never belong in the FBXs. Reimport the matching FBX or TIFF with its existing resource metadata in your working copy, preserving IDs and material assignments. Set skinning on the seven rigged models. Only the brackets are static.

- C-2298, outlet and drop use IC_C2298. FFCS, U-329 and slope use IC_C12357. Each pair is 2048². The master has its own 2048 × 1024 IC_AM1780 pair. The three new BCR and NMO sets cost about 26.7 MiB combined at BC7 with full mips. PTT_Dual maps to CommsWear/Data/CW_Comms and LS-671 to RT1523/Data/MX12275. These two pairs are also packed for an independent rebuild if the sibling TIFFs are absent. The original file paths resolve relative to the packed scene.
- BCR stores sRGB pigment and linear roughness. NMO carries tangent X, DirectX Y, metallic and occlusion in linear channels. The Blender graph recovers Z, reverses green for preview and applies AO separately. Guard against accidental premultiplication, double inversion and reimport with colour adjustments.
- The geometry checks cover orientation, closed edges, UV area, loose parts, rigid weights, triangulation and retained custom normals. Motion checks cover dial and switch ranges. Seating checks include 25 pairings of each tray and station, jack clearances and all five levels. Further checks in an isolated Reforger Play world covered the installed shelf, crew controls and moving switches, forced levels and distance views. The source comparison found the same vertex data, UVs, normals, weights and bind transforms. FBX document IDs, generated mesh-name suffixes and floating point tangent rounding can vary.
- The two farthest LS-671 levels omit the upper fastener heads but keep the rear tab reach. The last U-329 collar has a coarser cross-section. The dual PTT loses some clip and face relief, and the final slope proxy omits the bolt heads. Cable tip probes remain within .001 mm. Simplified solid plugs and handset proxies can overlap inside the socket and holder. Test visible continuity again if the adjoining art changes. The isolated mesh tests do not certify every scripted fit, hardware profile or multiplayer path.

## References and provenance

- The C-2298 and AM-1780 control legends follow [TM 11-5830-340-12, chapter 2](https://radionerds.com/images/6/69/TM_11-5830-340-12.pdf). Compare [the C-2298 face](https://www.reforger-military.com/products/c-2298-vrc-intercom-control-box), [cabinet and fittings](https://www.surplussales.com/items/104977/control-box-for-anvic-1-intercom-system/) and [the AM-1780](https://www.reforger-military.com/products/junction-box-am-1780-vrc). The master follows the dimensions of the visible game lip.
- FFCS size and switch layout use [TM 11-5830-263-10](https://www.liberatedmanuals.com/TM-11-5830-263-10.pdf), [the repair manual, table 1-2](https://www.liberatedmanuals.com/TM-11-5830-263-20-and-P.pdf), [Chelton's product sheet](https://cdn.chelton.com/datasheets/ANVIC3-US.pdf#page=5) and [an installed kit example](https://westkentuckysurplus.com/products/vic-3-intercom-kit-nos-5-crew-mcs-fccs-hmmwv-humvee-lmtv-m1068-m998-m1123-m1151). The plug uses the [Glenair connector drawings](https://www.glenair.com/catalogs/radio-connectors-and-cables.pdf#page=26).
- The twin switch follows [TEA's dual-comm PTT](https://teaheadsets.com/product/u94-dual-comm-tactical-ptt/) and [3M's harness example](https://multimedia.3m.com/mws/media/2384967O/3m-peltor-comtac-vi-brochure.pdf#page=6). The insertion envelope matches the existing plug.
- The interior speaker follows [TM 11-5820-890-10-8, figure 5-19](https://www.liberatedmanuals.com/TM-11-5820-890-10-8.pdf#page=162). The hanger uses [TB 11-5820-890-20-28, figure 5-7](https://www.liberatedmanuals.com/TB-11-5820-890-20-28.pdf#page=27), [TB 11-5820-890-20-29, item 10](https://www.liberatedmanuals.com/TB-11-5820-890-20-29.pdf#page=11) and [detail A](https://www.liberatedmanuals.com/TB-11-5820-890-20-29.pdf#page=26). Compare the [front and side photographs](https://www.ebay.com/itm/144660648847) and [vehicle installation](https://img.xrmb2.net/images/193172.jpeg).
- `SpeakerShell.npz` contains selected geometry, normals, tags and UVs from the project's existing Audio_LS671.blend. The original SHA-256 is `D777FE58E7B1C6E896F3A56F64ADAC87CBABA97254873E9C615FEAB281F933BE`. This revision separates the box, fits J2, repairs and rigs the controls, adds the holder and realigns the mounting sheet. The source contains no second handset or coil. Retain the project's original art and reuse terms for the shell, CW_Comms and MX12275.
- The remaining parts, generated coatings and fictional manufacturer and serial marks were authored for this package. Photographs and manuals are for reference only. No third-party photos, fonts, logos or game meshes are redistributed here. Hidden profiles and wear are informed estimates. Gloss and colour were checked across lighting conditions, with blown highlights excluded from palette decisions. There is no measured reflectance standard for the photographed units.

