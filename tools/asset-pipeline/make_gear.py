"""Models the gear shop, a cart with a striped awning, and the lamp that it sells.

blender -b --factory-startup -P make_gear.py -- <out dir> [look | bake]

MODEL=Lamp or MODEL=GearShop makes one of them.

Metres. Customers stand on the shop's -Y side, X is to their right and Z is up; it stands on the origin. The lamp grows along Z out of the
ground it hangs on, whichever way that looks, so it is the same from all sides.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

TOP, FLOOR = 1.06, 0.54  # the counter and the floor of the cart
WHEEL = (0.62, 0.34)  # where the axle is along the cart, and how large a wheel
CLOTH, STRIPES = 1.62, 13  # half as wide as the awning, and what it is sewn of
LAMPS = [(0.30 + 0.42 * (n % 3), 0.445, 1.52 + 0.44 * (n // 3)) for n in range(6)]  # where the game hangs lamps on the board
LOOSE = [(1.78, -0.25, 0.070), (2.05, -0.12, 0.070)]  # and where it puts them in the crate


def board(part, wide, deep, thick, x, y, z, bevel=0.008, wear=0.0):
    part.solid(block((wide, deep, thick), bevel), (x, y, z), wear=wear)


def roof(y):
    """How high the awning is over a place between the back and the front."""
    return 2.82 - 0.42 * ((y + 0.15) / 0.9) ** 2


def bow(x, first, last, up=0.0, n=26):
    ys = np.linspace(first, last, n)
    return np.stack([np.full(n, x), ys, roof(ys) + up], -1)


def ended(rows):
    """A sweep with its two ends closed."""
    return np.concatenate([np.broadcast_to(rows[:1].mean(1, keepdims=True), rows[:1].shape), rows, np.broadcast_to(rows[-1:].mean(1, keepdims=True), rows[:1].shape)])


# ---------------------------------------------------------------- the lamp
def lamp_iron(material):
    part = Big("Iron", material)
    base = [(-0.030, 0.0001), (-0.030, 0.110), (0.004, 0.120), (0.018, 0.118), (0.022, 0.114), (0.022, 0.0001)]
    part.grid(standing(base, (0, 0, 0), 48, 0.003), 0.3, ring=True)
    for turn, c, s in around(3):  # spikes that hold it in the ground
        part.grid(moved(lathe([(0, 0.0001), (0, 0.011), (0.040, 0.009), (0.075, 0.0005)], 10, 0.001, light=True), (0.078 * c, 0.078 * s, -0.010), (0, 90, 0)), 0.5, ring=True)
    # the cage: hoops over the glass, and a ring that ties them together
    a = np.linspace(0, math.pi, 25)
    for turn, c, s in around(3):
        side, high = 0.088 * np.sign(np.cos(a)) * np.abs(np.cos(a)) ** 0.55, 0.036 + 0.166 * np.sin(a) ** 0.55
        part.grid(sweep(np.stack([side * math.cos(math.radians(turn / 2)), side * math.sin(math.radians(turn / 2)), high], -1), squared(0.0052, 0.0052, 2.0, 10), (-math.sin(math.radians(turn / 2)), math.cos(math.radians(turn / 2)), 0)), 0.5, ring=True)
    a = np.linspace(0, 2 * math.pi + 0.08, 41)
    part.grid(ended(sweep(np.stack([0.0900 * np.cos(a), 0.0900 * np.sin(a), np.full(41, 0.112)], -1), squared(0.0050, 0.0050, 2.0, 10), (0, 0, 1))), 0.5, ring=True)
    return part.build()


def lamp_orange(material):
    part = Big("Orange", material)
    collar = [(0.018, 0.074), (0.018, 0.095), (0.044, 0.095), (0.052, 0.088), (0.052, 0.074), (0.018, 0.074)]
    part.grid(standing(collar, (0, 0, 0), 48, 0.002), 0.4, ring=True)
    return part.build()


def lamp_steel(material):
    part = Big("Steel", material)
    for turn, c, s in around(6, 0.5):
        screwed(part, 0.0062, (0.105 * c, 0.105 * s, 0.021), UP)
    part.grid(standing([(0.188, 0.0001), (0.188, 0.020), (0.196, 0.026), (0.206, 0.022), (0.211, 0.0001)], (0, 0, 0), 24, 0.002), 0.5, ring=True)  # where the hoops meet
    return part.build()


def lamp_glass(material):
    part = Big("Glass", material)
    part.grid(standing([(0.046, 0.0001), (0.046, 0.070), (0.100, 0.072), (0.128, 0.069), (0.148, 0.061), (0.165, 0.047), (0.176, 0.028), (0.181, 0.010), (0.182, 0.0001)], (0, 0, 0), 40, 0.003), ring=True)
    return part.build()


# ---------------------------------------------------------------- the cart
def cart_iron(material):
    part = Big("Iron", material)
    for y in (-0.48, 0.48):  # the frame with its axle, springs and feet
        board(part, 2.90, 0.07, 0.12, 0, y, 0.46)
        for n, long in enumerate((0.78, 0.58, 0.38)):
            board(part, long, 0.055, 0.016, WHEEL[0], y, 0.392 - n * 0.017, 0.003, 0.4)
        for x in (-1.24, 1.30):
            board(part, 0.06, 0.06, 0.42, x, y, 0.21)
            board(part, 0.20, 0.20, 0.022, x, y, 0.011)
            board(part, 0.10, 0.10, 0.10, x, y, 0.40)
    for x in (-1.40, -0.50, 0.30, 1.40):
        board(part, 0.07, 0.94, 0.09, x, 0, 0.46)
    spoke(part, (WHEEL[0], -0.70, WHEEL[1]), (WHEEL[0], 0.70, WHEEL[1]), 0.034, 0.3)
    for s in (-1, 1):  # the bar that it is towed by
        bar(part, (-1.42, s * 0.40, 0.46), (-2.12, s * 0.035, 0.46), 0.06, 0.08)
    part.grid(moved(lathe([(-0.02, 0.0001), (-0.02, 0.062), (0.10, 0.062), (0.12, 0.046), (0.12, 0.0001)], 28, 0.004), (-2.16, 0, 0.46), (0, 0, 180)), 0.4, ring=True)
    for x in (-1.40, 1.40):  # posts, bows and the rails between them
        for y in (-0.50, 0.50):
            board(part, 0.06, 0.06, 1.62, x, y, 1.80)
    for x in (-1.40, 0.0, 1.40):
        part.grid(ended(sweep(bow(x, 0.72, -1.05, -0.030), squared(0.020, 0.020, 3.0, 12), (0, 0, 1))), 0.2, ring=True)
    for y in (0.70, -0.50, -1.03):
        spoke(part, (-1.56, y, roof(y) - 0.045), (1.56, y, roof(y) - 0.045), 0.020)
    for x in (-1.40, 1.40):
        spoke(part, (x, -0.52, 1.95), (x, -1.00, roof(-1.0) - 0.05), 0.016)
    # round the counter, and what holds it up
    board(part, 2.96, 0.022, 0.080, 0, -0.806, TOP - 0.040, 0.004)
    for x in (-1.491, 1.491):
        board(part, 0.022, 0.76, 0.080, x, -0.425, TOP - 0.040, 0.004)
    gusset = plate([(0, 0), (0, -0.24), (-0.04, -0.24), (-0.25, -0.05), (-0.25, 0)], 0.020, 0.003, 1)
    for x in (-1.30, -0.44, 0.44, 1.30):
        part.solid(gusset, (x, -0.525, TOP - 0.070), SIDE)
    # shelves and the sign's frame
    for z in (1.46, 1.92):
        board(part, 1.34, 0.30, 0.022, -0.70, 0.35, z, 0.004)
        for x in (-1.30, -0.10):
            part.solid(plate([(0, 0), (0, -0.16), (-0.24, 0)], 0.014, 0.002, 1), (x, 0.49, z - 0.011), SIDE)
    for z in (2.965, 3.475):
        board(part, 2.60, 0.09, 0.055, 0, -0.36, z)
    for x in (-1.275, 1.275):
        board(part, 0.055, 0.085, 0.50, x, -0.36, 3.22)
    for x in (-0.95, 0.95):
        board(part, 0.055, 0.055, 0.42, x, -0.30, 2.84)
        spoke(part, (x, 0.45, roof(0.45)), (x, -0.31, 3.36), 0.016)
    # what lies about: the jerrycan's cap, a coil's hook, the vice on the counter
    spoke(part, (-0.10, 0.49, 2.30), (-0.10, 0.36, 2.32), 0.012)
    return part.build()


def cart_teal(material):
    part = Big("Teal", material)
    part.solid(corrugated(2.80, 1.56, 0.030, 0.008), (0, 0.500, 1.76))
    for x in (-1.02, -0.34, 0.34, 1.02):  # the front and the back of the cart
        for y in (-0.512, 0.512):
            part.solid(plate(box(-0.315, 0.315, -0.215, 0.215, 0.03), 0.026, 0.008), (x, y, 0.775), FRONT)
    for x in (-1.425, 1.425):
        part.solid(plate(box(-0.46, 0.46, -0.225, 0.225, 0.03), 0.026, 0.008), (x, 0, 0.775), SIDE)
    a = np.radians(np.linspace(8, 172, 22))  # over the wheels
    for y in (-0.645, 0.645):
        line = np.stack([WHEEL[0] + 0.415 * np.cos(a), np.full(22, y), WHEEL[1] + 0.415 * np.sin(a)], -1)
        part.grid(ended(sweep(line, squared(0.007, 0.115, 6.0, 20), (0, 1, 0))), 0.3, ring=True)
    # a jerrycan on the lower shelf
    part.solid(plate(rounded([(-0.10, 0, 0.02), (0.10, 0, 0.02), (0.10, 0.27, 0.03), (-0.10, 0.27, 0.03)]), 0.13, 0.014, 3), (-0.34, 0.36, 1.474), FRONT, 0.3)
    for s in (-1, 1):
        bar(part, (-0.34 - 0.065, 0.36 + s * 0.034, 1.775), (-0.34 + 0.035, 0.36 + s * 0.034, 1.775), 0.018, 0.018, 0.005, 0.5)
        for x in (-0.395, -0.315):
            board(part, 0.018, 0.018, 0.036, x, 0.36 + s * 0.034, 1.757, 0.003)
    crate_of(part, -1.16, 0.36, 1.934)
    return part.build()


def cart_orange(material):
    part = Big("Orange", material)
    for s in (-1, 1):  # rims
        rim = [(-0.085, 0.0001), (-0.085, 0.165), (-0.100, 0.200), (-0.085, 0.215), (0.085, 0.215), (0.100, 0.200), (0.085, 0.165), (0.030, 0.150), (0.045, 0.085), (0.075, 0.070), (0.075, 0.0001)]
        part.grid(moved(lathe(rim, 40, 0.005), (WHEEL[0], s * 0.645, WHEEL[1]), (0, 0, s * 90)), 0.3, ring=True)
    for z in (0.548, 1.000):  # the frame round the panels
        for y in (-0.500, 0.500):
            board(part, 2.86, 0.045, 0.045, 0, y, z, 0.006)
        for x in (-1.410, 1.410):
            board(part, 0.045, 0.98, 0.045, x, 0, z, 0.006)
    for x in (-1.41, -0.68, 0.0, 0.68, 1.41):
        for y in (-0.500, 0.500):
            board(part, 0.041, 0.038, 0.45, x, y, 0.775, 0.006)
    crate_of(part, -0.75, 0.36, 1.934)
    crate_of(part, -1.16, 0.36, 1.474)
    # a helmet on the upper shelf
    brim = [(0.0, 0.10), (0.0, 0.150), (0.008, 0.158), (0.014, 0.148), (0.030, 0.128), (0.075, 0.118), (0.115, 0.086), (0.136, 0.040), (0.141, 0.0001)]
    part.grid(standing(brim, (-0.36, 0.34, 1.934), 40, 0.003), 0.3, ring=True)
    bar(part, (-0.36, 0.34 - 0.115, 2.030), (-0.36, 0.34 + 0.115, 2.030), 0.022, 0.050, 0.008, 0.5)
    return part.build()


def cart_red(material):
    part = Big("Red", material)
    # a tool box on the counter, a bin
    part.solid(plate(rounded([(-0.19, 0, 0.012), (0.19, 0, 0.012), (0.19, 0.125, 0.02), (-0.19, 0.125, 0.02)]), 0.20, 0.008), (1.12, -0.42, TOP), FRONT, 0.2)
    part.solid(plate(rounded([(-0.185, 0, 0), (0.185, 0, 0), (0.185, 0.045, 0.03), (-0.185, 0.045, 0.03)]), 0.19, 0.010, 3), (1.12, -0.42, TOP + 0.130), FRONT, 0.2)
    crate_of(part, -0.97, 0.36, 1.474)
    return part.build()


def cloth(part, first):
    wide = 2 * CLOTH / STRIPES
    for n in range(first, STRIPES, 2):
        x = -CLOTH + (n + 0.5) * wide
        line = bow(x, 0.74, -1.07, 0.0, 30)
        hang = 0.012 * np.sin(np.linspace(0, 3 * math.pi, 30))[:, None] * [0, 0, 1]  # it sags between the rails
        part.grid(ended(sweep(line - hang, squared(wide / 2 - 0.0008, 0.007, 8.0, 20), (0, 0, 1))), 0.1, ring=True)
        a = np.linspace(math.pi, 2 * math.pi, 13)
        flap = [(wide / 2 - 0.001, 0.0), (-wide / 2 + 0.001, 0.0)] + [((wide / 2 - 0.001) * math.cos(t), -0.085 + 0.075 * math.sin(t)) for t in a]
        part.solid(plate(flap[::-1], 0.012, 0.002, 1), (x, -1.072, roof(-1.07) + 0.004), (82, 0, 0))


def cart_stripes(material):
    part = Big("Stripes", material)
    cloth(part, 0)
    return part.build()


def cart_canvas(material):
    part = Big("Canvas", material)
    cloth(part, 1)
    return part.build()


def cart_wood(material):
    part = Big("Wood", material)
    for n in range(3):
        along(part, block((2.96, 0.250, 0.060), 0.007), (0, -0.670 + n * 0.254, TOP - 0.030), wear=0.4)
    for n in range(4):
        along(part, block((2.76, 0.232, 0.030), 0.005), (0, -0.355 + n * 0.236, FLOOR - 0.018), wear=0.5)
    for n in range(5):  # what the lamps hang on
        along(part, block((1.34, 0.024, 0.186), 0.005), (0.72, 0.468, 1.36 + n * 0.190), wear=0.2)
    # a crate for lamps beside the cart
    for s in (-1, 1):
        for n in range(3):
            along(part, block((0.62, 0.018, 0.118), 0.004), (1.92, -0.18 + s * 0.220, 0.075 + n * 0.128), wear=0.3)
            along(part, block((0.422, 0.018, 0.118), 0.004), (1.92 + s * 0.301, -0.18, 0.075 + n * 0.128), (0, 0, 90), 0.3)
        for y in (-0.395, 0.035):
            along(part, block((0.40, 0.032, 0.032), 0.004), (1.92 + s * 0.275, y, 0.200), (0, 90, 0), 0.3)
    along(part, block((0.60, 0.42, 0.018), 0.003), (1.92, -0.18, 0.030))
    return part.build()


def cart_steel(material):
    part = Big("Steel", material)
    for s in (-1, 1):
        for turn, c, k in around(6):
            screwed(part, 0.013, (WHEEL[0] + 0.115 * c, s * (0.645 + 0.040), WHEEL[1] + 0.115 * k), (0, 0, s * 90))
        part.grid(moved(lathe([(0.070, 0.0001), (0.070, 0.050), (0.100, 0.044), (0.106, 0.0001)], 24, 0.003), (WHEEL[0], s * 0.645, WHEEL[1]), (0, 0, s * 90)), 0.5, ring=True)
    ball(part, (-2.31, 0, 0.46), 0.030)
    for x in np.linspace(-1.36, 1.36, 8):
        screwed(part, 0.012, (x, -0.818, TOP - 0.040), LOOK)
    for x in (-1.02, -0.34, 0.34, 1.02):
        for a in (-0.28, 0.28):
            for b in (-0.18, 0.18):
                screwed(part, 0.011, (x + a, -0.526, 0.775 + b), LOOK)
    for x in (-1.24, 1.24):
        for z in (2.965, 3.475):
            screwed(part, 0.012, (x, -0.406, z), LOOK)
    # the handles of the tool box and the drawers
    spoke(part, (1.04, -0.42, TOP + 0.205), (1.20, -0.42, TOP + 0.205), 0.009, 0.6)
    for x in (1.05, 1.19):
        spoke(part, (x, -0.42, TOP + 0.170), (x, -0.42, TOP + 0.207), 0.006)
    for x in (1.02, 1.22):
        board(part, 0.030, 0.012, 0.045, x, -0.528, TOP + 0.128, 0.003, 0.5)
    for n in range(14):  # bolts in the bins
        r = 0.016 + 0.004 * (n % 3)
        at = ((-1.16, 1.934), (-0.75, 1.934), (-1.16, 1.474), (-0.97, 1.474))[n % 4]
        nut = lathe([(-0.5 * r, 0.5 * r), (-0.5 * r, r), (0.5 * r, r), (0.5 * r, 0.5 * r), (-0.5 * r, 0.5 * r)], 6, 0.001, light=True)
        part.grid(moved(nut, (at[0] - 0.045 + 0.045 * (n // 4 % 3), 0.32 + 0.05 * (n % 3), at[1] + 0.045), (n * 50, n * 77, n * 31)), 0.5, ring=True)
    return part.build()


def cart_dark(material):
    part = Big("Dark", material)
    for s in (-1, 1):  # tyres with a tread
        tyre = [(-0.080, 0.212), (-0.095, 0.250), (-0.090, 0.310), (-0.070, 0.334), (-0.030, 0.340), (-0.022, 0.330), (0.022, 0.330), (0.030, 0.340), (0.070, 0.334), (0.090, 0.310), (0.095, 0.250), (0.080, 0.212), (-0.080, 0.212)]
        part.grid(moved(lathe(tyre, 56, 0.004), (WHEEL[0], s * 0.645, WHEEL[1]), (0, 0, 90)), 0.4, ring=True)
    # a cable in a coil on its hook
    a = np.linspace(0, 10 * math.pi, 150)
    r = 0.125 + 0.006 * np.sin(a * 0.31)
    part.grid(sweep(np.stack([-0.10 + r * np.cos(a), 0.375 + 0.045 * np.sin(np.linspace(0, 3 * math.pi, 150)), 2.18 + r * np.sin(a)], -1), squared(0.011, 0.011, 2.0, 8), (0, 1, 0)), 0.3, ring=True)
    # the wire of the bulbs, and their sockets
    part.grid(sweep(WIRE, squared(0.007, 0.007, 2.0, 8), (0, 1, 0)), ring=True)
    for x, y, z in BULBS:
        part.grid(standing([(z - 0.045, 0.0001), (z - 0.045, 0.020), (z + 0.008, 0.020), (z + 0.012, 0.0001)], (x, y, 0), 14, 0.002), ring=True)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.030), (0.035, 0.030), (0.035, 0.0001)], 20, 0.003), (-0.285, 0.36, 1.735), UP), ring=True)  # the jerrycan's cap
    return part.build()


def cart_black(material):
    part = Big("Black", material)
    board(part, 2.50, 0.05, 0.47, 0, -0.355, 3.22, 0.004)  # the sign
    return part.build()


def swag(n):
    x = np.linspace(-1.52, 1.52, n)
    return np.stack([x, np.full(n, -0.98), 2.385 - 0.075 * np.abs(np.cos(x / 1.52 * math.pi))], -1)


WIRE, BULBS = swag(90), [tuple(p) for p in swag(19)[1:-1]]


def cart_lights(material):
    part = Big("Lights", material)
    for x, y, z in BULBS:
        part.grid(standing([(z - 0.112, 0.0001), (z - 0.108, 0.014), (z - 0.090, 0.027), (z - 0.068, 0.027), (z - 0.048, 0.016), (z - 0.045, 0.0001)], (x, y, 0), 14, 0.002), ring=True)
    return part.build()


# ---------------------------------------------------------------- all of it
def canvas(name, tone):
    """Heavy cloth, bleached on its folds and stained by the dust."""
    p = Paint(name)
    big, fine = p.noise(11, detail=8), p.noise(260, detail=3)
    weave = p.math("MULTIPLY", p.noise(24, (0.8, 40, 40), 3, 0.6), p.noise(24, (40, 0.8, 40), 3, 0.6, 0, (3, 1, 2)))
    colour = p.mix(p.band(big, 0.3, 0.75), tone, tuple(c * 0.66 for c in tone))
    colour = p.mix(p.math("MULTIPLY", p.band(weave, 0.18, 0.42), 0.35), colour, tuple(min(1.0, c * 1.35 + 0.02) for c in tone))
    colour, rough, metal, bump = dirty(p, colour, 0.88, 0.0, p.math("ADD", p.math("MULTIPLY", weave, 1.2), p.math("MULTIPLY", fine, 0.3)), 0.32)
    p.end(colour, rough, metal, bump, 0.0006)
    return p


PAINTS = COATS | {"black": lambda: painted("Black coat", (0.016, 0.013, 0.016), gloss=0.5, soil=0.12, chipped=0.6), "wood": lambda: timber("Oak", False), "stripes": lambda: canvas("Red cloth", (0.46, 0.036, 0.020)), "canvas": lambda: canvas("Pale cloth", (0.60, 0.47, 0.31))}
WARM = (1.0, 0.72, 0.40)
MODELS = {  # what it is made of, what shines on it, how small it is built, how wide its picture is and what it is looked at from
    "Lamp": (((lamp_iron, "iron"), (lamp_orange, "orange"), (lamp_steel, "steel")), ((lamp_glass, ("M_LampGlass", WARM, 8.0)),), 1, 1024,
        (("lamp", (0.42, -0.42, 0.34), (0, 0, 0.075), 60), ("lamp_side", (0.0, -0.62, 0.10), (0, 0, 0.08), 60), ("lamp_top", (0.10, -0.12, 0.60), (0, 0, 0.05), 55), ("lamp_far", (1.8, -2.4, 1.5), (0, 0, 0.1), 40))),
    "GearShop": (((cart_iron, "iron"), (cart_teal, "teal"), (cart_orange, "orange"), (cart_red, "red"), (cart_stripes, "stripes"), (cart_canvas, "canvas"), (cart_wood, "wood"), (cart_steel, "steel"), (cart_dark, "dark"), (cart_black, "black")), ((cart_lights, ("M_GearShopLight", WARM, 8.0)),), 1 / 4, 4096,
        (("shop_front", (0, -5.6, 1.70), (0, 0, 1.75), 32), ("shop_far", (-4.2, -4.6, 1.8), (0, 0, 1.60), 32), ("shop_right", (4.4, -3.4, 2.2), (0.3, 0, 1.45), 32), ("shop_back", (3.6, 4.4, 3.2), (0, 0, 1.6), 32),
         ("shop_counter", (0.1, -2.5, 1.70), (0.1, 0, 1.55), 28), ("shop_wheel", (1.4, -2.4, 1.1), (0.6, -0.4, 0.55), 34)))}


def lamps_on_show():
    """The lamps that the game puts there, for the pictures."""
    paints = {}
    parts, glass = built(MODELS["Lamp"], paints, PAINTS)
    for n, (x, y, z) in enumerate(LAMPS + LOOSE):
        for o in parts + glass:
            each = o if n == 0 else o.copy()
            if n:
                bpy.context.collection.objects.link(each)
            each.location = [c * Big.small for c in (x, y, z)]
            each.rotation_euler = (math.radians(90) if n < len(LAMPS) else 0, 0, 0)


for name, (body, shining, small, side, views) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    if arguments()[1] == "look" and name == "GearShop":
        lamps_on_show()
    machine(name, parts, plain, [paints[key] for _, key in body], views, (WARM, 40 if small < 1 else 3, (0.2, -0.75, 2.25) if small < 1 else (0.5, -0.6, 0.7)), side)
