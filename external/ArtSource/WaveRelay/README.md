# Radio and chest display source

The two Blender 5.3.1 scenes contain the editable, game-scale meshes and packed textures. The matching FBX and TIFF files in [Reforger](Reforger/) are the import sources. Compiled resources and material assignments live in the addon. Leave this external folder out of Workshop builds.

| Scene | Export | Runtime folder |
| --- | --- | --- |
| [MPU5_Handheld.blend](MPU5_Handheld.blend) | [Radio_MPU5.fbx](Reforger/Radio_MPU5.fbx) | [Radios/MPU5](../../../Assets/Items/Equipment/Radios/MPU5/) |
| [MilkyWay_Carrier.blend](MilkyWay_Carrier.blend) | [EUD_Cradle.fbx](Reforger/EUD_Cradle.fbx) | [MilkyWay/Carrier](../../../Assets/Items/Equipment/Phones/MilkyWay/Carrier/) |

## Radio

The original S-band handheld, battery, GPS stub and three antennas share one atlas. LOD0 through LOD3 contain 46,270, 5,882, 1,068 and 788 triangles respectively, excluding the separate collision box. Unhide the armature, collision box and lower-detail meshes before export. Keep the rig in its rest pose. Preserve the single bone hierarchy, mesh names, vertex groups, UVs and original normals. The selector rotates around `i_selector`. Antennas, battery, cap, GPS and latch retain separate groups. The runtime animates the selector and status lamp. There is no in-game parts-removal menu.

The two MPU5 maps are 4096 × 4096. `WR_Case` uses the BCR and NMO maps, and `WR_Lamp` uses the live render target. The collision mesh uses ItemFireView. Keep skinning enabled in the radio resource. Check the selector contact profile in [GRAY_MPU5Component](../../../scripts/game/Radio/Handheld/GRAY_MPU5Component.c) after any changes to the case or pivots.

## Carrier

The carrier has three draw surfaces. Its shell uses `MW_Carrier` and 1024 × 512 maps, the handset reuses `MW_Hardware`, and the landscape glass reuses `MW_Display` from the [phone](../MilkyWay/README.md). The unfolded first-person prop has 18,946 triangles, no collision and no networking. Its position, folding animation, visibility and cleanup belong to [GRAY_MWChest](../../../scripts/game/MilkyWay/GRAY_MWChest.c). The screen is 1560 × 720 with a 1040-wide map. Verify that the top of the image faces away from the hinge and that local X still points to the left side of the display. The compass reads that axis from the entity's world transform.

Stock near depth of field recognizes a held gadget or inspection. A stowed, locally drawn carrier has neither state. The small `SCR_DepthOfFieldEffect.GetDOFType` extension keeps the inherited type and disallows near blur only while the local character is looking at an open tray. Closing the tray releases this exception.

## Reimport

1. Use metres, scale 1, -Z forward and Y up. Select all intended meshes and the radio armature where applicable. Export triangles with modifiers, normals and custom properties. Disable added leaf bones, animation baking and texture embedding. Use Y primary and X secondary bone axes.
2. Use a scratch copy of the addon. Put each FBX beside its existing XOB and the corresponding two TIFFs beside the EDDS files in Data. Reimport with Workbench. Preserve the existing resource identifiers and material links. BCR stores base color and roughness. NMO stores tangent normal XY, metallic and occlusion.
3. Inspect the lamp and selector on the radio and verify landscape text, heading, folding and focus in Play. Return compiled assets and metadata to their runtime folders and keep import sources here. See the [field guide](../../MILKY-WAY-RADIO.md).
