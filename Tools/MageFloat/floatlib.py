# Builds the floating Mage clips. See docs/ANIMATION_GUIDE.md, section 9 ("Floating"). Run with the editor CLOSED.
# Tune: LIFT (hover height, cm before her 0.9 scale), cfg in floatpose (thigh, shin, foot angles; + is forward), lean.
import unreal, math
L=lambda s: unreal.log_warning("TAG: "+str(s))
P="/Game/Heros/Mage/"
mesh=unreal.load_asset(P+"storm_mage")
opt=unreal.AnimPoseEvaluationOptions(); opt.set_editor_property("optional_skeletal_mesh",mesh)
APE=unreal.AnimPoseExtensions; WS=unreal.AnimPoseSpaces.WORLD; LS=unreal.AnimPoseSpaces.LOCAL
# --- quaternions (x,y,z,w); world = parent*local
def qm(a,b):
    ax,ay,az,aw=a;bx,by,bz,bw=b
    return (aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz)
def qi(a): return (-a[0],-a[1],-a[2],a[3])
def qn(a):
    n=math.sqrt(sum(c*c for c in a)); return tuple(c/n for c in a)
def ax(axis,deg):
    h=math.radians(deg)/2; s=math.sin(h); return (axis[0]*s,axis[1]*s,axis[2]*s,math.cos(h))
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
def rot(q,v):
    r=qm(qm(q,(v[0],v[1],v[2],0)),qi(q)); return r[:3]
def norm(v):
    n=math.sqrt(sum(c*c for c in v)); return tuple(c/n for c in v)
def between(a,b):
    a=norm(a);b=norm(b); c=(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]); d=sum(i*j for i,j in zip(a,b))
    return qn((c[0],c[1],c[2],1+d))
PAR={"spine_01":"pelvis","spine_02":"spine_01","spine_03":"spine_02","neck_01":"spine_03","head":"neck_01","head_end":"head","headfront":"head",
"clavicle_l":"spine_03","upperarm_l":"clavicle_l","lowerarm_l":"upperarm_l","hand_l":"lowerarm_l","clavicle_r":"spine_03","upperarm_r":"clavicle_r","lowerarm_r":"upperarm_r","hand_r":"lowerarm_r",
"thigh_l":"pelvis","calf_l":"thigh_l","foot_l":"calf_l","ball_l":"foot_l","ball_l_end":"ball_l","thigh_r":"pelvis","calf_r":"thigh_r","foot_r":"calf_r","ball_r":"foot_r","ball_r_end":"ball_r"}
for s in "lr":
    for f in ("index","middle","ring","pinky","thumb"):
        PAR["%s_01_%s"%(f,s)]="hand_"+s
        for i in (2,3): PAR["%s_%02d_%s"%(f,i,s)]="%s_%02d_%s"%(f,i-1,s)
ORDER=["pelvis"]+list(PAR)
def read(anim,t):
    p=APE.get_anim_pose_at_time(anim,t,opt); d={}
    for b in ORDER:
        l=APE.get_bone_pose(p,b,LS); r=l.rotation; v=l.translation
        d[b]=((v.x,v.y,v.z),(r.x,r.y,r.z,r.w))
    return d
def wrot(d):
    w={"pelvis":d["pelvis"][1]}
    for b,p in PAR.items(): w[b]=qm(w[p],d[b][1])
    return w
def pos(d,w=None):
    w=w or wrot(d); q={"pelvis":d["pelvis"][0]}
    for b,p in PAR.items():
        v=rot(w[p],d[b][0]); q[b]=tuple(a+100*c for a,c in zip(q[p],v))
    return q
def rebuild(d,w,pelvis=None):
    n={"pelvis":(pelvis or d["pelvis"][0],w["pelvis"])}
    for b,p in PAR.items(): n[b]=(d[b][0],qn(qm(qi(w[p]),w[b])))
    return n
def carry(w,d,root,q):
    """rotate root bone in world by q, children follow"""
    w[root]=qm(q,w[root]); done={root}
    for b,p in PAR.items():
        if p in done: w[b]=qm(w[p],d[b][1]); done.add(b)
def aim(w,d,b,child,dirn):
    carry(w,d,b,between(rot(w[b],d[child][0]),dirn))
def down(fwd,out):  # fwd/out degrees from straight down. forward=+Y
    f=math.radians(fwd);o=math.radians(out)
    return norm((math.tan(o),math.sin(f),-math.cos(f)))
LEN=10.0; TOE=24.0
def floatpose(d,t,move,lift):
    s=lambda per,ph=0: math.sin(2*math.pi*(t/per)+ph)
    base=wrot(d); w=dict(base); BOB=2.5
    lean=30 if move else 6
    carry(w,d,"pelvis",qm(ax(X,-lean+1.2*s(BOB,0.6)),ax(Y,1.5*s(5))))
    if move:
        carry(w,d,"neck_01",ax(X,18))
    out=14 if not move else 10
    for sd,sg in (("l",1),("r",-1)):
        # rotating about Y by negative angle moves a hanging arm toward +X (left)
        carry(w,d,"upperarm_"+sd,qm(ax(X,-(22 if move else 0)+2*s(BOB,-.6)),ax(Y,-sg*(out+2.5*s(BOB,-0.4)))))
    cfg={"l":(8,-14,30),"r":(27,-34,12)} if not move else {"l":(-30,-46,-42),"r":(-8,-60,-56)}
    for sd,sg,ph in (("l",1,-0.9),("r",-1,-1.7)):
        th,ca,ft=cfg[sd]; sw=3*s(BOB,ph); sw2=5*s(BOB,ph-0.7)
        aim(w,d,"thigh_"+sd,"calf_"+sd,down(th+sw,sg*4))
        aim(w,d,"calf_"+sd,"foot_"+sd,down(ca+sw2,sg*2))
        aim(w,d,"foot_"+sd,"ball_"+sd,down(ft+sw2,sg*4))
        aim(w,d,"ball_"+sd,"ball_%s_end"%sd,down(ft+sw2+8,sg*4))
    p=d["pelvis"][0]
    return rebuild(d,w,(p[0]+0.8*s(5),p[1],p[2]+lift+4*s(BOB)))
def layered(low,up,cut="spine_01"):
    """what the AnimBP does: torso from the cast in mesh space, everything else floating"""
    w=wrot(low); wu=wrot(up); d=dict(low); inn={cut}
    for b,p in PAR.items():
        if b in inn or p in inn: inn.add(b); w[b]=wu[b]; d[b]=(up[b][0],None)
    return rebuild(d,w,low["pelvis"][0])
def write(anim,poses,bones):
    c=anim.get_editor_property("controller") if False else None
    ctl=unreal.AnimationLibrary.get_animation_data_model(anim) if False else None
    ctrl=anim.controller
    ctrl.open_bracket("Float",False)
    for b in bones:
        sc=100.0 if b=="pelvis" else 1.0
        ok=ctrl.set_bone_track_keys(b,[unreal.Vector(*p[b][0]) for p in poses],[unreal.Quat(*p[b][1]) for p in poses],[unreal.Vector(sc,sc,sc)]*len(poses),False)
        if not ok: L("FAILED "+b)
    ctrl.close_bracket(False)
CHANGED=["pelvis","neck_01","upperarm_l","upperarm_r"]+[b+s for s in("_l","_r") for b in("thigh","calf","foot","ball")]
LIFT=33.5
at=unreal.AssetToolsHelpers.get_asset_tools(); EAL=unreal.EditorAssetLibrary
F="/Game/Heros/Mage/Float"
LEGS=["pelvis"]+[b+s for s in("_l","_r") for b in("thigh","calf","foot","ball")]
def dup(name,src,folder=F):
    p=folder+"/"+name
    return unreal.load_asset(p) if EAL.does_asset_exist(p) else at.duplicate_asset(name,folder,src)
def save(a): L(("saved",a.get_path_name(),EAL.save_loaded_asset(a,False)))
def yaw(d,w=None):
    q=pos(d,w); return math.degrees(math.atan2(q["thigh_l"][1]-q["thigh_r"][1],q["thigh_l"][0]-q["thigh_r"][0]))
def castpose(cast,d0,t,move):
    if move:  # match the moving lean
        w=wrot(cast); carry(w,cast,"pelvis",ax(X,-14)); carry(w,cast,"neck_01",ax(X,9)); cast=rebuild(cast,w)
    f=floatpose(d0,t,move,LIFT); wf=wrot(f); w=wrot(cast); y=ax(Z,yaw(cast)-yaw(f))
    for b in LEGS[1:]: w[b]=qm(y,wf[b])
    for s in "lr": w["ball_%s_end"%s]=qm(y,wf["ball_%s_end"%s])
    c=cast["pelvis"][0]; p=f["pelvis"][0]
    return rebuild(cast,w,(p[0]+.35*c[0],p[1]+.35*c[1],p[2]+.35*(c[2]-100)))
def times(a):
    n=unreal.AnimationLibrary.get_num_frames(a); T=a.get_play_length(); return [T*i/n for i in range(n+1)]
def clip60(name,T):
    """new 60 fps clip of T seconds. Copied from a Meshy cast because that one is natively 60 fps: the fps a clip is
    compressed at can't be set from Python, and a copy of the 30 fps idle stays 30. Every bone must be written after."""
    a=dup(name,unreal.load_asset(P+"storm_magemage_soell_cast_4")); n=int(round(T*60)); c=a.controller
    c.open_bracket("FPS",False); c.set_frame_rate(unreal.FrameRate(60,1),False); c.set_number_of_frames(unreal.FrameNumber(n),False); c.close_bracket(False)
    a.set_editor_property("force_root_lock",False)
    return a,[T*i/n for i in range(n+1)]
