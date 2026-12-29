"""CommsWear build for Blender MCP, Blender 5.3.

Invoke rebuild(output_dir) through Blender MCP in a fresh Blender session.
The modules share one Blender namespace so they see the active atlas and datum.
Only the geometry modules use millimetres. Scene and FBX units are metres.
"""

from pathlib import Path
import bpy

MODULES = (
    "surfaces mesh field switch studio checks release pocket boot crew r148 presentation cords".split()
)
SOURCE = Path(__file__).resolve().parent


def modules(output_dir):
    """Return authoring functions bound to a chosen output folder."""
    scope = {"__name__": "commswear", "ROOT": Path(output_dir).resolve()}
    for name in MODULES:
        filename = SOURCE / (name + ".py")
        exec(compile(filename.read_text(encoding="utf8"), str(filename), "exec"), scope)
    return scope


def rebuild(output_dir, *, replace_scene=False):
    """Generate the editable scene, source maps and ten separate FBX files.

    A rebuild replaces any hand edits in the generated collections. Pass
    replace_scene=True to do this intentionally inside an existing build.
    """
    scene = bpy.data.scenes.get("CommsWear")
    if scene:
        if not replace_scene or scene.get("Source") != "VoiceVolumeSliderDev / CommsWear":
            raise ValueError(
                "Use a fresh Blender session or specify replace_scene for an existing CommsWear build"
            )
    lib = modules(output_dir)
    if scene:
        lib["unpose"](scene)
    lib["paint"]()

    def make(key, fn):
        model = lib[key]
        lib["build"](model, lib[fn])
        lib["export_model"](model, lib.get(key + "_ATTACH"))

    for key, fn in (
        ("FIELD", "field"),
        ("CREW", "crew"),
        ("KEY", "switch"),
        ("PLUG", "plug"),
        ("BOOT", "boot"),
    ):
        make(key, fn)
    with lib["textiles"]():
        lib["paint_webbing"]()
        make("POCKET", "pocket")
    with lib["malysh"]():
        lib["paint"]()
        make("RECEIVER", "receiver")
        make("SELECTOR", "selector")
    for name in lib["RUNS"]:
        lib["assemble_cord"](name)
    lib["validate_set"]()
    result = lib["presentation"]()
    lib["package"](result, lib["ROOT"] / "CommsWear.blend")
    return result
