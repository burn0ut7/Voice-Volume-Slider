# Manpack artwork

[Operating controls and fixtures](../../MANPACKS.md) · [Compiled assets](../../../Assets/Items/Equipment/Radios/Manpacks/)

## Rebuilding

Run [manpacks.py](manpacks.py) from Blender 5.3 with a window, NumPy, Pillow and the fonts listed in [faceplates.py](faceplates.py). A clean file is easiest. The generator creates temporary export scenes and writes the FBX files and 2048² BCR and NMO TIFFs under `Reforger`. The `_check.png` swatches are local previews. Keep those, importer work files, test scenes and screenshots out of the release.

1. Work in millimetres. The operating face uses positive X to the operator's left, Y up, Z toward the operator. The generator converts this to Blender metres. For packs Y is up along the frame and Z points away from the wearer.
2. Keep the armatures, object names, five decreasing LODs, animation pivots and material slot names intact. The geometry checks reject degenerate triangles and open hardware shells. Paint and display windows are deliberately single-sided.
3. [carriers.py](carriers.py) uses the original Slider [ASIP source](../RT1523/ASIP/) for the skeleton and shoulder webbing. The 117F has a widened open pouch. The 77 has a separate tubular frame, shelf, two cargo ties, pads and belt. The loaded receivers are independent items. The worn slot offsets match the Spine5 transform and the ground models retain the receiver pivot.
4. Reimport the source copies through Workbench in the corresponding Manpacks folder, retaining existing resource identifiers and material assignments. The compiled XOB, EDDS, material and metadata belong in the addon. The editable files remain under `external`.
5. Check the receiver face, key travel, antenna sockets, occupied and empty rack, worn model and ground model in SliderLocal. Check the frequency 53.65 on the 77 and the two halves of both 117F rockers. Clear an inspection and reopen it before judging the returned pose.

## Reference decisions

* [RT-841 operator’s manual](https://www.cryptomuseum.com/radio/prc77/files/prc77_opr.pdf#page=30) and [photos of a field set](https://www.passionmilitaria.com/t123210-an-prc-77-radio-transceiver-transmetteur-recepteur) guide the paired AUDIO receptacles and analogue controls. [Glenair, catalog p. 22](https://www.glenair.com/catalogs/radio-connectors-and-cables.pdf#page=24) distinguishes the five- and six-contact faces. The two 77 inserts have five contacts on the perimeter. The 117F J1 adds a centre contact. Panel sockets use a keyed shell and sprung contacts. The radio model does not implement the electrical pinout.
* [TM 11-5820-667-12, figures 6-17 and 6-18](https://www.cryptomuseum.com/radio/prc77/files/prc77_opr.pdf#page=77) shows the LC-2 configuration. Frame dimensions, webbing wear and fit on the stock character are visual estimates.
* [ST 24-18-1, figure 3-6](https://www.radiomanual.info/schemi/Surplus_Handbooks/Armor_communications-electronics_data_ST24-18-1_1973.pdf#page=15) shows the CX-4655 loop and the AM-2060 alongside the RT. [TM 11-5820-498-12](https://radionerds.com/images/8/86/TM-11-5820-498-12.pdf#page=64) supplies the switch and loading scale markings.
* [Harris applications handbook](https://www.armyproperty.com/Resources/Catalogs/Harris-AN-PRC-117F%28C%29.pdf#page=7) and the [training panel diagram](https://myfmf.com/wp-content/uploads/2020/11/FMF-CORE-Material.pdf#page=67) guide the RT-1796 and the VRC-103(V)2 adapter. The brand lettering is fictional. The test jeeps demonstrate installation space, cabling and antennas. They do not assert an issued unit configuration.

Close labels use thin geometry on the appropriate moving part with a shared paint sample. At distance the legends come from the atlas. Preserve both paths when moving a label. The four drum numerals and 117F LCD come from the live [display renderer](../../../scripts/game/Radio/Manpack/GRAY_PackLCD.c).
