import sys,os; sys.path.insert(0,os.path.dirname(__file__)); from floatlib import *
d0=read(unreal.load_asset(P+"Idle/Idle_Mage"),0)
for n,s,rate,move,mont in(("Float_Cast4_Mage","storm_magemage_soell_cast_4",2.5,0,"Attack"),("Float_Cast7_Mage","storm_magemage_soell_cast_7",2.5,0,"Attack2"),("Float_Cast3_Mage","storm_magemage_soell_cast_3",3.,0,"Q"),("Float_Blink_Mage_60fps","Blink/Blink_Mage",2.5,1,"E")):
    src=unreal.load_asset(P+s); a,T=clip60(n,src.get_play_length()); ps=[castpose(read(src,t),d0,t/rate,move) for t in T]; write(a,ps,ORDER); save(a)
    m=dup("AM_Mage_%s_Float%s"%(mont,"_60fps" if move else ""),unreal.load_asset(P+"AM_Mage_"+mont))
    tr=m.get_editor_property("slot_anim_tracks"); 
    txt=tr[0].export_text().replace(src.get_path_name(),a.get_path_name()); t0=unreal.SlotAnimationTrack(); t0.import_text(txt); m.set_editor_property("slot_anim_tracks",[t0]); save(m)
    L((mont,m.get_play_length(),m.get_editor_property("rate_scale"),m.get_editor_property("slot_anim_tracks")[0].export_text()))
m=dup("AM_Mage_W_Slam",unreal.load_asset(P+"AM_Mage_R")); m.set_editor_property("rate_scale",3.0); m.set_editor_property("blend_out_trigger_time",0.2); save(m)
