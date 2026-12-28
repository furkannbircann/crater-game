"""Models the mirror that sends the star's light on: the foot that stands on the ground or hangs on a wall, and the dish that turns on it.

blender -b --factory-startup -P make_mirror.py -- <out dir> [look | bake]

MODEL=MirrorFoot or MODEL=MirrorDish makes one of them.

Metres. The foot grows along Z out of its ground, whichever way that looks. The dish turns round the origin, which is on top of the foot, PIVOT metres
over the ground, and its glass looks along Z.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

PIVOT, WIDE = 0.75, 0.46  # how high the dish turns, and how wide it is from its middle


# ---------------------------------------------------------------- the foot
def foot_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(-0.030, 0.0001), (-0.030, 0.200), (0.010, 0.215), (0.026, 0.212), (0.034, 0.200), (0.034, 0.0001)], (0, 0, 0), 56, 0.004), 0.3, ring=True)
    for turn, c, s in around(4):  # spikes that hold it in the ground
        part.grid(moved(lathe([(0, 0.0001), (0, 0.016), (0.070, 0.013), (0.130, 0.0005)], 12, 0.001, light=True), (0.150 * c, 0.150 * s, -0.010), (0, 90, 0)), 0.5, ring=True)
    part.grid(standing([(0.030, 0.0001), (0.030, 0.062), (0.070, 0.044), (0.560, 0.034), (0.600, 0.046), (0.640, 0.046), (0.650, 0.0001)], (0, 0, 0), 36, 0.004), 0.3, ring=True)
    for turn, c, s in around(3):  # struts from the plate to the post
        spoke(part, (0.165 * c, 0.165 * s, 0.030), (0.036 * c, 0.036 * s, 0.300), 0.012, 0.4)
    return part.build()


def foot_orange(material):
    part = Big("Orange", material)
    part.grid(standing([(0.330, 0.030), (0.330, 0.056), (0.345, 0.062), (0.445, 0.062), (0.460, 0.056), (0.460, 0.030), (0.330, 0.030)], (0, 0, 0), 40, 0.003), 0.4, ring=True)
    part.grid(standing([(0.034, 0.120), (0.034, 0.170), (0.044, 0.178), (0.056, 0.170), (0.056, 0.120), (0.034, 0.120)], (0, 0, 0), 56, 0.003), 0.5, ring=True)
    return part.build()


def foot_steel(material):
    part = Big("Steel", material)
    ball(part, (0, 0, PIVOT), 0.062, 0.4)
    part.grid(standing([(0.640, 0.0001), (0.640, 0.040), (0.690, 0.050), (0.715, 0.056), (0.722, 0.050), (0.722, 0.0001)], (0, 0, 0), 36, 0.003), 0.5, ring=True)
    for turn, c, s in around(8, 0.5):
        screwed(part, 0.0085, (0.192 * c, 0.192 * s, 0.033), UP)
    return part.build()


# ---------------------------------------------------------------- the dish
def hollow(r):
    """How far the glass lies over the pivot at so far from its middle."""
    return 0.085 + 0.050 * (r / WIDE) ** 2


def dish_iron(material):
    part = Big("Iron", material)
    back = [(hollow(r) - 0.022, r) for r in np.linspace(0.0001, WIDE, 9)]
    part.grid(standing([(-0.030, 0.0001), (-0.030, 0.052), (0.030, 0.070)] + back[2:] + [(hollow(WIDE) - 0.014, WIDE)] + [(hollow(r) - 0.014, r) for r in np.linspace(WIDE - 0.02, 0.0001, 8)], (0, 0, 0), 72, 0.003), 0.3, ring=True)
    for turn, c, s in around(6):  # ribs over the back
        spoke(part, (0.060 * c, 0.060 * s, 0.015), (0.420 * c, 0.420 * s, hollow(0.42) - 0.030), 0.011, 0.4)
    return part.build()


def dish_gold(material):
    part = Big("Gold", material)
    z = hollow(WIDE)
    part.grid(standing([(z - 0.026, WIDE - 0.012), (z - 0.026, WIDE + 0.020), (z - 0.012, WIDE + 0.034), (z + 0.012, WIDE + 0.034), (z + 0.024, WIDE + 0.020), (z + 0.018, WIDE - 0.014), (z - 0.026, WIDE - 0.012)], (0, 0, 0), 96, 0.004), 0.5, ring=True)
    return part.build()


def dish_orange(material):
    part = Big("Orange", material)
    z = hollow(WIDE)
    for turn, c, s in around(4, 0.5):  # clamps that hold the glass
        part.solid(block((0.085, 0.070, 0.066), 0.010), ((WIDE + 0.014) * c, (WIDE + 0.014) * s, z), (0, 0, turn), wear=0.4)
    return part.build()


def dish_dark(material):
    part = Big("Dark", material)
    for side in (-1, 1):  # what one turns it by
        x = side * 0.400  # its ends are in the iron
        part.grid(pipe([(x, -0.150, 0.112), (x + side * 0.130, -0.130, 0.055), (x + side * 0.150, 0, 0.040), (x + side * 0.130, 0.130, 0.055), (x, 0.150, 0.112)], 0.017), 0.5, ring=True)
    return part.build()


def dish_glass(material):
    part = Big("Glass", material)
    face = [(hollow(r), r) for r in np.linspace(0.0001, WIDE - 0.010, 14)]
    part.grid(standing([(hollow(0) - 0.012, 0.0001), (hollow(WIDE) - 0.012, WIDE - 0.010)] + face[::-1], (0, 0, 0), 96, 0.0005), ring=True)
    return part.build()


PAINTS = COATS | {"gold": lambda: metal("Gold", (0.83, 0.47, 0.13), (0.20, 0.36), soil=0.05)}
SILVER = (0.95, 0.90, 0.80)
MODELS = {
    "MirrorFoot": (((foot_iron, "iron"), (foot_orange, "orange"), (foot_steel, "steel")), (), 1, 1024,
        (("foot", (1.2, -1.4, 1.0), (0, 0, 0.35), 50), ("foot_near", (0.5, -0.6, 0.5), (0, 0, 0.1), 50))),
    "MirrorDish": (((dish_iron, "iron"), (dish_gold, "gold"), (dish_orange, "orange"), (dish_dark, "dark")), ((dish_glass, ("M_MirrorGlass", SILVER, 0.2)),), 1, 2048,
        (("dish", (0.9, -1.2, 1.3), (0, 0, 0.05), 50), ("dish_side", (0.2, -1.6, 0.16), (0, 0, 0.05), 50))),
}
for name, (body, shining, small, side, views) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    machine(name, parts, plain, [paints[key] for _, key in body], views, ((1.0, 0.9, 0.7), 12, (0.8, -0.9, 1.4)), side)
