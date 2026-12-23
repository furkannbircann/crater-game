"""Models the beam cutter of the last four tools, and the ring of coils that turns round its barrel.

blender -b --factory-startup -P make_cutter.py -- <out dir> [look | bake]

Metres. X runs from the hand to the tip and Z is up; the player sees it from behind, above and the left, which is +Y.
The ring is a model of its own, round X: a better cutter has more of them.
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
RINGS = [(0.260 + n * 0.065, 1 - n * 0.106) for n in range(4)]  # where the game puts them, and how big


def shell(material):
    part = Part("Shell", material)
    part.grid(loft([(-0.142, 0.036, 0.040, 0.0, 3.2), (-0.132, 0.047, 0.051, 0.0, 3.8), (-0.03, 0.052, 0.056, 0, 4.6), (0.125, 0.052, 0.056, 0, 4.6), (0.168, 0.045, 0.048, 0, 4.0), (0.176, 0.034, 0.036, 0, 3.4)], 96), ring=True)
    for side in (-1, 1):  # armour on its flanks
        part.solid(block((0.128, 0.010, 0.046), 0.0042, 3), (0.030, side * 0.0530, 0.014))
        part.solid(block((0.066, 0.010, 0.026), 0.0042, 3), (0.066, side * 0.0530, -0.030))
    part.solid(block((0.120, 0.044, 0.014), 0.0050, 3), (0.075, 0, 0.0580))
    return part.build()


def accent(material):
    part = Part("Accent", material)
    part.solid(block((0.086, 0.017, 0.006), 0.0022), (0.078, 0, 0.0665))
    part.grid(lathe([(0.176, 0.034), (0.176, 0.0445), (0.196, 0.0445), (0.196, 0.030)], 56, 0.0012), ring=True)
    return part.build()


def dark(material):
    part = Part("Dark", material)
    part.grid(loft([(-0.166, 0.0005, 0.0005, 0, 2.6), (-0.166, 0.026, 0.030, 0, 2.8), (-0.158, 0.035, 0.039, 0, 3.0), (-0.140, 0.039, 0.043, 0, 3.2), (-0.134, 0.033, 0.037, 0, 3.2)], 72), 0.2, ring=True)
    back_handle(part)
    grip = [(0.050, 0.0150), (0.058, 0.0215), (0.064, 0.0180)]
    for n in range(8):
        a = 0.068 + n * 0.0105
        grip += [(a, 0.0185), (a + 0.0015, 0.0168), (a + 0.0035, 0.0168), (a + 0.0050, 0.0185)]
    part.grid(moved(lathe(grip + [(0.156, 0.0185), (0.160, 0.0215), (0.170, 0.0215), (0.174, 0.0001)], 36, 0.0006), (0.120, 0, 0), (0, 78, 0)), 0.8, ring=True)
    for side in (-1, 1):
        part.solid(block((0.050, 0.006, 0.050), 0.0025), (-0.082, side * 0.0500, -0.002))
        for n in range(4):
            part.solid(block((0.0035, 0.0085, 0.040), 0.0012), (-0.099 + n * 0.0115, side * 0.0535, -0.002), (0, 0, side * 28))
        hose = smooth_path([(-0.110, side * 0.046, -0.034), (-0.070, side * 0.064, -0.050), (0.040, side * 0.068, -0.054), (0.130, side * 0.062, -0.046), (0.185, side * 0.040, -0.028)], 100, 40)
        turns = 0.0065 + 0.0006 * np.sin(np.arange(100) * 2.1)
        part.grid(sweep(hose, np.array([squared(t, t, 2.0, 16) for t in turns]), (0, 0, 1)), 0.1, ring=True)
    part.solid(block((0.126, 0.040, 0.012), 0.004, 3), (-0.078, 0, 0.0540))  # the bed of the cell
    return part.build()


def barrel(material):
    part = Part("Barrel", material)
    fins = [(0.190, 0.0300), (0.206, 0.0300)]
    for n in range(26):
        a, r = 0.2085 + n * 0.0098, 0.0350 - n * 0.00042
        fins += [(a, r), (a + 0.0046, r), (a + 0.0052, r - 0.0065), (a + 0.0092, r - 0.0065)]
    part.grid(lathe(fins + [(0.466, 0.0245)], 44, 0.0006, light=True), 0.1, ring=True)
    part.grid(lathe([(0.464, 0.0240), (0.466, 0.0380), (0.474, 0.0430), (0.492, 0.0430), (0.496, 0.0385), (0.500, 0.0385), (0.504, 0.0430), (0.512, 0.0430), (0.520, 0.0340), (0.520, 0.0250), (0.505, 0.0220)], 56, 0.0009), 0.4, ring=True)
    return part.build()


def bright(material):
    part = Part("Bright", material)
    for n in range(3):  # claws round the lens
        a = n * 120 + 60
        s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
        part.solid(block((0.052, 0.0110, 0.0095), 0.0022), (0.530, -0.0330 * s, 0.0330 * c), (a, 0, 0), 0.5)
        part.solid(block((0.026, 0.0085, 0.0070), 0.0018), (0.560, -0.0275 * s, 0.0275 * c), tuple(np.degrees(np.array(turn_in(a)))), 0.8)
    for x in (-0.134, -0.028):  # what holds the energy cell
        part.grid(moved(lathe([(-0.008, 0.0001), (-0.008, 0.0195), (-0.005, 0.0215), (0.005, 0.0215), (0.008, 0.0195), (0.008, 0.0001)], 40), (x, 0, 0.0770)), 0.4, ring=True)
        part.solid(block((0.012, 0.030, 0.022), 0.002), (x, 0, 0.0640))
    for n in range(4):
        a = math.radians(45 + 90 * n)
        part.grid(moved(lathe([(-0.052, 0.0017), (0.052, 0.0017)], 10), (-0.081, 0.0183 * math.sin(a), 0.0770 + 0.0183 * math.cos(a))), 0.5, ring=True)
    for side in (-1, 1):
        for x, z in ((-0.024, 0.029), (-0.024, -0.001), (0.084, 0.029), (0.084, -0.001), (0.041, -0.036), (0.091, -0.036)):
            part.grid(moved(screw(0.0034), (x, side * 0.0575, z), (0, 0, side * 90)), 0.4, ring=True)
        part.grid(moved(lathe([(-0.010, 0.0001), (-0.010, 0.0105), (0.005, 0.0105), (0.007, 0.0085), (0.013, 0.0085), (0.013, 0.0001)], 6, 0.0007), (-0.108, side * 0.047, -0.035), (0, 25, side * 25)), 0.3, ring=True)
    return part.build()


def turn_in(a):
    """The turn of a claw's end, which leans in towards the beam."""
    from mathutils import Matrix
    return (Matrix.Rotation(math.radians(a), 3, "X") @ Matrix.Rotation(math.radians(20), 3, "Y")).to_euler("XYZ")


def lights(material):
    part = Part("Lights", material)
    part.grid(moved(lathe([(-0.047, 0.0001), (-0.047, 0.0125), (0.047, 0.0125), (0.047, 0.0001)], 32), (-0.081, 0, 0.0770)), ring=True)
    part.grid(lathe([(0.506, 0.0215), (0.520, 0.0195), (0.532, 0.0130), (0.537, 0.0001)], 40, 0.0020), ring=True)
    for side in (-1, 1):
        part.solid(block((0.062, 0.004, 0.0060), 0.0014), (-0.004, side * 0.0530, -0.0185))
        part.solid(block((0.050, 0.004, 0.0045), 0.0012), (0.030, side * 0.0580, 0.0140))
    return part.build()


# ---------------------------------------------------------------- the ring
def ring_steel(material):
    part = Part("Ring", material)
    part.grid(lathe([(-0.0095, 0.034), (-0.0095, 0.0470), (0.0095, 0.0470), (0.0095, 0.034), (-0.0095, 0.034)], 56), 0.2, ring=True)
    part.grid(lathe([(-0.0100, 0.0660), (-0.0100, 0.0790), (-0.0060, 0.0830), (0.0060, 0.0830), (0.0100, 0.0790), (0.0100, 0.0660), (-0.0100, 0.0660)], 72), 0.3, ring=True)
    for n in range(4):
        a = n * 90 + 45
        s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
        part.solid(block((0.0110, 0.0100, 0.0260), 0.0015), (0, -0.0565 * s, 0.0565 * c), (a, 0, 0), 0.2)
        part.solid(block((0.0225, 0.0230, 0.0070), 0.0020), (0, -0.0835 * s, 0.0835 * c), (a, 0, 0), 0.4)
    return part.build()


def ring_coils(material):
    part = Part("Coils", material)
    for n in range(4):
        for k in range(9):
            a = n * 90 + (k - 4) * 5.4
            s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
            part.solid(block((0.0250, 0.0064, 0.0220), 0.0030, 3), (0, -0.0745 * s, 0.0745 * c), (a, 0, 0), 0.2)
    return part.build()


def ring_lights(material):
    part = Part("Ring lights", material)
    for n in range(4):
        a = n * 90 + 45
        s, c = math.sin(math.radians(a)), math.cos(math.radians(a))
        part.solid(block((0.0130, 0.0150, 0.0040), 0.0012), (0, -0.0870 * s, 0.0870 * c), (a, 0, 0))
    return part.build()


bpy.ops.wm.read_factory_settings(use_empty=True)
light_up()
grip, orange = rubber("Rubber"), painted("Orange coat", (0.78, 0.200, 0.020))
tube, steel_ = metal("Barrel", (0.10, 0.097, 0.10), (0.28, 0.50)), metal("Turned")
ring_metal, copper = metal("Ring steel", (0.27, 0.26, 0.26), (0.26, 0.48)), metal("Copper", (0.62, 0.255, 0.115), (0.24, 0.42), soil=0.10)
SHELLS = {"Cutter": painted("White coat", (0.66, 0.63, 0.66), (0.126, 0.172), (-0.112, -0.034), soil=0.26), "DeepCutter": painted("Night coat", (0.050, 0.036, 0.085), (0.126, 0.172), (-0.112, -0.034), soil=0.20)}
glows = {"Cutter": glowing("M_CutterLight", (1.0, 0.10, 0.06), 3.0), "DeepCutter": glowing("M_DeepCutterLight", (0.45, 0.24, 1.0), 3.0)}
ring = [ring_steel(ring_metal.m), ring_coils(copper.m), ring_lights(glows["Cutter"])]
for name, coat in SHELLS.items():
    parts, glow = [shell(coat.m), accent(orange.m), dark(grip.m), barrel(tube.m), bright(steel_.m)], lights(glows[name])
    if MODE == "look":
        rings = []
        for n, (x, size) in enumerate(RINGS[: 2 if name == "Cutter" else 4]):
            for o in ring:
                c = o.copy()
                c.location.x, c.scale, c.rotation_euler.x, c.hide_render = x, (size,) * 3, n * 0.5, False
                bpy.context.collection.objects.link(c)
                rings.append(c)
        for o in ring:
            o.hide_render = True
        bpy.context.view_layer.update()
        print("TRIS", {o.name: sum(len(f.vertices) - 2 for f in o.data.polygons) for o in parts + ring})
        picture(name + "_side", (-0.02, 0.72, 0.36), (0.20, 0, 0.0), 42, (960, 540))
        if name == "Cutter":
            picture(name + "_back", (-0.56, 0.28, 0.36), (0.05, 0.02, 0.0), 50, (960, 540))
            picture(name + "_front", (0.86, 0.34, 0.20), (0.42, 0, 0.0), 50, (960, 540))
        held(name + "_view", parts + [glow] + rings, *POSE)
        for o in rings:
            o.hide_render = True
            o.hide_set(True)
    else:
        whole = join(parts, name, True)
        print("TRIS", name, sum(len(f.vertices) - 2 for f in whole.data.polygons))
        ready = bake(whole, (coat, orange, grip, tube, steel_), name, plain=[glow])
        bpy.data.objects.remove(ready)
        parts = [whole]
    for o in parts + [glow]:
        o.hide_render = True
        o.hide_set(True)
if MODE == "bake":
    whole = join(ring[:2], "CutterRing", True)
    glows["Cutter"].name = "M_CutterRingLight"
    ready = bake(whole, (ring_metal, copper), "CutterRing", 1024, ring[2:])
    print("TRIS CutterRing", sum(len(f.vertices) - 2 for f in ready.data.polygons))
    bpy.data.objects.remove(ready)
    for image in list(bpy.data.images):
        bpy.data.images.remove(image)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out(), "cutter.blend"), compress=True)
