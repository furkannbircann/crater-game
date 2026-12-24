"""Models the bucket hoist in the pieces that the game moves, and bakes them.

blender -b --factory-startup -P make_hoist.py -- <folder> look|bake     ONLY="HoistHead HoistJib" picks models, or views when looking

Metres. The hoist looks along -Y with its hopper behind it, and everything above the tower turns about Z. The boom is made of equal
pieces, so that the game can give it any length.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

SIDE = (90, 0, 90)  # stands a plate up so that its outline is Y and Z
FOOT, HEAD, PLATE = 0.30, 4.60, 4.70  # the legs run between the first two, the tower ends at the third
BACK, RIM = 1.80, 1.95  # the hopper's middle and its rim
CHORD, TOP, HALF = 5.30, 5.95, 0.34  # the boom's lower tubes, its upper one, and how far the lower ones are from the middle
ROOT, SECTION = -0.90, 1.25  # where the boom's equal pieces start, and how long one is
RAIL = 5.275  # what the trolley's wheels run on
WINCH, MAST = (0, 0.95, 5.55), (0, 0.05, 6.90)
TRUNNION = 0.50  # the bucket tips about this height


def leg(a, b, z):
    h = 0.98 - 0.26 * (z - FOOT) / (HEAD - FOOT)
    return np.array([a * h, b * h, z])


def on_leg(part, shape, a, b, wear=0.2):
    """Puts a piece on a leg and leans it with it. Its X and Y are measured from the leg's middle, its Z from the ground."""
    points = shape[0].copy()
    points[:, :2] += np.array([leg(a, b, z)[:2] for z in points[:, 2]])
    part.solid((points, shape[1]), wear=wear)


def way(start, to):
    """The middle, the length and the turn of a straight piece that is modelled along X."""
    a, b = np.array(start, float), np.array(to, float)
    d = b - a
    long = np.linalg.norm(d)
    return (a + b) / 2, long, -math.degrees(math.asin(d[2] / long)), math.degrees(math.atan2(d[1], d[0]))


def bar(part, start, to, wide, tall, bevel=0.008, wear=0.2, roll=0):
    at, long, up, round_ = way(start, to)
    part.solid(block((long, wide, tall), bevel), at, (roll, up, round_), wear)


def rolled(part, outline, start, to, roll=0, bevel=0.003, wear=0.2):
    """A steel section of this outline between two points."""
    at, long, up, round_ = way(start, to)
    points, faces = plate(outline, long, bevel, 1)
    part.solid((moved(points, (0, 0, 0), SIDE), faces), at, (roll, up, round_), wear)


def ell(s, t=0.012):
    return [(-s / 2, -s / 2), (s / 2, -s / 2), (s / 2, -s / 2 + t), (-s / 2 + t, -s / 2 + t), (-s / 2 + t, s / 2), (-s / 2, s / 2)]


def eye(w, h, f=0.022, t=0.016):
    a, b, c, d = w / 2, h / 2, t / 2, h / 2 - f
    return [(-a, -b), (a, -b), (a, -d), (c, -d), (c, d), (a, d), (a, b), (-a, b), (-a, d), (-c, d), (-c, -d), (-a, -d)]


def disc(part, at, radius, thick, turn=(0, 0, 0), sides=32, b=0.004, wear=0.3):
    part.grid(moved(lathe([(-thick / 2, 0.0001), (-thick / 2, radius), (thick / 2, radius), (thick / 2, 0.0001)], sides, b, light=sides < 24), at, turn), wear, ring=True)


def sheave(part, at, radius, thick=0.05, turn=(0, 0, 0)):
    t = thick / 2
    part.grid(moved(lathe([(-t, 0.0001), (-t, radius), (-t * 0.55, radius), (-t * 0.2, radius - 0.022), (t * 0.2, radius - 0.022), (t * 0.55, radius), (t, radius), (t, 0.0001)], 36, 0.002, light=True), at, turn), 0.6, ring=True)


# ---------------------------------------------------------------- the chute through the tower
LIP, SLOPE = (0, -1.55, 3.17), -23.0
LONG = 2.85 / math.cos(math.radians(SLOPE))


def trough(s):
    """Half its width this far down."""
    return 0.58 + 0.70 * max(0.0, 1 - s / 0.62)


def lay(part, shape, at, turn=(0, 0, 0), wear=0.0):
    """Puts a piece on the chute, as if it lay flat with its lip at the origin."""
    part.solid((moved(moved(shape[0], at, turn), LIP, (SLOPE, 0, 0)), shape[1]), wear=wear)


def chute_steel(part):
    edge = [(trough(s), s) for s in (0, 0.62, LONG)]
    lay(part, plate(edge + [(-x, s) for x, s in edge[::-1]], 0.016, 0.002, 1), (0, 0, 0), wear=0.7)
    for a in (-1, 1):
        for (x0, s0), (x1, s1), low in ((edge[0], edge[1], 0.10), (edge[1], edge[2], 0.33)):
            long, turn = math.hypot(x1 - x0, s1 - s0), math.degrees(math.atan2(s1 - s0, a * (x1 - x0)))
            side = plate([(-long / 2, 0), (long / 2, 0), (long / 2, 0.33), (-long / 2, low)], 0.014, 0.002, 1)
            lay(part, (moved(side[0], (0, 0, 0), FRONT), side[1]), (a * (x0 + x1) / 2, (s0 + s1) / 2, 0), (0, 0, turn), 0.6)


def chute_iron(part):
    for s in (0.20, 0.62, 1.10, 1.60, 2.10, 2.60):
        lay(part, block((2 * trough(s) + 0.10, 0.045, 0.060), 0.004), (0, s, -0.038))
    for s in (0.62, 1.10, 1.60, 2.10, 2.60):
        for a in (-1, 1):
            lay(part, block((0.030, 0.045, 0.34), 0.004), (a * (trough(s) + 0.024), s, 0.16))
    # what shakes it, and the arms it rests on
    for a in (-1, 1):
        for z in (2.02, 2.74):
            y = -0.83 if z > 2.4 else 0.86
            bar(part, leg(a, math.copysign(1, y), z), (a * 0.60, y, z), 0.055, 0.055)
            part.grid(standing([(z + 0.025, 0.0001), (z + 0.025, 0.045), (z + 0.085, 0.045), (z + 0.085, 0.0001)], (a * 0.61, y, 0), 18, 0.004), ring=True)


# ---------------------------------------------------------------- the tower and the hopper
def tower_orange(material):
    part = Big("Orange", material)
    for a in (-1, 1):
        for b in (-1, 1):
            points, faces = block((0.17, 0.17, HEAD - FOOT), 0.016)
            on_leg(part, (moved(points, (0, 0, (HEAD + FOOT) / 2)), faces), a, b, 0.3)
        for z in (1.70, 3.62):
            bar(part, leg(a, -1, z), leg(a, 1, z), 0.09, 0.11, 0.008)
            bar(part, leg(-1, a, z), leg(1, a, z), 0.09, 0.11, 0.008)
        for low, high in ((0.42, 1.62), (1.78, 3.54), (3.70, 4.42)):  # crossed braces, one just inside the other
            for b, off in ((-1, 0.030), (1, -0.030)):
                s, t = leg(a, -b, low + 0.06), leg(a, b, high - 0.06)
                rolled(part, ell(0.070), s + [a * off, 0, 0], t + [a * off, 0, 0], 0 if b < 0 else 180)
                if low > 3:
                    s, t = leg(-b, a, low + 0.06), leg(b, a, high - 0.06)
                    rolled(part, ell(0.070), s + [0, a * off, 0], t + [0, a * off, 0], 0 if b < 0 else 180)
        bar(part, (a * 0.80, -0.88, 4.52), (a * 0.80, 0.88, 4.52), 0.10, 0.155, 0.010)
        bar(part, (-0.745, a * 0.80, 4.52), (0.745, a * 0.80, 4.52), 0.10, 0.155, 0.010)
        # the hopper's legs
        for y in (BACK - 0.52, BACK + 0.52):
            rolled(part, eye(0.12, 0.12, 0.014, 0.012), (a * 0.98, y, 0.30), (a * 0.98, y, RIM - 0.10), 90)
        rolled(part, ell(0.060), (a * 0.98, BACK - 0.48, 0.45), (a * 0.98, BACK + 0.48, 1.50), 0)
        rolled(part, ell(0.060), (a * 0.955, BACK + 0.48, 0.45), (a * 0.955, BACK - 0.48, 1.50), 180)
    band = [(RIM - 0.24, 0.985), (RIM - 0.24, 1.012), (RIM - 0.02, 1.012), (RIM + 0.012, 1.028), (RIM + 0.030, 1.005), (RIM + 0.016, 0.955), (RIM - 0.012, 0.955), (RIM - 0.012, 0.986), (RIM - 0.24, 0.985)]
    part.grid(standing(band, (0, BACK, 0), 72, 0.006), ring=True)
    # the ladder's cage
    for z in (2.75, 3.35, 3.95, 4.50):
        x = -(0.98 - 0.26 * (z - FOOT) / (HEAD - FOOT)) - 0.17
        a = np.linspace(-math.pi / 2, math.pi / 2, 19)
        hoop = [(x, 0.24, z)] + [(x - 0.16 - 0.30 * math.cos(t), -0.30 * math.sin(t), z) for t in a] + [(x, -0.24, z)]
        rows = sweep(np.array(hoop), squared(0.026, 0.006, 4.0, 12), (0, 0, 1))
        part.grid(rows, 0.3, ring=True)
        for end in (0, -1):
            part.grid(cap(rows[end]), 0.3, ring=True)
    for t in (-0.95, -0.32, 0.32, 0.95):
        ends = [(-(0.98 - 0.26 * (z - FOOT) / (HEAD - FOOT)) - 0.33 - 0.292 * math.cos(t), 0.292 * math.sin(t), z) for z in (2.72, 4.53)]
        bar(part, ends[0], ends[1], 0.034, 0.008, 0.002)
    return part.build()


def tower_iron(material):
    part = Big("Iron", material)
    for a in (-1, 1):
        rolled(part, eye(0.20, 0.34), (a * 0.98, -1.17, 0.13), (a * 0.98, 2.56, 0.13))
        for y in (-0.98, 0.98, BACK - 0.52, BACK + 0.52):  # stiffeners in the skids, under what stands on them
            for s in (-1, 1):
                part.solid(block((0.085, 0.016, 0.292), 0.002), (a * 0.98 + s * 0.052, y, 0.13))
            part.solid(block((0.27, 0.27, 0.022), 0.004), (a * 0.98, y, 0.311))
    for y in (-1.10, 0.0, 1.06, 2.40):
        rolled(part, eye(0.13, 0.24), (-0.972, y, 0.15), (0.972, y, 0.15))
    part.solid(block((1.74, 2.16, 0.020), 0.004), (0, 0, 0.285))
    # gussets where the braces meet the legs
    corner = plate([(-0.055, -0.16), (0.16, -0.16), (0.20, -0.10), (0.20, 0.10), (0.16, 0.16), (-0.055, 0.16)], 0.014, 0.002, 1)
    for a in (-1, 1):
        for b in (-1, 1):
            for z in (0.50, 1.70, 3.62):
                on_leg(part, (moved(corner[0], (a * 0.091, 0, z), (90, 0, -90 * b)), corner[1]), a, b)
            for z in (3.62, 4.36):
                on_leg(part, (moved(corner[0], (0, b * 0.091, z), (90, 0, 180 if a > 0 else 0)), corner[1]), a, b)
    part.solid(plate(box(-0.90, 0.90, -0.90, 0.90, 0.06), 0.09, 0.010), (0, 0, PLATE - 0.050))
    # the ring that the top turns on
    part.grid(standing([(PLATE - 0.01, 0.52), (PLATE - 0.01, 0.78), (PLATE + 0.045, 0.78), (PLATE + 0.055, 0.70), (PLATE + 0.10, 0.70), (PLATE + 0.10, 0.52), (PLATE - 0.01, 0.52)], (0, 0, 0), 64, 0.005), ring=True)
    # the hopper's ribs, neck and gate
    for n in range(8):
        a = math.radians(n * 45 + 22.5)
        fin = plate([(0.262, 0.62), (0.985, RIM - 0.24), (1.010, RIM - 0.24), (1.010, RIM - 0.34), (0.330, 0.62)], 0.016, 0.002, 1)
        part.solid(fin, (0, BACK, 0), (90, 0, math.degrees(a)))
    for z, r in ((1.14, 0.632),):
        part.grid(standing([(z - 0.035, r - 0.020), (z - 0.035, r + 0.060), (z + 0.035, r + 0.075), (z + 0.035, r + 0.020), (z - 0.035, r - 0.020)], (0, BACK, 0), 48, 0.004), ring=True)
    part.solid(plate(box(-0.36, 0.36, -0.36, 0.36, 0.03), 0.030, 0.004), (0, BACK, 0.575))
    part.solid(plate(box(-0.36, 0.36, -0.36, 0.36, 0.03), 0.030, 0.004), (0, BACK, 0.500))
    for a in (-1, 1):
        for y in (BACK - 0.52, BACK + 0.52):  # they hold the rim
            part.solid(plate([(0, 0), (0.14, 0), (0.14, 0.13), (0, 0.13)], 0.030, 0.004, 1), (a * 0.985, y, RIM - 0.235), (90, 0, 180 if a > 0 else 0))
            part.solid(block((0.17, 0.17, 0.020), 0.004), (a * 0.98, y, RIM - 0.095))
    chute_iron(part)
    return part.build()


def tower_steel(material):
    part = Big("Steel", material)
    cone = [(0.49, 0.20), (0.49, 0.262), (0.62, 0.262), (RIM - 0.24, 0.975), (RIM - 0.01, 0.990), (RIM - 0.01, 0.966), (RIM - 0.24, 0.950), (0.63, 0.236), (0.60, 0.20), (0.49, 0.20)]
    part.grid(standing(cone, (0, BACK, 0), 72, 0.006), 0.4, ring=True)
    part.solid(block((0.50, 0.95, 0.022), 0.003), (0, BACK + 0.20, 0.5375), wear=0.7)  # the gate that shuts it
    chute_steel(part)
    # the ladder
    rail = lambda z: -(0.98 - 0.26 * (z - FOOT) / (HEAD - FOOT)) - 0.17
    for y in (-0.22, 0.22):
        bar(part, (rail(0.38), y, 0.38), (rail(4.95), y, 4.95), 0.022, 0.055, 0.004, 0.5)
    for z in np.arange(0.58, 4.75, 0.28):
        spoke(part, (rail(z), -0.22, z), (rail(z), 0.22, z), 0.013, 0.8, 8)
    gear(part, 0.70, 0.075, 60, (0, 0, PLATE + 0.140), UP)
    for n in range(20):
        a = n * math.pi / 10
        screwed(part, 0.018, (0.742 * math.cos(a), 0.742 * math.sin(a), PLATE + 0.046), UP)
    for a in (-1, 1):
        for b in (-1, 1):
            for z in (0.50, 1.70, 3.62):
                for dy, dz in ((-0.02, 0.10), (-0.02, -0.10), (0.12, 0.07), (0.12, -0.07)):
                    x, y, _ = leg(a, b, z + dz)
                    screwed(part, 0.015, (x + a * 0.099, y - b * dy, z + dz), (0, 0, 0 if a > 0 else 180))
            for dx in (-0.105, 0.105):
                for dy in (-0.105, 0.105):
                    screwed(part, 0.014, (a * 0.98 + dx, b * 0.98 + dy, 0.323), UP)
    # the rod that moves the gate
    spoke(part, (0, BACK + 0.62, 0.5375), (0, BACK + 0.74, 0.5375), 0.018, 0.8)
    return part.build()


def tower_teal(material):
    part = Big("Teal", material)
    # the engine house in the tower's foot, and what pushes the gate
    part.solid(plate(box(-0.66, 0.66, -0.64, 0.64, 0.05), 1.08, 0.018, 3), (0, 0, 0.86))
    part.solid(plate(box(-0.70, 0.70, -0.68, 0.68, 0.06), 0.06, 0.014, 2), (0, 0, 1.43))
    part.grid(moved(lathe([(0, 0.0001), (0, 0.055), (0.30, 0.055), (0.30, 0.0001)], 24, 0.006), (0, BACK + 0.70, 0.5375), (0, 0, 90)), 0.2, ring=True)
    # the shaker under the chute
    part.grid(moved(lathe([(-0.17, 0.0001), (-0.17, 0.070), (-0.15, 0.082), (0.15, 0.082), (0.17, 0.070), (0.17, 0.0001)], 28, 0.004), moved(np.array([0, 1.35, -0.155]), LIP, (SLOPE, 0, 0))), 0.2, ring=True)
    return part.build()


def tower_cream(material):
    part = Big("Cream", material)
    part.solid(plate(box(-0.21, 0.21, -0.29, 0.29, 0.025), 0.15, 0.010, 2), (-0.36, -0.715, 0.98), FRONT)
    return part.build()


def tower_dark(material):
    part = Big("Dark", material)
    for n in range(8):  # louvres on the engine house
        part.solid(block((0.58, 0.040, 0.012), 0.003, 1), (0.28, -0.648, 0.56 + n * 0.085), (38, 0, 0))
        for a in (-1, 1):
            part.solid(block((0.040, 0.90, 0.012), 0.003, 1), (a * 0.668, 0, 0.56 + n * 0.085), (0, a * 38, 0))
    part.solid(plate(box(-0.17, 0.17, -0.13, 0.13, 0.012), 0.010, 0.002), (-0.36, -0.793, 1.09), FRONT)
    for x in (-0.47, -0.36, -0.25):
        disc(part, (x, -0.797, 0.84), 0.024, 0.030, LOOK, 18, 0.003)
    part.grid(pipe([(-0.36, -0.715, 0.70), (-0.36, -0.72, 0.52), (-0.60, -0.76, 0.40), (-0.84, -0.86, 0.45), (-0.86, -0.84, 1.10), (-0.80, -0.79, 2.40), (-0.70, -0.69, 4.40)], 0.017, 90, 10, 10), ring=True)
    smoke = pipe([(0.46, 0.44, 1.40), (0.46, 0.44, 1.60), (0.46, 0.50, 1.74), (0.46, 0.62, 1.80)], 0.040, 24, 14, 6)
    part.grid(smoke, ring=True)
    part.grid(cap(smoke[-1]), ring=True)
    return part.build()


def tower_warning(material):
    part = Big("Warning", material)
    part.solid(block((2.16, 0.030, 0.235), 0.006), (0, -1.183, 0.14))
    for a in (-1, 1):
        part.solid(block((0.030, 1.70, 0.115), 0.005), (a * 0.862, 0, 4.52))
    part.solid(block((1.70, 0.030, 0.115), 0.005), (0, -0.862, 4.52))
    return part.build()


def tower_status(material):
    part = Big("Status", material)
    part.grid(standing([(1.275, 0.0001), (1.275, 0.034), (1.340, 0.030), (1.355, 0.0001)], (-0.36, -0.735, 0), 20, 0.004), ring=True)
    return part.build()


# ---------------------------------------------------------------- what turns on top of it
CAB = 0.91  # its middle
CAB_FLOOR = 4.97


def head_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(PLATE + 0.185, 0.50), (PLATE + 0.185, 0.755), (PLATE + 0.300, 0.755), (PLATE + 0.300, 0.50), (PLATE + 0.185, 0.50)], (0, 0, 0), 64, 0.006), ring=True)
    part.solid(plate(box(-0.585, 0.585, -0.88, 2.18, 0.05), 0.030, 0.005), (0, 0, 5.105))
    # the counterweight
    for n, y in enumerate((1.78, 1.96, 2.14)):
        part.solid(plate(rounded([(-0.60, 0.0, 0.04), (0.60, 0.0, 0.04), (0.60, 1.02, 0.16), (-0.60, 1.02, 0.16)]), 0.165, 0.016, 2), (0, y, 4.86), FRONT)
    # what the drum hangs between
    stand = plate(rounded([(-0.30, 0, 0), (0.30, 0, 0), (0.115, 0.545, 0.0), (-0.115, 0.545, 0.0)]), 0.035, 0.006)
    for x in (-0.405, 0.405):
        part.solid(stand, (x, WINCH[1], 5.12), SIDE)
        disc(part, (x, WINCH[1], WINCH[2]), 0.085, 0.080, sides=28)
    # the mast's head and its sheave's cheeks
    for x in (-0.055, 0.055):
        part.solid(plate(rounded([(-0.13, -0.16, 0.03), (0.13, -0.16, 0.03), (0.09, 0.14, 0.03), (-0.09, 0.14, 0.03)]), 0.022, 0.004), (x, MAST[1], MAST[2]), SIDE)
    part.solid(block((0.24, 0.20, 0.05), 0.008), (0, MAST[1], MAST[2] - 0.17))
    # feet of the mast and pins of the boom
    for a in (-1, 1):
        part.solid(plate(rounded([(-0.13, 0, 0), (0.13, 0, 0), (0.05, 0.22, 0.0), (-0.05, 0.22, 0.0)]), 0.030, 0.004), (a * 0.415, -0.26, 5.115), SIDE)
        disc(part, (a * 0.38, -0.26, 5.27), 0.035, 0.16, sides=18)
    for y in (-0.92, -0.10):  # under the cab
        part.solid(block((1.02, 0.09, 0.10), 0.008), (0.66, y, 4.925))
    for x, y, z, turn in LAMPS:
        part.solid(block((0.30, 0.13, 0.20), 0.016, 3), (x, y, z), (turn, 0, 0))
        part.solid(block((0.05, 0.05, 0.16), 0.005), (x, y + 0.07, z + 0.12))
    return part.build()


LAMPS = ((0.72, -0.98, 4.76, 28), (1.12, -0.98, 4.76, 28), (-0.44, -0.86, 4.94, 24))


def head_orange(material):
    part = Big("Orange", material)
    for a in (-1, 1):
        rolled(part, eye(0.09, 0.17, 0.016, 0.014), (a * 0.60, -0.90, 5.028), (a * 0.60, 2.24, 5.028))
        # the mast
        bar(part, (a * 0.36, -0.26, 5.30), (a * 0.075, MAST[1], MAST[2] - 0.13), 0.085, 0.085, 0.010, 0.3)
        spoke(part, (a * 0.075, MAST[1] + 0.02, MAST[2] - 0.08), (a * 0.47, 1.62, 5.14), 0.026, 0.3)
        # the boom's root
        bar(part, (a * HALF, 0.02, CHORD), (a * HALF, ROOT, CHORD), 0.090, 0.090, 0.010, 0.3)
        bar(part, (a * HALF, -0.12, CHORD + 0.02), (a * 0.02, ROOT + 0.01, TOP - 0.02), 0.055, 0.055, 0.006, 0.2)
        # a rail to hold on to
        for y in (0.42, 1.02, 1.62) if a > 0 else (-0.80, -0.20, 0.42, 1.02, 1.62):
            spoke(part, (a * 0.585, y, 5.11), (a * 0.585, y, 6.02), 0.017, 0.5, 10)
        for z in (5.56, 6.02):
            spoke(part, (a * 0.585, 0.42 if a > 0 else -0.80, z), (a * 0.585, 1.62, z), 0.017, 0.7, 10)
    bar(part, (-0.235, -0.085, 5.98), (0.235, -0.085, 5.98), 0.055, 0.055, 0.006)
    # the winch's gear case and its motor's feet
    case = rounded([(-0.21, -0.22, 0.10), (0.62, -0.30, 0.10), (0.62, 0.02, 0.10), (-0.21, 0.22, 0.10)])
    part.solid(plate(case, 0.12, 0.018, 3), (0.505, WINCH[1], WINCH[2]), SIDE)
    return part.build()


def head_teal(material):
    part = Big("Teal", material)
    motor = [(-0.30, 0.0001), (-0.30, 0.105), (-0.27, 0.130), (-0.20, 0.130)] + [(x + d, r) for x in np.arange(-0.18, 0.17, 0.04) for d, r in ((0, 0.150), (0.022, 0.150), (0.024, 0.134), (0.038, 0.134))] + [(0.20, 0.13), (0.24, 0.13), (0.24, 0.0001)]
    part.grid(moved(lathe(motor, 32, 0.003, light=True), (0.20, 1.44, 5.40)), 0.2, ring=True)
    part.solid(block((0.40, 0.22, 0.16), 0.010), (0.18, 1.44, 5.19))
    # what feeds it
    part.solid(plate(box(-0.17, 0.17, -0.30, 0.30, 0.02), 0.20, 0.010), (-0.40, 0.10, 5.42), FRONT)
    return part.build()


def cab_side():
    return [(-0.90, 0.0), (-1.06, 0.50), (-0.88, 1.28), (0.02, 1.28), (0.02, 0.0)]


def head_cream(material):
    part = Big("Cream", material)
    part.solid(plate(cab_side(), 0.80, 0.026, 3), (CAB, 0, CAB_FLOOR), SIDE)
    part.solid(plate(box(-0.46, 0.46, -1.02, 0.08, 0.06), 0.060, 0.018, 3), (CAB, 0, CAB_FLOOR + 1.305))
    part.solid(block((0.42, 0.46, 0.13), 0.022, 3), (CAB + 0.02, -0.36, CAB_FLOOR + 1.395))  # its cooler
    return part.build()


PANES = {  # each pane of the cab: its outline, where it is and how it is turned
    "upper": (box(-0.33, 0.33, -0.335, 0.335, 0.04), (CAB, -0.970, CAB_FLOOR + 0.89), (90 - 13.0, 0, 0)),
    "lower": (box(-0.33, 0.33, -0.175, 0.175, 0.04), (CAB, -0.982, CAB_FLOOR + 0.255), (90 + 17.7, 0, 0)),
    "back": (box(-0.24, 0.24, -0.22, 0.22, 0.04), (CAB, 0.020, CAB_FLOOR + 0.86), (90, 0, 180))}


def pane(part, grow, thick):
    for outline, at, turn in PANES.values():
        part.solid(plate([(x + math.copysign(grow, x), y + math.copysign(grow, y)) for x, y in outline], thick, 0.004, 1), at, turn, 0.3)
    side = [(-0.94, 0.52), (-0.80, 1.17), (-0.47, 1.17), (-0.47, 0.52)], [(-0.36, 0.52), (-0.36, 1.17), (-0.08, 1.17), (-0.08, 0.52)]
    for a in (-1, 1):
        for outline in side:
            middle = np.mean(outline, 0)
            part.solid(plate([tuple(p + np.sign(p - middle) * grow) for p in np.array(outline)], thick, 0.004, 1), (CAB + a * 0.400, 0, CAB_FLOOR), SIDE, 0.3)


def head_glass(material):
    part = Big("Glass", material)
    pane(part, 0.0, 0.034)
    return part.build()


def head_dark(material):
    part = Big("Dark", material)
    pane(part, 0.028, 0.022)
    # a wiper, a door's handle, the cooler's slots, hoses along the deck
    bar(part, (CAB - 0.02, -1.080, CAB_FLOOR + 0.545), (CAB + 0.20, -0.985, CAB_FLOOR + 1.00), 0.014, 0.012, 0.002)
    for a in (-1, 1):
        part.solid(block((0.030, 0.13, 0.026), 0.006), (CAB + a * 0.418, -0.30, CAB_FLOOR + 0.42))
    for n in range(4):
        part.solid(block((0.34, 0.012, 0.012), 0.002, 1), (CAB + 0.02, -0.593, CAB_FLOOR + 1.355 + n * 0.026))
    part.grid(pipe([(-0.40, 0.20, 5.24), (-0.42, 0.34, 5.15), (-0.30, 0.42, 5.135), (-0.05, 1.20, 5.135), (0.02, 1.36, 5.16), (0.04, 1.44, 5.26)], 0.020, 60, 10, 10), ring=True)
    part.grid(pipe([(-0.30, 0.10, 5.24), (-0.28, 0.02, 5.15), (0.20, -0.04, 5.14), (0.48, -0.10, 5.14), (0.56, -0.12, 5.20)], 0.016, 50, 10, 10), ring=True)
    for x, y, z, turn in LAMPS:
        part.solid(block((0.264, 0.020, 0.164), 0.006, 1), moved(np.array([0, -0.062, 0]), (x, y, z), (turn, 0, 0)), (turn, 0, 0))
    return part.build()


def head_steel(material):
    part = Big("Steel", material)
    sheave(part, MAST, 0.12, 0.060)
    disc(part, MAST, 0.030, 0.17, sides=18)
    for y in (1.78, 2.14):  # rods through the counterweight, and eyes to lift it by
        for x in (-0.36, 0.36):
            a = np.linspace(0, 2 * math.pi, 21)
            part.grid(sweep(np.array([(x + 0.045 * math.sin(t), y, 5.93 - 0.045 * math.cos(t)) for t in a[:-1]] + [(x, y, 5.885)]), squared(0.012, 0.012, 2.0, 8), (0, 1, 0)), 0.5, ring=True)
    for x in (-0.44, 0.44):
        for z in (5.05, 5.65):
            spoke(part, (x, 1.68, z), (x, 2.25, z), 0.022, 0.6)
    for n in range(16):
        a = (n + 0.5) * math.pi / 8
        if abs(math.cos(a)) > 0.92:  # the deck hides the others
            screwed(part, 0.017, (0.705 * math.cos(a), 0.705 * math.sin(a), PLATE + 0.300), UP)
    for a in (-0.14, 0.0, 0.14):  # on the gear case
        screwed(part, 0.013, (0.565, WINCH[1] + a, WINCH[2] + 0.10), (0, 0, 0))
        screwed(part, 0.013, (0.565, WINCH[1] + a, WINCH[2] - 0.15), (0, 0, 0))
    disc(part, (0.572, WINCH[1], WINCH[2]), 0.060, 0.030, sides=28)
    disc(part, (0.572, 1.44, 5.40), 0.045, 0.030, sides=28)
    return part.build()


def head_warning(material):
    part = Big("Warning", material)
    part.solid(block((1.08, 0.020, 0.20), 0.005), (0, 2.232, 5.34))
    return part.build()


def head_lights(material):
    part = Big("Lights", material)
    for x, y, z, turn in LAMPS:
        part.solid(plate(box(-0.112, 0.112, -0.062, 0.062, 0.012), 0.012, 0.003), moved(np.array([0, -0.074, 0]), (x, y, z), (turn, 0, 0)), (90 + turn, 0, 0))
    return part.build()


def head_beacon(material):
    part = Big("Beacon", material)
    part.grid(standing([(MAST[2] + 0.13, 0.0001), (MAST[2] + 0.13, 0.048), (MAST[2] + 0.22, 0.042), (MAST[2] + 0.245, 0.0001)], (0, MAST[1], 0), 22, 0.006), ring=True)
    return part.build()


# ---------------------------------------------------------------- the boom, from a piece's start along -Y
def frame(part, y):
    """What ties the three tubes together. No two bars end in the same point, as those would be welded into one."""
    spoke(part, (-HALF, y, CHORD), (HALF, y, CHORD), 0.026, 0.2, 10)
    for a in (-1, 1):
        spoke(part, (a * (HALF - 0.004), y, CHORD + 0.012), (a * 0.012, y, TOP - 0.006), 0.024, 0.2, 10)


def jib_orange(material):
    part = Big("Orange", material)
    for a in (-1, 1):
        bar(part, (a * HALF, 0, CHORD), (a * HALF, -SECTION, CHORD), 0.090, 0.090, 0.008, 0.3)
        spoke(part, (a * HALF, -0.02, CHORD + 0.03), (a * 0.012, -SECTION / 2, TOP - 0.02), 0.022, 0.2, 10)
        spoke(part, (a * 0.012, -SECTION / 2, TOP - 0.02), (a * HALF, -SECTION + 0.02, CHORD + 0.03), 0.022, 0.2, 10)
    spoke(part, (0, 0, TOP), (0, -SECTION, TOP), 0.047, 0.3, 16)
    spoke(part, (-HALF, -0.05, CHORD), (HALF, -SECTION + 0.05, CHORD), 0.018, 0.2, 10)
    frame(part, -0.045)
    return part.build()


def jib_iron(material):
    part = Big("Iron", material)
    for y in (-0.011, -SECTION + 0.011):
        for a in (-1, 1):
            part.solid(plate(box(-0.075, 0.075, -0.058, 0.085, 0.012), 0.020, 0.003, 1), (a * HALF, y, CHORD), FRONT, 0.3)
        disc(part, (0, y, TOP), 0.082, 0.020, LOOK, 20, 0.003)
    return part.build()


def jib_steel(material):
    part = Big("Steel", material)
    for a in (-1, 1):  # the rail
        bar(part, (a * 0.425, 0, RAIL - 0.007), (a * 0.425, -SECTION, RAIL - 0.007), 0.095, 0.014, 0.003, 0.9)
        for dx in (-0.052, 0.052):
            screwed(part, 0.011, (a * HALF + dx, -0.022, CHORD + 0.066), LOOK)
    return part.build()


def tip_orange(material):
    part = Big("Orange", material)
    for a in (-1, 1):
        bar(part, (a * HALF, 0, CHORD), (a * HALF, -0.42, CHORD), 0.090, 0.090, 0.010, 0.3)
    spoke(part, (0, 0, TOP + 0.002), (0, -0.40, CHORD + 0.10), 0.040, 0.3, 16)
    frame(part, -0.045)
    part.solid(block((0.86, 0.07, 0.17), 0.012), (0, -0.43, CHORD + 0.02))
    return part.build()


def tip_iron(material):
    part = Big("Iron", material)
    for a in (-1, 1):
        part.solid(plate(box(-0.075, 0.075, -0.058, 0.085, 0.012), 0.020, 0.003, 1), (a * HALF, -0.011, CHORD), FRONT, 0.3)
        part.solid(plate(rounded([(-0.12, -0.09, 0.02), (0.12, -0.09, 0.02), (0.07, 0.10, 0.02), (-0.07, 0.10, 0.02)]), 0.018, 0.003), (a * 0.045, -0.26, CHORD + 0.02), SIDE)
        part.solid(block((0.10, 0.06, 0.10), 0.008), (a * 0.425, -0.30, RAIL + 0.055))
    part.solid(block((0.16, 0.12, 0.05), 0.008), (0, -0.40, CHORD + 0.13))
    disc(part, (0, -0.011, TOP), 0.082, 0.020, LOOK, 20, 0.003)
    return part.build()


def tip_steel(material):
    part = Big("Steel", material)
    sheave(part, (0, -0.26, CHORD + 0.02), 0.105, 0.046)
    for a in (-1, 1):
        bar(part, (a * 0.425, 0, RAIL - 0.007), (a * 0.425, -0.40, RAIL - 0.007), 0.095, 0.014, 0.003, 0.9)
    return part.build()


def tip_dark(material):
    part = Big("Dark", material)
    for a in (-1, 1):  # they stop the trolley
        part.grid(moved(lathe([(0, 0.0001), (0, 0.036), (0.05, 0.036), (0.07, 0.026), (0.07, 0.0001)], 20, 0.006), (a * 0.425, -0.272, RAIL + 0.058), (0, 0, 90)), 0.5, ring=True)
    return part.build()


def tip_warning(material):
    part = Big("Warning", material)
    part.solid(block((0.90, 0.016, 0.20), 0.004), (0, -0.472, CHORD + 0.02))
    return part.build()


def tip_beacon(material):
    part = Big("Beacon", material)
    part.grid(standing([(CHORD + 0.155, 0.0001), (CHORD + 0.155, 0.040), (CHORD + 0.225, 0.036), (CHORD + 0.245, 0.0001)], (0, -0.40, 0), 20, 0.005), ring=True)
    return part.build()


# ---------------------------------------------------------------- what runs along it and what hangs from that
def trolley_orange(material):
    part = Big("Orange", material)
    side = rounded([(-0.36, 5.07, 0.03), (0.36, 5.07, 0.03), (0.36, 5.40, 0.06), (-0.36, 5.40, 0.06)])
    for a in (-1, 1):
        part.solid(plate(side, 0.022, 0.005), (a * 0.505, 0, 0), SIDE, 0.4)
    for y in (-0.31, 0.31):
        part.solid(block((1.0, 0.060, 0.090), 0.008), (0, y, 5.125), wear=0.3)
    return part.build()


def trolley_iron(material):
    part = Big("Iron", material)
    for a in (-1, 1):
        part.solid(block((0.020, 0.66, 0.15), 0.005), (a * 0.052, 0, 5.125))
        for y in (-0.22, 0.22):
            disc(part, (a * 0.505, y, RAIL + 0.058), 0.040, 0.055, sides=20)
        for y in (-0.36, 0.36):
            part.solid(block((0.07, 0.05, 0.07), 0.010), (a * 0.470, y, RAIL + 0.06))
    return part.build()


def trolley_steel(material):
    part = Big("Steel", material)
    for a in (-1, 1):
        for y in (-0.22, 0.22):
            part.grid(moved(lathe([(-0.028, 0.0001), (-0.028, 0.070), (-0.016, 0.070), (-0.014, 0.056), (0.026, 0.056), (0.026, 0.0001)], 28, 0.003), (a * 0.438, y, RAIL + 0.057), (0, 0, 180 if a > 0 else 0)), 0.8, ring=True)
    for y in (-0.21, 0.21):
        sheave(part, (0, y, 5.125), 0.100, 0.050)
        disc(part, (0, y, 5.125), 0.022, 0.15, sides=16)
    return part.build()


def trolley_teal(material):
    part = Big("Teal", material)
    part.grid(moved(lathe([(-0.14, 0.0001), (-0.14, 0.055), (-0.12, 0.070), (0.10, 0.070), (0.12, 0.055), (0.12, 0.0001)], 24, 0.004), (-0.600, 0.10, 5.19), (0, 0, 90)), 0.2, ring=True)
    part.solid(block((0.09, 0.10, 0.10), 0.010), (-0.565, -0.09, 5.19))
    return part.build()


def hook_orange(material):
    part = Big("Orange", material)
    cheek = rounded([(-0.135, 1.33, 0.05), (0.135, 1.33, 0.05), (0.135, 1.555, 0.09), (-0.135, 1.555, 0.09)])
    for a in (-1, 1):
        part.solid(plate(cheek, 0.024, 0.005), (a * 0.045, 0, 0), SIDE, 0.6)
    return part.build()


def hook_steel(material):
    part = Big("Steel", material)
    sheave(part, (0, 0, 1.46), 0.110, 0.052)
    disc(part, (0, 0, 1.46), 0.026, 0.145, sides=20)
    part.grid(standing([(1.265, 0.0001), (1.265, 0.040), (1.300, 0.046), (1.340, 0.036), (1.345, 0.0001)], (0, 0, 0), 20, 0.004), 0.5, ring=True)
    for a in (-1, 1):
        disc(part, (a * 0.655, 0, TRUNNION), 0.034, 0.130, sides=20, wear=0.8)
    return part.build()


def hook_iron(material):
    part = Big("Iron", material)
    a = np.linspace(0, math.pi, 25)
    bow = [(0.655, 0, TRUNNION - 0.02), (0.655, 0, 0.66), (0.655, 0, 0.80)] + [(0.655 * math.cos(t), 0, 0.80 + 0.435 * math.sin(t) ** 0.8) for t in a[1:-1]] + [(-0.655, 0, 0.80), (-0.655, 0, 0.66), (-0.655, 0, TRUNNION - 0.02)]
    rows = sweep(smooth_path(bow, 56, 8), squared(0.036, 0.022, 4.0, 16), (0, 1, 0))
    part.grid(rows, 0.5, ring=True)
    for k in (0, -1):
        part.grid(cap(rows[k]), 0.5, ring=True)
    for a in (-1, 1):
        disc(part, (a * 0.655, 0, TRUNNION), 0.074, 0.052, sides=28, wear=0.5)
    part.solid(block((0.15, 0.085, 0.05), 0.010), (0, 0, 1.240), wear=0.5)
    return part.build()


def bucket_red(material):
    part = Big("Red", material)
    k = -TRUNNION
    shell = [(k + 0.035, 0.0001), (k + 0.035, 0.425), (k + 0.070, 0.455), (k + 0.80, 0.560), (k + 0.80, 0.540), (k + 0.085, 0.435), (k + 0.065, 0.400), (k + 0.065, 0.0001)]
    part.grid(standing(shell, (0, 0, 0), 64, 0.006), 0.5, ring=True)
    return part.build()


def bucket_iron(material):
    part = Big("Iron", material)
    k = -TRUNNION
    part.grid(standing([(k + 0.715, 0.545), (k + 0.715, 0.578), (k + 0.790, 0.590), (k + 0.825, 0.586), (k + 0.832, 0.556), (k + 0.800, 0.536), (k + 0.715, 0.545)], (0, 0, 0), 64, 0.005), 0.8, ring=True)
    part.grid(standing([(k, 0.375), (k, 0.440), (k + 0.050, 0.470), (k + 0.115, 0.476), (k + 0.115, 0.452), (k + 0.040, 0.375), (k, 0.375)], (0, 0, 0), 64, 0.005), 0.8, ring=True)
    for a in (-1, 1):  # where it hangs
        points, faces = plate(rounded([(-0.13, -0.16, 0.05), (0.13, -0.16, 0.05), (0.13, 0.13, 0.05), (-0.13, 0.13, 0.05)]), 0.050, 0.008)
        part.solid((moved(points, (0, 0, 0), SIDE), faces), (a * 0.533, 0, 0), (0, a * 8.2, 0))
        disc(part, (a * 0.575, 0, 0), 0.060, 0.070, sides=24)
    for n in range(8):
        a = math.radians(n * 45 + 22.5)
        ends = [(r * math.cos(a), r * math.sin(a), k + z) for r, z in ((0.468, 0.11), (0.560, 0.725))]
        bar(part, ends[0], ends[1], 0.050, 0.020, 0.004, 0.8, 0)
    return part.build()


def bucket_cream(material):
    part = Big("Cream", material)
    k = -TRUNNION
    part.grid(standing([(k + 0.30, 0.480), (k + 0.30, 0.4945), (k + 0.46, 0.5175), (k + 0.46, 0.503), (k + 0.30, 0.480)], (0, 0, 0), 64, 0.002), 0.4, ring=True)
    return part.build()


def bucket_steel(material):
    part = Big("Steel", material)
    k = -TRUNNION
    # the latch that lets it tip
    bar(part, (0, -0.555, k + 0.56), (0, -0.640, k + 0.90), 0.035, 0.018, 0.004, 0.8)
    disc(part, (0, -0.560, k + 0.58), 0.030, 0.075, sides=16)
    ball(part, (0, -0.644, k + 0.915), 0.026)
    for a in (-1, 1):
        for y in (-0.095, 0.095):
            for z in (-0.12, 0.09):
                screwed(part, 0.012, (a * (0.558 + z * 0.144), y, z), (0, 0, 0 if a > 0 else 180))
    return part.build()


def drum_steel(material):
    part = Big("Rope", material)
    turns = 17
    long = 0.56
    rope = [(-0.29, 0.0001), (-0.29, 0.225)]
    for n in range(turns):
        x = -long / 2 + n * long / turns
        rope += [(x + 0.002, 0.228), (x + 0.008, 0.241), (x + long / turns / 2, 0.247), (x + long / turns - 0.008, 0.241)]
    part.grid(lathe(rope + [(0.29, 0.225), (0.29, 0.0001)], 40, 0.001, light=True), 0.3, ring=True)
    disc(part, (0, 0, 0), 0.040, 0.84, sides=20)
    return part.build()


def drum_orange(material):
    part = Big("Orange", material)
    gear(part, 0.335, 0.036, 24, (-0.310, 0, 0))
    part.grid(moved(lathe([(-0.018, 0.0001), (-0.018, 0.345), (0.018, 0.345), (0.018, 0.0001)], 48, 0.005), (0.310, 0, 0)), 0.4, ring=True)
    return part.build()


def drum_iron(material):
    part = Big("Iron", material)
    for n in range(6):
        a = math.radians(n * 60)
        for x in (-0.310, 0.310):
            disc(part, (x, 0.290 * math.sin(a), 0.290 * math.cos(a)), 0.026, 0.062, sides=12)
    return part.build()


def soil_mound(material):
    """A heap of dug ground one metre in radius."""
    part = Big("Soil", material)
    r, a = np.linspace(1, 0.0005, 40), np.arange(96) / 96 * 2 * math.pi
    rng = np.random.default_rng(4)
    rows = []
    lumps = [(rng.uniform(0, 0.93) ** 0.5, rng.uniform(0, 6.3), rng.uniform(0.04, 0.15)) for _ in range(170)]
    for q in r:
        x, y = q * np.cos(a), q * np.sin(a)
        z = 0.46 * (1 - q ** 1.35) + 0.012 * np.sin(x * 9 + 1) * np.cos(y * 7 + 2)
        for lr, la, size in lumps:
            d = np.hypot(x - lr * math.cos(la), y - lr * math.sin(la)) / size
            z = z + size * 0.30 * np.clip(1 - d * d, 0, 1) ** 1.3 * min(1, (1 - q) * 9 + 0.05)
        rows.append(np.stack([x, y, z], -1))
    part.grid(np.array(rows), ring=True)
    return part.build()


def soil_clod(material):
    """A clod of it about a metre across: a ball that has been cut flat here and there."""
    part = Big("Soil", material)
    rng = np.random.default_rng(11)
    cuts = rng.normal(size=(15, 3))
    cuts /= np.linalg.norm(cuts, axis=1, keepdims=True)
    deep = rng.uniform(0.34, 0.47, 15)
    t, a = np.linspace(0.0005, math.pi - 0.0005, 20)[:, None], (np.arange(28) / 28 * 2 * math.pi)[None]
    way = np.stack([np.sin(t) * np.cos(a), np.sin(t) * np.sin(a), np.cos(t) * np.ones_like(a)], -1)
    far = np.min(np.where(way @ cuts.T > 0.05, deep / np.maximum(way @ cuts.T, 0.05), 9), -1)
    far = np.minimum(far, 0.52) + 0.012 * np.sin(way @ (9, 4, 2)) * np.sin(way @ (-3, 8, 7))
    part.grid(way * far[..., None], ring=True)
    return part.build()


# ---------------------------------------------------------------- all of it
def glass():
    p = Paint("Glass")
    streak = p.noise(9, (1, 1, 5), 6, 0.6)
    colour, rough = p.mix(streak, (0.012, 0.030, 0.036), (0.030, 0.062, 0.070)), p.mix(streak, 0.06, 0.18)
    colour, rough, shine, bump = dirty(p, colour, rough, 0.0, p.math("MULTIPLY", streak, 0.02), 0.10)
    p.end(colour, rough, shine, bump, 0.0004)
    return p


def soil():
    p = Paint("Soil")
    big, fine, grit = p.noise(22, detail=9, rough=0.7), p.noise(120, detail=6, rough=0.75), p.noise(300, detail=3)
    colour = p.mix(p.band(big, 0.30, 0.72), tuple(c * 0.55 for c in SOIL), tuple(c * 1.15 for c in SOIL))
    colour = p.mix(p.band(fine, 0.55, 0.75), colour, (0.52, 0.19, 0.075))
    colour = p.mix(p.math("MULTIPLY", p.hollow(0.02), 0.8), colour, tuple(c * 0.3 for c in SOIL))
    p.end(colour, 0.95, 0.0, p.math("ADD", p.math("MULTIPLY", fine, 1.6), p.math("ADD", p.math("MULTIPLY", grit, 0.7), big)), 0.0022)
    return p


ORANGE, TEAL = (0.78, 0.200, 0.020), (0.040, 0.095, 0.130)
PAINTS = {
    "orange": lambda: painted("Orange coat", ORANGE), "teal": lambda: painted("Teal coat", TEAL, gloss=0.42), "red": lambda: painted("Red coat", (0.40, 0.030, 0.018), soil=0.30, chipped=2.5),
    "cream": lambda: painted("Cream coat", (0.52, 0.42, 0.28)), "warning": lambda: painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=2.0),
    "iron": lambda: metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True), "steel": lambda: metal("Steel", (0.42, 0.41, 0.395), (0.24, 0.46)),
    "dark": lambda: rubber("Rubber"), "glass": glass, "soil": soil}
LIGHT, STATUS, BEACON = ("M_HoistLight", (1.0, 0.80, 0.52), 6.0), ("M_HoistStatus", (0.15, 1.0, 0.35), 5.0), ("M_HoistBeacon", (1.0, 0.10, 0.05), 6.0)
MODELS = {  # what each model is made of, what shines on it, and how wide its picture is
    "HoistTower": (((tower_orange, "orange"), (tower_iron, "iron"), (tower_steel, "steel"), (tower_teal, "teal"), (tower_cream, "cream"), (tower_dark, "dark"), (tower_warning, "warning")), ((tower_status, STATUS),), 4096),
    "HoistHead": (((head_iron, "iron"), (head_orange, "orange"), (head_teal, "teal"), (head_cream, "cream"), (head_glass, "glass"), (head_dark, "dark"), (head_steel, "steel"), (head_warning, "warning")), ((head_lights, LIGHT), (head_beacon, BEACON)), 4096),
    "HoistJib": (((jib_orange, "orange"), (jib_iron, "iron"), (jib_steel, "steel")), (), 1024),
    "HoistTip": (((tip_orange, "orange"), (tip_iron, "iron"), (tip_steel, "steel"), (tip_dark, "dark"), (tip_warning, "warning")), ((tip_beacon, BEACON),), 1024),
    "HoistTrolley": (((trolley_orange, "orange"), (trolley_iron, "iron"), (trolley_steel, "steel"), (trolley_teal, "teal")), (), 1024),
    "HoistHook": (((hook_orange, "orange"), (hook_steel, "steel"), (hook_iron, "iron")), (), 1024),
    "HoistBucket": (((bucket_red, "red"), (bucket_iron, "iron"), (bucket_cream, "cream"), (bucket_steel, "steel")), (), 2048),
    "HoistDrum": (((drum_steel, "steel"), (drum_orange, "orange"), (drum_iron, "iron")), (), 1024),
    "SoilMound": (((soil_mound, "soil"),), (), 1024),
    "SoilClod": (((soil_clod, "soil"),), (), 512)}
VIEWS = (("front", (-5.2, -8.6, 2.2), (0.3, -1.6, 3.5), 26), ("eye", (3.0, -4.6, 1.7), (0, 0.2, 2.9), 24), ("back", (4.6, 7.0, 3.2), (0, 0.4, 3.3), 26), ("whole", (13.0, -9.0, 3.0), (0, -4.6, 3.6), 24),
    ("cab", (2.9, -3.2, 6.2), (0.45, -0.1, 5.6), 32), ("winch", (-2.2, 2.9, 6.9), (0, 0.9, 5.5), 32), ("hopper", (2.7, 4.2, 3.1), (0, 1.5, 1.25), 28), ("chute", (-1.9, -3.4, 4.2), (0, -0.4, 2.7), 28),
    ("bucket", (-1.4, -4.3, 4.6), (0, -2.0, 4.25), 32), ("trolley", (-1.3, -3.2, 4.75), (0, -2.0, 5.1), 38), ("clod", (-1.8, -5.4, 1.5), (-3.0, -3.0, 0.5), 40), ("tip", (1.6, -6.6, 5.6), (0, -5.0, 5.5), 34), ("foot", (-2.6, -2.8, 1.7), (-0.3, 0, 1.0), 28))


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    light_up()


def built(name, paints):
    body, shining, _ = MODELS[name]
    for _, key in body:
        paints.setdefault(key, PAINTS[key]())
    return [make(paints[key].m) for make, key in body], [make(glowing(*light)) for make, light in shining]


def put(objects, at, turn=0, size=(1, 1, 1)):
    for o in objects:
        o.location = [c * Big.small for c in at]
        o.rotation_euler, o.scale = (math.radians(turn), 0, 0), size


LAMP = ((1.0, 0.80, 0.52), 40, (1.0, -1.6, 4.4))
if arguments()[1] == "look":
    fresh()
    paints, parts, plain = {}, [], []
    boom, out_, high, tip = 4.5, float(os.environ.get("OUT", 2.0)), float(os.environ.get("HIGH", 3.4)), float(os.environ.get("TIP", 0))
    pieces = round((boom + 0.45 + ROOT) / SECTION)
    long = (boom + 0.45 + ROOT) / pieces
    for name in MODELS:
        body, shining = built(name, paints)
        parts, plain = parts + body, plain + shining
        everything = body + shining
        if name == "HoistJib":
            for n in range(pieces):
                here = everything if n == 0 else [o.copy() for o in body]
                for o in here if n else ():
                    bpy.context.collection.objects.link(o)
                put(here, (0, ROOT - n * long, 0), 0, (1, long / SECTION, 1))
        elif name == "HoistTip":
            put(everything, (0, ROOT - pieces * long, 0))
        elif name == "HoistTrolley":
            put(everything, (0, -out_, 0))
        elif name == "HoistHook":
            put(everything, (0, -out_, high))
        elif name == "HoistBucket":
            put(everything, (0, -out_, high + TRUNNION), tip)
        elif name == "HoistDrum":
            put(everything, WINCH)
        elif name == "SoilMound":
            put(everything, (0, BACK, RIM - 0.06), 0, (0.95, 0.95, 1.3))
        elif name == "SoilClod":
            put(everything, (-3.0, -3.0, 0.45))
    ropes = Big("Ropes", paints["dark"].m)
    for y in (-0.11, 0.11):
        spoke(ropes, (0, y - out_, high + 1.46), (0, y - out_, 5.125), 0.012)
    spoke(ropes, (0, WINCH[1], WINCH[2] + 0.24), (0, -out_ + 0.21, 5.225), 0.012)
    for a in (-1, 1):
        spoke(ropes, (a * 0.03, MAST[1], MAST[2] + 0.02), (a * 0.03, ROOT - pieces * long * 0.72, TOP), 0.016)
    parts.append(ropes.build())
    machine("Hoist", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("ONLY", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(name, paints)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
