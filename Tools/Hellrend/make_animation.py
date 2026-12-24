# NOTE: the clip itself is now made by Tools/AssassinAnims/bake.py (its "Hellrend_Assassin" entry), which matches the katana grip in the palm. Do not run this again: it would bring back the old wrist angle.
# Builds the Assassin's Hellrend clip and montage from Meshy's Charged_Ground_Slam. Run with the editor CLOSED.
# KEYS: (game second, second in the source clip). The strike (0.8) must match Hellrend's Delay in Assassin.cpp / HellrendAbility.cpp.
import unreal, math
L=lambda s: unreal.log_warning("TAG: "+str(s))
P="/Game/Heros/Assassin/"; EAL=unreal.EditorAssetLibrary; at=unreal.AssetToolsHelpers.get_asset_tools()
KEYS=[(0,0.1),(0.22,0.85),(0.62,1.33),(0.72,1.55),(0.80,1.78),(1.20,2.0),(1.35,2.3),(1.70,3.0)]
# Where the blade points (her right... x: her left, y: forward, z: up) and how firmly (0 = as in the source clip).
BLADE=[(0,(0,.3,1),0),(0.22,(-.15,-.35,1),1),(0.62,(-.1,-.75,1),1),(0.72,(0,.5,1),1),(0.80,(0.05,.55,-1),1),(1.20,(0.05,.55,-1),1),(1.45,(0,.8,-.6),0),(1.7,(0,1,0),0)]
def ease(keys,t,i=1):
    for a,b in zip(keys,keys[1:]):
        if t<=b[0]+1e-6: return a,b,(t-a[0])/(b[0]-a[0])
    return keys[-1],keys[-1],0
def smooth(x): return x*x*(3-2*x)
def qm(a,b):
    ax,ay,az,aw=a;bx,by,bz,bw=b
    return (aw*bx+ax*bw+ay*bz-az*by,aw*by-ax*bz+ay*bw+az*bx,aw*bz+ax*by-ay*bx+az*bw,aw*bw-ax*bx-ay*by-az*bz)
def qi(a): return (-a[0],-a[1],-a[2],a[3])
def rot(q,v): return qm(qm(q,(v[0],v[1],v[2],0)),qi(q))[:3]
def unit(v):
    n=math.sqrt(sum(c*c for c in v)) or 1; return tuple(c/n for c in v)
def between(a,b,w):
    a=unit(a);b=unit(b); d=max(-1,min(1,sum(i*j for i,j in zip(a,b)))); ang=math.acos(d)*w
    c=unit((a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])); s=math.sin(ang/2); return (c[0]*s,c[1]*s,c[2]*s,math.cos(ang/2))
T=lambda q:(q.x,q.y,q.z,q.w)
src=unreal.load_asset(P+"crimson_sentinelCharged_Ground_Slam"); APE=unreal.AnimPoseExtensions; SP=unreal.AnimPoseSpaces
opt=unreal.AnimPoseEvaluationOptions(); opt.set_editor_property("optional_skeletal_mesh",unreal.load_asset(P+"crimson_sentinel"))
def dup(name,s):
    p=P+"Hellrend/"+name
    return unreal.load_asset(p) if EAL.does_asset_exist(p) else at.duplicate_asset(name,P+"Hellrend",s)
clip=dup("Hellrend_Assassin",src); n=int(round(KEYS[-1][0]*60)); c=clip.controller
c.open_bracket("Hellrend",False); c.set_number_of_frames(unreal.FrameNumber(n),False)
tracks={}
for i in range(n+1):
    t=i/60; a,b,x=ease(KEYS,t); x=x*x if b[0]==0.80 else x
    p=APE.get_anim_pose_at_time(src,min(a[1]+(b[1]-a[1])*x,src.get_play_length()-0.001),opt)
    for bone in APE.get_bone_names(p):
        l=APE.get_bone_pose(p,bone,SP.LOCAL); q=l.rotation
        if str(bone)=="hand_r":
            ba,bb,bx=ease(BLADE,t); bx=smooth(bx)
            d=tuple(u+(v-u)*bx for u,v in zip(unit(ba[1]),unit(bb[1]))); w=ba[2]+(bb[2]-ba[2])*bx
            hand=T(APE.get_bone_pose(p,"hand_r",SP.WORLD).rotation); arm=T(APE.get_bone_pose(p,"lowerarm_r",SP.WORLD).rotation)
            new=qm(between(rot(hand,(0,0,-1)),d,w),hand)   # the katana lies along the hand's -Z
            q=unreal.Quat(*qm(qi(arm),new))
        tr=tracks.setdefault(str(bone),([],[],[])); tr[0].append(l.translation); tr[1].append(q); tr[2].append(l.scale3d)
for bone,(a,b,s) in tracks.items():
    if not c.set_bone_track_keys(bone,a,b,s,False): L("FAILED "+bone)
c.close_bracket(False); L(("clip",clip.get_play_length(),EAL.save_loaded_asset(clip,False)))
MP=P+"Hellrend/AM_Assassin_Hellrend"
f=unreal.AnimMontageFactory(); f.set_editor_property("target_skeleton",unreal.load_asset(P+"crimson_sentinel_Skeleton")); f.set_editor_property("source_animation",clip)
m=unreal.load_asset(MP) if EAL.does_asset_exist(MP) else at.create_asset("AM_Assassin_Hellrend",P+"Hellrend",unreal.AnimMontage,f)
L(("montage",m.get_play_length(),m.get_editor_property("slot_anim_tracks")[0].export_text(),EAL.save_loaded_asset(m,False)))
