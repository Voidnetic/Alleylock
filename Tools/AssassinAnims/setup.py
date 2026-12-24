# Makes the montages for the clips from bake.py and puts them in BP_Assassin / ABP_Assassin. Run with the editor CLOSED, after bake.py.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from animlib import *
at=unreal.AssetToolsHelpers.get_asset_tools(); EAL=unreal.EditorAssetLibrary; AL=unreal.AnimationLibrary
load=unreal.load_asset
#        clip            montage                     blend in, out   (old montage to copy effect notifies from, new second)
MONT=[("Attack_Spin","AM_Assassin_Attack_Spin",.06,.18,None),("Attack_Slash","AM_Assassin_Attack_Slash",.06,.18,None),
      ("Q_Dash","AM_Assassin_Q_Dash",.04,.10,None),("Q_Strike","AM_Assassin_Q_Strike",.04,.18,None),
      ("W_Flip","AM_Assassin_W_Flip",.05,.18,("AM_Assassin_W",.15)),("E_Smoke","AM_Assassin_E_Smoke",.06,.18,("AM_Assassin_E",.20))]
made={}
for clip,name,bi,bo,copy in MONT:
    path=OUT+"/"+name; a=load(OUT+"/"+clip)
    if EAL.does_asset_exist(path): m=load(path)
    else:
        f=unreal.AnimMontageFactory(); f.set_editor_property("target_skeleton",load(P+"crimson_sentinel_Skeleton")); f.set_editor_property("source_animation",a)
        m=at.create_asset(name,OUT,unreal.AnimMontage,f)
    for prop,v in (("blend_in",bi),("blend_out",bo)):
        b=m.get_editor_property(prop); b.set_editor_property("blend_time",v); m.set_editor_property(prop,b)
    if copy:
        AL.remove_all_animation_notify_tracks(m); AL.add_animation_notify_track(m,"Effects")
        for e in AL.get_animation_notify_events(load(P+copy[0])):
            old=e.get_editor_property("notify")
            if not old: continue
            new=AL.add_animation_notify_event(m,"Effects",copy[1],old.get_class())
            for k in ("effect","offset","rotation","attach_to_hero","override_colour","colour","override_radius","radius","friendly_effect","enemy_effect","lifetime","heal_per_second","fade_out_time"):
                try: v=old.get_editor_property(k)
                except Exception: continue
                new.set_editor_property(k,v)
            L(("notify",name,new.get_class().get_name(),[(k,str(new.get_editor_property(k))[:60]) for k in ("offset","radius")]))
    made[clip]=m; L((name,round(m.get_play_length(),3),EAL.save_loaded_asset(m,False)))
bp=load(P+"BP_Assassin"); cdo=unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("basic_attack_montage",made["Attack_Spin"]); cdo.set_editor_property("alt_basic_attack_montage",made["Attack_Slash"])
m=list(cdo.get_editor_property("ability_montages")); m[0],m[1],m[2]=made["Q_Dash"],made["W_Flip"],made["E_Smoke"]; cdo.set_editor_property("ability_montages",m)
cdo.get_editor_property("abilities")[0].set_editor_property("arrival_montage",made["Q_Strike"])
L(("bp",cdo.get_editor_property("melee_hit_point"),EAL.save_loaded_asset(bp,False)))
abp=load(P+"ABP_Assassin"); swapped=0
for g in ("AnimGraph",):
    for i in range(12):
        n=unreal.find_object(None,P+"ABP_Assassin.ABP_Assassin:%s.AnimGraphNode_SequencePlayer_%d"%(g,i))
        if not n: continue
        s=n.get_editor_property("node"); cur=s.get_editor_property("sequence"); L((n.get_name(),cur.get_name() if cur else None))
        new={"crimson_sentinelAlert":"Idle_Assassin","Run_Forward_Assassin":"Run_Assassin"}.get(cur.get_name() if cur else "")
        if new: s.set_editor_property("sequence",load(OUT+"/"+new)); n.set_editor_property("node",s); swapped+=1
unreal.BlueprintEditorLibrary.compile_blueprint(abp); L(("abp swapped",swapped,EAL.save_loaded_asset(abp,False)))
