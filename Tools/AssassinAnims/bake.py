# Bakes the clips in clips.py into Content/Heros/Assassin/Clean. Run with the editor CLOSED (or only for clips that don't exist yet).
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from animlib import *; from clips import CLIPS
at=unreal.AssetToolsHelpers.get_asset_tools(); EAL=unreal.EditorAssetLibrary
for name,c in CLIPS.items():
    src=unreal.load_asset(P+c["src"]); name=name.split("/")[-1]; path=(P+"Hellrend" if "Hellrend" in name else OUT)+"/"+name
    a=unreal.load_asset(path) if EAL.does_asset_exist(path) else at.duplicate_asset(name,OUT,src)
    ln=src.get_play_length() if c.get("loop") else c["keys"][-1][0]
    k=a.controller; k.open_bracket("bake",False)
    if c.get("loop"): n=unreal.AnimationLibrary.get_num_frames(src)
    else:
        n=int(round(ln*60)); k.set_frame_rate(unreal.FrameRate(60,1),False); k.set_number_of_frames(unreal.FrameNumber(n),False)
    tr={}
    for i in range(n+1):
        s,_=sample(c,src,ln*i/n)
        for b,(p,q,z) in s.items():
            x=tr.setdefault(b,([],[],[]))
            if x[1]:                                   # same side of the quaternion sphere: no spinning in between
                l=x[1][-1]
                if l.x*q.x+l.y*q.y+l.z*q.z+l.w*q.w<0: q=unreal.Quat(-q.x,-q.y,-q.z,-q.w)
            x[0].append(p); x[1].append(q); x[2].append(z)
    for b,x in tr.items():
        if not k.set_bone_track_keys(b,x[0],x[1],x[2],False): L("FAILED %s %s"%(name,b))
    k.close_bracket(False); L((name,round(a.get_play_length(),3),n,EAL.save_loaded_asset(a,False)))
