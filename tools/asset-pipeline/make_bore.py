"""Models the automatic drill in the pieces that the game moves: a machine that stands on its own cutter crown and mills the ground around it with an arm.

blender -b --factory-startup -P make_bore.py -- <folder> look|bake     ONLY="BoreBody BoreArm" picks models, or views when looking

Metres. The arm reaches along X. Body, turret and crown stand on the origin and turn about Z; the boom has its origin in its pivot, the arm where the
head sits on it, and the head turns about X: see KraterBore.cpp. The deck on top is as wide as the shaker's foot, which can stand on it.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

PIVOT = (0.62, 0, 0.84)  # where the boom hangs in the turret
SKIRT, RING, DRUM, DECK = 0.29, 0.54, 1.10, 2.25  # where the skirt, the turret and the hold begin, and the deck's top


def eight(r, cut):
    return [(r, -r + cut), (r, r - cut), (r - cut, r), (-r + cut, r), (-r, r - cut), (-r, -r + cut), (-r + cut, -r), (r - cut, -r)]


def around(count, first=0.0):
    for n in range(count):
        a = first + n * 2 * math.pi / count
        yield math.degrees(a), math.cos(a), math.sin(a)


def tapered(part, start, to, profile, sides=12, wear=0.5):
    """A round piece between two points, from shares of the way and radii."""
    a, b = np.array(start, float), np.array(to, float)
    _, long, up, round_ = way(a, b)
    part.grid(moved(lathe([(x * long, r) for x, r in profile], sides, 0.002, light=True), a, (0, up, round_)), wear, ring=True)


def holder(part, start, to, r):
    tapered(part, start, to, [(-0.25, 0.0001), (-0.25, r), (0.42, r * 0.92), (0.50, r * 0.6), (0.50, 0.0001)], 12, 0.4)


def tip(part, start, to, r):
    tapered(part, start, to, [(0.45, 0.0001), (0.45, r * 0.56), (0.72, r * 0.50), (1.0, r * 0.10), (1.0, 0.0001)], 10, 1.0)


# ---------------------------------------------------------------- the crown under it
def crown_picks():
    for row, (count, r, z, out, down) in enumerate(((14, 0.80, 0.13, 0.13, -0.085), (9, 0.55, 0.05, 0.03, -0.10), (5, 0.28, 0.05, 0.02, -0.10))):
        for _, x, y in around(count, row * 0.3):
            yield (r * x, r * y, z), ((r + out) * x - 0.075 * y, (r + out) * y + 0.075 * x, z + down)


def crown_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(0.035, 0.0001), (0.035, 0.62), (0.090, 0.775), (0.215, 0.800), (0.235, 0.760), (0.300, 0.745), (0.300, 0.0001)], (0, 0, 0), 72, 0.008), 0.6, ring=True)
    for at, to in crown_picks():
        holder(part, at, to, 0.040)
    for turn, x, y in around(7, 0.2):  # blades that lift what is cut
        part.solid(plate([(-0.13, 0), (0.13, 0), (0.09, 0.135), (-0.09, 0.105)], 0.030, 0.004, 1), (0.815 * x, 0.815 * y, 0.085), (90, 0, turn + 90 + 14), 0.7)
    return part.build()


def crown_steel(material):
    part = Big("Steel", material)
    for at, to in crown_picks():
        tip(part, at, to, 0.040)
    return part.build()


# ---------------------------------------------------------------- what stands still
def body_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(SKIRT, 0.0001), (SKIRT, 0.780), (SKIRT + 0.035, 0.800), (0.470, 0.800), (0.500, 0.770), (RING - 0.006, 0.770), (RING - 0.006, 0.0001)], (0, 0, 0), 72, 0.008), 0.4, ring=True)
    for turn, x, y in around(12):
        part.solid(block((0.030, 0.050, 0.140), 0.005, 1), (0.812 * x, 0.812 * y, 0.400), (0, 0, turn), 0.5)
    part.grid(standing([(RING - 0.01, 0.0001), (RING - 0.01, 0.40), (DRUM + 0.02, 0.40), (DRUM + 0.02, 0.0001)], (0, 0, 0), 32, 0.004), ring=True)
    # the floor of the hold and the deck on top of it, with what grips the shaker's foot
    part.grid(standing([(DRUM, 0.0001), (DRUM, 0.700), (DRUM + 0.045, 0.790), (DRUM + 0.085, 0.790), (DRUM + 0.095, 0.0001)], (0, 0, 0), 72, 0.006), 0.4, ring=True)
    part.solid(plate(eight(0.745, 0.17), 0.045, 0.008), (0, 0, DECK - 0.0225), wear=0.5)
    for a in (-1, 1):
        for b in (-1, 1):
            part.solid(plate([(-0.10, 0), (0.062, 0), (0.062, 0.095), (0.022, 0.095), (0.022, 0.030), (-0.10, 0.030)], 0.090, 0.004, 1), (a * 0.655, b * 0.42, DECK - 0.004), (90, 0, 0 if a > 0 else 180), 0.6)
            part.solid(plate([(-0.10, 0), (0.062, 0), (0.062, 0.095), (0.022, 0.095), (0.022, 0.030), (-0.10, 0.030)], 0.090, 0.004, 1), (a * 0.42, b * 0.655, DECK - 0.004), (90, 0, 90 if b > 0 else -90), 0.6)
    # hinges and frame of the hatch at the back
    for z in (1.42, 1.86):
        part.solid(block((0.05, 0.09, 0.07), 0.006, 1), (-0.780, 0.245, z), (0, 0, -17), 0.5)
    # rungs up the side
    for z in np.arange(1.28, 2.10, 0.20):
        loop = smooth_path([(-0.17, 0.72, z), (-0.17, 0.90, z), (0.17, 0.90, z), (0.17, 0.72, z)], 30, 8)
        part.grid(sweep(loop, squared(0.014, 0.014, 2.0, 10), (0, 0, 1)), 0.9, ring=True)
    return part.build()


def body_orange(material):
    part = Big("Orange", material)
    outside = [(DRUM + 0.085, 0.0001), (DRUM + 0.085, 0.755)]
    for z in (1.40, 1.72, 2.02):  # beads pressed into the sheet
        outside += [(z - 0.030, 0.755), (z - 0.014, 0.773), (z + 0.014, 0.773), (z + 0.030, 0.755)]
    part.grid(standing(outside + [(2.115, 0.755), (2.115, 0.0001)], (0, 0, 0), 96, 0.005), 0.25, ring=True)
    for turn, x, y in around(8, math.pi / 8):  # posts that carry the deck
        part.solid(plate([(-0.045, -0.018), (0.045, -0.018), (0.032, 0.045), (-0.032, 0.045)], 0.95, 0.005, 1), (0.760 * x, 0.760 * y, 1.640), (0, 0, turn - 90), 0.5)
    hatch = plate(rounded([(-0.21, -0.27, 0.05), (0.21, -0.27, 0.05), (0.21, 0.27, 0.05), (-0.21, 0.27, 0.05)]), 0.030, 0.006)
    part.solid(hatch, (-0.788, 0, 1.64), (90, 0, -90), 0.4)
    return part.build()


def body_warning(material):
    part = Big("Warning", material)
    part.solid(plate(eight(0.735, 0.165), 0.095, 0.005, 1), (0, 0, DECK - 0.090))
    return part.build()


def body_steel(material):
    part = Big("Steel", material)
    for turn, x, y in around(16, 0.1):
        screwed(part, 0.015, (0.745 * x, 0.745 * y, DRUM + 0.040), (0, 0, turn))
    for a in (-1, 1):
        for b in (-1, 1):
            screwed(part, 0.018, (a * 0.58, b * 0.58, DECK + 0.001), UP)
    spoke(part, (-0.825, -0.15, 1.52), (-0.825, -0.15, 1.76), 0.014, 0.9)  # the hatch's bolt
    return part.build()


def body_teal(material):
    part = Big("Teal", material)
    motor = [(-0.20, 0.0001), (-0.20, 0.085), (-0.175, 0.112)]
    for n in range(8):
        x = -0.150 + n * 0.036
        motor += [(x, 0.112), (x + 0.004, 0.128), (x + 0.018, 0.128), (x + 0.022, 0.112)]
    motor += [(0.150, 0.112), (0.165, 0.140), (0.195, 0.140), (0.195, 0.0001)]
    for x in (-0.20, 0.20):  # two pumps, standing at the hold's side
        part.grid(moved(lathe(motor, 32, 0.004, light=True), (x, -0.860, 1.46), (0, 90, 0)), 0.2, ring=True)
        part.solid(block((0.20, 0.14, 0.05), 0.006), (x, -0.820, 1.235))
    return part.build()


def body_cream(material):
    part = Big("Cream", material)
    part.solid(plate(box(-0.17, 0.17, -0.13, 0.13, 0.018), 0.13, 0.008, 2), (0, -0.800, 1.875), FRONT)
    return part.build()


GAUGE = [(-0.093 + n * 0.062, -0.872, 1.925) for n in range(4)]


def body_dark(material):
    part = Big("Dark", material)
    part.solid(plate(box(-0.135, 0.135, -0.040, 0.040, 0.010), 0.012, 0.002, 1), (0, -0.868, 1.925), FRONT)
    for x in (-0.09, -0.03, 0.03, 0.09):
        disc(part, (x, -0.870, 1.815), 0.017, 0.022, LOOK, 14, 0.003)
    for x in (-0.20, 0.20):  # hoses from the pumps down to the turret
        part.grid(pipe([(x, -0.860, 1.64), (x, -0.880, 1.74), (x * 1.6, -0.830, 1.76), (x * 1.9, -0.790, 1.60), (x * 1.9, -0.770, 1.30), (x * 1.8, -0.700, 1.13)], 0.020, 60, 10, 8), ring=True)
    return part.build()


def gauge(n):
    def make(material):
        part = Big(f"Lamp{n}", material)
        x, y, z = GAUGE[n]
        part.solid(plate(box(-0.024, 0.024, -0.026, 0.026, 0.006), 0.014, 0.003, 1), (x, y, z), FRONT)
        return part.build()
    return make


# ---------------------------------------------------------------- what turns with the arm
def turret_teal(material):
    part = Big("Teal", material)
    part.grid(standing([(RING, 0.0001), (RING, 0.700), (RING + 0.050, 0.725), (DRUM - 0.055, 0.725), (DRUM - 0.008, 0.690), (DRUM - 0.008, 0.0001)], (0, 0, 0), 72, 0.008), 0.3, ring=True)
    for b in (-1, 1):  # the cheeks the boom hangs between
        cheek = plate([(0.60, 0.575), (0.735, 0.575), (0.790, 0.740), (0.790, 0.900), (0.735, 0.965), (0.60, 1.045)], 0.045, 0.008)
        part.solid(cheek, (0, b * 0.190, 0), (90, 0, 0), 0.6)
    return part.build()


def turret_iron(material):
    part = Big("Iron", material)
    gear(part, 0.735, 0.050, 60, (0, 0, RING + 0.028), UP)
    return part.build()


def turret_steel(material):
    part = Big("Steel", material)
    disc(part, PIVOT, 0.060, 0.480, LOOK, 24, 0.006, 0.7)
    for turn, x, y in around(10, 0.55):
        if abs(turn - 360 * (turn > 180)) > 30:
            screwed(part, 0.016, (0.722 * x, 0.722 * y, 0.84), (0, 0, turn))
    return part.build()


def turret_warning(material):
    part = Big("Warning", material)
    part.solid(block((0.030, 0.62, 0.200), 0.006), (-0.716, 0, 0.83))
    return part.build()


# ---------------------------------------------------------------- the arm
def boom_orange(material):
    part = Big("Orange", material)
    part.solid(block((0.80, 0.250, 0.235), 0.022), (0.24, 0, 0), wear=0.5)
    return part.build()


def boom_iron(material):
    part = Big("Iron", material)
    part.solid(block((0.075, 0.300, 0.285), 0.014), (0.625, 0, 0), wear=0.7)
    part.solid(block((0.110, 0.110, 0.075), 0.010), (0.42, 0, -0.140), wear=0.5)
    for b in (-1, 1):
        disc(part, (0, b * 0.135, 0), 0.105, 0.030, LOOK, 28, 0.004, 0.6)
    return part.build()


def boom_warning(material):
    part = Big("Warning", material)
    part.solid(block((0.16, 0.256, 0.241), 0.022), (0.49, 0, 0))
    return part.build()


def boom_dark(material):
    part = Big("Dark", material)
    for b in (-0.055, 0.055):  # hoses along its back
        part.grid(pipe([(-0.10, b, 0.10), (-0.05, b, 0.145), (0.10, b, 0.150), (0.46, b, 0.150), (0.58, b, 0.165), (0.66, b, 0.100)], 0.017, 50, 10, 8), ring=True)
    return part.build()


def arm_steel(material):
    part = Big("Steel", material)
    part.solid(block((1.50, 0.165, 0.155), 0.014), (-0.85, 0, 0), wear=0.8)
    return part.build()


def arm_teal(material):
    part = Big("Teal", material)
    part.grid(lathe([(-0.235, 0.0001), (-0.235, 0.120), (-0.215, 0.135), (-0.060, 0.135), (-0.040, 0.155), (0.0, 0.155), (0.0, 0.0001)], 36, 0.004), 0.5, ring=True)
    for turn, y, z in around(8, 0.2):
        screwed(part, 0.012, (-0.040, 0.146 * y, 0.146 * z), (0, 0, 180))
    return part.build()


# ---------------------------------------------------------------- the head on its end
HEAD = [(0.000, 0.120), (0.030, 0.175), (0.120, 0.215), (0.210, 0.205), (0.300, 0.155), (0.360, 0.085), (0.385, 0.0001)]


def head_picks():
    x, r = np.array(HEAD).T
    for start in range(3):  # three rows wound round it
        for n in range(8):
            s = 0.045 + n * 0.042
            a = start * 2 * math.pi / 3 + n * 0.42
            q, slope = float(np.interp(s, x, r)), float(np.interp(s + 0.02, x, r) - np.interp(s - 0.02, x, r)) / 0.04
            out = np.array([-slope, 1.0]) / math.hypot(slope, 1)
            here = np.array([s, q * math.cos(a), q * math.sin(a)])
            yield here, here + 0.098 * np.array([out[0], out[1] * math.cos(a) - 0.55 * math.sin(a), out[1] * math.sin(a) + 0.55 * math.cos(a)])


def head_iron(material):
    part = Big("Iron", material)
    part.grid(lathe([(0.0, 0.0001)] + HEAD, 48, 0.006), 0.7, ring=True)
    for at, to in head_picks():
        holder(part, at, to, 0.030)
    return part.build()


def head_steel(material):
    part = Big("Steel", material)
    for at, to in head_picks():
        tip(part, at, to, 0.030)
    return part.build()


AMBER = (1.0, 0.45, 0.09)
MODELS = {  # what each model is made of, what shines on it, and how wide its picture is
    "BoreBody": (((body_iron, "iron"), (body_orange, "orange"), (body_steel, "steel"), (body_teal, "teal"), (body_cream, "cream"), (body_dark, "dark"), (body_warning, "warning")),
        tuple((gauge(n), (f"M_BoreLamp{n + 1}", AMBER, 5.0)) for n in range(4)), 2048),
    "BoreTurret": (((turret_teal, "teal"), (turret_iron, "iron"), (turret_steel, "steel"), (turret_warning, "warning")), (), 1024),
    "BoreCrown": (((crown_iron, "iron"), (crown_steel, "steel")), (), 1024),
    "BoreBoom": (((boom_orange, "orange"), (boom_iron, "iron"), (boom_warning, "warning"), (boom_dark, "dark")), (), 1024),
    "BoreArm": (((arm_steel, "steel"), (arm_teal, "teal")), (), 1024),
    "BoreHead": (((head_iron, "iron"), (head_steel, "steel")), (), 1024)}
VIEWS = (("front", (2.7, -3.9, 1.9), (0.35, 0, 1.0), 34), ("back", (-3.2, 2.9, 2.2), (0.1, 0, 1.05), 34), ("arm", (2.3, -2.2, 1.3), (1.1, 0, 0.45), 38), ("deck", (1.4, -2.0, 3.6), (0, 0, 1.9), 36), ("foot", (0.8, -2.6, 0.5), (0.1, 0, 0.35), 36))
LAMP = ((1.0, 0.80, 0.52), 25, (1.6, -2.2, 3.0))

if arguments()[1] == "look":
    fresh()
    paints, parts, plain = {}, [], []
    dip, reach = math.radians(38), 1.02  # as if it were cutting
    ahead = np.array([math.cos(dip), 0, -math.sin(dip)])
    where = {"BoreBoom": np.array(PIVOT), "BoreArm": np.array(PIVOT) + ahead * reach, "BoreHead": np.array(PIVOT) + ahead * reach}
    for name in MODELS:
        body, shining = built(MODELS[name], paints, COATS)
        parts, plain = parts + body, plain + shining
        if name in where:
            for o in body:
                o.location, o.rotation_euler = [c * Big.small for c in where[name]], (0, dip, 0)
    machine("Bore", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("ONLY", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(MODELS[name], paints, COATS)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
