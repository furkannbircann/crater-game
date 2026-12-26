"""Brings the sounds of make_sounds.py and cut_sounds.py into the game. Run by the editor:

UnrealEditor-Cmd Krater.uproject -run=pythonscript -EnablePlugins=PythonScriptPlugin
    -script="tools/asset-pipeline/import_sounds.py <folder with the .wav files> <name of a loop> ..."

A sound that is there already is kept: delete it in the editor first to bring in a new one.
"""
import sys
from pathlib import Path

import unreal

PLACE = "/Game/Krater/Sounds"
folder, loops = Path(sys.argv[1]), sys.argv[2:]
library = unreal.EditorAssetLibrary
assert all((folder / f"S_{name}.wav").exists() for name in loops), f"no such loops in {folder}: {loops}, they are named without S_"
for file in sorted(folder.glob("S_*.wav")):
    path = f"{PLACE}/{file.stem}"
    if library.does_asset_exist(path):
        unreal.log(f"KEPT {path}")
        continue
    task = unreal.AssetImportTask()
    for name, value in (("filename", str(file)), ("destination_path", PLACE), ("automated", True), ("save", False)):
        task.set_editor_property(name, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = library.load_asset(path)
    if file.stem[2:] in loops: # left uncompressed, so that nothing is added where the end meets the start
        wave.set_editor_property("looping", True)
        wave.set_editor_property("sound_asset_compression_type", unreal.SoundAssetCompressionType.PCM)
    library.save_loaded_asset(wave)
    unreal.log(f"MADE {path}: {type(wave).__name__}, {wave.get_editor_property('duration'):.2f} s, loops {wave.get_editor_property('looping')}, {wave.get_editor_property('sound_asset_compression_type')}")
