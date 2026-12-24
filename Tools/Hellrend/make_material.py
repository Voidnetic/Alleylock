# Builds Content/VFX/FireWall/M_FireWall, the material of the Assassin's Hellrend (see VFX/FireWall.h).
# Run with the editor CLOSED. To change it: delete M_FireWall.uasset, edit the code below, run this again.
import unreal
L=lambda s: unreal.log_warning("TAG: "+str(s))
MEL=unreal.MaterialEditingLibrary; EAL=unreal.EditorAssetLibrary
PATH="/Game/VFX/FireWall/M_FireWall"
# Moves the corners of each card. Card kinds as in EFireCard (FireWall.cpp).
WPO=r"""
float kind=Kind.x, s=Kind.y, f=Place.x, sz=Place.y;
float3 right=ResolvedView.ViewRight, up=normalize(lerp(float3(0,0,1),ResolvedView.ViewUp,0.35));
float3 R=float3(0,0,0);
if(kind<0.5){                         // flame of the wall
  float a=Age-f*RaceTime-s*0.05;
  float grow=saturate(a/0.09), burst=1+0.75*exp(-max(a,0)*6);
  float end=1-smoothstep(BurnTime-0.25*s,BurnTime+FadeTime*(0.6+0.4*s),Age);
  float pulse=1+0.14*sin(Age*(7+5*s)+s*50);
  float h=Height*sz*grow*burst*end*pulse;
  float w=FlameWidth*sz*(0.75+0.25*end)*step(0.001,grow*end);
  float lean=(sin(Age*5+s*40)*0.10+sin(Age*9+f*30)*0.06)*h*Corner.y*Corner.y;
  R=right*(Corner.x*w+lean)+up*Corner.y*h;
}
else if(kind<1.5){                    // spark rising from the wall
  float a=Age-f*RaceTime-s*0.3;
  float t=frac(max(a,0)*(0.7+0.6*s)+s);
  float on=step(0,a)*(1-smoothstep(BurnTime,BurnTime+FadeTime,Age));
  float3 p=up*(30+t*Height*(1.0+0.7*sz))+right*(sin(t*7+s*60)*28+(s-0.5)*60);
  float r=7*sz*(1-t)*on;
  R=p+right*Corner.x*r+up*(Corner.y*2-1)*r*1.8;
}
else if(kind>2.5){                    // (kind 2, the crack, stays a plain strip)
float glow=HasWeapon*(Age<0?smoothstep(0,0.5,Charge):exp(-Age*5));
if(kind<3.5){                         // flame on the blade
  float3 p=lerp(Hilt,Tip,f);
  float h=(26+22*frac(s*7+Age*3.1))*sz*glow*(1+0.8*max(Charge,0)), w=15*sz*glow;
  R=p+right*(Corner.x*w+sin(Age*14+s*40)*5*Corner.y)+up*(Corner.y*h-6);
}
else{                                 // spark flying into the blade
  float t=frac(Charge*1.8+s);
  float ang=f*6.2832+t*2.5;
  float3 from=float3(cos(ang),sin(ang),0)*(150+130*s)+float3(0,0,20);
  float3 p=lerp(from,lerp(Hilt,Tip,0.65),t*t);
  float r=6*sz*sin(t*3.1416)*step(Age,0)*HasWeapon*saturate(Charge*4)*step(Charge,0.97);
  R=p+right*Corner.x*r+up*(Corner.y*2-1)*r*1.5;
}
}
return R;
"""
# Draws the fire. Returns colour and opacity.
PIX=r"""
struct FFireNoise{
  float h(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
  float n(float2 p){float2 i=floor(p),u=frac(p);u=u*u*(3-2*u);
    return lerp(lerp(h(i),h(i+float2(1,0)),u.x),lerp(h(i+float2(0,1)),h(i+float2(1,1)),u.x),u.y);}
  float fbm(float2 p){return n(p)*0.55+n(p*2.1+7.3)*0.3+n(p*4.3+3.1)*0.15;}
};
FFireNoise N;
float kind=Kind.x, s=Kind.y, f=Place.x;
float3 hot=lerp(Colour.rgb,float3(0.8,1,0.35),0.6);
if(kind<0.5||(kind>2.5&&kind<3.5)){   // flames: hard-edged, torn upward by scrolling noise
  float x=Corner.x, y=Corner.y;
  float n=N.fbm(float2(x*1.5+s*37,y*2.6-Age*(2.6+s)+s*91));
  float side=1-abs(x+(N.n(float2(y*3-Age*2.5,s*53))-0.5)*0.7*y);
  float v=side*(1.35-0.75*y)+(n-0.55)*1.25-y*y*0.55;
  v-=pow(saturate(1-y*4),2)*(0.25+1.3*x*x);     // round bottom, so cards behind each other do not show as steps
  float mask=smoothstep(0.10,0.16,v);
  float3 c=RimColour.rgb*1.5;
  c=lerp(c,Colour.rgb*0.55,smoothstep(0.24,0.32,v));
  c=lerp(c,Colour.rgb*1.5,smoothstep(0.55,0.63,v));
  c=lerp(c,hot*2.4,smoothstep(0.98,1.08,v));
  return float4(c,mask*0.94);
}
if(kind>1.5&&kind<2.5){               // crack in the floor
  float d=f*Length;
  float jag=(N.n(float2(d*0.045,3))-0.5)*0.55+(N.n(float2(d*0.13,9))-0.5)*0.25;
  float across=abs(Corner.x-jag*0.6);
  float reach=Age<0?pow(Charge,1.4):1.0;
  float open=Age<0?0.05+0.05*Charge:0.12+0.16*exp(-max(Age-f*RaceTime,0)*5);
  open*=saturate((reach-f)*8)*saturate(f*30+0.2);
  open*=0.7+0.6*N.n(float2(d*0.08,21));
  float lit=Age<0?0.45+0.55*Charge:1-smoothstep(BurnTime,BurnTime+FadeTime+0.6,Age);
  float gone=Age<0?1:1-smoothstep(BurnTime+FadeTime,BurnTime+FadeTime+1.0,Age);
  float core=1-smoothstep(open*0.45,open*0.6,across);
  float edge=1-smoothstep(open,open*1.15+0.001,across);
  float halo=saturate(1-across/(open*3.5+0.001)); halo*=halo*0.35*lit;
  float3 c=lerp(RimColour.rgb*1.8,Colour.rgb*1.2,edge)*lit;
  c=lerp(c,hot*2.6*lit,core);
  return float4(c,max(edge*0.95,halo)*gone*step(0.004,open));
}
// sparks: small diamonds
float q=abs(Corner.x)+abs(Corner.y*2-1);
return float4(lerp(Colour.rgb*3,hot*5,step(q,0.5)),step(q,1));
"""
if EAL.does_asset_exist(PATH): raise Exception("Delete Content/VFX/FireWall/M_FireWall.uasset first (emptying an existing material crashes Unreal)")
m=unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_FireWall","/Game/VFX/FireWall",unreal.Material,unreal.MaterialFactoryNew())
m.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode",unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("two_sided",True)
def ex(c,x,y): return MEL.create_material_expression(m,c,x,y)
S={"Age":0,"Charge":0,"RaceTime":.28,"BurnTime":2.5,"FadeTime":.5,"Height":300,"FlameWidth":55,"Length":1320,"HasWeapon":0}
V={"Colour":(0.08,1,0.12,1),"RimColour":(0.32,0.02,0.75,1),"BladeHilt":(0,0,0,0),"BladeTip":(0,0,100,0)}
nodes={}
for i,(k,v) in enumerate(S.items()):
    e=ex(unreal.MaterialExpressionScalarParameter,-900,i*90); e.set_editor_property("parameter_name",k); e.set_editor_property("default_value",float(v)); nodes[k]=(e,"")
for i,(k,v) in enumerate(V.items()):
    e=ex(unreal.MaterialExpressionVectorParameter,-900,850+i*200); e.set_editor_property("parameter_name",k); e.set_editor_property("default_value",unreal.LinearColor(*v)); nodes[k]=(e,"")
for i,k in enumerate(("Corner","Kind","Place")):
    e=ex(unreal.MaterialExpressionTextureCoordinate,-900,-300+i*90); e.set_editor_property("coordinate_index",i); nodes[k]=(e,"")
nodes["Hilt"]=nodes["BladeHilt"]; nodes["Tip"]=nodes["BladeTip"]
def custom(code,out,names,y):
    c=ex(unreal.MaterialExpressionCustom,-300,y); c.set_editor_property("code",code); c.set_editor_property("output_type",out)
    ins=[]
    for n in names:
        i=unreal.CustomInput(); i.set_editor_property("input_name",n); ins.append(i)
    c.set_editor_property("inputs",ins)
    for n in names:
        if not MEL.connect_material_expressions(nodes[n][0],nodes[n][1],c,n): L("connect failed "+n)
    return c
O=unreal.CustomMaterialOutputType
common=["Corner","Kind","Place","Age","Charge","RaceTime","BurnTime","FadeTime"]
w=custom(WPO,O.CMOT_FLOAT3,common+["Height","FlameWidth","HasWeapon","Hilt","Tip"],0)
p=custom(PIX,O.CMOT_FLOAT4,common+["Length","Colour","RimColour"],600)
def mask(r,g,b,a,y):
    e=ex(unreal.MaterialExpressionComponentMask,0,y)
    for n,v in zip("rgba",(r,g,b,a)): e.set_editor_property(n,v)
    MEL.connect_material_expressions(p,"",e,""); return e
MP=unreal.MaterialProperty
L((MEL.connect_material_property(mask(1,1,1,0,600),"",MP.MP_EMISSIVE_COLOR),MEL.connect_material_property(mask(0,0,0,1,750),"",MP.MP_OPACITY),MEL.connect_material_property(w,"",MP.MP_WORLD_POSITION_OFFSET)))
MEL.recompile_material(m); L(("saved",EAL.save_loaded_asset(m,False)))
