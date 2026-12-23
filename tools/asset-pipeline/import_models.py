"""Brings .glb models into the game, with their textures and materials. Run by the editor:

UnrealEditor-Cmd Krater.uproject -run=pythonscript -EnablePlugins=PythonScriptPlugin
    -script="tools/asset-pipeline/import_models.py /Game/Krater/Tools a.glb b.glb"
"""
import sys

import unreal

place, files = sys.argv[1], sys.argv[2:]
for file in files:
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.mesh_pipeline.set_editor_property("collision", False)
    pipeline.mesh_pipeline.set_editor_property("build_nanite", False)
    pipeline.mesh_pipeline.set_editor_property("generate_lightmap_u_vs", False)
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline)
    task = unreal.AssetImportTask()
    for name, value in (("filename", file), ("destination_path", place), ("automated", True), ("replace_existing", True), ("save", True), ("options", stack)):
        task.set_editor_property(name, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    unreal.log(f"IMPORTED {file}: {list(task.get_editor_property('imported_object_paths'))}")

for path in unreal.EditorAssetLibrary.list_assets(place):
    asset = unreal.load_asset(path)
    more = ""
    if isinstance(asset, unreal.StaticMesh):
        box = asset.get_bounding_box()
        more = f"{box.min} to {box.max}, {asset.get_num_triangles(0)} triangles, {[str(m.material_interface.get_path_name()) for m in asset.static_materials]}"
    elif isinstance(asset, unreal.MaterialInstanceConstant):
        more = str(asset.parent.get_path_name())
    elif isinstance(asset, unreal.Texture2D):
        more = f"{asset.blueprint_get_size_x()} wide, sRGB {asset.srgb}, {asset.compression_settings}"
    unreal.log(f"HAVE {path} {type(asset).__name__} {more}")
