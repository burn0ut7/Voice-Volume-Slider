# Milky Way handset source

The [playable phone](../../../prefabs/Items/Equipment/Phones/Phone_MilkyWay.et) and [interaction code](../../../scripts/game/MilkyWay/) live in Voice Volume Slider. See the [player guide](../../MILKY-WAY.md) for controls. The editable files here stay outside the runtime asset folders.

## Inspect the handset

Open [MilkyWay.blend](MilkyWay.blend) and play from frame 1 at 30 fps. The 354-frame inspection switches cameras at the milestones below. The root in **00 / Controls** drives each key, the tray and the display. The animation keys the sliders, so moving the playhead restores the animated values.

| Frame | View |
| --- | --- |
| 1 | Face and lock screen |
| 43 | Upper and lower volume controls |
| 96 | Power key and display standby |
| 165 | Rear glass and the Milky Way mark |
| 204 | Camera lenses |
| 222 | Tray and connector |
| 314 | Front |

The housing measures 70.9 × 146.3 × 7.6 mm before camera protrusions. The display covers 64.5 × 139.75 mm. The packed 1080 × 2340 lock screen is a Blender preview. In Reforger, the material named `MW_Display` takes a live 720 × 1560 render target with the same aspect ratio. Screen coordinates start at the top left. Texture V runs upward, so panel Y uses 1 − V.

## Re-export

[MilkyWay_Reforger.blend](MilkyWay_Reforger.blend) contains the skinned model, four inspection actions and the collision box. Select `MilkyWay_Rig` to inspect the control properties. The [FBX](Reforger/Phone_MilkyWay.fbx) exports the rest pose and all four levels. Keep the Data directory next to it. Preserve the material slots, the UVs, the five bone names and the ItemFireView box. The motion comes from the rig and Slider's panel controls.

| Triangles | LOD 0 | LOD 1 | LOD 2 | LOD 3 |
| --- | ---: | ---: | ---: | ---: |
| Handset | 32,804 | 5,384 | 1,912 | 496 |
| Glass | 84 | 42 | 26 | 10 |
| Total | 32,888 | 5,426 | 1,938 | 506 |

In game coordinates the face points along +Z and the upper end along +Y. The root sits at the bottom. The glass centre is (0, 73.15, 3.8) mm with screen right along −X. The side keys move 0.295 mm toward the body along +X. The tray travels 20 mm along −Y in Blender.

| Bone | Function | Height above base |
| --- | --- | ---: |
| `i_root` | Fixed housing | 0 mm |
| `i_side` | Lock and wake | 84.2 mm |
| `i_volume_down` | Lower volume | 104.2 mm |
| `i_volume_up` | Raise volume | 114.15 mm |
| `i_tray` | SIM tray inspection | 0 mm |

The two 2048² hardware maps pack base colour with roughness in alpha (BCR) and tangent normal XY with metalness and occlusion (NMO). The ridge image supplies only the background in game. Text, time, icons, targets and navigation are drawn on the glass. The images used by both Blender scenes are packed and also available under [Reforger/Data](Reforger/Data/).

Import to `Assets/Items/Equipment/Phones/MilkyWay/` using the existing resource IDs and material assignments. Keep only compiled assets and their metadata in that runtime folder. After geometry changes, repeat projection and side-button checks with both straight and tilted views.
