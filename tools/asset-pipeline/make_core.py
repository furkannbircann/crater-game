"""Models the core of the world: a shell that opens like a locket, in two halves, and the stand in the camp that it is carried to.

blender -b --factory-startup -P make_core.py -- <out dir> [look | bake]        MODEL=CoreBowl|CoreLid|CoreStand makes only that one

Metres. Somebody in front of it stands on its -Y side, X is to their right and Z is up. Both halves have the middle of the shell at 0, and
the hinge is behind it; the ground under the stand is at 0. KraterCore.cpp has these places too: the hinge, and how high the stand holds the shell.
"""
import math
import os
import sys

import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

SHELL, WALL = 0.340, 0.030
HINGE = 0.372
HIGH = 1.15  # the middle of the shell on the stand
RINGS = (14, 26, 38, 50, 62)  # degrees over the rim: with the cap they are the six rings of the star labyrinth


def on_shell(up, r=SHELL):
    """Height and radius at some degrees over the rim."""
    a = math.radians(up)
    return r * math.sin(a), r * math.cos(a)


def half(side):
    """The wall of one half, from its pole over the rim and back inside. Side is 1 for the lid and -1 for the bowl."""
    outside = [on_shell(a) for a in np.linspace(89.9, 3, 16)]
    inside = [on_shell(a, SHELL - WALL) for a in np.linspace(3, 89.9, 14)]
    return [(side * h, r) for h, r in outside + inside]


def glass(side):
    def make(material):
        part = Big("Glass", material)
        part.grid(standing(half(side), (0, 0, 0), 96, 0.0), 0.0, ring=True)
        return part.build()
    return make


def round_wire(part, z, radius, thick, wear=0.6):
    turn = np.linspace(0, 2 * math.pi, 9)[:-1] + 0.4
    part.grid(standing([(z + thick * math.sin(a), radius + thick * math.cos(a)) for a in list(turn) + [turn[0]]], (0, 0, 0), 96, 0.0), wear, ring=True)


def rim(part, side):
    """The golden lip that shuts on the other one."""
    part.grid(standing([(side * z, r) for z, r in ((0.002, SHELL - WALL - 0.004), (0.002, SHELL + 0.014), (0.022, SHELL + 0.014), (0.028, SHELL + 0.004), (0.028, SHELL - WALL - 0.004), (0.002, SHELL - WALL - 0.004))], (0, 0, 0), 96, 0.002), 0.5, ring=True)


def rib(part, angle, low, high, side):
    a = math.radians(angle)
    line = [(on_shell(u, SHELL + 0.002)[1] * math.cos(a), on_shell(u, SHELL + 0.002)[1] * math.sin(a), side * on_shell(u, SHELL + 0.002)[0]) for u in np.linspace(low, high, 14)]
    part.grid(closed(sweep(line, squared(0.012, 0.007, 3.0, 14), (-math.sin(a), math.cos(a), 0))), 0.5, ring=True)


def bowl_gold(material):
    part = Big("Gold", material)
    rim(part, -1)
    for n in range(6):
        rib(part, 30 + 60 * n, 5, 64, -1)
    # the foot that it stands on
    part.grid(standing([(-0.300, 0.150), (-0.356, 0.165), (-0.366, 0.165), (-0.366, 0.120), (-0.330, 0.110), (-0.300, 0.150)], (0, 0, 0), 64, 0.003), 0.5, ring=True)
    for s in (-1, 1):  # what the hands hold
        part.grid(closed(pipe([(s * 0.335, -0.085, -0.075), (s * 0.392, -0.060, -0.080), (s * 0.402, 0, -0.082), (s * 0.392, 0.060, -0.080), (s * 0.335, 0.085, -0.075)], 0.014, 40, 14, 12)), 0.8, ring=True)
        board(part, 0.030, 0.050, 0.030, s * 0.055, HINGE - 0.010, -0.018, 0.006, 0.5)  # the hinge
    board(part, 0.075, 0.022, 0.034, 0, -(SHELL + 0.018), -0.020, 0.006, 0.6)  # the latch
    return part.build()


def bowl_steel(material):
    part = Big("Steel", material)
    part.grid(moved(lathe([(-0.085, 0.0001), (-0.085, 0.011), (0.085, 0.011), (0.085, 0.0001)], 20, 0.002), (0, HINGE, 0)), 0.6, ring=True)
    return part.build()


def bowl_light(material):
    """A line of light under the lip."""
    part = Big("Lights", material)
    part.grid(standing([(-0.036, SHELL - 0.004), (-0.036, SHELL + 0.005), (-0.048, SHELL + 0.004), (-0.048, SHELL - 0.006), (-0.036, SHELL - 0.004)], (0, 0, 0), 96, 0.0), ring=True)
    return part.build()


def bowl_sand(material):
    """The ground inside, with a crater in it."""
    part = Big("Sand", material)
    r = SHELL - WALL - 0.002
    part.grid(standing([(-0.060, 0.0001), (-0.060, 0.120), (-0.030, 0.165), (-0.026, 0.200), (-0.040, 0.240), (-0.034, r)], (0, 0, 0), 72, 0.004), 0.0, ring=True)
    return part.build()


def lid_gold(material):
    part = Big("Gold", material)
    rim(part, 1)
    for up in RINGS:
        z, r = on_shell(up, SHELL + 0.001)
        round_wire(part, z, r, 0.0045)
    part.grid(standing([(0.318, 0.0001), (0.318, 0.095), (0.338, 0.088), (0.352, 0.060), (0.358, 0.030), (0.358, 0.0001)], (0, 0, 0), 48, 0.003), 0.6, ring=True)
    for turn, c, s in around(6, math.pi / 6):  # a star of six on the cap
        bar(part, (0.028 * c, 0.028 * s, 0.355), (0.150 * c, 0.150 * s, 0.312), 0.018, 0.016, 0.004, 0.7)
    board(part, 0.045, 0.050, 0.030, 0, HINGE - 0.010, 0.018, 0.006, 0.5)
    board(part, 0.050, 0.020, 0.040, 0, -(SHELL + 0.022), 0.010, 0.006, 0.7)
    return part.build()


def lid_light(material):
    part = Big("Lights", material)
    part.grid(standing([(0.357, 0.0001), (0.357, 0.022), (0.366, 0.018), (0.370, 0.0001)], (0, 0, 0), 24, 0.001), ring=True)
    return part.build()


def stand_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(-0.10, 0.0001), (-0.10, 0.46), (0.045, 0.46), (0.065, 0.44), (0.065, 0.0001)], (0, 0, 0), 48, 0.008), 0.3, ring=True)
    part.grid(standing([(0.06, 0.0001), (0.06, 0.150), (0.16, 0.085), (0.66, 0.070), (0.74, 0.110), (0.74, 0.0001)], (0, 0, 0), 40, 0.006), 0.2, ring=True)
    for turn, c, s in around(3, math.pi / 6):  # the arms of the cradle
        part.grid(closed(pipe([(0.075 * c, 0.075 * s, 0.66), (0.20 * c, 0.20 * s, 0.70), (0.275 * c, 0.275 * s, 0.80), (0.300 * c, 0.300 * s, HIGH - 0.215)], 0.024, 40, 14, 12)), 0.4, ring=True)
    return part.build()


def stand_orange(material):
    part = Big("Orange", material)
    part.grid(standing([(0.30, 0.080), (0.30, 0.104), (0.56, 0.098), (0.56, 0.074), (0.30, 0.080)], (0, 0, 0), 40, 0.006), 0.4, ring=True)
    for turn, c, s in around(3, math.pi / 6):
        board(part, 0.11, 0.11, 0.05, 0.36 * c, 0.36 * s, 0.075, 0.010, 0.4)
    return part.build()


def stand_gold(material):
    part = Big("Gold", material)
    part.grid(standing([(HIGH - 0.225, 0.262), (HIGH - 0.225, 0.322), (HIGH - 0.200, 0.326), (HIGH - 0.200, 0.279), (HIGH - 0.225, 0.262)], (0, 0, 0), 72, 0.003), 0.5, ring=True)
    part.grid(standing([(0.72, 0.0001), (0.72, 0.120), (0.752, 0.120), (0.752, 0.0001)], (0, 0, 0), 40, 0.004), 0.5, ring=True)
    return part.build()


def stand_steel(material):
    part = Big("Steel", material)
    for turn, c, s in around(3, math.pi / 6):
        screwed(part, 0.022, (0.36 * c, 0.36 * s, 0.100), UP)
    return part.build()


def stand_light(material):
    part = Big("Lights", material)
    part.grid(standing([(0.064, 0.205), (0.064, 0.235), (0.074, 0.232), (0.074, 0.208), (0.064, 0.205)], (0, 0, 0), 64, 0.001), ring=True)
    return part.build()


PAINTS = COATS | {
    "glass": lambda: painted("Shell", (0.035, 0.014, 0.075), gloss=0.10, soil=0.04, chipped=0.15),
    "gold": lambda: metal("Gold", (0.83, 0.47, 0.13), (0.20, 0.36), soil=0.05),
    "sand": lambda: painted("Sand", (0.42, 0.13, 0.045), gloss=0.60, soil=0.04, chipped=0.15)}
WARM = (1.0, 0.66, 0.26)
MODELS = {
    "CoreBowl": (((glass(-1), "glass"), (bowl_gold, "gold"), (bowl_steel, "steel"), (bowl_sand, "sand")), ((bowl_light, ("M_CoreLight", WARM, 5.0)),), 1 / 2, 1024, 0.40,
        (("bowl_front", (0.9, -1.3, 1.25), (0, 0, 0.36), 50), ("bowl_low", (-1.0, 1.3, 0.55), (0, 0, 0.34), 50))),
    "CoreLid": (((glass(1), "glass"), (lid_gold, "gold")), ((lid_light, ("M_CoreLight", WARM, 5.0)),), 1 / 2, 1024, 0.10,
        (("lid_front", (0.9, -1.3, 1.0), (0, 0, 0.24), 50), ("lid_back", (-0.9, 1.3, 0.8), (0, 0, 0.24), 50))),
    "CoreStand": (((stand_iron, "iron"), (stand_orange, "orange"), (stand_gold, "gold"), (stand_steel, "steel")), ((stand_light, ("M_CoreStandLight", WARM, 5.0)),), 1 / 4, 1024, 0,
        (("stand_front", (1.3, -2.4, 1.6), (0, 0, 0.55), 45),)),
}

for name, (body, shining, small, side, lift, views) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    if arguments()[1] == "look":
        for o in parts + plain:
            o.location = (0, 0, lift * small)
    machine(name, parts, plain, [paints[key] for _, key in body], views, ((1.0, 0.72, 0.40), 14, (0.6, -1.4, 2.2)), side)
