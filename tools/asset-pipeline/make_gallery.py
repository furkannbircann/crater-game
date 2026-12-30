"""Blender -b --factory-startup -P make_gallery.py -- <out> bake
MODEL selects a single mesh. Metres, front -Y, same coatings as the altar.
"""
import os
import sys

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from make_scene import Big, PAINTS, WARM, UP, around, bar, board, disc, fresh, glowing, hoop, lathe, machine, math, moved, standing

FRONT = (0, 0, -90)


def ring(p, x, y, z, r, w, depth, sides=40):
    t = depth / 2
    profile = [(-t, r-w), (-t, r), (t, r), (t, r-w), (-t, r-w)]
    p.grid(moved(lathe(profile, sides, 0.003), (x, y, z), FRONT), 0.45, ring=True)


def star(p, x, y, z, r):
    for i in range(4):
        a = i * math.pi / 4
        length = r if i % 2 == 0 else r * 0.62
        dx, dz = math.cos(a)*length, math.sin(a)*length
        bar(p, (x-dx,y,z-dz), (x+dx,y,z+dz), r*.14, r*.14, .003)
    disc(p, (x,y,z), r*.29, r*.23, FRONT, 12)


def gallery(p):
    iron, teal, orange, gold, warning, steel, light = p
    board(iron, 5.78, 1.32, .25, 0, 0, .15, .045)
    board(teal, 5.58, 1.18, .56, 0, 0, .52, .035)
    board(iron, 5.74, 1.35, .11, 0, 0, .835, .024)
    board(warning, 5.45, .045, .09, 0, -.67, .82)
    board(teal, 5.46, .14, 1.64, 0, .53, 1.69)
    board(iron, 5.85, 1.52, .14, 0, 0, 2.51, .026)
    board(orange, 6.03, 1.68, .22, 0, -.04, 2.66, .065, .55)
    board(gold, 5.56, .04, .04, 0, -.88, 2.65)
    for s in (-1,1):
        x = 2.76*s
        board(iron, .21, 1.2, 2.32, x, 0, 1.35, .045)
        board(orange, .17, .17, 2.18, x, -.60, 1.4, .03)
        for z in (.24,.86,2.29):
            board(iron, .29,.28,.21,x,-.57,z,.025)
            disc(steel,(x,-.72,z),.061,.045,FRONT,6)
        bar(iron,(x,-.5,1.93),(s*2.34,-.5,2.46),.10,.10)
        for z in (.17,2.81):
            board(iron,.52,1.36,.16,2.43*s,0,z,.025)
    for i in range(6):
        x = (i-2.5)*.88
        board(iron,.80,.09,1.38,x,.41,1.65,.04)
        ring(gold,x,.35,1.59,.354,.015,.02)
        disc(steel,(x,-.05,.93),.328,.09,UP)
        disc(gold,(x,-.05,.989),.296,.03,UP)
        disc(iron,(x,-.05,1.02),.27,.036,UP)
        hoop(light,.97,.312,.018,.02,sides=32,at=(x,-.05,0))
        disc(iron,(x,-.09,2.39),.22,.10,UP)
        disc(light,(x,-.09,2.33),.155,.035,UP)
        board(orange,.79,.07,.38,x,-.60,.52,.03,.45)
        for j in range(3):
            board(iron,.47,.04,.037,x,-.64,.44+j*.075)
        for s in (-1,1):
            disc(steel,(x+s*.33,-.65,.52),.032,.025,FRONT,6)
    # A jeweller's loupe propped on the roof.
    board(iron,2.32,.7,.13,0,0,2.82,.025)
    bar(iron,(.04,0,3.34),(1.18,0,2.87),.21,.22,.045)
    bar(orange,(.32,0,3.22),(1.13,0,2.89),.24,.26,.035)
    ring(iron,-.42,0,3.60,.77,.146,.28,64)
    ring(gold,-.42,-.142,3.60,.735,.08,.046,64)
    ring(light,-.42,0,3.60,.627,.028,.105,64)
    star(gold,-.42,0,3.60,.609)
    disc(light,(-.42,-.095,3.6),.12,.06,FRONT)
    for i in range(16):
        a = i*math.pi/8
        disc(steel,(-.42+.695*math.cos(a),-.17,3.60+.695*math.sin(a)),.024,.028,FRONT,6)


def relic(kind, parts):
    iron, gold, copper, light = parts
    disc(iron,(0,0,.035),.205,.068,UP,sides=8)
    disc(gold,(0,0,.082),.185,.03,UP,sides=8)
    if kind == 'Watcher':
        board(copper,.26,.19,.245,0,0,.22,.04)
        board(gold,.405,.30,.28,0,0,.47,.065)
        board(iron,.35,.09,.16,0,-.13,.47,.04)
        for s in (-1,1):
            disc(light,(s*.083,-.18,.47),.043,.024,FRONT)
            disc(copper,(s*.20,0,.47),.081,.045,(0,0,0))
            bar(gold,(s*.17,0,.30),(s*.24,-.03,.14),.083,.095,.016)
        disc(iron,(0,0,.63),.11,.05,UP)
        star(light,0,0,.72,.078)
    elif kind == 'Orrery':
        disc(copper,(0,0,.15),.09,.12,UP)
        ring(gold,0,0,.445,.29,.038,.058)
        ring(copper,0,0,.445,.205,.025,.04)
        bar(iron,(-.18,0,.25),(.18,0,.64),.035,.035)
        star(light,0,-.03,.445,.134)
        for x,z in ((-.188,.522),(.231,.302)):
            disc(gold,(x,-.025,z),.059,.084,FRONT)
    elif kind == 'Urn':
        profile = [(0.09,.10),(.15,.11),(.26,.206),(.39,.215),(.49,.116),(.57,.096),(.59,.14),(.63,.14),(.63,.103),(.58,.078),(.52,.001)]
        copper.grid(standing(profile,(0,0,0),36,.008),.4,ring=True)
        for z,r in ((.14,.115),(.36,.219),(.40,.211),(.60,.145)):
            hoop(gold,z,r,.022,.024,sides=32)
        for s in (-1,1):
            ring(gold,s*.18,0,.45,.116,.028,.044)
        star(light,0,-.205,.30,.081)
    elif kind == 'SunDial':
        disc(iron,(0,0,.16),.114,.14,UP)
        disc(copper,(0,0,.43),.26,.094,FRONT)
        ring(gold,0,-.056,.43,.255,.039,.045)
        for i in range(12):
            a=i*math.pi/6
            dx,dz=math.sin(a),math.cos(a)
            bar(gold,(dx*.17,-.06,.43+dz*.17),(dx*.205,-.06,.43+dz*.205),.019,.019,.002)
        bar(light,(-.085,-.087,.29),(.095,-.087,.59),.029,.03,.003)
        disc(gold,(0,-.10,.43),.041,.04,FRONT)
    elif kind == 'Scarab':
        disc(copper,(0,0,.19),.089,.19,UP)
        disc(iron,(0,0,.39),.144,.158,FRONT)
        disc(gold,(0,0,.55),.093,.105,FRONT)
        for s in (-1,1):
            for i in range(4):
                bar(gold if i%2==0 else copper,(s*.093,0,.32+i*.05),(s*(.215+.036*i),0,.26+i*.121),.076,.055,.012)
            disc(light,(s*.036,-.055,.56),.019,.026,FRONT,12)
        star(light,0,-.09,.385,.091)
    else:
        for z in (.115,.596):
            disc(gold,(0,0,z),.211,.052,UP,sides=12)
        for _,c,s in around(4,math.pi/4):
            disc(copper,(.176*c,.176*s,.356),.021,.456,UP,sides=12)
        for sign in (-1,1):
            profile=[(.356+sign*t,r) for t,r in ((.018,.024),(.13,.128),(.214,.143))]
            iron.grid(standing(sorted(profile),(0,0,0),28,.005),.36,ring=True)
            hoop(gold,.344+sign*.155,.138,.018,.023,sides=32)
        disc(light,(0,0,.356),.041,.106,UP)


for name in ('Gallery','Watcher','Orrery','Urn','SunDial','Scarab','Hourglass'):
    if os.getenv('MODEL',name) != name:
        continue
    fresh()
    big = name == 'Gallery'
    Big.small = 1/6 if big else 1
    keys = ['iron','teal','orange','gold','warning','steel'] if big else ['iron','gold','copper']
    paints = [PAINTS[k]() for k in keys]
    parts = [Big(k,paint.m) for k,paint in zip(keys,paints)]
    lamp = Big('Lamp',glowing('M_'+name+'Light',WARM,4))
    if big:
        gallery(parts+[lamp])
    else:
        relic(name,parts+[lamp])
    view = ((1.5,-9,3.0),(0,0,2.08)) if big else ((.48,-1.45,.56),(0,0,.37))
    machine(name,[p.build() for p in parts],[lamp.build()],paints,[(name,*view,47)],(WARM,10,(1,-2,3)),2048 if big else 512)
