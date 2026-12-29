# H-250 coiled lead

[The Blender generator](build_cord.py) creates [the source FBX](Reforger/Cord_H250.fbx) used by the [runtime coil](../../../scripts/game/Radio/Leads/GRAY_LeadCoil.c). The plug, receiver, radio and mounts use the existing RT-1523 models and material IDs from Slider's `84cce1f` art set. The spring is a separate model with its own resource ID. Keep this directory outside the Workshop build.

## Rebuild

Run from this directory with Blender 5.3.1. The script starts from an empty background scene. It checks the guide names and weights before exporting.

```sh
blender --background --factory-startup --python-exit-code 1 --python build_cord.py -- Reforger/Cord_H250.fbx
```

To reimport, put the FBX beside [Cord_H250.xob.meta](../../../Assets/Items/Equipment/Radios/RT1523/Cord_H250.xob.meta) in a development copy and rebuild for PC in Resource Manager. Preserve the GUID, skinning, all five LODs and the assignment of `Lead_Jacket` to [Lead_Jacket.emat](../../../Assets/Items/Equipment/Radios/RT1523/Data/Lead_Jacket.emat). Keep the compiled XOB and its metadata in the runtime folder. The FBX and intermediate TXO stay out of the runtime index.

## Rig contract

The bind axis runs along Blender +Y, which imports along model +Z. All distances are metres. The middle 0.249 m has 46 turns, with 0.095 m at either end. The unscaled winding radius is 7.7 mm and the jacket radius is 2.21 mm. These are visual tuning values. The bore and pitch of an issued H-250 were not measured.

- `i_root` parents all 59 outer guides (`i_arc_0` through `i_arc_58`) and 47 inner guides (`i_wall_6` through `i_wall_52`). Both ends of the spring need the paired guides.
- The two nearest turns supply the longitudinal weights. The inner and outer guides carry different radial and depth scales, preserving the jacket thickness as the coil opens. Keep the generator's skew and depth factors in sync with `GRAY_LeadCoil.Draw`.
- Keep the final ferrule weighted to the last guide. It extends 12 mm into the microphone housing to cover the seam during a bend.
- Verify the plug and ferrule, the full coil beside a post and the resting loop in a side view. Check a close crop with both endpoints outside the camera frustum.

| Mesh | Samples per turn | Sides | Triangles | Maximum weights |
| --- | ---: | ---: | ---: | ---: |
| LOD 0 | 20 | 8 | 14,976 | 4 |
| LOD 1 | 12 | 6 | 6,816 | 4 |
| LOD 2 | 7 | 4 | 2,704 | 4 |
| LOD 3 | Straight | 5 | 620 | 1 |
| LOD 4 | Straight | 3 | 372 | 1 |

See [Radio cords](../../RADIO-CORDS.md) for placement, mechanics and validation.
