import sys,os; sys.path.insert(0,os.path.dirname(__file__)); from floatlib import *
src=unreal.load_asset(P+"Idle/Idle_Mage")
for n,m in(("Float_Idle_Mage_60fps",False),("Float_Move_Mage_60fps",True)):
    a,T=clip60(n,src.get_play_length())
    D=[read(src,t) for t in T]; D[-1]=D[0]
    write(a,[floatpose(d,t,m,LIFT) for d,t in zip(D,T)],ORDER); save(a); L((n,a.get_play_length(),unreal.AnimationLibrary.get_num_frames(a)))
