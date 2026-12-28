"""Models the golden seal in the floor of the core's room, which the star's light wakes: a heavy round lid with a star of light in it.

blender -b --factory-startup -P make_seal.py -- <out dir> [look | bake]

Metres. It lies on the ground at the origin and looks along Z. What shines is in a material of its own, which the game lets light run through from the middle.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

WIDE = 1.5  # from its middle to its rim
FACE = 0.150  # how high its face lies
POINTS = 5  # as many as the moon had veins


def at(turn, r, z=FACE):
    return (r * math.cos(math.radians(turn)), r * math.sin(math.radians(turn)), z)


def star(tip, inner):
    """The corners of the star, tip and dent by turns, and the first again."""
    return [at(90 + k * 180 / POINTS, inner if k % 2 else tip) for k in range(2 * POINTS + 1)]


TIP, DENT = 0.800, 0.400


def beside(corners, far):
    """The same closed line so far beside it, with its corners where the two sides meet."""
    flat = [np.array(p[:2]) for p in corners[:-1]]
    out = []
    for before, here, after in zip(flat[-1:] + flat[:-1], flat, flat[1:] + flat[:1]):
        a, b = (here - before) / np.linalg.norm(here - before), (after - here) / np.linalg.norm(after - here)
        na, nb = np.array((a[1], -a[0])), np.array((b[1], -b[0]))
        out.append(tuple(here + (na + nb) * far / (1 + na @ nb)) + (corners[0][2],))
    return out + out[:1]


def seal_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(-0.250, 0.0001), (-0.250, WIDE - 0.02), (0.020, WIDE), (0.085, WIDE), (0.110, WIDE - 0.035), (0.110, 1.340), (0.060, 1.330), (0.060, 0.0001)], (0, 0, 0), 128, 0.008), 0.35, ring=True)
    return part.build()


def seal_gold(material):
    part = Big("Gold", material)
    part.grid(standing([(0.050, 0.0001), (0.050, 1.300), (0.130, 1.300), (0.148, 1.280), (0.148, 1.130), (FACE - 0.020, 1.110), (FACE - 0.020, 0.980), (FACE, 0.960), (FACE, 0.300), (FACE + 0.030, 0.280), (FACE + 0.030, 0.205), (FACE - 0.010, 0.190), (FACE - 0.010, 0.0001)], (0, 0, 0), 128, 0.005), 0.35, ring=True)
    for way in (-0.040, 0.040):  # a raised rim on both sides of the line of light
        corners = beside(star(TIP, DENT), way)
        for a, b in zip(corners, corners[1:]):
            spoke(part, a, b, 0.014, 0.5)
            ball(part, a, 0.014, 0.5)
    return part.build()


def seal_orange(material):
    part = Big("Orange", material)
    for turn, c, s in around(2 * POINTS, 0.5):  # clamps that hold it shut
        part.solid(block((0.230, 0.170, 0.090), 0.016), (1.395 * c, 1.395 * s, 0.120), (0, 0, turn), wear=0.4)
    return part.build()


def seal_steel(material):
    part = Big("Steel", material)
    for turn, c, s in around(2 * POINTS, 0.5):
        for way in (-0.045, 0.045):
            screwed(part, 0.018, (1.395 * c - way * s, 1.395 * s + way * c, 0.165), UP)
    for turn, c, s in around(4 * POINTS, 0.5):
        screwed(part, 0.014, (1.205 * c, 1.205 * s, 0.148), UP)
    return part.build()


def seal_light(material):
    part = Big("Light", material)
    corners = star(TIP, DENT)
    for a, b in zip(corners, corners[1:]):
        spoke(part, a, b, 0.022, 0)
        ball(part, a, 0.022, 0)
    z, wide, ring_ = FACE - 0.018, 0.026, [math.radians(t) for t in range(0, 361, 30)]
    part.grid(standing([(z + wide * math.sin(t), 1.045 + wide * math.cos(t)) for t in ring_], (0, 0, 0), 128, 0.0005), 0, ring=True)
    for k in range(POINTS):
        spoke(part, at(90 + k * 72, 0.300), at(90 + k * 72, TIP), 0.012, 0)
        for turn, inner in ((36, DENT + 0.090), (24, 0.700), (48, 0.700)):  # from between the points out into the ground
            spoke(part, at(90 + k * 72 + turn, inner), at(90 + k * 72 + turn, 1.300, 0.140), 0.020 if turn == 36 else 0.012, 0)
    part.grid(standing([(FACE - 0.012, 0.0001), (FACE - 0.012, 0.195), (FACE + 0.022, 0.185), (FACE + 0.050, 0.120), (FACE + 0.060, 0.0001)], (0, 0, 0), 48, 0.002), ring=True)
    return part.build()


PAINTS = COATS | {"gold": lambda: metal("Gold", (0.62, 0.34, 0.09), (0.28, 0.50), soil=0.25)}
VIEWS = (("seal", (2.2, -2.6, 2.4), (0, 0, 0), 50), ("seal_near", (0.6, -1.7, 0.9), (0.2, -0.6, 0.1), 50))
fresh()
Big.small = 1
paints = {}
body = ((seal_iron, "iron"), (seal_gold, "gold"), (seal_orange, "orange"), (seal_steel, "steel"))
parts, plain = built((body, ((seal_light, ("M_SealLight", (1.0, 0.62, 0.18), 1.5)),)), paints, PAINTS)
machine("LightSeal", parts, plain, [paints[key] for _, key in body], VIEWS, ((1.0, 0.9, 0.7), 12, (0.8, -0.9, 1.4)), 2048)
