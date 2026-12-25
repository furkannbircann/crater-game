"""Brings the robots of make_robot.py into the game. All of them share the bones of the first one. Run by the editor:

UnrealEditor-Cmd Krater.uproject -run=pythonscript -EnablePlugins=PythonScriptPlugin
    -script="tools/asset-pipeline/import_robot.py /Game/Krater/Robots SKM_RobotMiner.glb SKM_RobotForeman.glb"
"""
import os
import sys

import unreal

place, files = sys.argv[1], sys.argv[2:]
library = unreal.EditorAssetLibrary
BONES = place + "/SK_Robot"

for file in files:
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    shared, mesh = pipeline.common_skeletal_meshes_and_animations_properties, pipeline.mesh_pipeline
    mesh.set_editor_property("create_physics_asset", False)
    mesh.set_editor_property("import_static_meshes", False)
    if library.does_asset_exist(BONES):
        shared.set_editor_property("skeleton", unreal.load_asset(BONES))
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline)
    task = unreal.AssetImportTask()
    for name, value in (("filename", file), ("destination_path", place), ("automated", True), ("replace_existing", True), ("save", True), ("options", stack)):
        task.set_editor_property(name, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    unreal.log(f"IMPORTED {file}: {list(task.get_editor_property('imported_object_paths'))}")
    name = os.path.splitext(os.path.basename(file))[0]
    for slot in unreal.load_asset(f"{place}/{name}").materials:  # a packaged game cannot add this by itself
        paint = slot.material_interface.get_base_material()
        unreal.MaterialEditingLibrary.set_material_usage(paint, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
        unreal.MaterialEditingLibrary.recompile_material(paint)
        library.save_loaded_asset(paint)
    if not library.does_asset_exist(BONES):
        library.rename_asset(f"{place}/{name}_Skeleton", BONES)
        library.save_asset(f"{place}/{name}", False)

for path in library.list_assets(place):
    asset = unreal.load_asset(path)
    more = ""
    if isinstance(asset, unreal.SkeletalMesh):
        box = asset.get_bounds()
        more = f"{box.origin} and {box.box_extent} to each side, bones {asset.skeleton.get_path_name()}, {[(str(m.material_slot_name), m.material_interface.get_path_name()) for m in asset.materials]}"
    elif isinstance(asset, unreal.Skeleton):
        pose = unreal.AnimPoseExtensions.get_reference_pose(asset)
        for bone in unreal.AnimPoseExtensions.get_bone_names(pose):
            t = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
            unreal.log(f"BONE {bone} at {t.translation.x:.2f} {t.translation.y:.2f} {t.translation.z:.2f}, turned {t.rotation.x:.3f} {t.rotation.y:.3f} {t.rotation.z:.3f} {t.rotation.w:.3f}, size {t.scale3d.x:.3f}")
    elif isinstance(asset, unreal.Texture2D):
        more = f"{asset.blueprint_get_size_x()} wide, sRGB {asset.srgb}, {asset.compression_settings}"
    unreal.log(f"HAVE {path} {type(asset).__name__} {more}")
