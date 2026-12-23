"""Models the drill of the third to the sixth tool, and the bit that turns in it.

blender -b --factory-startup -P make_drill.py -- <out dir> [look | bake]

Metres. X runs from the hand to the tip and Z is up; the player sees it from behind, above and the left, which is +Y.
The bit is a model of its own: it turns about X, and starts where the drill's nose ends.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

MODE = arguments()[1]
POSE = (56, 27, -27), 11, -14
NOSE = 0.28


def shell(material):
    part = Part("Shell", material)
    part.grid(loft([(-0.132, 0.046, 0.052, 0, 3.0), (-0.120, 0.059, 0.066, 0, 3.6), (0.0, 0.063, 0.071, 0, 4.2), (0.099, 0.063, 0.071, 0, 4.2), (0.104, 0.054, 0.062, 0, 4.0)], 96), ring=True)
    part.solid(block((0.120, 0.030, 0.010), 0.004, 3), (0.030, 0, 0.0725))  # the ridge on its back
    return part.build()


def dark(material):
    """Everything of rubber and plastic."""
    part = Part("Dark", material)
    part.grid(loft([(-0.158, 0.0005, 0.0005, 0, 2.6), (-0.158, 0.034, 0.040, 0, 2.8), (-0.150, 0.044, 0.050, 0, 3.0), (-0.130, 0.050, 0.056, 0, 3.2), (-0.126, 0.044, 0.050, 0, 3.2)], 72), 0.2, ring=True)
    for n in range(5):  # cooling slats at the back
        part.solid(block((0.006, 0.052, 0.0045), 0.0015), (-0.159, 0, -0.022 + n * 0.011), (0, 24, 0))
    # a bumper between the motor and the gears
    rows = [(0.098, 0.058, 0.066, 0, 4.0), (0.100, 0.0685, 0.0765, 0, 4.0)]
    for n in range(3):
        a = 0.1035 + n * 0.0085
        rows += [(a, 0.0685, 0.0765, 0, 4.0), (a + 0.0015, 0.0660, 0.0740, 0, 4.0), (a + 0.0040, 0.0660, 0.0740, 0, 4.0), (a + 0.0055, 0.0685, 0.0765, 0, 4.0)]
    part.grid(loft(rows + [(0.130, 0.0685, 0.0765, 0, 4.0), (0.132, 0.046, 0.052, 0, 3.8)], 72, 0.0007), 0.1, ring=True)
    back_handle(part)
    # the handle for the other hand
    grip = [(0.086, 0.0001), (0.086, 0.0250), (0.092, 0.0260), (0.094, 0.0175)]
    for n in range(9):
        a = 0.098 + n * 0.0115
        grip += [(a, 0.0178), (a + 0.0015, 0.0162), (a + 0.0035, 0.0162), (a + 0.0050, 0.0178)]
    part.grid(moved(lathe(grip + [(0.204, 0.0178), (0.206, 0.0215), (0.214, 0.0215), (0.218, 0.0160), (0.219, 0.0001)], 36, 0.0006), (0.205, 0, 0), (0, -SIDE_UP, 90)), 0.8, ring=True)
    for side in (-1, 1):  # vents
        part.solid(block((0.096, 0.006, 0.070), 0.0025), (-0.050, side * 0.0625, 0))
        for n in range(7):
            part.solid(block((0.0035, 0.0090, 0.056), 0.0012), (-0.086 + n * 0.012, side * 0.0665, 0), (0, 0, side * 28))
    part.solid(block((0.088, 0.044, 0.012), 0.004, 3), (0.028, 0, 0.0815))  # under the gauge
    hose = smooth_path([(-0.120, -0.040, 0.040), (-0.105, -0.066, 0.064), (-0.040, -0.074, 0.076), (0.060, -0.074, 0.080), (0.140, -0.066, 0.070), (0.172, -0.046, 0.046)], 110, 40)
    turns = 0.0075 + 0.0007 * np.sin(np.arange(110) * 2.1)
    part.grid(sweep(hose, np.array([squared(t, t, 2.0, 16) for t in turns]), (0, 0, 1)), 0.1, ring=True)
    return part.build()


SIDE_UP = 22


def gears(material):
    part = Part("Gears", material)
    part.grid(loft([(0.128, 0.054, 0.060, 0, 3.6), (0.150, 0.057, 0.062, 0, 3.2), (0.166, 0.055, 0.058, 0, 2.6), (0.170, 0.066, 0.067, 0, 2.2), (0.184, 0.066, 0.067, 0, 2.1), (0.187, 0.056, 0.056, 0, 2.0), (0.222, 0.050, 0.050, 0, 2.0), (0.234, 0.043, 0.043, 0, 2.0)], 72), ring=True)
    for n in range(8):  # ribs that stiffen the neck
        a = n * 45 + 22.5
        part.solid(block((0.046, 0.0055, 0.016), 0.0018), (0.207, -0.052 * math.sin(math.radians(a)), 0.052 * math.cos(math.radians(a))), (a, 0, 0))
    for n in range(6):  # lugs for the long screws
        a = math.radians(n * 60 + 30)
        part.grid(moved(lathe([(0.134, 0.0001), (0.134, 0.0085), (0.169, 0.0085)], 20), (0, -0.0615 * math.sin(a), 0.0630 * math.cos(a))), ring=True)
    return part.build()


def bright(material):
    """Turned steel: the nose, the clamp of the side handle, plates and screws."""
    part = Part("Bright", material)
    part.grid(lathe([(0.228, 0.040), (0.230, 0.0500), (0.236, 0.0515), (0.240, 0.0475), (0.246, 0.0475), (0.250, 0.0515), (0.262, 0.0515), (0.266, 0.0440), (0.276, 0.0420), (0.276, 0.0001)], 56), 0.2, ring=True)
    part.grid(lathe([(0.194, 0.050), (0.194, 0.0605), (0.217, 0.0605), (0.217, 0.050)], 56), 0.2, ring=True)
    part.grid(moved(lathe([(0.056, 0.0155), (0.072, 0.0155), (0.072, 0.0095), (0.088, 0.0095)], 6, 0.0007), (0.205, 0, 0), (0, -SIDE_UP, 90)), 0.2, ring=True)
    for side in (-1, 1):
        for x, z in ((-0.104, 0.043), (-0.104, -0.043), (0.012, 0.045), (0.012, -0.045), (0.090, 0.045), (0.090, -0.045)):
            part.grid(moved(screw(0.0046), (x, side * (0.0590 if x > 0 else 0.0565), z), (0, 0, side * 90)), 0.4, ring=True)
    for n in range(6):
        a = math.radians(n * 60 + 30)
        part.grid(moved(screw(0.0056), (0.132, -0.0615 * math.sin(a), 0.0630 * math.cos(a)), (0, 180, 0)), 0.4, ring=True)
    for at, turn in (((-0.121, -0.041, 0.041), (0, -40, -50)), ((0.171, -0.047, 0.047), (0, 45, 50))):  # where the hose goes in
        part.grid(moved(lathe([(-0.010, 0.0001), (-0.010, 0.0118), (0.006, 0.0118), (0.008, 0.0095), (0.014, 0.0095), (0.014, 0.0001)], 6, 0.0007), at, turn), 0.3, ring=True)
    for x in (-0.010, 0.066):
        part.grid(moved(screw(0.0032), (x, 0, 0.0865), (0, -90, 0)), 0.4, ring=True)
    return part.build()


def gauge(material):
    """The lights on its back, and the trigger's."""
    part = Part("Gauge", material)
    for n in range(4):
        part.solid(block((0.0095, 0.026, 0.0030), 0.0010), (0.0065 + n * 0.0145, 0, 0.0880))
    return part.build()


# ---------------------------------------------------------------- the bit
TURNS, LONG = 1.75, 0.290


def flutes():
    """How far the cone and the edge of its two blades stand out, from the chuck to the tip."""
    u = np.concatenate([np.linspace(0, 0.06, 7), np.linspace(0.075, 0.94, 118), np.linspace(0.95, 1, 5)])
    core = 0.033 * (1 - u) ** 0.85 + 0.0065
    edge = np.maximum((0.0765 * (1 - u) ** 0.80 + 0.0100) * step(-0.02, 0.055, u), core)
    return u, core, edge


def auger(material):
    part = Part("Auger", material)
    six = lambda a, x: 1 - 0.09 * (np.cos(6 * a) > 0.55) * (0.004 < x < 0.030)
    part.grid(lathe([(-0.006, 0.0001), (-0.006, 0.0370), (0.000, 0.0430), (0.003, 0.0430), (0.006, 0.0430), (0.028, 0.0430), (0.032, 0.0430), (0.036, 0.0405), (0.046, 0.0400), (0.050, 0.0300)], 72, shape=six), 0.3, ring=True)
    u, core, edge = flutes()
    # columns follow the blades round, so that their edges stay sharp
    share = np.array([0, 0.02, 0.045, 0.06, 0.075, 0.13, 0.19, 0.245, 0.26, 0.275, 0.31, 0.38, 0.47, 0.58, 0.70, 0.82, 0.92])
    out_by = np.array([0, 0.10, 0.62, 0.94, 1.0, 1.0, 1.0, 1.0, 0.94, 0.62, 0.30, 0.13, 0.05, 0.0, 0.0, 0.0, 0.0])
    angle = np.concatenate([share, share + 1]) * math.pi
    out_by = np.concatenate([out_by, out_by])
    a = angle[None] + (u * TURNS * 2 * math.pi)[:, None]
    r = core[:, None] + (edge - core)[:, None] * out_by[None]
    p = np.stack([np.repeat((0.040 + u * LONG)[:, None], len(angle), 1), r * np.sin(a), r * np.cos(a)], -1)
    p = np.concatenate([p[:1] * [1, 0.5, 0.5], p])  # closed behind the first turn
    u = np.concatenate([u[:1], u])
    worn = np.clip(out_by[None] * (0.35 + 0.6 * u[:, None]) + 0.4 * u[:, None], 0, 1)
    part.grid(p, worn, ring=True)
    return part.build()


def teeth(material):
    part = Part("Teeth", material)
    u, _, edge = flutes()
    for blade in range(2):
        for n in range(9):
            at = 0.085 + n * 0.098
            r, a = float(np.interp(at, u, edge)), blade * math.pi + 0.16 * math.pi + at * TURNS * 2 * math.pi
            k = 1.0 - 0.45 * at
            base = np.array([[-0.0085, -0.0065], [0.0085, -0.0065], [0.0085, 0.0065], [-0.0085, 0.0065]]) * k
            low = np.array([[x, y, -0.006] for x, y in base])
            top = np.array([[x * 0.75, y * 0.75, 0.0035 * k] for x, y in base])
            points = np.concatenate([low, top, [[0.0025 * k, -0.0035 * k, 0.0125 * k]]])
            faces = [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7), (4, 5, 8), (5, 6, 8), (6, 7, 8), (7, 4, 8), (3, 2, 1, 0)]
            part.solid((points, faces), (0.040 + at * LONG, r * math.sin(a), r * math.cos(a)), (-math.degrees(a), 0, 0))
    tip = lathe([(0.318, 0.0001), (0.318, 0.0125), (0.330, 0.0135), (0.362, 0.0001)], 5, 0.0)
    part.grid(tip, ring=True)
    return part.build(flat=True)


bpy.ops.wm.read_factory_settings(use_empty=True)
light_up()
grip, cast, turned_steel, hard = rubber("Rubber"), metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True), metal("Turned"), metal("Tool steel", (0.30, 0.29, 0.285), (0.24, 0.50), soil=0.34)
SHELLS = {"Drill": painted("Orange coat", (0.78, 0.200, 0.020), (0.030, 0.099), (-0.112, 0.029)), "DeepDrill": painted("Purple coat", (0.115, 0.042, 0.185), (0.030, 0.099), (-0.112, 0.029))}
lamp, points = glowing("M_DrillLamp", (1.0, 0.55, 0.12), 3.0), glowing("M_DrillTeeth", (0.60, 0.63, 0.68), 0.0)
bit, bit_teeth = auger(hard.m), teeth(points)
for o in (bit, bit_teeth):
    o.location.x = NOSE
for name, coat in SHELLS.items():
    parts, lights = [shell(coat.m), dark(grip.m), gears(cast.m), bright(turned_steel.m)], gauge(lamp)
    if MODE == "look":
        bpy.context.view_layer.update()
        print("TRIS", {o.name: sum(len(f.vertices) - 2 for f in o.data.polygons) for o in parts + [bit, bit_teeth]})
        picture(name + "_side", (-0.16, 0.72, 0.36), (0.16, 0, 0.0), 42, (960, 540))
        if name == "Drill":
            picture(name + "_back", (-0.62, 0.30, 0.34), (0.05, 0.02, 0.0), 50, (960, 540))
            picture(name + "_bit", (0.70, 0.42, 0.20), (0.42, 0, 0.0), 50, (960, 540))
        held(name + "_view", parts + [lights, bit, bit_teeth], *POSE)
    else:
        whole = join(parts, name, True)
        print("TRIS", name, sum(len(f.vertices) - 2 for f in whole.data.polygons))
        lamp.name = f"M_{name}Lamp"
        ready = bake(whole, (coat, grip, cast, turned_steel), name, plain=[lights])
        bpy.data.objects.remove(ready)
        parts = [whole]
    for o in parts + [lights]:
        o.hide_render = True
        o.hide_set(True)
if MODE == "bake":
    for o in (bit, bit_teeth):
        o.location.x = 0
    bpy.context.view_layer.update()
    ready = bake(join([bit], "DrillBit"), (hard,), "DrillBit", 1024, [bit_teeth])
    print("TRIS DrillBit", sum(len(f.vertices) - 2 for f in ready.data.polygons))
    bpy.data.objects.remove(ready)
    for image in list(bpy.data.images):
        bpy.data.images.remove(image)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out(), "drill.blend"), compress=True)
