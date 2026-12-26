"""Models the drones' nest, a deck with three pads around a mast, and the drone: a hull on four thrusters without propellers, and claws that hold its load.

blender -b --factory-startup -P make_nest.py -- <out dir> [look | bake]

Metres. The nest looks at the pit along -Y, X is to the right of who looks at its front and Z is up; the ground is at 0. The drone flies along -Y, and its
place is the middle of its hull. KraterNest.cpp has these places too: the pads, how high a drone stands on its claws, and where its load hangs.
MODEL=Nest or MODEL=Drone makes only that one.
"""
import math
import os
import sys

import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *


def hoop(part, profile, at, wear=0.2, sides=64, b=0.004):
    """A level ring from heights and radii that come back to where they began."""
    part.grid(standing(profile, at, sides, b), wear, ring=True)


def flat(part, size, r, angle, z, bevel=0.008, wear=0.2, lean=0.0):
    """A box out on a circle, turned with it: how deep it is outwards, how wide across and how tall."""
    a = math.radians(angle)
    part.solid(block(size, bevel), (r * math.cos(a), r * math.sin(a), z), (0, lean, angle), wear)


# ---------------------------------------------------------------- the nest
DECK, PAD = 0.97, 1.17  # what the machines stand on, and what the claws of a drone stand on
OUT = 1.25  # from the mast to the middle of a pad
PADS = (-90, 30, 150)
CORNER = 2.05
DISH, DISH_TURN = (0.42, 0.12, 2.98), (0, -38, -62)
SIDES = [n * 60 for n in range(6)]  # the deck has six sides, one of them in front


def pad(n):
    a = math.radians(PADS[n])
    return OUT * math.cos(a), OUT * math.sin(a), 0


def nest_iron(material):
    part = Big("Iron", material)
    corners = [(CORNER * math.cos(math.radians(a + 60)), CORNER * math.sin(math.radians(a + 60))) for a in SIDES]
    part.solid(plate(corners, 0.09, 0.012), (0, 0, DECK - 0.045), wear=0.3)
    for a in SIDES:
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        bar(part, (0.2 * c, 0.2 * s, 0.80), (1.86 * c, 1.86 * s, 0.80), 0.10, 0.16)
        flat(part, (0.13, 0.13, 0.86), 1.72, a, 0.44)
        flat(part, (0.34, 0.34, 0.045), 1.72, a, 0.022, 0.012)
        bar(part, (1.64 * c, 1.64 * s, 0.20), (0.95 * c, 0.95 * s, 0.76), 0.06, 0.06)
        n = math.radians(a + 60)
        bar(part, (1.72 * c, 1.72 * s, 0.30), (1.72 * math.cos(n), 1.72 * math.sin(n), 0.30), 0.05, 0.05)
    # the mast, and the feet of the pads
    part.grid(standing([(DECK, 0.0001), (DECK, 0.29), (DECK + 0.06, 0.29), (DECK + 0.10, 0.17), (2.05, 0.145), (3.02, 0.105), (3.02, 0.0001)], (0, 0, 0), 48, 0.006), 0.25, ring=True)
    for n in range(3):
        part.grid(standing([(DECK, 0.0001), (DECK, 0.44), (DECK + 0.04, 0.44), (DECK + 0.05, 0.33), (1.13, 0.33), (1.13, 0.0001)], pad(n), 48, 0.005), 0.25, ring=True)
    for s in (-1, 1):  # the arm that holds the dish, and the rail round the aerials
        bar(part, (0, 0, 2.72), (s * 0.40, 0.12, 2.90), 0.05, 0.05)
    return part.build()


def nest_orange(material):
    part = Big("Orange", material)
    for a in SIDES:  # the skirt of the deck
        flat(part, (0.045, 1.72, 0.25), CORNER * math.cos(math.pi / 6) + 0.012, a + 30, DECK - 0.115, 0.014, 0.35)
    for n in range(3):
        hoop(part, [(1.09, 0.50), (1.09, 0.655), (1.125, 0.685), (PAD - 0.006, 0.665), (PAD + 0.004, 0.635), (PAD + 0.004, 0.555), (1.13, 0.52), (1.09, 0.50)], pad(n), 0.4, 80, 0.005)
    for z, r in ((1.22, 0.205), (2.12, 0.180), (2.60, 0.160)):
        part.grid(standing([(z, 0.0001), (z, r), (z + 0.13, r - 0.006), (z + 0.13, 0.0001)], (0, 0, 0), 48, 0.010), 0.4, ring=True)
    return part.build()


def nest_steel(material):
    part = Big("Steel", material)
    for n in range(3):
        x, y, _ = pad(n)
        part.grid(standing([(1.12, 0.0001), (1.12, 0.545), (PAD - 0.018, 0.545), (PAD - 0.018, 0.0001)], (x, y, 0), 64, 0.004), 0.6, ring=True)
        for k in range(12):  # the bars of the grating
            a = math.radians(k * 30 + 15)
            bar(part, (x + 0.17 * math.cos(a), y + 0.17 * math.sin(a), PAD - 0.012), (x + 0.545 * math.cos(a), y + 0.545 * math.sin(a), PAD - 0.012), 0.020, 0.016, 0.003, 0.8)
        for r in (0.17, 0.36):
            hoop(part, [(PAD - 0.02, r - 0.012), (PAD - 0.02, r + 0.012), (PAD - 0.002, r + 0.012), (PAD - 0.002, r - 0.012), (PAD - 0.02, r - 0.012)], (x, y, 0), 0.8, 48, 0.002)
        for _, c, s in around(6, 0.52):
            screwed(part, 0.017, (x + 0.655 * c, y + 0.655 * s, PAD - 0.016), UP)
    for a in SIDES:
        for d in (-0.72, 0.72):
            n = math.radians(a + 30)
            r = CORNER * math.cos(math.pi / 6) + 0.036
            screwed(part, 0.020, (r * math.cos(n) - d * math.sin(n), r * math.sin(n) + d * math.cos(n), DECK - 0.115), (0, 0, a + 30))
    part.grid(moved(lathe([(0.0, 0.0001), (0.012, 0.13), (0.055, 0.27), (0.125, 0.385), (0.145, 0.385), (0.075, 0.265), (0.032, 0.125), (0.022, 0.0001)], 56, 0.003), DISH, DISH_TURN), 0.4, ring=True)
    for x, y, z in ((-0.36, 0.10, 3.62), (-0.43, 0.16, 3.36)):  # aerials
        spoke(part, (x, y, 2.86), (x, y, z), 0.009, 0.6)
        ball(part, (x, y, z), 0.018)
    part.grid(standing([(3.02, 0.0001), (3.02, 0.115), (3.06, 0.115), (3.06, 0.0001)], (0, 0, 0), 40, 0.004), 0.5, ring=True)
    for z in (3.06, 3.30):
        part.grid(standing([(z, 0.0001), (z, 0.082), (z + 0.022, 0.082), (z + 0.022, 0.0001)], (0, 0, 0), 32, 0.003), 0.5, ring=True)
    for _, c, s in around(4, 0.4):
        spoke(part, (0.074 * c, 0.074 * s, 3.07), (0.074 * c, 0.074 * s, 3.31), 0.007, 0.6)
    for s in (-1, 1):  # the lids of the accumulators
        a = math.radians(-90 + s * 60)
        for z in (DECK + 0.02, DECK + 0.66):
            part.grid(standing([(z, 0.0001), (z, 0.165), (z + 0.035, 0.165), (z + 0.042, 0.0001)], (1.36 * math.cos(a), 1.36 * math.sin(a), 0), 32, 0.004), 0.5, ring=True)
    board(part, 0.30, 0.012, 0.16, 0, 1.153, DECK + 0.64, 0.004, 0.4)  # the front of the cabinet
    return part.build()


def nest_teal(material):
    part = Big("Teal", material)
    board(part, 0.62, 0.40, 0.86, 0, 1.36, DECK + 0.45, 0.022, 0.3)
    for s in (-1, 1):
        a = math.radians(-90 + s * 60)
        part.grid(standing([(DECK, 0.0001), (DECK, 0.145), (DECK + 0.70, 0.145), (DECK + 0.70, 0.0001)], (1.36 * math.cos(a), 1.36 * math.sin(a), 0), 40, 0.006), 0.3, ring=True)
    return part.build()


def nest_copper(material):
    part = Big("Copper", material)
    for n in range(9):  # windings on the mast
        z, r = 1.46 + n * 0.062, 0.178
        hoop(part, [(z, 0.10), (z, r), (z + 0.022, r + 0.012), (z + 0.044, r), (z + 0.044, 0.10), (z, 0.10)], (0, 0, 0), 0.5, 40, 0.004)
    for s in (-1, 1):
        a = math.radians(-90 + s * 60)
        for n in range(5):
            z = DECK + 0.17 + n * 0.095
            hoop(part, [(z, 0.12), (z, 0.156), (z + 0.020, 0.165), (z + 0.040, 0.156), (z + 0.040, 0.12), (z, 0.12)], (1.36 * math.cos(a), 1.36 * math.sin(a), 0), 0.5, 32, 0.003)
    return part.build()


def nest_warning(material):
    part = Big("Stripes", material)
    for a in SIDES:
        flat(part, (0.030, 1.94, 0.070), CORNER * math.cos(math.pi / 6) + 0.004, a + 30, DECK - 0.275, 0.004)
    return part.build()


def nest_dark(material):
    part = Big("Dark", material)
    for n in range(3):
        x, y, _ = pad(n)
        part.grid(standing([(1.13, 0.0001), (1.13, 0.155), (PAD - 0.006, 0.150), (PAD - 0.002, 0.0001)], (x, y, 0), 40, 0.004), 0.3, ring=True)
        a = math.radians(PADS[n])
        side = (-math.sin(a) * 0.12, math.cos(a) * 0.12)
        line = [(0.16 * math.cos(a) + side[0], 0.16 * math.sin(a) + side[1], 1.42), (0.34 * math.cos(a) + side[0], 0.34 * math.sin(a) + side[1], 1.40), (0.48 * math.cos(a) + side[0], 0.48 * math.sin(a) + side[1], 1.16), (0.80 * math.cos(a) + side[0], 0.80 * math.sin(a) + side[1], 1.05)]
        part.grid(closed(pipe(line, 0.022, 36, 12, 8)), 0.3, ring=True)
    # what feeds the dish
    part.grid(moved(lathe([(0.02, 0.0001), (0.02, 0.016), (0.20, 0.013), (0.20, 0.034), (0.25, 0.026), (0.25, 0.0001)], 20, 0.002), DISH, DISH_TURN), 0.3, ring=True)
    for x in (-0.16, 0.0, 0.16):  # from the cabinet up the mast
        part.grid(closed(pipe([(x, 1.17, DECK + 0.80), (x, 0.95, DECK + 1.02), (x * 0.7, 0.50, DECK + 1.08), (x * 0.4, 0.16, DECK + 1.20), (x * 0.4, 0.155, DECK + 1.40)], 0.017, 40, 10, 10)), 0.3, ring=True)
    for n in range(5):
        board(part, 0.24, 0.016, 0.014, 0, 1.152, DECK + 0.14 + n * 0.036, 0.003)
    return part.build()


def pad_light(n):
    def make(material):
        part = Big("Lights", material)
        hoop(part, [(PAD - 0.004, 0.575), (PAD - 0.004, 0.622), (PAD + 0.013, 0.618), (PAD + 0.013, 0.579), (PAD - 0.004, 0.575)], pad(n), 0, 80, 0.002)
        return part.build()
    return make


def beacon(material):
    part = Big("Lights", material)
    part.grid(standing([(3.08, 0.0001), (3.08, 0.056), (3.30, 0.056), (3.30, 0.0001)], (0, 0, 0), 32, 0.004), ring=True)
    return part.build()


# ---------------------------------------------------------------- the drone
THRUST, ARM = 0.50, (45, 135, 225, 315)  # how far out the thrusters are, and where
STAND = 0.62  # how high it stands on its claws


def drone_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(-0.135, 0.0001), (-0.135, 0.115), (-0.085, 0.205), (-0.030, 0.262), (0.020, 0.275), (0.020, 0.0001)], (0, 0, 0), 40, 0.004), 0.3, ring=True)
    for a in ARM:
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        bar(part, (0.20 * c, 0.20 * s, 0.020), ((THRUST - 0.13) * c, (THRUST - 0.13) * s, 0.0), 0.105, 0.060, 0.012, 0.4)
        part.grid(standing([(-0.055, 0.0001), (-0.055, 0.030), (-0.020, 0.050), (0.050, 0.050), (0.082, 0.028), (0.090, 0.0001)], (THRUST * c, THRUST * s, 0), 28, 0.003), 0.3, ring=True)
        for k in range(6):  # the vanes that hold its heart
            b = math.radians(a + k * 60)
            bar(part, (THRUST * c + 0.04 * math.cos(b), THRUST * s + 0.04 * math.sin(b), 0.010), (THRUST * c + 0.130 * math.cos(b), THRUST * s + 0.130 * math.sin(b), 0.010), 0.008, 0.050, 0.002, 0.4)
    for a in range(0, 360, 90):  # the knees of the claws
        flat(part, (0.080, 0.062, 0.062), 0.185, a, -0.085, 0.010, 0.4, 30)
    return part.build()


def drone_orange(material):
    part = Big("Orange", material)
    part.grid(standing([(0.045, 0.0001), (0.045, 0.262), (0.088, 0.285), (0.135, 0.262), (0.185, 0.190), (0.210, 0.105), (0.214, 0.0001)], (0, 0, 0), 56, 0.008, lambda a, x: 1 + 0.05 * np.cos(4 * a)), 0.5, ring=True)
    for a in ARM:
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        bar(part, (0.235 * c, 0.235 * s, 0.062), ((THRUST - 0.155) * c, (THRUST - 0.155) * s, 0.040), 0.080, 0.028, 0.008, 0.6)
        hoop(part, [(-0.010, 0.128), (-0.010, 0.158), (0.030, 0.168), (0.072, 0.158), (0.084, 0.140), (0.078, 0.128), (-0.010, 0.128)], (THRUST * c, THRUST * s, 0), 0.6, 32, 0.004)
    return part.build()


def drone_steel(material):
    part = Big("Steel", material)
    hoop(part, [(0.012, 0.20), (0.012, 0.284), (0.052, 0.290), (0.052, 0.20), (0.012, 0.20)], (0, 0, 0), 0.6, 48, 0.003)
    for a in range(0, 360, 90):  # the claws: they carry the load, and the drone stands on them
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        line = [(0.18, -0.085), (0.300, -0.150), (0.372, -0.290), (0.366, -0.450), (0.262, -STAND + 0.020)]
        path = smooth_path([(r * c, r * s, z) for r, z in line], 20, 4)
        thick = np.linspace(1.0, 0.55, 20)
        part.grid(closed(sweep(path, np.array([squared(0.030 * t, 0.021 * t, 3.0, 10) for t in thick]), (-s, c, 0))), 0.6, ring=True)
        ball(part, (0.262 * c, 0.262 * s, -STAND + 0.020), 0.020)
        for d in (-1, 1):
            spoke(part, (0.200 * c - s * d * 0.045, 0.200 * s + c * d * 0.045, -0.095), (0.200 * c - s * d * 0.020, 0.200 * s + c * d * 0.020, -0.095), 0.014, 0.6)
    for a in ARM:
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        hoop(part, [(-0.088, 0.112), (-0.088, 0.146), (-0.030, 0.152), (-0.030, 0.128), (-0.088, 0.112)], (THRUST * c, THRUST * s, 0), 0.6, 32, 0.003)
    for _, c, s in around(8, math.pi / 8):
        screwed(part, 0.009, (0.232 * c, 0.232 * s, 0.158), (0, -58, math.degrees(math.atan2(s, c))))
    part.grid(moved(lathe([(0, 0.050), (0, 0.068), (0.030, 0.066), (0.030, 0.052), (0, 0.050)], 36, 0.002), (0, -0.290, 0.090), LOOK), 0.6, ring=True)
    spoke(part, (0.09, 0.13, 0.16), (0.10, 0.17, 0.40), 0.005, 0.6)
    ball(part, (0.10, 0.17, 0.40), 0.011)
    return part.build()


def drone_teal(material):
    part = Big("Teal", material)
    for s in (-1, 1):  # what it lives from, on its back
        part.grid(moved(lathe([(-0.10, 0.0001), (-0.10, 0.040), (-0.092, 0.047), (0.092, 0.047), (0.10, 0.040), (0.10, 0.0001)], 28, 0.003), (s * 0.075, 0.13, 0.195), (0, 0, 90)), 0.3, ring=True)
    return part.build()


def drone_copper(material):
    part = Big("Copper", material)
    for a in ARM:
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        for n in range(3):
            r = THRUST - 0.200 + n * 0.022
            part.grid(moved(lathe([(-0.007, 0.0001), (-0.007, 0.062), (0.007, 0.062), (0.007, 0.0001)], 24, 0.002, light=True), (r * c, r * s, 0.012), (0, 0, a)), 0.5, ring=True)
    return part.build()


def drone_black(material):
    part = Big("Black", material)
    part.grid(moved(lathe([(-0.09, 0.0001), (-0.09, 0.092), (0.0, 0.086), (0.008, 0.078), (0.008, 0.0001)], 40, 0.004), (0, -0.282, 0.090), LOOK), 0.3, ring=True)
    return part.build()


def drone_dark(material):
    part = Big("Dark", material)
    for s in (-1, 1):
        part.grid(closed(pipe([(s * 0.075, 0.035, 0.205), (s * 0.085, -0.02, 0.238), (s * 0.150, -0.05, 0.226), (s * 0.225, -0.06, 0.150)], 0.009, 24, 10, 6)), 0.3, ring=True)
    part.grid(standing([(-0.150, 0.0001), (-0.150, 0.075), (-0.130, 0.085), (-0.130, 0.0001)], (0, 0, 0), 32, 0.003), 0.3, ring=True)
    return part.build()


def thrust(material):
    """The light of the thrusters: rings under them, and a line round their sides."""
    part = Big("Lights", material)
    for a in ARM:
        at = (THRUST * math.cos(math.radians(a)), THRUST * math.sin(math.radians(a)), 0)
        hoop(part, [(-0.070, 0.050), (-0.070, 0.108), (-0.058, 0.108), (-0.058, 0.050), (-0.070, 0.050)], at, 0, 24, 0.002)
        hoop(part, [(-0.030, 0.140), (-0.030, 0.1545), (-0.010, 0.1565), (-0.010, 0.140), (-0.030, 0.140)], at, 0, 32, 0.001)
    return part.build()


def drone_eye(material):
    part = Big("Lights", material)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.050), (0.018, 0.045), (0.028, 0.028), (0.031, 0.0001)], 32, 0.002), (0, -0.290, 0.090), LOOK), ring=True)
    return part.build()


# ---------------------------------------------------------------- both of them
PAINTS = COATS | {"black": lambda: painted("Black coat", (0.016, 0.013, 0.016), gloss=0.5, soil=0.12, chipped=0.6), "copper": lambda: metal("Copper", (0.62, 0.27, 0.13), (0.24, 0.42), soil=0.10)}
AMBER, TURQUOISE = (1.0, 0.62, 0.20), (0.06, 0.75, 0.62)
MODELS = {  # what it is made of, what shines on it, how small it is built, how wide its picture is, what it is looked at from and how high it hangs then
    "Nest": (((nest_iron, "iron"), (nest_orange, "orange"), (nest_steel, "steel"), (nest_teal, "teal"), (nest_copper, "copper"), (nest_warning, "warning"), (nest_dark, "dark")),
        tuple((pad_light(n), (f"M_NestPad{n + 1}", TURQUOISE, 5.0)) for n in range(3)) + ((beacon, ("M_NestBeacon", AMBER, 5.0)),), 1 / 6, 2048,
        (("nest_front", (0, -8.2, 2.6), (0, 0, 1.55), 38), ("nest_above", (4.6, -4.6, 4.8), (0, 0, 1.25), 38), ("nest_back", (-3.8, 6.2, 2.8), (0, 0, 1.5), 38), ("nest_near", (0.5, -3.4, 2.1), (0, -0.4, 1.35), 34)), 0),
    "Drone": (((drone_iron, "iron"), (drone_orange, "orange"), (drone_steel, "steel"), (drone_teal, "teal"), (drone_copper, "copper"), (drone_black, "black"), (drone_dark, "dark")),
        ((thrust, ("M_DroneThrust", TURQUOISE, 7.0)), (drone_eye, ("M_DroneEye", (1.0, 0.85, 0.62), 6.0))), 1 / 2, 1024,
        (("drone_front", (0.7, -2.1, 0.45), (0, 0, -0.10), 46), ("drone_above", (-1.2, -1.3, 1.5), (0, 0, -0.05), 46), ("drone_below", (1.0, -1.5, -0.42), (0, 0, -0.08), 44), ("drone_back", (0.9, 1.9, 0.6), (0, 0, -0.10), 46)), STAND),
}

for name, (body, shining, small, side, views, high) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    if arguments()[1] == "look" and high:
        for o in parts + plain:
            o.location = (0, 0, high * small)
        views = [(view, (x, y, z + high), (a, b, c + high), lens) for view, (x, y, z), (a, b, c), lens in views]
    machine(name, parts, plain, [paints[key] for _, key in body], views, ((1.0, 0.72, 0.40), 14, (1.6, -2.6, 3.4) if name == "Nest" else (0.7, -1.3, 1.9)), side)
