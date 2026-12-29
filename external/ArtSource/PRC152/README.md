# HARRUS AN/PRC-152(V)2(C)

The [editable Blender 5.3.1 scene](H152_Reforger.blend) has the game meshes, packed maps and control rig. [Reforger](Reforger/) contains the three rest-pose FBXs and their shared import maps. The [compiled assets](../../../Assets/Items/Equipment/Radios/H152/) use the existing material and resource IDs. Keep this source folder outside the Workshop build.

## What to compare

| Reference | Interpretation in Slider |
| --- | --- |
| [Harris AN/PRC-152 specification, p. 2](https://tcpremier.l3harris.com/pdf/datasheets/AN-PRC-152.pdf#page=2) | CARC Green 383. The painted shell and slightly darker battery are visual matches under daylight. No measured color sample was available. |
| [Arnold Reinhold's National Cryptologic Museum photograph](https://commons.wikimedia.org/wiki/File:Harris_PRC-152_multiband_radio.agr.jpg) | Use the white selector witness, steel collars, cap eye, doubled cord, slotted speaker face, pale key carriers and two contact banks as landmarks. The photograph shows the RF socket uncovered. Slider takes a removable whip. |
| [Army FM 6-02.53, p. 57](https://www.eastcoastreflector.com/wp-content/uploads/2023/10/TACTICAL-RADIO-OPERATIONS.pdf#page=57) and [Harris equipment catalog, p. 198](https://w2hx.com/x/Harris/Catalogs/harris-product-catalog-2015.pdf#page=200) | Tall rear GPS profile and extended short blade with the keeper closed. The cord path and rubber molding radii are estimates. |
| [Student guide, pp. 24–29 and 51–60](https://studylib.net/doc/26288460/prc-152-manual) | The physical keys, selector detents and four-row LCD follow the original 152 family. See [operation and simulation limits](../../PRC152-MENUS.md). |

HARRUS, FALKON III and the serial number are fictional. The pack stays fixed and shares the receiver's collision box. The live LCD replaces the blank preview glass.

## Export and import

Use metres with the receiver base at the origin, front along +Y and up along +Z. Unhide the rig, collision and all visual levels before exporting. Keep the 23 bones in rest pose with no animation bake or leaf bones. Each weighted vertex belongs to one bone. The 20 controls move along or about local Y. The white end of the rear selector points at CT at rest, then rotates through LD to PT. The front dial rests on SCAN.

The shared 4096 × 4096 BCR stores color and roughness. The 4096 × 4096 NMO stores tangent X/Y, metalness and occlusion. Preserve unassociated alpha on both. The existing EM texture drives only keypad light. Keep the receiver material assignments `H152` and `H152_LCD`, full-screen UVs on the LCD and skinning enabled. The separate GPS and whip FBXs each include an ItemFireView collision box. Their sockets are `i_gps` and `i_antenna`.

| Visual triangles | LOD 0 | LOD 1 | LOD 2 | LOD 3 |
| --- | ---: | ---: | ---: | ---: |
| Receiver including glass | 25,172 | 1,818 | 214 | 92 |
| Whip | 1,100 | 172 | 84 | 28 |
| GPS | 476 | 76 | 26 | 8 |

The close mesh has recessed speaker slots, a separate seal around the glass, rounded keypad and side controls, and modeled contact pads. The other three levels retain the previous geometry. Rebuild in an isolated Slider copy with the TIFFs in the runtime Data folder and the FBXs beside their matching XOBs. Preserve the existing metadata. Rebuild textures before meshes and return only changed EDDS and XOB files to the runtime folder.

## Acceptance checks

After export, reimport the FBXs and check for degenerate triangles, stray weights, misplaced pivots and clipped display content. Check all button strokes, both directions of both rockers, and both directions of the two selectors. In Workbench, inspect the front, sides and deck. The front witness must agree with F and the white rear index must agree with PT, LD and CT. At an angle, look for occlusion within the grille and script-driven light confined to the keys and glass.
