# The Assassin's animation clips, described by numbers. Used by bake.py (makes the assets).
# Space: x = her left, y = forward, z = up. "keys" retimes a Meshy clip: (second in our clip, second in the source).
# "blade" aims the katana: (second, direction it points, how firmly 0..1; 0 = the wrist as the source clip has it).
# "arm" holds the sword arm still: (upper arm direction, forearm direction, how firmly).
# Pick blade directions the forearm can reach: animlib.py never bends the wrist past BEND or rolls it past ROLL, or the sword looks loose in the hand.
READY=(-.1,.9,.35)         # standing: blade forward and slightly up
ARM=((-.35,-.50,-.80),(-.40,-.62,-.68),.94); TRAIL=(-.68,-.62,-.38)   # running and dashing: arm low and back, blade trailing
SM="crimson_sentinel"; N=(0,1,0)
CLIPS={
 # loops
 "Idle_Assassin":  dict(src=SM+"Alert", loop=True, blade=[(0,READY,.7)]),
 "Run_Assassin":   dict(src="Run/Run_Forward_Assassin", loop=True, arm=ARM, blade=[(0,TRAIL,1)]),
 # basic attacks, taking turns. The hit is at 0.4 of the clip (Melee Hit Point): 0.34 s
 "Attack_Spin":    dict(src=SM+"Axe_Spin_Attack", keys=[(0,.28),(.20,.78),(.34,.99),(.43,1.14),(.60,1.45),(.85,2.45)],
                        blade=[(0,N,0),(.24,N,0),(.34,(.1,1,-.2),.6),(.44,N,0)]),
 "Attack_Slash":   dict(src=SM+"Charged_Slash", keys=[(0,.42),(.22,.98),(.34,1.20),(.43,1.36),(.60,1.60),(.85,2.15)],
                        blade=[(0,N,0)]),
 # Q: the dash itself, then (own montage, starts on arrival) the chop. Hit at 0.08 s
 "Q_Dash":         dict(src="Dash/Dash_Forward_Assassin", keys=[(0,.09),(.08,.20),(.40,.42)], arm=ARM, blade=[(0,TRAIL,1)]),
 "Q_Strike":       dict(src=SM+"Charged_Ground_Slam", keys=[(0,1.42),(.08,1.68),(.18,1.80),(.28,1.95),(.60,3.0)],
                        blade=[(0,(.2,.4,.9),.5),(.05,(.3,.8,.5),.4),(.08,(.1,1,-.1),.7),(.14,(.3,.8,-.4),.8),(.28,(.4,.8,-.35),.7),(.50,N,0)]),
 # W: rising slash into the backflip. Hit at 0.18 s, lands at about 0.55 s
 "W_Flip":         dict(src=SM+"Backflip_inplace", keys=[(0,.18),(.10,.37),(.18,.49),(.26,.60),(.52,1.24),(.64,1.42),(.90,2.12)],
                        blade=[(0,N,0),(.12,N,0),(.18,(.1,1,.1),.7),(.26,N,0)]),
 # E: slams a smoke bomb down with the sword hand, blade kept flat above the ground. Bomb lands at 0.20 s
 "E_Smoke":        dict(src=SM+"Charged_Ground_Slam", keys=[(0,1.15),(.10,1.48),(.20,1.74),(.30,1.90),(.60,3.0)],
                        blade=[(0,N,0),(.10,N,0),(.20,(.65,.75,-.05),.9),(.34,(.65,.75,-.05),.9),(.50,N,0)]),
 # R: charge with the blade up, strike it into the ground at 0.8 s (Hellrend's Delay)
 "../Hellrend/Hellrend_Assassin": dict(src=SM+"Charged_Ground_Slam", keys=[(0,.1),(.22,.85),(.62,1.33),(.72,1.55),(.80,1.78),(1.20,2.0),(1.35,2.3),(1.70,3.0)],
                        blade=[(0,N,0),(.22,(-.1,.3,1),.6),(.66,(-.1,.3,1),.5),(.73,(.3,.8,.5),.2),(.80,(.2,.7,-.7),.9),(1.25,(.2,.7,-.7),.9),(1.50,N,0)]),
}
