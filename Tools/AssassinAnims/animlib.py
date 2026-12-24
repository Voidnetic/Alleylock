import unreal, math
L=lambda s: unreal.log_warning("TAG: "+str(s))
P="/Game/Heros/Assassin/"; OUT=P+"Clean"
APE=unreal.AnimPoseExtensions; SP=unreal.AnimPoseSpaces
_o=unreal.AnimPoseEvaluationOptions(); _o.set_editor_property("optional_skeletal_mesh",unreal.load_asset(P+"crimson_sentinel"))
def pose(a,t): return APE.get_anim_pose_at_time(a,t,_o)
def qm(a,b):
    ax,ay,az,aw=a;bx,by,bz,bw=b
    return (aw*bx+ax*bw+ay*bz-az*by,aw*by-ax*bz+ay*bw+az*bx,aw*bz+ax*by-ay*bx+az*bw,aw*bw-ax*bx-ay*by-az*bz)
def qi(a): return (-a[0],-a[1],-a[2],a[3])
def rot(q,v): return qm(qm(q,(v[0],v[1],v[2],0)),qi(q))[:3]
def unit(v):
    n=math.sqrt(sum(c*c for c in v)) or 1; return tuple(c/n for c in v)
def between(a,b,w):
    a=unit(a);b=unit(b); ang=math.acos(max(-1,min(1,sum(i*j for i,j in zip(a,b)))))*w
    c=unit((a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])); s=math.sin(ang/2); return (c[0]*s,c[1]*s,c[2]*s,math.cos(ang/2))
T=lambda q:(q.x,q.y,q.z,q.w)
def pchip(k,t):
    """smooth curve through the keys that never runs backwards, so the retiming has no jerks"""
    if t<=k[0][0]: return k[0][1]
    if t>=k[-1][0]: return k[-1][1]
    n=len(k); h=[k[i+1][0]-k[i][0] for i in range(n-1)]; d=[(k[i+1][1]-k[i][1])/h[i] for i in range(n-1)]
    m=[d[0]]+[0 if d[i-1]*d[i]<=0 else 2*d[i-1]*d[i]/(d[i-1]+d[i]) for i in range(1,n-1)]+[d[-1]]
    i=next(i for i in range(n-1) if t<=k[i+1][0]); x=(t-k[i][0])/h[i]
    return ((1+2*x)*(1-x)**2)*k[i][1]+x*(1-x)**2*h[i]*m[i]+x*x*(3-2*x)*k[i+1][1]+x*x*(x-1)*h[i]*m[i+1]
def aim(b,t):
    if len(b)==1 or t<=b[0][0]: return unit(b[0][1]),b[0][2]
    for p,q in zip(b,b[1:]):
        if t<=q[0]:
            x=(t-p[0])/(q[0]-p[0]); u,v=unit(p[1]),unit(q[1])
            r=between(u,v,x); return rot(r,u),p[2]+(q[2]-p[2])*x
    return unit(b[-1][1]),b[-1][2]
# ---- the grip. In the hand's own space the fingers run along -Y. The katana lies across the palm, leaning 25 degrees toward the fingers.
LEAN=25.0
FING=(0,-1,0); AXIS=(0,-math.sin(math.radians(LEAN)),-math.cos(math.radians(LEAN)))
def angle(a,b): return math.degrees(math.acos(max(-1,min(1,sum(i*j for i,j in zip(unit(a),unit(b)))))))
def about(axis,deg):
    a=unit(axis); h=math.radians(deg)/2; s=math.sin(h); return (a[0]*s,a[1]*s,a[2]*s,math.cos(h))
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def slerp(a,b,w):
    d=sum(i*j for i,j in zip(a,b))
    if d<0: b=tuple(-c for c in b); d=-d
    if d>.9995: r=tuple(i+(j-i)*w for i,j in zip(a,b))
    else:
        o=math.acos(d); r=tuple((i*math.sin((1-w)*o)+j*math.sin(w*o))/math.sin(o) for i,j in zip(a,b))
    n=math.sqrt(sum(c*c for c in r)); return tuple(c/n for c in r)
BEND=38.0   # the wrist never bends further than this
ROLL=80.0   # nor does it roll further than this from the source clip (the forearm takes half)
def hold(fore,d):
    """hand rotation that points the blade along d as well as the wrist allows"""
    th=angle(fore,d); n=cross(fore,d); rest=90-LEAN
    t=max(rest-BEND,min(rest+BEND,th))
    blade=rot(about(n,t),unit(fore)); fing=rot(about(n,t-rest),unit(fore))
    q=between(FING,fing,1); ax=rot(q,AXIS)
    pa=[v-sum(i*j for i,j in zip(ax,fing))*f for v,f in zip(ax,fing)]; pb=[v-sum(i*j for i,j in zip(blade,fing))*f for v,f in zip(blade,fing)]
    a=angle(pa,pb); a=a if sum(i*j for i,j in zip(cross(pa,pb),fing))>=0 else -a
    return qm(about(fing,a),q)
def twist(q,axis):
    """degrees q turns around axis"""
    a=unit(axis); d=sum(i*j for i,j in zip(q[:3],a)); r=math.degrees(2*math.atan2(d,q[3])); return (r+180)%360-180
CH=["clavicle_r","upperarm_r","lowerarm_r","hand_r"]
def sample(c,src,t):
    """local bone transforms {bone:(translation, quat, scale)} of clip c at second t, with the katana held along the clip's blade track"""
    ln=src.get_play_length(); s=t if c.get("loop") else pchip(c["keys"],t); p=pose(src,max(0,min(s,ln-.0005)))
    out={str(b):None for b in APE.get_bone_names(p)}
    for b in out:
        l=APE.get_bone_pose(p,b,SP.LOCAL); out[b]=(l.translation,l.rotation,l.scale3d)
    W={b:T(APE.get_bone_pose(p,b,SP.WORLD).rotation) for b in CH}
    loc={b:T(out[b][1]) for b in CH}; tr=lambda b:(out[b][0].x,out[b][0].y,out[b][0].z)
    if c.get("arm"):                       # hold the sword arm still: (upper arm direction, forearm direction, how firmly)
        u,f,w=c["arm"]
        W["upperarm_r"]=qm(between(rot(W["upperarm_r"],tr("lowerarm_r")),u,w),W["upperarm_r"]); W["lowerarm_r"]=qm(W["upperarm_r"],loc["lowerarm_r"])
        W["lowerarm_r"]=qm(between(rot(W["lowerarm_r"],tr("hand_r")),f,w),W["lowerarm_r"]); W["hand_r"]=qm(W["lowerarm_r"],loc["hand_r"])
    fore=rot(W["lowerarm_r"],tr("hand_r")); d,w=aim(c["blade"],t)
    straight=qm(between(rot(W["hand_r"],FING),fore,1),W["hand_r"])     # the source hand, in line with the forearm: what counts as "not rolled"
    want=hold(fore,d); r=twist(qm(want,qi(straight)),fore)
    x=max(0,min(1,(angle(fore,d)-10)/45)); keep=x*x*(3-2*x)          # blade almost in line with the arm: its roll means nothing, so leave it
    want=qm(about(fore,max(-ROLL,min(ROLL,r))*keep-r),want)
    hand=slerp(W["hand_r"],want,w); tw=twist(qm(hand,qi(straight)),fore)
    W["lowerarm_r"]=qm(about(fore,tw*.5),W["lowerarm_r"])      # the forearm rolls along, so the wrist does not wring
    for b,par in (("upperarm_r","clavicle_r"),("lowerarm_r","upperarm_r")): out[b]=(out[b][0],unreal.Quat(*qm(qi(W[par]),W[b])),out[b][2])
    out["hand_r"]=(out["hand_r"][0],unreal.Quat(*qm(qi(W["lowerarm_r"]),hand)),out["hand_r"][2])
    return out,dict(bend=angle(fore,rot(hand,FING)),twist=tw,off=angle(rot(hand,AXIS),d))
