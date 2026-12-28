"""Models the big things on the roofs of the camp's shops, which say what is sold there without a word: crossed tools, the gear of a miner, and a digger on a crane.

blender -b --factory-startup -P make_showpieces.py -- <out dir> [look | bake]

MODEL=BigTools makes one of them. Metres. Customers look at them from the -Y side, X is to their right and Z is up. Each stands on the origin, but the
digger hangs from it. The constructors of KraterBench, KraterGearShop and KraterVendor have these places too: the end of the crane's rope, the lens of the lamp, and where the small lamps shine from.
"""
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

HOOK = (1.45, 0.0, 1.98)  # where the digger hangs from the crane
LENS, PIVOT, ASIDE = 0.44, 0.74, -0.15  # how wide the big lamp's glass is from its middle, how high that is, and how far to the right
CROSS = 0.62  # how high the tools cross


def leaned(part, foot, angle, make):
    """What this makes standing up is leaned over to the right by some degrees, about its foot."""
    first = len(part.points)
    make()
    for k in range(first, len(part.points)):
        part.points[k] = moved(part.points[k], foot, (0, angle, 0))


def circle(r, n=28, x=0.0, z=0.0):
    a = np.arange(n) / n * 2 * math.pi
    return [(x + r * math.cos(t), z + r * math.sin(t)) for t in a]


def ring(part, at, inner, outer, thick, turn=LOOK, sides=36, b=0.006):
    t = thick / 2
    part.grid(moved(lathe([(-t, inner), (-t, outer), (t, outer), (t, inner), (-t, inner)], sides, b, light=True), at, turn), 0.4, ring=True)


def shade(iron, light, neck, down):
    """A small lamp at the end of a pipe: its shade, and the bulb in it. Down is the way it looks."""
    a = np.array(neck, float)
    d = np.array(down, float) / np.linalg.norm(down)
    turn = (0, -math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])))
    if iron:
        iron.grid(moved(lathe([(-0.03, 0.0001), (-0.03, 0.035), (0.03, 0.045), (0.06, 0.075), (0.15, 0.125), (0.155, 0.118), (0.065, 0.065), (0.05, 0.0001)], 28, 0.003), a, turn), 0.3, ring=True)
    if light:
        light.grid(moved(lathe([(0.055, 0.0001), (0.06, 0.030), (0.10, 0.048), (0.13, 0.040), (0.148, 0.0001)], 20, 0.003), a, turn), ring=True)


# ---------------------------------------------------------------- a hammer and a spanner, crossed
LEAN = 40
FEET = {-1: (0.50, -0.075, 0.13), 1: (-0.56, 0.075, 0.13)}  # of the hammer, which leans to the left and is in front, and of the spanner
FOOT = {-1: FEET[1][0], 1: FEET[-1][0]}  # where a foot is on each side
TOOL_LAMP = ((0, -0.42, 1.66), (0, 0.42, -0.72))


def tools_handle(material):
    part = Big("Handle", material)
    grip = [(0.045, -0.06), (0.075, 0.02), (0.080, 0.20), (0.066, 0.42), (0.058, 0.80), (0.056, 1.12)]
    outline = [(-x, z) for x, z in grip[::-1]] + grip
    leaned(part, FEET[-1], -LEAN, lambda: part.solid(plate(outline[::-1], 0.105, 0.028, 3), (0, 0, 0), FRONT, 0.5))
    return part.build()


def tools_steel(material):
    part = Big("Steel", material)

    def hammer():
        z = 1.20
        part.solid(block((0.21, 0.17, 0.20), 0.030, 3), (0, 0, z), wear=0.6)
        part.grid(moved(lathe([(0.0, 0.0001), (0.0, 0.070), (0.16, 0.066), (0.19, 0.098), (0.29, 0.104), (0.305, 0.092), (0.305, 0.0001)], 40, 0.008), (-0.06, 0, z), (0, 0, 180)), 0.7, ring=True)
        for s in (-1, 1):  # its claw
            line = smooth_path([(0.04, s * 0.040, z + 0.02), (0.18, s * 0.046, z + 0.030), (0.32, s * 0.056, z - 0.015), (0.43, s * 0.068, z - 0.13)], 26, 8)
            thin = np.linspace(1, 0.22, 26)
            part.grid(closed(sweep(line, np.array([squared(0.036 * (0.55 + 0.45 * t), 0.072 * t, 3.4, 20) for t in thin]), (0, 1, 0))), 0.7, ring=True)

    def spanner():
        long, r, t = 1.42, 0.215, 0.085
        part.solid(plate([(-0.062, 0.10), (0.062, 0.10), (0.056, long - 0.12), (-0.056, long - 0.12)], 0.060, 0.016, 3), (0, 0, 0), FRONT, 0.5)
        for y in (-0.0305, 0.0305):  # raised edges along it
            for x in (-0.043, 0.043):
                board(part, 0.022, 0.014, 0.98, x, y, 0.70, 0.004, 0.7)
        # the open end, turned a little as on a real one
        a = np.radians(np.linspace(117, 423, 30))
        jaw = [(r * math.cos(c), long + r * math.sin(c)) for c in a] + [(r * 0.45, long + r * 0.12), (r * 0.24, long - r * 0.16), (-r * 0.24, long - r * 0.16), (-r * 0.45, long + r * 0.12)]
        jaw = [(x * math.cos(0.26) - (z - long) * math.sin(0.26), long + x * math.sin(0.26) + (z - long) * math.cos(0.26)) for x, z in jaw]
        part.solid(plate(jaw, t, 0.012, 2), (0, 0, 0), FRONT, 0.7)
        ring(part, (0, 0, 0.03), 0.078, 0.150, t, b=0.012)
    leaned(part, FEET[-1], -LEAN, hammer)
    leaned(part, FEET[1], LEAN, spanner)
    for s in (-1, 1):  # the bolts that hold them
        screwed(part, 0.034, (FOOT[s], -0.155 if s > 0 else 0.004, 0.16), LOOK)
        for x in (-0.105, 0.105):
            for y in (-0.15, 0.15):
                screwed(part, 0.018, (FOOT[s] + x, y, 0.045), UP)
    return part.build()


def tools_iron(material):
    part = Big("Iron", material)
    for s in (-1, 1):  # a clamp on a plate for each
        board(part, 0.32, 0.42, 0.045, FOOT[s], 0, 0.018, 0.008, 0.2)
        for y in ((-0.142, -0.008) if s > 0 else (0.018, 0.132)):
            part.solid(plate([(-0.12, 0.03), (0.12, 0.03), (0.075, 0.26), (-0.075, 0.26)], 0.024, 0.005, 1), (FOOT[s], y, 0), FRONT, 0.3)
        spoke(part, (FOOT[s], 0.17, 0.06), (0, 0.17, CROSS + 0.10), 0.022)  # stays behind them
    spoke(part, (0, 0.19, CROSS + 0.10), (0, -0.05, CROSS + 0.10), 0.022)
    board(part, 1.30, 0.07, 0.05, 0, 0.17, 0.045, 0.006, 0.2)
    part.grid(closed(pipe([(0, 0.17, 0.05), (0, 0.30, 0.70), (0, 0.27, 1.56), (0, 0.02, 1.86), (0, -0.30, 1.82), TOOL_LAMP[0]], 0.018, 60, 12, 14)), 0.2, ring=True)
    shade(part, None, *TOOL_LAMP)
    return part.build()


def tools_light(material):
    part = Big("Lights", material)
    shade(None, part, *TOOL_LAMP)
    return part.build()


# ---------------------------------------------------------------- a miner's gear: a lamp between a coil of rope and a bundle of dynamite
TIP = -6  # it looks down a little, at whoever stands before the shop


def lamp_piece(part, profile, sides=64, b=0.008, wear=0.3):
    """A round piece of the lamp from places towards the customer and radii."""
    part.grid(moved(moved(lathe(profile, sides, b), (0, 0, 0), LOOK), (0, 0, PIVOT), (-TIP, 0, 0)), wear, ring=True)


def aside(part):
    part.points = [p + np.array([ASIDE, 0, 0]) for p in part.points]


STICKS, ROPE = (0.86, 0.03, 0.07), (-1.05, 0.0, 0.40)  # the foot of the dynamite, and the middle of the coil
PLACES = [(-0.215, -0.10), (0.0, -0.10), (0.215, -0.10), (-0.108, 0.087), (0.108, 0.087)]
STRAPS = (0.20, 0.58)
FUSE = [(0, -0.10, 0.84), (0.0, -0.10, 0.98), (0.10, -0.12, 1.06), (0.24, -0.14, 1.00), (0.33, -0.14, 1.06), (0.34, -0.14, 1.18)]


def dynamite_red(material):
    part = Big("Red", material)

    def sticks():
        for n, (x, y) in enumerate(PLACES):
            top = 0.80 + (0.05 if n in (1, 3) else 0)
            part.grid(standing([(0.0, 0.0001), (0.0, 0.090), (0.02, 0.106), (top - 0.02, 0.106), (top, 0.092), (top, 0.0001)], (x, y, 0), 28, 0.004), 0.4, ring=True)
    leaned(part, STICKS, 7, sticks)
    return part.build()


def dynamite_cream(material):
    """The folded paper at the ends of the sticks, and a label round each."""
    part = Big("Cream", material)

    def papers():
        for n, (x, y) in enumerate(PLACES):
            top = 0.80 + (0.05 if n in (1, 3) else 0)
            part.grid(standing([(top - 0.004, 0.0001), (top - 0.004, 0.070), (top + 0.012, 0.062), (top + 0.020, 0.0001)], (x, y, 0), 24, 0.004), ring=True)
            part.grid(standing([(0.31, 0.100), (0.31, 0.1085), (0.45, 0.1085), (0.45, 0.100)], (x, y, 0), 28, 0.001), ring=True)
    leaned(part, STICKS, 7, papers)
    return part.build()


def gear_rope(material):
    part = Big("Rope", material)
    a = np.linspace(0, 6 * 2 * math.pi, 330)
    r = 0.225 + 0.022 * np.sin(a * 0.37) + 0.012 * np.sin(a * 2)
    line = np.stack([ROPE[0] + r * np.cos(a), np.linspace(-0.10, 0.075, 330) + 0.012 * np.sin(a * 1.3), ROPE[2] + r * 1.12 * np.sin(a)], -1)
    b = np.arange(12) / 12 * 2 * math.pi
    lay = np.array([(0.027 * (1 + 0.13 * np.cos(3 * b - k * 0.62)))[:, None] * np.stack([np.cos(b), np.sin(b)], -1) for k in range(330)])
    part.grid(closed(sweep(line, lay, (0, 1, 0))), 0.2, ring=True)
    c = np.linspace(0, 4 * 2 * math.pi, 90)  # tied round at the foot
    tie = np.stack([ROPE[0] + np.linspace(-0.07, 0.07, 90), -0.012 + 0.140 * np.cos(c), ROPE[2] - 0.250 + 0.060 * np.sin(c)], -1)
    part.grid(closed(sweep(tie, lay[:90] * 0.8, (1, 0, 0))), 0.2, ring=True)
    return part.build()


def biglamp_coat(material):
    part = Big("Orange", material)
    lamp_piece(part, [(-0.40, 0.0001), (-0.40, 0.20), (-0.36, 0.27), (-0.22, 0.37), (-0.05, 0.455), (0.17, 0.485), (0.17, 0.30), (0.10, 0.0001)])
    aside(part)
    return part.build()


def biglamp_iron(material):
    part = Big("Iron", material)
    lamp_piece(part, [(0.12, 0.40), (0.12, 0.525), (0.15, 0.545), (0.235, 0.545), (0.255, 0.530), (0.255, 0.455), (0.225, 0.430), (0.12, 0.40)], 72)  # the ring that holds the glass
    for n in range(4):  # fins at its back
        x = -0.385 + n * 0.055
        r = 0.285 + n * 0.034
        lamp_piece(part, [(x, r - 0.09), (x, r), (x + 0.018, r), (x + 0.018, r - 0.09), (x, r - 0.09)], 48, 0.003)
    lamp_piece(part, [(-0.50, 0.0001), (-0.50, 0.05), (-0.46, 0.085), (-0.38, 0.085), (-0.38, 0.0001)], 28)
    # the fork that it hangs in, its foot and the beam under it
    a = np.radians(np.linspace(180, 360, 36))
    line = np.concatenate([[(-0.61, 0, PIVOT + 0.10)], np.stack([0.61 * np.cos(a), np.zeros(36), PIVOT + 0.56 * np.sin(a)], -1), [(0.61, 0, PIVOT + 0.10)]])
    part.grid(closed(sweep(line, squared(0.055, 0.016, 5, 20), (0, 1, 0))), 0.4, ring=True)
    part.grid(standing([(0.04, 0.0001), (0.04, 0.16), (0.09, 0.15), (0.12, 0.09), (0.20, 0.08), (0.20, 0.0001)], (0, 0, 0), 32, 0.006), 0.3, ring=True)
    for s in (-1, 1):
        spoke(part, (s * 0.52, 0, 0.03), (s * 0.34, 0, 0.30), 0.022)
    # the band of a helmet that goes over it
    b = np.radians(np.linspace(28, 152, 30))
    part.grid(closed(sweep(np.stack([0.60 * np.cos(b), np.full(30, 0.10), PIVOT + 0.60 * np.sin(b)], -1), squared(0.085, 0.012, 6, 20), (0, 1, 0))), 0.4, ring=True)
    for s in (-1, 1):
        spoke(part, (s * 0.527, 0.10, PIVOT + 0.275), (s * 0.44, 0.10, PIVOT + 0.20), 0.030)
    for turn in (0, 90):  # a cage before the glass
        c = np.radians(np.linspace(-78, 78, 26))
        bow = np.stack([0.50 * np.sin(c), -0.235 - 0.135 * np.cos(c), np.zeros(26)], -1)
        part.grid(moved(moved(closed(sweep(bow, squared(0.016, 0.016, 2.4, 12), (0, 0, 1))), (0, 0, 0), (0, turn, 0)), (0, 0, PIVOT), (-TIP, 0, 0)), 0.5, ring=True)
    aside(part)
    board(part, 2.60, 0.13, 0.08, 0, 0, 0.0, 0.010, 0.2)
    # a tray for the dynamite, and the peg of the rope
    board(part, 0.76, 0.46, 0.035, STICKS[0], 0.03, 0.055, 0.006, 0.2)
    spoke(part, (ROPE[0], 0.12, 0.02), (ROPE[0], 0.12, ROPE[2] + 0.24), 0.028)
    spoke(part, (ROPE[0], 0.14, ROPE[2] + 0.215), (ROPE[0], -0.13, ROPE[2] + 0.235), 0.026)
    return part.build()


def biglamp_steel(material):
    part = Big("Steel", material)
    lamp_piece(part, [(0.10, 0.0001), (0.10, 0.12), (0.16, 0.30), (0.20, 0.435), (0.215, 0.435), (0.215, 0.445), (0.10, 0.445), (0.05, 0.0001)], 56, 0.004)
    for s in (-1, 1):  # what it turns on
        part.grid(moved(lathe([(0, 0.0001), (0, 0.075), (0.045, 0.075), (0.065, 0.045), (0.10, 0.045), (0.10, 0.0001)], 28, 0.005), (s * 0.60, 0, PIVOT), (0, 0, 0 if s > 0 else 180)), 0.6, ring=True)
        part.grid(moved(lathe([(0, 0.0001), (0, 0.035), (0.20, 0.035), (0.20, 0.0001)], 20, 0.004), (s * 0.42, 0, PIVOT), (0, 0, 0 if s > 0 else 180)), 0.6, ring=True)
    for _, c, z in around(8, 0.39):
        screwed(part, 0.022, moved(np.array([0.498 * c, -0.255, 0.498 * z]), (0, 0, PIVOT), (-TIP, 0, 0)), LOOK)
    aside(part)
    for x in (-1.24, -0.72, 1.27):
        screwed(part, 0.024, (x, 0, 0.044), UP)
    return part.build()


def biglamp_dark(material):
    part = Big("Dark", material)  # its cable
    part.grid(closed(pipe([(0, 0.47, PIVOT - 0.06), (0.04, 0.66, PIVOT - 0.16), (0.20, 0.62, 0.30), (0.36, 0.34, 0.10), (0.50, 0.20, 0.03)], 0.026, 50, 14, 14)), 0.2, ring=True)
    aside(part)

    def bound():  # the straps round the sticks, and their fuse
        for z in STRAPS:
            a = np.arange(40) / 40 * 2 * math.pi
            far = [max(x * math.cos(t) + y * math.sin(t) for x, y in PLACES) + 0.110 for t in a]
            slope = np.gradient(np.array(far + far + far), 2 * math.pi / 40)[40:80]
            band = np.stack([np.array(far) * np.cos(a) - slope * np.sin(a), np.array(far) * np.sin(a) + slope * np.cos(a)], -1)
            middle = band.mean(0)
            rows = [np.concatenate([middle + (band - middle) * k, np.full((40, 1), z + h)], 1) for k, h in ((0.90, -0.035), (1.0, -0.035), (1.0, 0.035), (0.90, 0.035))]
            part.grid(np.array(rows), 0.3, ring=True)
        part.grid(closed(pipe(FUSE, 0.017, 50, 12, 10)), 0.2, ring=True)
    leaned(part, STICKS, 7, bound)
    return part.build()


def biglamp_glass(material):
    part = Big("Glass", material)
    rings = [(0.205, LENS)] + [(0.225 + 0.050 * (1 - (r / LENS) ** 2) + (0.010 if n % 2 else 0), r) for n, r in enumerate(np.linspace(LENS - 0.02, 0.05, 13))] + [(0.285, 0.0001)]
    lamp_piece(part, [(0.12, 0.0001)] + rings, 56, 0.002)
    aside(part)
    leaned(part, STICKS, 7, lambda: ball(part, FUSE[-1], 0.040))  # the fuse burns
    return part.build()


# ---------------------------------------------------------------- the crane
CRANE_LAMP = ((0.80, -0.10, 1.72), (0.52, -0.22, -0.72))


def crane_coat(material):
    part = Big("Yellow", material)
    for s in (-1, 1):  # two channels each for the mast and the jib, with a web between them
        rolled(part, [(-0.04, -0.09), (0.04, -0.09), (0.04, -0.07), (-0.015, -0.07), (-0.015, 0.07), (0.04, 0.07), (0.04, 0.09), (-0.04, 0.09)][::1], (0, s * 0.075, 0.10), (0, s * 0.075, 1.70), 0 if s > 0 else 180, 0.004)
        part.solid(plate([(-0.18, 1.42), (0.05, 1.36), (1.50, 2.02), (1.56, 2.10), (1.50, 2.18), (1.40, 2.18), (-0.10, 1.66), (-0.18, 1.60)], 0.026, 0.005, 2), (0, s * 0.135, 0), FRONT, 0.4)
    for z in np.linspace(0.28, 1.30, 5):
        board(part, 0.13, 0.13, 0.020, 0, 0, z, 0.003)
    return part.build()


def crane_iron(material):
    part = Big("Iron", material)
    board(part, 0.62, 0.62, 0.045, 0, 0, 0.018, 0.008, 0.2)
    part.solid(block((0.26, 0.28, 0.14), 0.012), (0, 0, 0.10), wear=0.2)
    for s in (-1, 1):
        part.solid(plate([(0.08, 0.04), (0.27, 0.04), (0.08, 0.34)], 0.022, 0.003, 1), (0, 0, 0), (90, 0, 0 if s > 0 else 180), 0.3)
        part.solid(plate([(0.10, 0.04), (0.27, 0.04), (0.10, 0.30)], 0.022, 0.003, 1), (0, 0, 0), (90, 0, 90 * s), 0.3)
    spoke(part, (0.02, 0, 0.80), (0.72, 0, 1.70), 0.034, 0.3, 18)  # the strut under the jib
    for x, z, r in ((0.02, 0.80, 0.07), (0.72, 1.70, 0.06)):
        disc(part, (x, 0, z), r, 0.29, LOOK)
    disc(part, (-0.02, 0, 1.52), 0.10, 0.32, LOOK)
    # the drum of the rope, behind the mast
    disc(part, (-0.20, 0, 0.66), 0.085, 0.24, LOOK)
    for y in (-0.12, 0.12):
        disc(part, (-0.20, y, 0.66), 0.135, 0.016, LOOK)
        board(part, 0.22, 0.018, 0.10, -0.12, y, 0.66, 0.003)
    part.grid(closed(pipe([(0.62, -0.13, 1.72), (0.70, -0.14, 1.80), (0.78, -0.12, 1.80), CRANE_LAMP[0]], 0.014, 24, 10, 4)), 0.2, ring=True)
    shade(part, None, *CRANE_LAMP)
    return part.build()


def crane_steel(material):
    part = Big("Steel", material)
    sheave(part, (1.45, 0, 2.10), 0.105, 0.06, LOOK)
    disc(part, (1.45, 0, 2.10), 0.034, 0.33, LOOK, 20)
    for x in (-0.24, 0.24):
        for y in (-0.24, 0.24):
            screwed(part, 0.026, (x, y, 0.045), UP)
    for s in (-1, 1):
        for x, z in ((-0.02, 1.52), (0.72, 1.70)):
            screwed(part, 0.030, (x, s * 0.155, z), LOOK if s < 0 else (0, 0, 90))
    # the rope from its drum over the jib, and down to the hook
    spoke(part, (-0.27, 0, 0.72), (-0.10, 0, 1.78), 0.011, 0.5, 10)
    spoke(part, (-0.10, 0, 1.775), (1.42, 0, 2.205), 0.011, 0.5, 10)
    sheave(part, (-0.08, 0, 1.70), 0.075, 0.05, LOOK)
    spoke(part, (1.548, 0, 2.10), (1.548, 0, 2.06), 0.011, 0.5, 10)
    spoke(part, (1.548, 0, 2.065), (HOOK[0], 0, HOOK[2] + 0.02), 0.011, 0.5, 10)
    return part.build()


def crane_light(material):
    part = Big("Lights", material)
    shade(None, part, *CRANE_LAMP)
    return part.build()


# ---------------------------------------------------------------- the digger, hanging from its chains
CAB, FLOOR, TRACK = -0.42, -0.86, -1.02  # the heights of the top of the cab, of the deck, and of the middle of the tracks


def link(part, at, long, turn, wire=0.011):
    a = np.arange(16) / 16 * 2 * math.pi
    line = np.stack([0.020 * np.cos(a), np.zeros(16), (long / 2 - 0.02) * np.sign(np.sin(a)) * (np.abs(np.sin(a)) > 1e-6) + 0.020 * np.sin(a)], -1)
    line = moved(line, (0, 0, 0), turn)
    rings = []
    for k in range(16):
        t = line[(k + 1) % 16] - line[k - 1]
        t /= np.linalg.norm(t)
        n = np.cross(t, moved(np.array([0, 1.0, 0]), (0, 0, 0), turn))
        b = np.cross(t, n)
        c = np.arange(8) / 8 * 2 * math.pi
        rings.append(line[k] + wire * (np.outer(np.cos(c), n) + np.outer(np.sin(c), b)))
    part.grid(np.array(rings + rings[:1]) + np.array(at), 0.6, ring=True)


def chain(part, start, to):
    a, b = np.array(start, float), np.array(to, float)
    d = b - a
    count = max(2, round(np.linalg.norm(d) / 0.062))
    for n in range(count):
        turn = Vector(d / np.linalg.norm(d)).to_track_quat("Z", "Y").to_matrix() @ Matrix.Rotation(math.pi / 2 * (n % 2), 3, "Z")
        link(part, a + d * (n + 0.5) / count, np.linalg.norm(d) / count + 0.030, [math.degrees(v) for v in turn.to_euler("XYZ")])


EYES = [(x, y, CAB + 0.02) for x in (-0.42, 0.02) for y in (-0.17, 0.17)]  # where the chains hold it


def digger_steel(material):
    part = Big("Steel", material)
    ring(part, (0, 0, -0.03), 0.028, 0.050, 0.030)
    for x, y, z in EYES:
        chain(part, (0.03 * np.sign(x + 0.2), 0.02 * np.sign(y), -0.085), (x, y, z + 0.03))
    for a, b, r in (((0.20, 0, -0.74), (0.44, 0, -0.50), 0.022), ((0.62, 0, -0.37), (0.86, 0, -0.43), 0.020), ((0.955, 0, -0.62), (0.93, 0, -0.80), 0.016)):
        spoke(part, a, b, r, 0.7)
    for x, z, r in ((0.12, -0.70, 0.040), (0.55, -0.37, 0.036), (0.88, -0.50, 0.036), (0.90, -0.92, 0.030)):
        disc(part, (x, 0, z), r, 0.19, LOOK, 20)
    for s in (-1, 1):  # the wheels in its tracks
        for x in (-0.42, 0.42):
            disc(part, (x, s * 0.29, TRACK), 0.085, 0.165, LOOK, 28)
            disc(part, (x, s * 0.29, TRACK), 0.036, 0.185, LOOK, 18)
        for x in np.linspace(-0.25, 0.25, 4):
            disc(part, (x, s * 0.29, TRACK - 0.055), 0.042, 0.165, LOOK, 18)
    for n in range(5):  # the teeth of its bucket
        part.solid(block((0.024, 0.026, 0.085), 0.004), (0.735, -0.10 + n * 0.05, -1.055), (0, -24, 0), 0.8)
    return part.build()


def digger_iron(material):
    part = Big("Iron", material)
    ring(part, (0, 0, -0.03), 0.0285, 0.030, 0.012)
    for s in (-1, 1):
        part.solid(block((0.80, 0.07, 0.10), 0.010), (0, s * 0.29, TRACK), wear=0.2)
        board(part, 0.30, 0.20, 0.09, 0, s * 0.13, TRACK + 0.02)
    part.grid(standing([(TRACK, 0.0001), (TRACK, 0.17), (FLOOR + 0.01, 0.20), (FLOOR + 0.01, 0.0001)], (0, 0, 0), 36, 0.004), 0.2, ring=True)
    # the bucket, open towards the tracks
    curl = [(0.93, -0.80), (1.03, -0.86), (1.055, -0.97), (0.99, -1.07), (0.87, -1.10), (0.75, -1.06)]
    line = smooth_path([(x, 0, z) for x, z in curl], 26, 4)
    part.grid(closed(sweep(line, squared(0.135, 0.011, 8, 24), (0, 1, 0))), 0.6, ring=True)
    side = [(x, z) for x, _, z in line[::3]] + [(0.755, -1.055), (0.86, -0.86)]
    for y in (-0.128, 0.128):
        part.solid(plate(side, 0.016, 0.003, 1), (0, y, 0), FRONT, 0.6)
    spoke(part, (-0.50, 0.17, -0.55), (-0.50, 0.17, -0.40), 0.026)  # its exhaust
    for x, y, z in EYES:
        ring(part, (x, y, z), 0.014, 0.034, 0.018)
    return part.build()


def digger_coat(material):
    part = Big("Yellow", material)
    part.solid(plate(box(-0.60, 0.26, -0.29, 0.29, 0.06), 0.050, 0.010), (0, 0, FLOOR + 0.035), wear=0.3)  # the deck
    part.solid(plate(rounded([(-0.60, FLOOR + 0.06, 0.03), (-0.16, FLOOR + 0.06, 0), (-0.16, FLOOR + 0.30, 0), (-0.60, FLOOR + 0.30, 0.09)]), 0.56, 0.016, 3), (0, 0, 0), FRONT, 0.3)  # the engine under its hood
    x0, x1, y0, y1 = -0.15, 0.20, -0.285, 0.0  # the cab, at the customer's side
    for x, lean in ((x0 + 0.02, 0), (x1 - 0.02, 0)):
        for y in (y0 + 0.02, y1 - 0.02):
            board(part, 0.040, 0.040, CAB - FLOOR - 0.04, x, y, (CAB + FLOOR) / 2 + 0.02, 0.005, 0.3)
    board(part, x1 - x0 + 0.03, y1 - y0 + 0.03, 0.035, (x0 + x1) / 2, (y0 + y1) / 2, CAB, 0.010, 0.3)
    for y in (y0 + 0.02, y1 - 0.02):
        board(part, x1 - x0 - 0.04, 0.030, 0.13, (x0 + x1) / 2, y, FLOOR + 0.12, 0.004, 0.3)
    board(part, 0.030, y1 - y0 - 0.04, 0.13, x1 - 0.02, (y0 + y1) / 2, FLOOR + 0.12, 0.004, 0.3)
    for y in (-0.17, 0.17):  # what the chains hold behind the cab
        board(part, 0.05, 0.05, 0.17, -0.42, y, CAB - 0.075, 0.006)
    board(part, 0.05, 0.05, CAB - FLOOR - 0.06, 0.02, 0.17, (CAB + FLOOR) / 2 + 0.03, 0.006)
    # the boom and the stick
    part.solid(plate([(0.06, -0.77), (0.17, -0.77), (0.42, -0.46), (0.58, -0.41), (0.90, -0.54), (0.92, -0.48), (0.87, -0.45), (0.58, -0.30), (0.36, -0.36), (0.07, -0.66)], 0.090, 0.012, 2), (0, 0.055, 0), FRONT, 0.4)
    part.solid(plate([(0.84, -0.42), (0.92, -0.42), (0.965, -0.56), (0.935, -0.94), (0.87, -0.94), (0.84, -0.56)], 0.070, 0.010, 2), (0, 0.055 - 0.082, 0), FRONT, 0.4)
    return part.build()


def digger_dark(material):
    part = Big("Dark", material)
    for s in (-1, 1):  # the tracks: a band round the wheels with its cleats
        a = np.radians(np.linspace(-90, 90, 14))
        half = [(0.42 + 0.125 * math.cos(t), TRACK + 0.125 * math.sin(t)) for t in a]
        loop = np.array(half + [(-x, 2 * TRACK - z) for x, z in half])
        inner = np.array([(x - 0.028 * n[0], z - 0.028 * n[1]) for (x, z), n in zip(loop, [(math.cos(t), math.sin(t)) for t in a] + [(-math.cos(t), -math.sin(t)) for t in a])])
        y0, y1 = s * 0.29 - 0.085, s * 0.29 + 0.085
        put = lambda p, y: np.stack([p[:, 0], np.full(len(p), y), p[:, 1]], -1)
        rows = np.array([put(loop, y0), put(loop, y1), put(inner, y1), put(inner, y0), put(loop, y0)])
        part.grid(rows, 0.3, ring=True)
        close = np.concatenate([loop, loop[:1]])
        far = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(close, axis=0), axis=1))])
        for q in np.linspace(0, far[-1], 34, endpoint=False):
            x, z = np.interp(q, far, close[:, 0]), np.interp(q, far, close[:, 1])
            x2, z2 = np.interp(q + 0.01, far, close[:, 0]), np.interp(q + 0.01, far, close[:, 1])
            part.solid(block((0.034, 0.182, 0.020), 0.003, 1), (x, s * 0.29, z), (0, -math.degrees(math.atan2(z2 - z, x2 - x)), 0), 0.4)
    # the panes of the cab, the grille of the engine, and hoses along the boom
    for y in (-0.268, -0.018):
        board(part, 0.29, 0.010, 0.25, 0.025, y, CAB - 0.14, 0.002)
    for x in (-0.128, 0.182):
        board(part, 0.010, 0.22, 0.25, x, -0.143, CAB - 0.14, 0.002)
    for n in range(5):
        board(part, 0.26, 0.012, 0.016, -0.38, -0.282, FLOOR + 0.11 + n * 0.034, 0.003)
    part.grid(closed(pipe([(0.12, 0.105, -0.66), (0.34, 0.112, -0.36), (0.58, 0.112, -0.31), (0.80, 0.09, -0.40), (0.88, 0.02, -0.56)], 0.011, 40, 10, 8)), 0.2, ring=True)
    return part.build()


# ---------------------------------------------------------------- all of it
YELLOW = (0.66, 0.330, 0.030)
PAINTS = COATS | {"yellow": lambda: painted("Yellow coat", YELLOW, chipped=2.2, soil=0.28), "worn": lambda: painted("Worn orange", ORANGE, chipped=2.2, soil=0.28), "rope": lambda: painted("Rope", (0.46, 0.31, 0.15), gloss=0.80, chipped=0.3), "rust": lambda: metal("Old steel", (0.40, 0.37, 0.34), (0.34, 0.60), soil=0.30)}
WARM = (1.0, 0.72, 0.40)
MODELS = {  # what it is made of, what shines on it, how small it is built, how wide its picture is and what it is looked at from
    "BigTools": (((tools_handle, "yellow"), (tools_steel, "rust"), (tools_iron, "iron")), ((tools_light, ("M_BigToolsLight", WARM, 8.0)),), 1 / 4, 2048,
        (("tools", (0.2, -4.2, 0.5), (0, 0, 0.85), 42), ("tools_side", (2.6, -2.8, 1.6), (0, 0, 0.8), 42), ("tools_back", (-2.2, 3.4, 1.8), (0, 0, 0.8), 42))),
    "BigGear": (((biglamp_coat, "worn"), (biglamp_iron, "iron"), (biglamp_steel, "steel"), (biglamp_dark, "dark"), (dynamite_red, "red"), (dynamite_cream, "cream"), (gear_rope, "rope")), ((biglamp_glass, ("M_BigGearLight", WARM, 4.0)),), 1 / 4, 2048,
        (("lamp", (0.4, -3.8, 0.3), (0, 0, 0.66), 42), ("lamp_side", (2.6, -2.6, 1.3), (0, 0, 0.66), 42), ("lamp_back", (-2.2, 3.0, 1.5), (0, 0, 0.66), 42))),
    "BigCrane": (((crane_coat, "yellow"), (crane_iron, "iron"), (crane_steel, "steel")), ((crane_light, ("M_BigCraneLight", WARM, 8.0)),), 1 / 4, 2048,
        (("crane", (0.6, -5.2, 0.6), (0.65, 0, 1.1), 40), ("crane_back", (-2.4, 4.2, 2.2), (0.5, 0, 1.1), 40))),
    "BigDigger": (((digger_coat, "worn"), (digger_iron, "iron"), (digger_steel, "steel"), (digger_dark, "dark")), (), 1 / 4, 2048,
        (("digger", (0.2, -4.0, 0.7), (0.15, 0, 0.65), 46), ("digger_side", (2.4, -2.6, 1.5), (0.15, 0, 0.6), 46), ("digger_back", (-2.2, 2.8, 1.4), (0.15, 0, 0.6), 46)))}

for name, (body, shining, small, side, views) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    if name == "BigDigger" and arguments()[1] == "look":
        for o in parts:  # above the ground of the picture
            o.location = (0, 0, 1.25 * small)
    machine(name, parts, plain, [paints[key] for _, key in body], views, (WARM, 40, (0.6, -2.2, 2.6)), side)
