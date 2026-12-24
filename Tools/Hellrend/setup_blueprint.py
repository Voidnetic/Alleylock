# Imports the Hellrend icon and sets icon + montage in BP_Assassin. Run with the editor CLOSED.
import unreal
L=lambda s: unreal.log_warning("TAG: "+str(s)); P="/Game/Heros/Assassin/"; EAL=unreal.EditorAssetLibrary
t=unreal.AssetImportTask()
for k,v in dict(filename=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()+"Assets/assasin/ability ui/hellrend.png"),destination_path=P+"Icons",destination_name="T_Assassin_Hellrend",automated=True,replace_existing=True,save=False).items(): t.set_editor_property(k,v)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
tex=unreal.load_asset(P+"Icons/T_Assassin_Hellrend"); old=unreal.load_asset(P+"Icons/T_Assassin_DeathMark")
for k in ("compression_settings","lod_group","mip_gen_settings","srgb"): tex.set_editor_property(k,old.get_editor_property(k))
L(("icon",tex.get_editor_property("compression_settings"),EAL.save_loaded_asset(tex,False)))
bp=unreal.load_asset(P+"BP_Assassin"); cdo=unreal.get_default_object(bp.generated_class())
m=list(cdo.get_editor_property("ability_montages")); L([x.get_name() if x else None for x in m])
m[3]=unreal.load_asset(P+"Hellrend/AM_Assassin_Hellrend"); cdo.set_editor_property("ability_montages",m)
ab=list(cdo.get_editor_property("abilities")); L([(a.get_name(),a.get_editor_property("icon").get_name() if a.get_editor_property("icon") else None) for a in ab])
# The Blueprint keeps its own copy of the list, still holding the old ultimate: put the new one (made by the C++ constructor) in.
ult=unreal.find_object(cdo,"Hellrend")
if not ult: raise Exception("no Hellrend on BP_Assassin: build the C++ first")
ult.set_editor_property("icon",tex); ab[3]=ult; cdo.set_editor_property("abilities",ab)
L(("bp",EAL.save_loaded_asset(bp,False)))
