# Imports the WAV files made by make_sounds.js and fills Content/Audio/SFX/DA_SfxBank from sounds.json.
# Run with the editor CLOSED (it overwrites assets), see README > Sound effects:
#   UnrealEditor-Cmd.exe Alleylock.uproject -run=pythonscript -script="<project>/Tools/Sfx/import_sounds.py <wav folder>"
# Changes made by hand to the bank are lost: change the numbers in make_sounds.js instead if you plan to run this again.
import json, os, sys
import unreal

SRC = sys.argv[1]
DEST = "/Game/Audio/SFX"
EAL = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
log = lambda s: unreal.log_warning("TAG: " + str(s))
rows = json.load(open(os.path.join(SRC, "sounds.json")))

tasks = []
for row in rows:
    for name in row["files"]:
        t = unreal.AssetImportTask()
        for k, v in dict(filename=os.path.join(SRC, name + ".wav"), destination_path=DEST + "/Waves", destination_name=name,
                         automated=True, replace_existing=True, replace_existing_settings=False, save=False).items():
            t.set_editor_property(k, v)
        tasks.append(t)
tools.import_asset_tasks(tasks)

waves = {}
for row in rows:
    for name in row["files"]:
        w = unreal.load_asset(DEST + "/Waves/" + name)
        if not w:
            raise Exception("not imported: " + name)
        # In memory from the start: a streamed sound could come a moment after its animation.
        w.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.FORCE_INLINE)
        EAL.save_loaded_asset(w, False)
        waves[name] = w


def attenuation(name, inner, falloff):
    path = DEST + "/" + name
    a = unreal.load_asset(path) if EAL.does_asset_exist(path) else tools.create_asset(name, DEST, unreal.SoundAttenuation, unreal.SoundAttenuationFactory())
    s = a.get_editor_property("attenuation")
    s.set_editor_property("attenuate", True)
    s.set_editor_property("spatialize", True)
    s.set_editor_property("distance_algorithm", unreal.AttenuationDistanceModel.LINEAR)
    s.set_editor_property("attenuation_shape", unreal.AttenuationShape.SPHERE)
    s.set_editor_property("attenuation_shape_extents", unreal.Vector(inner, 0, 0))
    s.set_editor_property("falloff_distance", falloff)
    a.set_editor_property("attenuation", s)
    EAL.save_loaded_asset(a, False)
    return a


path = DEST + "/DA_SfxBank"
if EAL.does_asset_exist(path):
    bank = unreal.load_asset(path)
else:
    f = unreal.DataAssetFactory()
    f.set_editor_property("data_asset_class", unreal.SfxBank)
    bank = tools.create_asset("DA_SfxBank", DEST, unreal.SfxBank, f)
bank.set_editor_property("near_attenuation", attenuation("ATT_Sfx_Near", 900, 1900))
bank.set_editor_property("far_attenuation", attenuation("ATT_Sfx_Far", 1800, 4500))

key = {str(e.name).replace("_", "").lower(): e for e in unreal.Sfx}
entries = unreal.Map(unreal.Sfx, unreal.SfxEntry)
for row in rows:
    e = unreal.SfxEntry()
    for k, v in dict(sounds=[waves[n] for n in row["files"]], volume=row["volume"], variation=row["pitch"], min_gap=row["gap"], max_voices=row["voices"],
                     reach=getattr(unreal.SfxReach, row["reach"]), music_level=row["duck"], music_hold=row["hold"]).items():
        e.set_editor_property(k, v)
    entries[key[row["name"].lower()]] = e
bank.set_editor_property("entries", entries)
EAL.save_loaded_asset(bank, False)
log("bank saved: %d moments, %d files" % (len(entries), len(waves)))
missing = [k for k in key if k != "none" and k not in {r["name"].lower() for r in rows}]
log("moments without a sound: %s" % (missing or "none"))
