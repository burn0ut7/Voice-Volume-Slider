"""Blender MCP build for the nine vehicle intercom parts. Tested on Blender 5.3.1.

Run in an isolated Blender process. Give rebuild() a new directory outside the
addon. The original collection names and source files are reserved for edits.
The generated FBXs appear in OUTPUT/Reforger, all coordinates in metres.
"""

from pathlib import Path
import bpy

SOURCE = Path(__file__).resolve().parent
MODULES = "coatings mesh studio fittings c2298 c12357 plug dual outlet bracket drop am1780 speaker tests export presentation".split()
LIBRARY = "Intercom"
PARTS = (
    ("VIC1", "legacy", "C1"),
    ("VIC3", "modern", "C3"),
    ("SIX", "six", "U329"),
    ("DUAL", "dual", "TWIN"),
    ("OUTLET", "outlet", "JACK"),
    ("TRAY", "bracket", None),
    ("DROP", "drop", None),
    ("MASTER", "master", "AM"),
    ("SPEAKER", "speaker", "LS_INFO"),
)
CHECKS = (
    "validate_legacy",
    "validate_modern",
    "coupling_clearance",
    "validate_dual",
    "outlet_fit",
    "mounted_fit",
    "legacy_fit",
    "validate_drop",
    "validate_master",
    "validate_speaker",
)


def modules(output_dir, **paths):
    """Read the module set without rebuilding. Use to export a manually edited collection."""
    root = Path(output_dir).resolve()
    if root == SOURCE or root == SOURCE / "Reforger":
        raise ValueError("Choose a separate output directory")
    lib = {
        "__name__": "intercom",
        "ROOT": root,
        "SOURCE": SOURCE,
        "COMMS_DATA": SOURCE.parent / "CommsWear" / "Reforger" / "Data",
        "MX_DATA": SOURCE.parent / "RT1523" / "Reforger" / "Data",
    }
    for key, path in paths.items():
        if key not in ("COMMS_DATA", "MX_DATA"):
            raise TypeError(key)
        lib[key] = Path(path).resolve()
    for name in MODULES:
        path = SOURCE / (name + ".py")
        exec(compile(path.read_text(encoding="utf8"), str(path), "exec"), lib)
    return lib


def _borrow(lib):
    """Read only the two shared texture pairs if their sibling source folders are absent."""
    missing = []
    for alias, key, prefix in (
        ("IC_LS671", "MX_DATA", "MX12275"),
        ("IC_Dual", "COMMS_DATA", "CW_Comms"),
    ):
        for kind in ("BCR", "NMO"):
            if not (lib[key] / (prefix + "_" + kind + ".tif")).is_file():
                missing.append(alias + "_" + kind + ".tif")
    if not missing:
        return
    with bpy.data.libraries.load(str(SOURCE / "Intercom.blend")) as (src, dest):
        assert set(missing).issubset(src.images)
        dest.images = list(missing)
    for im, alias in zip(dest.images, missing):
        assert im and im.packed_file and im.name == alias, alias


def rebuild(output_dir, *, preview=False, pixels=2200, samples=22, **paths):
    """Rebuild and audit in a fresh Blender scene. Never alter an open production collection."""
    path = Path(output_dir).resolve()
    if path.exists() and any(path.iterdir()):
        raise ValueError("Choose an empty output folder")
    if bpy.data.scenes.get(LIBRARY) or any(i.name.startswith("IC_") for i in bpy.data.images):
        raise ValueError("Use a clean factory-startup Blender process")
    lib = modules(path, **paths)
    if any(bpy.data.collections.get(lib[key]) for key, _, _ in PARTS):
        raise ValueError("Existing asset collections")
    _borrow(lib)
    for key, fn, sockets in PARTS:
        name = lib[key]
        lib["select_sheet"](name)
        if key in ("VIC1", "VIC3", "MASTER"):
            lib["paint"]()
        lib["build"](name, lib[fn])
        lib["export_model"](name, lib.get(sockets))
    for check in CHECKS:
        lib[check]()
    scene = lib["overview"](path / (LIBRARY + ".png") if preview else None, pixels, samples)
    lib["package"](scene, path / (LIBRARY + ".blend"))
    return lib
