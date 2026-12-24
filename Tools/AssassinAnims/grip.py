# Puts the katana in the Assassin's palm: turned across the hand by LEAN degrees (animlib.py aims the clips with the same angle) and moved
# from the wrist into the fingers. Run with the editor CLOSED.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from animlib import *
TOWARD_FINGERS=.075; INTO_PALM=.025      # metres
OLD=((-.2352,-.063,-.266),(-90,0,0))     # how it sat before, along the hand's -Z through the wrist
q=between((0,0,-1),AXIS,1); r=unreal.Rotator(); r.pitch,r.yaw,r.roll=OLD[1]
loc=rot(q,OLD[0]); loc=unreal.Vector(loc[0]+INTO_PALM,loc[1]-TOWARD_FINGERS,loc[2])
bp=unreal.load_asset(P+"BP_Assassin")
k=unreal.find_object(None,bp.generated_class().get_path_name()+":Katana_GEN_VARIABLE")
k.set_editor_property("relative_location",loc); k.set_editor_property("relative_rotation",unreal.Quat(*qm(q,T(r.quaternion()))).rotator())
unreal.BlueprintEditorLibrary.compile_blueprint(bp); L(("grip",str(loc),str(k.relative_rotation),unreal.EditorAssetLibrary.save_loaded_asset(bp,False)))
