"""Imports the item icons from "Assets/UI/item icons" as /Game/UI/ItemIcons/T_Item_<Id> and checks them.

UnrealEditor-Cmd.exe Alleylock.uproject -run=pythonscript -script="<this file>" -unattended -nop4 -nosplash -stdout
Afterwards the game mode finds them by name (Shop/ItemCatalogue.cpp). Log lines start with SHOPICONS.
"""
import os
import unreal

SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Assets", "UI", "item icons")
TARGET = "/Game/UI/ItemIcons"

tasks = []
for name in sorted(os.listdir(SOURCE)):
    if not name.endswith(".png"):
        continue
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SOURCE, name)
    task.destination_path = TARGET
    task.destination_name = "T_Item_" + name[:-4]
    task.automated = True
    task.replace_existing = True
    task.save = False
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

done = 0
for task in tasks:
    path = "%s/%s" % (TARGET, task.destination_name)
    texture = unreal.load_asset(path)
    if not texture:
        unreal.log_warning("SHOPICONS: FAILED " + path)
        continue
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    # Drawn at 70 to 150 pixels: mip maps keep the small ones smooth.
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    texture.set_editor_property("never_stream", True)
    done += unreal.EditorAssetLibrary.save_asset(path, False)
unreal.log_warning("SHOPICONS: %d of %d imported" % (done, len(tasks)))
