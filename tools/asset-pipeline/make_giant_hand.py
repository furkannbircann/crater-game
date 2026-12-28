"""Models the hand that the giant gives its crystal with, in pieces that the game puts together, so that its fingers can open.

MODEL=palm|joint|tip blender -b --factory-startup -P make_giant_hand.py -- <out dir> [look | bake]

Ten times the size of a player's hand: the game makes it as big as the giant needs it. The palm has its wrist at the origin, the knuckles along X, the back up
and the thumb along -Y. A joint of a finger goes along X from the ball that it turns on.
"""
import math
import os
import sys

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

KNUCKLES = ((1.36, -0.48), (1.43, -0.16), (1.36, 0.16), (1.22, 0.47))  # the index finger first
THUMB = (0.42, -0.60, -0.16)
JOINT, TIP = 0.50, 0.40


def palm_iron(material):
    part = Big("Iron", material)
    ball(part, (0, 0, 0), 0.40, 0.5)
    part.solid(block((1.10, 1.20, 0.46), 0.14, 4), (0.78, 0, -0.01), wear=0.5)
    part.solid(block((0.46, 0.46, 0.40), 0.13, 4), (0.44, -0.46, -0.10), (0, 0, -20), wear=0.5)
    part.grid(lathe([(-0.42, 0.0001), (-0.42, 0.40), (-0.34, 0.46), (-0.10, 0.44), (-0.06, 0.36), (-0.06, 0.0001)], 48, 0.02), 0.5, ring=True)
    return part.build()


def palm_orange(material):
    part = Big("Orange", material)
    part.solid(block((0.78, 0.96, 0.16), 0.07, 4), (0.74, 0.02, 0.25), wear=0.5)
    return part.build()


def palm_steel(material):
    part = Big("Steel", material)
    for x, y in KNUCKLES:
        ball(part, (x, y, 0), 0.205, 0.6)
        spoke(part, (x - 0.30, y * 0.94, 0.02), (x, y, 0), 0.120, 0.5, 20)
    ball(part, THUMB, 0.23, 0.6)
    for x in (0.44, 1.04):
        for y in (-0.36, 0.40):
            screwed(part, 0.055, (x, y, 0.335), UP)
    return part.build()


def barrel(long, last):
    """The iron round a joint, and what is under it: a tip is round at its end."""
    end = [(long * 0.60, 0.190), (long * 0.84, 0.165), (long * 0.97, 0.105), (long * 1.02, 0.0001)] if last else [(long * 0.80, 0.190), (long * 0.88, 0.165), (long * 0.88, 0.0001)]
    return [(0.10, 0.0001), (0.10, 0.165), (0.15, 0.195), *end]


def joint(long, last):
    def iron(material):
        part = Big("Iron", material)
        part.grid(lathe(barrel(long, last), 40, 0.012), 0.6, ring=True)
        return part.build()

    def steel(material):
        part = Big("Steel", material)
        ball(part, (0, 0, 0), 0.165, 0.7)
        spoke(part, (0, 0, 0), (long * 0.95 if not last else long * 0.5, 0, 0), 0.105, 0.5, 20)
        part.grid(lathe([(0.20, 0.0001), (0.20, 0.204), (0.225, 0.208), (0.25, 0.204), (0.25, 0.0001)], 40, 0.004), 0.7, ring=True)
        return part.build()
    return (iron, "iron"), (steel, "steel")


MODELS = {
    "palm": ("GiantPalm", ((palm_iron, "iron"), (palm_orange, "orange"), (palm_steel, "steel"))),
    "joint": ("GiantJoint", joint(JOINT, False)),
    "tip": ("GiantTip", joint(TIP, True))}
name, body = MODELS[os.environ.get("MODEL", "palm")]
VIEWS = ((name + "_a", (3.4, -3.0, 2.6), (0.6, 0, 0), 50),) if name == "GiantPalm" else ((name + "_a", (1.4, -1.6, 1.0), (0.22, 0, 0), 60),)
fresh()
Big.small = 1
paints = {}
parts, plain = built((body, ()), paints, COATS)
machine(name, parts, plain, [paints[key] for _, key in body], VIEWS, ((1.0, 0.9, 0.7), 60, (1.5, -2.0, 3.0)), 1024)
