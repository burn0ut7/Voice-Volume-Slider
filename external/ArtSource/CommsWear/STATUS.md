# CommsWear art notes

VoiceVolumeSliderDev · `647C19ACB69E7915` · 29 December 2026

[CommsWear.blend](CommsWear.blend) contains ten models at real scale. The `Studio` collection positions them for display. Each model collection contains five mesh levels. Seven accessories have rigid attachment rigs, both leads have independent ring weights and the pocket is static. Wire physics owns lead motion, equipment placement, prefabs and runtime behavior.

## Runtime inventory

All 19 resources live under `Assets/Items/Equipment/Radios/CommsWear/`. Prefix the path with the braced ID to form the ResourceName. Keep the matching `.meta` beside every resource.

| File | ID | LOD0 | LOD1 | LOD2 | LOD3 | LOD4 |
|---|---|---:|---:|---:|---:|---:|
| Headset_CT3.xob | `{32AD35CFD9131EAF}` | 19,760 | 9,172 | 3,450 | 1,140 | 638 |
| Headset_H161.xob | `{55CFF30184A82269}` | 17,968 | 7,544 | 2,926 | 896 | 528 |
| Headset_R148.xob | `{B6847F6FAD0990CB}` | 9,316 | 3,660 | 1,246 | 512 | 366 |
| PTT_U94.xob | `{A32F6A646609EEA9}` | 6,862 | 3,222 | 792 | 296 | 208 |
| PTT_R148.xob | `{5B68A0D1DAC1D6A9}` | 6,064 | 2,980 | 788 | 176 | 110 |
| Plug_TP120.xob | `{9EDCD5561CD85878}` | 2,320 | 1,252 | 284 | 124 | 100 |
| Boot_12.xob | `{9687735D7BD4A5F5}` | 1,480 | 648 | 192 | 60 | 30 |
| Pocket_Field.xob | `{AA9F9B3D7C75AD12}` | 6,780 | 2,580 | 1,272 | 336 | 232 |
| Cord_Collar.xob | `{B76DB55BB2844C8A}` | 204 | 152 | 126 | 52 | 38 |
| Cord_Patch.xob | `{51201586C8E64F5A}` | 716 | 536 | 446 | 180 | 134 |

Each model uses one material. Each `Data/` stem has an `.emat`, `_BCR.edds` and `_NMO.edds`. BCR stores sRGB color and roughness. NMO stores DirectX normal XY, metalness and ambient occlusion.

| Stem | Material ID | Map size | Models |
|---|---|---:|---|
| CW_Comms | `{2B3F70579A7100EC}` | 2048² | CT-3, H-161, U-94, plug, boot and both leads |
| CW_R148 | `{E591B64B558801BF}` | 1024² | R-148 receiver and selector |
| CW_Webbing | `{9945014BF248E039}` | 1024² | Pocket |

## Attachment points

Enfusion coordinates are in metres, +Y up and +Z forward. Socket local +Z points out. The head origin is midway between the ears, including on the single left receiver. Both switches use body centre. The U-94 clip faces −Z.

| Model | Joint | Position (X, Y, Z) | Outward direction |
|---|---|---|---|
| CT-3 | i_cable | −.10000, −.05400, −.01800 | −.10000, −.96804, −.23001 |
| H-161 | i_cable | −.11130, −.05220, −.01118 | −.03501, −.96021, −.27706 |
| R-148 receiver | i_cable | −.10220, −.03898, +.01782 | −.06198, −.90776, +.41489 |
| U-94 | i_headset | −.01612, +.02996, 0 | +Y |
| U-94 | i_radio | −.01612, −.06090, 0 | −Y |
| R-148 selector | i_headset | −.00635, +.04056, +.00155 | +Y |
| R-148 selector | i_radio | +.00635, +.04056, +.00155 | +Y |
| TP-120 | i_headset | 0, 0, 0 | −Y |
| TP-120 | i_cable | 0, +.04670, 0 | +Y |
| Boot_12 | i_cable | 0, 0, +.02200 | +Z |

- **Headgear.** Scale the three axes of the `i_band` local identity delta to 0.01 with zero translation to conceal the band. Restore identity to show it. The earpieces, microphones and exits stay fixed.
- **Transmit.** Move `i_key` by +.002 along local Y, toward model −X. Release with identity. Rest points are `(.02738, 0, 0)` for U-94 and `(.02630, .01890, .00105)` for R-148.
- **Connections.** The TP-120 shoulder meets the U-94 jack. Insertion is 19.84 mm. The R-148 uses captive leads at the same end of its selector. The larger +X lead is assigned to the radio from the photographed diameters. The shared 12 × 22 mm boot has a metal seat at zero and accepts a 4.8 mm lead.
- **Pocket.** Bottom centre at zero, rear face at Z −.03123. Set the radio base at Y +.0042. The opening clears 72 × 43 mm. Overall height is 105.5 mm. Both 67 × 39 and 70 × 41 mm sets clear every level.

## Native leads

The first ring is at the origin. All `i_run_k` joints are siblings under `i_root`, with identity axes and a bind centre of `(0, 0, k × pitch)` along model +Z. Each vertex belongs to its ring alone at weight 1. The closed jacket uses the black rubber area of CW_Comms, radial normals, flat end faces and no collision shapes.

| Lead | Joint suffixes | Pitch | Radius | End Z |
|---|---|---:|---:|---:|
| Cord_Collar | 0–12 | .020 m | .0021 m | .240 m |
| Cord_Patch | 0–44 | .012 m | .0024 m | .528 m |

For an axis-aligned move, set the joint’s translation delta to the desired centre in model space minus its bind centre. Restore identity to reset. Resolve by name and check for −1 specifically. Valid joint IDs can be negative. The five levels use 8, 6, 5, 4 and 3 sides. The last two retain even stations and both ends. Continue driving the full rig at every distance.

## Base-game fittings

Use the worn helmet directly for integrated crew gear. The following points are in stock model space. The measured `Head` bind origin is `(.000003, 1.61842, −.031989)`, axes `(−X, +Y, −Z)`.

| Worn prefab | Mesh | Exit and direction |
|---|---|---|
| `{C8EAB0985B66824A}Prefabs/Characters/HeadGear/Helmet_DH132_01/Helmet_DH132A_01.et` | `{DBCFBB874F5A5EAD}Assets/Characters/HeadGear/Helmet_DH132/Helmet_DH132_01.xob` | Stub `(−.1064, 1.5846, −.0294)` toward `(.166, −.973, .160)` |
| `{EB2F05A3751B905A}Prefabs/Characters/HeadGear/Helmet_TSh4_01/Helmet_TSh4_01.et` | `{DAB07C1DB655B072}Assets/Characters/HeadGear/Helmet_TSh4/Helmet_TSh4_01.xob` | Ear cover `(−.093, 1.618, −.047)` toward `(−.310, −.941, −.130)` |
| `{D6B1ACA46036E9CE}Prefabs/Characters/HeadGear/Helmet_TSh4_01/Helmet_TSh4_01_open.et` | `{75448D46119DBADB}Assets/Characters/HeadGear/Helmet_TSh4/Helmet_TSh4_01_open.xob` | Same ear cover exit |

Both TSh-4 openings are inferred from the lower seam and checked with a cable-sized probe. Neither mesh has a projecting stub.

`{E1A5D4B878AA8980}Prefabs/Items/Equipment/Radios/Radio_R148.et` uses `{36E9CC93A2EDB4E5}Assets/Items/Equipment/Radios/Radio_R148/Radio_R148_01.xob`. Its four-screw plate is bare. The measured seat is `(−.05290, .24090, .00765)`, normal +Y. Inset Boot_12 by .00030 for an exit at `(−.05290, .26260, .00765)`.

## Rebuilding and verification

The packed file and [Reforger](Reforger) exports use metres. The design functions take millimetres. Blender +Y becomes game +Z and Blender +Z becomes game +Y. For a fresh build, send this Python to Blender MCP in a clean session with `source` pointing to this folder and `output` to a separate build directory.

```python
from pathlib import Path
from runpy import run_path

api = run_path(str(Path(source) / "build.py"))
scene = api["rebuild"](output)
```

The tabletop bends are display poses. For manual export, call `api["modules"](output)["unpose"](scene)` to clear the display transforms and straighten both leads. Use the ten FBXs and six `Reforger/Data` TIFFs in an isolated Workbench copy with the original metadata. Preserve the full assigned material paths. Enable skinning on the nine rigged models. The generated Python rebuild replaces hand edits in its own generated collections only when `replace_scene=True` is specified.

Blender 5.3.1 checks cover topology, UVs, rigid weights, cable clearance, pocket volume and 25 plug/jack LOD combinations. Workbench 1.9.0.42 matched all 50 triangle counts and loaded all ten models after restart. Play confirmed the anchors, control deltas and all 58 lead pivots. Both leads passed isolated joint translation, bend and reset checks. Integration testing confirmed H-161 fit bare and helmeted, plus both R-148 exits and key travel under PASGT and SSh-68. Both leads were also tested on the wearer.

## References and provenance

- CT-3 profile and hardware follow the [3M brochure](https://digicomglobal911.com/wp-content/uploads/2020/01/ComTac-III-ACH-Brochure.pdf), [olive headset](https://www.catalystsurplus.com/product-page/3m-peltor-comtac-iii-single-lead-od-green) and [single-lead kit](https://www.venturesurplus.com/products/peltor-comtac-iii-ach-kit-single-com-w-ptt/).
- U-94 and plug dimensions come from the [Sordin drawing](https://www.ddsafety.ch/document/Sordin-PTT-System-Nexus-M9177-5-2.pdf), [switch photos](https://mtac.it/gb/ptts-wiring/1972-sordin-nexus-u-94a-ptt-button) and [Amphenol section](https://connectors.nexus.com/Asset/TP-120.pdf). The generic boot uses [five-pin cable details](https://www.falconclaw.eu/products/ptt-cable-5-pin-lemo).
- H-161 references include [TM 11-5965-262-13](https://pa3ect.nl/wp-content/uploads/2023/04/161.pdf#page=5), [VIC-1 compatibility](https://www.tacticomusa.com/products/audio-accessories/audio-accessories/H-161%28%29-U/) and [worn examples](https://boothcampco.com/products/headset-microphone-h-161-d-u). See also [TSh-4](https://tynys.kz/products/tankovyj-shlemofon-tsh-3-tsh-4-zimnij-letnij/) and the [Bohemia head sizing template](https://github.com/BohemiaInteractive/Arma-Reforger-Samples/tree/main/SampleMod_NewCharacter/Assets/Characters/SampleCharacter).
- R-148 left-ear instructions and selector details come from the [Russian photo archive](https://wfi.lomasm.ru/русский.lomasm~_радиостанция_р-148), [assembled kit](https://www.radionic.ru/node/56718), [museum photograph](https://commons.wikimedia.org/wiki/File:Radiostacja_R-148.jpg) and [top plate views](https://rwd-mb3.de/ntechnik/pages/r148.htm).
- The pocket adapts [issue webbing](https://www.devildogdepot.com/product/usmc-pocket-radio-mbitr-pouch/) and [MBITR construction](https://www.zentauron.de/en/radio-bags/3193-radio-bag-mbitr.html) to a shorter open top.

Independent visual review covered silhouette, construction, surfaces, jacket bends and pocket webbing through LOD4. The short lead can show its 20 mm segments around tight bends. The worn elastic route, cushion compression and fine casting contours remain photographic estimates. All new meshes and maps were authored in Blender MCP. PELTAR, NEXIS, SORLIN and ASTRACOM are substitute markings. Reference photographs, stock geometry, sample assets and font files are excluded. No separate license is assigned here.
