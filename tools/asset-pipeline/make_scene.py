"""Models what makes the crater a place: the altar for the core, the flags round the claim, the yard behind the furnace, the rocks, and an old digger
that somebody left here long ago.

blender -b --factory-startup -P make_scene.py -- <out dir> [look | bake]        MODEL=CoreAltar|BorderFlag|Yard|CraterRock|CraterSpire|CraterStone|MoonBoulder|OldDigger makes only that one

Metres. The front looks along -Y, X is to the right of who stands before it, Z is up and the ground is at 0. KraterCore.cpp has the height of the altar's seat
and its steps, and KraterScene.cpp where everything stands and what is solid in the yard.
"""
import math
import os
import sys

import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

FRONT = (90, 0, 0)


def hoop(part, z, r, wide, tall, wear=0.4, sides=64, b=0.004, at=(0, 0, 0)):
    """A level ring: its foot, the middle of it, and how wide and tall it is."""
    part.grid(standing([(z, r - wide / 2), (z, r + wide / 2), (z + tall, r + wide / 2), (z + tall, r - wide / 2), (z, r - wide / 2)], at, sides, b), wear, ring=True)


def drum(part, at, r, tall, lying=None, wear=0.3):
    """A barrel with two ribs. It stands, or lies turned by so many degrees."""
    shape = [(0, 0.0001), (0, r), (0.33 * tall, r), (0.35 * tall, r + 0.012), (0.37 * tall, r), (0.65 * tall, r), (0.67 * tall, r + 0.012), (0.69 * tall, r), (tall, r), (tall, r - 0.02), (tall - 0.02, r - 0.03), (tall - 0.02, 0.0001)]
    part.grid(moved(lathe(shape, 32, 0.004), at, UP if lying is None else (0, 0, lying)), wear, ring=True)


# ---------------------------------------------------------------- the altar of the core
STEPS = ((2.30, 0.16), (1.90, 0.32), (1.50, 0.48))  # radius and height of each
DAIS = STEPS[-1][1]
SEAT = DAIS + 1.15


def tusk(side, out=0.0, first=0.0, last=1.0, scale=1.0, n=48):
    """The line of an arm that rises beside the core and bends over it, and how thick it is on the way."""
    line = smooth_path([(1.70, 0.12, 0.30), (2.06, 0.12, 1.20), (2.12, 0.10, 2.30), (1.78, 0.06, 3.35), (1.05, 0.0, 4.02)], 80, 60)
    pick = np.linspace(first * 79, last * 79, n)
    line = np.stack([np.interp(pick, np.arange(80), line[:, c]) for c in range(3)], -1)
    line[:, 0] -= out
    share = pick / 79
    thick = (0.26 - 0.17 * share) * scale
    return line * [side, 1, 1], np.array([squared(t, t * 0.72, 3.5, 28) for t in thick])


def altar_iron(material):
    part = Big("Iron", material)
    low = 0.0
    for r, high in STEPS:
        part.grid(standing([(low - 0.10, 0.0001), (low - 0.10, r), (high - 0.045, r), (high - 0.045, r - 0.03), (high, r - 0.03), (high, 0.60), (high, 0.40), (high, 0.0001)], (0, 0, 0), 96, 0.008), 0.3, ring=True)
        low = high
    z = DAIS
    part.grid(standing([(z, 0.0001), (z, 0.46), (z + 0.10, 0.44), (z + 0.16, 0.20), (z + 0.62, 0.13), (z + 0.70, 0.20), (z + 0.70, 0.0001)], (0, 0, 0), 48, 0.008), 0.3, ring=True)
    for turn, c, s in around(3, math.pi / 6):  # the arms of the cradle
        part.grid(closed(pipe([(0.10 * c, 0.10 * s, SEAT - 0.49), (0.22 * c, 0.22 * s, SEAT - 0.44), (0.28 * c, 0.28 * s, SEAT - 0.34), (0.300 * c, 0.300 * s, SEAT - 0.215)], 0.030, 40, 14, 12)), 0.4, ring=True)
    for side in (-1, 1):
        line, shape = tusk(side)
        part.grid(closed(sweep(line, shape)), 0.35, ring=True)
        part.solid(block((0.86, 0.80, 0.26), 0.03), (side * 1.72, 0.12, 0.29), wear=0.4)
        board(part, 0.30, 0.30, 0.62, side * 1.28, -1.36, 0.31, 0.03, 0.4)
    return part.build()


def altar_orange(material):
    part = Big("Orange", material)
    for side in (-1, 1):  # plates over the arms, like the scales of a beast
        for first, last in ((0.10, 0.27), (0.31, 0.47), (0.51, 0.66), (0.70, 0.82)):
            line, shape = tusk(side, -0.030, first, last, 1.03, 14)
            part.grid(closed(sweep(line, shape)), 0.6, ring=True)
        board(part, 0.34, 0.34, 0.10, side * 1.28, -1.36, 0.66, 0.02, 0.6)
    return part.build()


def altar_gold(material):
    part = Big("Gold", material)
    for r, high in STEPS:
        hoop(part, high - 0.040, r - 0.012, 0.045, 0.046, 0.5)
    for n in range(6):  # the six rings of the star labyrinth
        hoop(part, DAIS - 0.002, 0.62 + 0.13 * n, 0.026, 0.010, 0.3)
    hoop(part, SEAT - 0.225, 0.300, 0.055, 0.026, 0.5, 72, 0.003)
    hoop(part, DAIS + 0.36, 0.16, 0.06, 0.05, 0.5, 48)
    hoop(part, 3.98, 1.02, 0.10, 0.11, 0.5)  # the crown over it
    hoop(part, 4.02, 0.80, 0.045, 0.05, 0.5)
    for turn, c, s in around(12):
        bar(part, (0.80 * c, 0.80 * s, 4.045), (1.00 * c, 1.00 * s, 4.045), 0.03, 0.03, 0.004)
    for turn, c, s in around(6, math.pi / 6):
        tapered(part, (1.02 * c, 1.02 * s, 4.06), (1.10 * c, 1.10 * s, 4.52), [(0, 0.0001), (0, 0.045), (1, 0.004), (1, 0.0001)], 10)
    for side in (-1, 1):
        for at in (0.29, 0.49, 0.68):
            line, shape = tusk(side, 0, at - 0.012, at + 0.012, 1.10, 6)
            part.grid(closed(sweep(line, shape)), 0.6, ring=True)
    return part.build()


def altar_steel(material):
    part = Big("Steel", material)
    for side in (-1, 1):
        for x in (-0.32, 0.32):
            for y in (-0.29, 0.29):
                screwed(part, 0.030, (side * 1.72 + x, 0.12 + y, 0.425), UP)
    for r, high in STEPS[:2]:
        for turn, c, s in around(24, 0.13):
            screwed(part, 0.018, ((r - 0.20) * c, (r - 0.20) * s, high), UP)
    return part.build()


def altar_light(material):
    part = Big("Lights", material)
    low = 0.0
    for r, high in STEPS:
        hoop(part, low + 0.055, r - 0.004, 0.02, 0.026, 0, 64, 0.001)
        low = high
    hoop(part, DAIS - 0.004, 0.50, 0.05, 0.012, 0, 56, 0.001)
    hoop(part, 3.972, 1.02, 0.045, 0.012, 0, 64, 0.001)
    for side in (-1, 1):
        line, shape = tusk(side, 0.0, 0.14, 0.95, 1.0)
        thick = shape[:, :, 0].max(1)
        line[:, 0] -= side * thick * 0.99  # along the inside of the arm
        part.grid(closed(sweep(line, np.array([squared(0.016, 0.030, 3, 10)] * len(line)))), ring=True)
        part.grid(standing([(0.71, 0.0001), (0.71, 0.10), (0.84, 0.085), (0.88, 0.0001)], (side * 1.28, -1.36, 0), 24, 0.004), ring=True)
    return part.build()


# ---------------------------------------------------------------- a flag at the border of the claim
def flag_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(-0.5, 0.0001), (-0.5, 0.020), (1.66, 0.016), (1.66, 0.0001)], (0, 0, 0), 12, 0.003), 0.3, ring=True)
    part.grid(standing([(-0.1, 0.0001), (-0.1, 0.13), (0.03, 0.11), (0.08, 0.05), (0.08, 0.0001)], (0, 0, 0), 20, 0.006), 0.3, ring=True)
    return part.build()


def flag_warning(material):
    part = Big("Stripes", material)
    part.grid(standing([(0.30, 0.0001), (0.30, 0.026), (0.92, 0.026), (0.92, 0.0001)], (0, 0, 0), 14, 0.003), 0.3, ring=True)
    part.grid(standing([(1.655, 0.0001), (1.655, 0.030), (1.70, 0.034), (1.73, 0.0001)], (0, 0, 0), 14, 0.003), 0.4, ring=True)
    return part.build()


def flag_cloth(material):
    """The game colours it and lets it wave: it hangs on the pole at X 0.02."""
    part = Big("Cloth", material)
    x, v = np.linspace(0, 1, 15)[:, None], np.linspace(-1, 1, 7)[None]
    tall = 0.215 * (1 - 0.86 * x)
    p = np.stack([0.018 + 0.66 * x * np.ones_like(v), 0.045 * np.sin(x * 7 + 0.5 * v) * x, 1.40 + tall * v - 0.05 * x ** 2 * np.ones_like(v)], -1)
    part.grid(p)
    part.grid(p + [0, 0.004, 0], flip=True)
    return part.build()


# ---------------------------------------------------------------- the yard behind the furnace
TANK = (-1.95, 0.95, 1.02)


def yard_teal(material):
    part = Big("Teal", material)
    part.grid(moved(lathe([(-1.55, 0.0001), (-1.52, 0.30), (-1.36, 0.56), (-1.15, 0.66), (1.15, 0.66), (1.36, 0.56), (1.52, 0.30), (1.55, 0.0001)], 56, 0.01), TANK), 0.3, ring=True)
    drum(part, (1.10, 1.45, 0), 0.29, 0.88)
    drum(part, (0.62, 0.35, 0.29), 0.29, 0.88, 62)
    part.solid(block((0.95, 0.72, 0.66), 0.03), (3.05, 1.55, 0.33), (0, 0, 8), 0.5)
    return part.build()


def yard_orange(material):
    part = Big("Orange", material)
    for x in (-0.95, 0.95):
        part.solid(plate([(-0.60, 0), (0.60, 0), (0.52, 0.72), (-0.52, 0.72)], 0.14, 0.01), (TANK[0] + x, TANK[1], 0), (90, 0, 90), 0.4)
    drum(part, (0.46, 1.62, 0), 0.29, 0.88)
    for n in range(3):  # bottles of gas, chained to their rack
        part.grid(standing([(0.05, 0.0001), (0.05, 0.13), (1.22, 0.13), (1.34, 0.09), (1.38, 0.045), (1.46, 0.045), (1.46, 0.0001)], (2.20 + 0.31 * n, -1.32, 0), 28, 0.008), 0.4, ring=True)
    part.solid(block((0.80, 0.66, 0.52), 0.03), (3.02, 1.52, 0.93), (0, 0, -11), 0.5)
    return part.build()


def yard_red(material):
    part = Big("Red", material)
    drum(part, (0.80, 2.18, 0), 0.29, 0.88)
    drum(part, (0.79, 1.72, 0.885), 0.29, 0.88)
    part.grid(moved(lathe([(-0.02, 0.17), (0.02, 0.17), (0.02, 0.21), (-0.02, 0.21), (-0.02, 0.17)], 28, 0.006), (TANK[0] + 0.30, TANK[1], 2.10), UP), 0.6, ring=True)  # the valve's wheel
    for a in (0, 60, 120):
        part.solid(block((0.36, 0.024, 0.02), 0.004), (TANK[0] + 0.30, TANK[1], 2.10), (0, 0, a))
    return part.build()


def yard_iron(material):
    part = Big("Iron", material)
    for x in (-0.95, 0.95):  # the straps of the tank
        part.grid(moved(lathe([(-0.05, 0.655), (-0.05, 0.680), (0.05, 0.680), (0.05, 0.655), (-0.05, 0.655)], 56, 0.004), (TANK[0] + x, TANK[1], TANK[2])), 0.4, ring=True)
    part.grid(standing([(TANK[2] + 0.60, 0.0001), (TANK[2] + 0.60, 0.16), (TANK[2] + 0.72, 0.16), (TANK[2] + 0.72, 0.05), (2.10, 0.035), (2.10, 0.0001)], (TANK[0] + 0.30, TANK[1], 0), 24, 0.006), 0.4, ring=True)
    for n, (x, z) in enumerate(((0, 0.17), (0.35, 0.17), (0.70, 0.17), (1.05, 0.17), (0.175, 0.472), (0.525, 0.472), (0.875, 0.472), (0.35, 0.775))):  # a stack of pipes
        end = 1.45 + 0.09 * math.sin(n * 2.6)
        part.grid(moved(lathe([(-1.5, 0.140), (-1.5, 0.168), (end, 0.168), (end, 0.140), (-1.5, 0.140)], 28, 0.004), (-2.15, -1.78 + x, z)), 0.4, ring=True)
    for x in (-3.2, -1.1):
        for y in (-1.98, -0.52):
            board(part, 0.07, 0.07, 1.0, x, y, 0.5, 0.008, 0.4)
    for x in (2.02, 3.0):
        board(part, 0.05, 0.05, 1.15, x, -1.10, 0.575, 0.006, 0.4)
    bar(part, (2.02, -1.14, 0.95), (3.0, -1.14, 0.95), 0.03, 0.06)
    bar(part, (2.02, -1.14, 0.35), (3.0, -1.14, 0.35), 0.03, 0.06)
    part.grid(standing([(0, 0.0001), (0, 0.24), (0.05, 0.22), (0.07, 0.05), (3.0, 0.035), (3.0, 0.0001)], (1.62, 0.25, 0), 20, 0.006), 0.3, ring=True)  # the post of a lamp
    bar(part, (1.62, 0.25, 2.95), (1.62, -0.45, 3.10), 0.05, 0.05)
    part.solid(block((0.46, 0.30, 0.14), 0.03), (1.62, -0.55, 3.08), (-14, 0, 0), 0.4)
    return part.build()


def yard_steel(material):
    part = Big("Steel", material)
    gear(part, 0.72, 0.16, 26, (1.50, 2.30, 0.70), (0, -14, 90))
    part.grid(closed(pipe([(TANK[0] - 1.0, TANK[1], 1.66), (TANK[0] - 1.0, TANK[1], 2.02), (TANK[0] - 1.0, TANK[1] - 0.7, 2.05), (TANK[0] - 1.0, -1.0, 2.05), (TANK[0] - 1.0, -2.5, 2.05)], 0.075, 60, 18, 20)), 0.4, ring=True)
    for y in (0.2, -1.0, -2.1):
        disc(part, (TANK[0] - 1.0, y, 2.05), 0.125, 0.07, (0, 0, 90), 24)
    return part.build()


def yard_copper(material):
    """Bars that were cast and never fetched, crosswise on each other."""
    part = Big("Copper", material)
    bar_of = plate([(-0.095, 0), (0.095, 0), (0.066, 0.11), (-0.066, 0.11)], 0.56, 0.010)
    for level in range(5):
        for n in range(3 if level < 4 else 2):
            off = (n - 1) * 0.205
            place = (2.55 + (0 if level % 2 else off), 0.10 + (off if level % 2 else 0), 0.10 + level * 0.115)
            part.solid(bar_of, place, (90, 0, 90 if level % 2 else 0), 0.6)
    return part.build()


def yard_wood(material):
    part = Big("Wood", material)
    for x in (-0.28, 0, 0.28):
        along(part, block((0.09, 0.72, 0.06), 0.006), (2.55 + x, 0.10, 0.03))
    for n in range(5):
        along(part, block((0.74, 0.115, 0.022), 0.004), (2.55, -0.20 + 0.15 * n, 0.075))
    return part.build()


def yard_slag(material):
    """What the furnace leaves of the ground."""
    part = Big("Slag", material)
    r, a = np.linspace(0, 1, 40)[:, None], (np.arange(80) / 80 * 2 * math.pi)[None]
    x, y = 1.55 * r * np.cos(a), 1.15 * r * np.sin(a)
    rough = np.sin(x * 9 + 1.3 * np.sin(y * 7)) * np.sin(y * 11 + 0.8 * np.sin(x * 6)) * 0.055 + np.sin(x * 23 + y * 9) * np.sin(y * 27 - x * 5) * 0.030
    part.grid(np.stack([-1.35 + x, 2.75 + y, 1.12 * (1 - r ** 1.15) + rough * np.minimum(1, (1.03 - r) * 6) - 0.05], -1)[::-1], ring=True)
    return part.build()


def yard_light(material):
    part = Big("Lights", material)
    part.solid(block((0.38, 0.22, 0.02), 0.004), (1.62, -0.566, 3.01), (-14, 0, 0))
    return part.build()


# ---------------------------------------------------------------- rocks of the crater
def stone(name, seed, wide, tall, waist, rows=44, sides=40):
    """A rock of layers, some harder than others, broken flat at its sides. Waist gives its radius from the ground up."""
    def make(material):
        part = Big(name, material)
        rng = np.random.default_rng(seed)
        z, a = np.linspace(0, 1, rows)[:, None], (np.arange(sides) / sides * 2 * math.pi)[None]
        r = np.interp(z, np.linspace(0, 1, len(waist)), waist)
        layer = sum(np.sin(z * f + p) * s for f, p, s in zip((17, 31, 58), rng.uniform(0, 6, 3), (0.050, 0.038, 0.016)))
        side = np.full((rows, sides), 9.0)
        for turn, far in zip(np.arange(9) / 9 * 2 * math.pi + rng.uniform(-0.25, 0.25, 9), rng.uniform(0.82, 1.03, 9)):
            c = np.cos(a - turn)
            side = np.minimum(side, np.where(c > 0.1, far / np.maximum(c, 0.1), 9))
        bump = sum(np.sin(a * k + p + z * q) * s for k, p, q, s in zip((2, 3, 5, 9), rng.uniform(0, 6, 4), (3, -5, 8, 13), (0.07, 0.05, 0.030, 0.018)))
        r = r * (np.minimum(side, 1.12) + layer + bump)
        top = np.sqrt(np.clip((1 - z) / 0.07, 0.004, 1))
        lean = 0.10 * z ** 2
        p = np.stack([wide * (r * top * np.cos(a) + lean), wide * r * top * np.sin(a) * 0.86, tall * (z + 0.02 * np.sin(a * 2 + 1) * z) - 0.12 * tall], -1)
        lid = p[-1].mean(0) + (p[-1] - p[-1].mean(0)) * 0.05
        part.grid(np.concatenate([p, lid[None]]), ring=True)
        return part.build()
    return make


def moon_boulder(material, rows=84, sides=104):
    """A lump of the moon that hangs in the air: broken flat here and there, with dents of small stones that hit it. About a metre wide, its middle at 0."""
    part = Big("MoonBoulder", material)
    rng = np.random.default_rng(5)
    h, a = np.linspace(-math.pi / 2, math.pi / 2, rows)[:, None], (np.arange(sides) / sides * 2 * math.pi)[None]
    h = np.clip(h, -math.pi / 2 + 1e-3, math.pi / 2 - 1e-3)
    way = np.stack([np.cos(h) * np.cos(a), np.cos(h) * np.sin(a), np.sin(h) * np.ones_like(a)], -1)
    ways = lambda n: (lambda v: v / np.linalg.norm(v, axis=1, keepdims=True))(rng.normal(size=(n, 3)))
    r = np.full((rows, sides), 0.56)
    for face, far in zip(ways(16), rng.uniform(0.44, 0.52, 16)):  # sides where it broke off
        c = way @ face
        r = np.minimum(r, np.where(c > 0.25, far / np.maximum(c, 0.25), 9))
    r += sum(np.sin(way @ f * k + p) * s for f, k, p, s in zip(ways(9), (4, 5, 6, 9, 11, 13, 19, 23, 29), rng.uniform(0, 6, 9), (0.012, 0.012, 0.010, 0.006, 0.005, 0.005, 0.003, 0.003, 0.002)))
    hits, wides = [], []
    for hit, wide in zip(ways(400), np.concatenate([rng.uniform(0.26, 0.36, 12), rng.uniform(0.09, 0.20, 388)])):  # none cuts into another
        if all(math.acos(np.clip(hit @ h, -1, 1)) > 1.12 * (wide + w) for h, w in zip(hits, wides)):
            hits.append(hit)
            wides.append(wide)
    for hit, wide in zip(hits, wides):  # a bowl with a raised rim
        d = np.arccos(np.clip(way @ hit, -1, 1)) / wide
        r += wide * 0.34 * np.where(d < 1, 1.25 * d ** 3 - 1, 0.25 * np.exp(-(d - 1) * 9))
    part.grid(way * r[..., None] * (1.12, 0.92, 0.88), ring=True)
    return part.build()


def moon_paint():
    """Pale rock without a colour of its own: the game gives each stone the one of its layer."""
    p = Paint("MoonRock")
    big, fine, grit = p.noise(9, detail=8, rough=0.65), p.noise(48, detail=8, rough=0.7), p.noise(210, detail=4)
    colour = p.mix(p.band(big, 0.36, 0.66), (0.24, 0.24, 0.24), (0.50, 0.50, 0.50))
    colour = p.mix(p.math("MULTIPLY", p.band(fine, 0.52, 0.72), 0.55), colour, (0.13, 0.13, 0.13))
    colour = p.mix(p.band(p.corner(0.006), 0.02, 0.16), colour, (0.74, 0.74, 0.74))
    p.end(colour, p.mix(fine, 0.86, 0.98), 0.0, p.math("ADD", p.math("MULTIPLY", fine, 1.6), p.math("MULTIPLY", grit, 0.5)), 0.0030)
    return p


def rock_paint():
    """The bands of the crater's walls, blown full of sand on top."""
    p = Paint("Rock")
    x, y, z = p.axes()
    big, fine, grit = p.noise(9, detail=8, rough=0.65), p.noise(52, detail=8, rough=0.7), p.noise(230, detail=4)
    band = p.noise(5, (0.25, 0.25, 9), 6, 0.6, 0.3)
    colour = p.mix(p.band(band, 0.40, 0.60), (0.200, 0.050, 0.020), (0.52, 0.205, 0.060))
    colour = p.mix(p.math("MULTIPLY", p.band(big, 0.45, 0.72), 0.6), colour, (0.115, 0.036, 0.020))
    colour = p.mix(p.math("MULTIPLY", p.band(fine, 0.52, 0.70), 0.5), colour, (0.46, 0.150, 0.050))
    colour = p.mix(p.band(p.corner(0.006), 0.02, 0.16), colour, (0.58, 0.26, 0.105))
    p.end(colour, p.mix(fine, 0.86, 0.98), 0.0, p.math("ADD", p.math("MULTIPLY", fine, 1.4), p.math("ADD", p.math("MULTIPLY", grit, 0.4), band)), 0.0030)
    return p


# ---------------------------------------------------------------- the old digger, half in the sand
WHEEL, AXLE = 4.6, (0, 0, 2.3)
TILT = (0, 0, 0)


def on_wheel(r, a, side=0.0):
    return AXLE[0] + r * math.cos(a), AXLE[1] + side, AXLE[2] + r * math.sin(a)


def digger_rust(material):
    part = Big("Rust", material)
    for side in (-0.62, 0.62):
        ring = moved(lathe([(-0.09, WHEEL - 0.42), (-0.09, WHEEL), (0.09, WHEEL), (0.09, WHEEL - 0.42), (-0.09, WHEEL - 0.42)], 72, 0.01), (AXLE[0], AXLE[1] + side, AXLE[2]), (0, 0, 90))
        part.grid(ring, 0.5, ring=True)
        for turn, c, s in around(8, 0.2):
            a = math.radians(turn)
            bar(part, on_wheel(0.5, a, side), on_wheel(WHEEL - 0.3, a, side), 0.16, 0.24, 0.02, 0.4)
    part.grid(moved(lathe([(-1.15, 0.01), (-1.15, 0.12), (-1.15, 0.34), (-0.80, 0.34), (-0.80, 0.78), (0.80, 0.78), (0.80, 0.34), (1.15, 0.34), (1.15, 0.12), (1.15, 0.01)], 40, 0.02), AXLE, (0, 0, 90)), 0.5, ring=True)
    # the arm it hangs on, broken where it goes into the sand
    for side in (-1.05, 1.05):
        for a, b in (((0, 2.55), (11.5, 0.9)), ((0, 2.05), (11.0, -0.9))):
            bar(part, (a[0], side, a[1]), (b[0], side, b[1]), 0.20, 0.26, 0.02, 0.4)
        for n in range(6):
            x = 0.9 + n * 1.75
            up, low = 2.55 - 0.1435 * x, 2.05 - 0.268 * x
            nx = x + 1.75
            bar(part, (x, side, up), (nx, side, 2.05 - 0.268 * nx), 0.11, 0.11, 0.01, 0.4)
            bar(part, (nx, side, 2.05 - 0.268 * nx), (nx, side, 2.55 - 0.1435 * nx), 0.10, 0.10, 0.01, 0.4)
    for n in range(7):
        x = 1.6 + n * 1.5
        bar(part, (x, -1.05, 2.55 - 0.1435 * x), (x, 1.05, 2.55 - 0.1435 * x), 0.10, 0.10, 0.01, 0.4)
    return part.build()


def digger_orange(material):
    """Its buckets, with some gone, and the hut of who steered it."""
    part = Big("Orange", material)
    shell = plate([(-0.55, -0.08), (0.52, -0.08), (0.74, 0.86), (0.55, 0.92), (-0.30, 0.74), (-0.62, 0.30)], 1.16, 0.03)
    for n in range(12):
        if n in (4, 7, 9):
            continue
        a = n * math.pi / 6 + 0.1
        points, faces = shell
        # the outline's X runs along the rim and its Y outwards
        c, s = math.cos(a), math.sin(a)
        out, rim = np.array([c, 0, s]), np.array([-s, 0, c])
        p = np.array(AXLE) + rim * points[:, :1] + out * (points[:, 1:2] + WHEEL) + np.array([0, 1, 0]) * points[:, 2:3]
        part.solid((p, [f[::-1] for f in faces]), (0, 0, 0), wear=0.8)
    part.solid(block((2.5, 2.0, 2.1), 0.06), (8.6, 2.9, 0.55), (13, -9, 24), 0.8)
    part.solid(block((2.8, 2.3, 0.12), 0.03), (8.78, 2.68, 1.66), (13, -9, 24), 0.8)
    return part.build()


def digger_dark(material):
    part = Big("Dark", material)
    points, faces = block((1.7, 0.04, 0.95), 0.01)
    part.solid((points + [0, -1.0, 0.25], faces), (8.6, 2.9, 0.55), (13, -9, 24))
    points, faces = block((0.04, 1.4, 0.95), 0.01)
    part.solid((points + [-1.25, 0, 0.25], faces), (8.6, 2.9, 0.55), (13, -9, 24))
    return part.build()


# ---------------------------------------------------------------- all of them
PAINTS = COATS | {
    "gold": lambda: metal("Gold", (0.83, 0.47, 0.13), (0.20, 0.36), soil=0.05), "copper": lambda: metal("Copper", (0.62, 0.27, 0.13), (0.24, 0.42), soil=0.15),
    "wood": lambda: timber("Wood", False), "rock": rock_paint, "moon": moon_paint,
    "slag": lambda: metal("Slag", (0.075, 0.060, 0.058), (0.50, 0.85), True, soil=0.35), "rust": lambda: metal("Rust", (0.190, 0.072, 0.030), (0.62, 0.90), True, soil=0.55),
    "worn": lambda: painted("Worn coat", (0.55, 0.170, 0.035), gloss=0.62, soil=0.55, chipped=3)}
WARM, LAMP, CLOTH = (1.0, 0.66, 0.26), (1.0, 0.80, 0.52), (1.0, 0.30, 0.03)
MODELS = {
    "CoreAltar": (((altar_iron, "iron"), (altar_orange, "orange"), (altar_gold, "gold"), (altar_steel, "steel")), ((altar_light, ("M_CoreAltarLight", WARM, 5.0)),), 1 / 6, 2048,
        (("altar_front", (1.6, -8.2, 2.2), (0, 0, 1.95), 38), ("altar_near", (0.5, -2.7, 2.3), (0, 0, 1.6), 32), ("altar_back", (-5.0, 6.0, 3.4), (0, 0, 1.9), 38)), (1.5, -4, 4.5)),
    "BorderFlag": (((flag_iron, "iron"), (flag_warning, "warning")), ((flag_cloth, ("M_BorderCloth", CLOTH, 0.4)),), 1 / 3, 512, (("flag_front", (1.0, -3.4, 1.3), (0.2, 0, 0.9), 42),), (1, -2, 2)),
    "Yard": (((yard_teal, "teal"), (yard_orange, "orange"), (yard_red, "red"), (yard_iron, "iron"), (yard_steel, "steel"), (yard_copper, "copper"), (yard_wood, "wood"), (yard_slag, "slag")),
        ((yard_light, ("M_YardLight", LAMP, 8.0)),), 1 / 6, 2048,
        (("yard_front", (1.5, -8.5, 3.0), (0, 0.4, 0.8), 34), ("yard_right", (6.5, 1.0, 2.6), (0, 0.4, 0.7), 32), ("yard_back", (-1.5, 8.5, 3.0), (0, 0.4, 0.8), 34)), (1.6, -1.0, 2.8)),
    "CraterRock": (((stone("Rock", 3, 1.7, 1.9, (1.0, 0.98, 0.92, 0.90, 0.74, 0.60)), "rock"),), (), 1 / 6, 1024, (("rock_front", (2.0, -6.0, 1.6), (0, 0, 0.6), 38),), (2, -4, 4)),
    "CraterSpire": (((stone("Rock", 11, 2.7, 6.6, (1.0, 0.90, 0.84, 0.66, 0.62, 0.64, 0.45, 0.43, 0.30, 0.18)), "rock"),), (), 1 / 12, 1024, (("spire_front", (3.0, -12.0, 3.0), (0, 0, 2.6), 38),), (3, -6, 7)),
    "CraterStone": (((stone("Rock", 23, 1.0, 1.3, (0.80, 0.98, 1.0, 0.92, 0.70, 0.42), 9, 12), "rock"),), (), 1 / 4, 512, (("stone_front", (1.2, -3.6, 1.2), (0, 0, 0.4), 38),), (1.5, -3, 3)),
    "MoonBoulder": (((moon_boulder, "moon"),), (), 1 / 4, 1024, (("moonboulder_front", (0.6, -2.4, 0.9), (0, 0, 0.1), 32), ("moonboulder_back", (-1.6, 1.8, 0.9), (0, 0, 0.1), 32)), (1.5, -3, 3)),
    "OldDigger": (((digger_rust, "rust"), (digger_orange, "worn"), (digger_dark, "dark")), (), 1 / 16, 2048,
        (("digger_front", (4.0, -19.0, 4.0), (3.4, 0, 2.0), 34), ("digger_near", (-7.0, -9.0, 2.0), (1.0, 0, 2.6), 34)), (3, -8, 9)),
}

if __name__ == "__main__":
    for name, (body, shining, small, side, views, lamp) in MODELS.items():
        if os.environ.get("MODEL", name) != name:
            continue
        fresh()
        Big.small = small
        paints = {}
        parts, plain = built((body, shining), paints, PAINTS)
        machine(name, parts, plain, [paints[key] for _, key in body], views, ((1.0, 0.72, 0.40), 14, lamp), side)
