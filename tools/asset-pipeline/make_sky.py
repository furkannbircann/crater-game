"""Models the asteroid catcher, its claw and the stone it catches, and the post and the satellite of the orbital laser.

blender -b --factory-startup -P make_sky.py -- <out dir> [look | bake]

Metres. The catcher looks at the pit along -Y, X is to the right of who looks at its front and Z is up; the ground is at 0. The place of a claw is its hinge:
it stands up along Z, holds the stone on its +Y side and opens along -Y. The satellite shines down along -Z, and its place is the middle of its hull.
KraterCatcher.cpp and KraterLaser.cpp have these places too. MODEL=Catcher and so on makes only that one.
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


def round_up(part, profile, at=(0, 0, 0), wear=0.3, sides=64, b=0.006):
    """A round body from heights and radii, shut below and above."""
    part.grid(standing([(profile[0][0], 0.0001), *profile, (profile[-1][0], 0.0001)], at, sides, b), wear, ring=True)


def flat(part, size, r, angle, z, bevel=0.008, wear=0.2, lean=0.0):
    """A box out on a circle, turned with it: how deep it is outwards, how wide across and how tall."""
    a = math.radians(angle)
    part.solid(block(size, bevel), (r * math.cos(a), r * math.sin(a), z), (0, lean, angle), wear)


def out_at(r, angle, z=0.0):
    a = math.radians(angle)
    return r * math.cos(a), r * math.sin(a), z


# ---------------------------------------------------------------- the catcher
FLOOR = 0.36  # the top of its base
HINGE, HINGE_HIGH, CLAWS = 1.12, 2.10, (90, -30, 210)
BIN, BIN_LOW, BIN_BRIM = (0, -1.86, 0), (FLOOR, 0.50), (1.36, 0.74)
EDGE = 1.95
SIDES = [n * 45 + 22.5 for n in range(8)]


def catcher_iron(material):
    part = Big("Iron", material)
    part.solid(plate([out_at(EDGE / math.cos(math.pi / 8), a)[:2] for a in SIDES], 0.10, 0.014), (0, 0, FLOOR - 0.05), wear=0.3)
    for a in SIDES:  # its feet and what ties them together
        part.solid(block((0.18, 0.18, 0.28), 0.012), out_at(1.86, a, 0.15), (0, 0, a), 0.2)
        flat(part, (0.46, 0.40, 0.05), 1.86, a, 0.025, 0.014)
        bar(part, out_at(0.5, a, 0.20), out_at(1.80, a, 0.20), 0.12, 0.16)
    # the body of the crusher: a foot, ribs, and the collar that carries the claws
    round_up(part, [(FLOOR, 0.98), (FLOOR + 0.07, 0.98), (FLOOR + 0.10, 0.84), (FLOOR + 0.20, 0.82)], sides=72)
    for a in range(15, 375, 30):
        flat(part, (0.10, 0.055, 1.42), 0.90, a, 1.12, 0.010, 0.4)
    hoop(part, [(1.80, 0.86), (1.80, 1.02), (1.86, 1.06), (1.98, 1.06), (2.02, 1.03), (2.02, 0.94), (1.80, 0.86)], (0, 0, 0), 0.5, 80, 0.006)
    for a in CLAWS:
        side = (-math.sin(math.radians(a)), math.cos(math.radians(a)))
        for s in (-1, 1):  # the cheeks of a hinge
            x, y, _ = out_at(1.08, a)
            part.solid(plate([(-0.20, -0.42), (0.10, -0.42), (0.20, -0.02), (0.15, 0.13), (0.05, 0.19), (-0.08, 0.15), (-0.20, -0.06)], 0.055, 0.008), (x + s * 0.335 * side[0], y + s * 0.335 * side[1], HINGE_HIGH), (90, 0, a), 0.5)
        flat(part, (0.22, 0.66, 0.10), 1.02, a, 1.72, 0.012, 0.4)
    # the mast of the dish
    x, y, _ = out_at(1.66, 150)
    round_up(part, [(FLOOR, 0.16), (FLOOR + 0.05, 0.16), (FLOOR + 0.07, 0.075), (2.10, 0.060), (3.02, 0.048)], (x, y, 0), 0.25, 32, 0.004)
    bar(part, (x, y, 2.96), (x, y, 3.14), 0.09, 0.09)
    return part.build()


def catcher_orange(material):
    part = Big("Orange", material)
    for a in SIDES:  # the skirt of the base
        flat(part, (0.045, 2 * EDGE * math.tan(math.pi / 8) - 0.05, 0.20), EDGE + 0.012, a + 22.5, FLOOR - 0.10, 0.014, 0.35)
    part.grid(standing([(0.60, 0.0001), (0.60, 0.80), (0.66, 0.845), (1.22, 0.875), (1.60, 0.93), (1.80, 1.00), (1.84, 0.985), (1.84, 0.86), (1.16, 0.60), (1.16, 0.0001)], (0, 0, 0), 96, 0.010), 0.45, ring=True)
    hoop(part, [(BIN_BRIM[0] - 0.12, 0.70), (BIN_BRIM[0] - 0.12, 0.765), (BIN_BRIM[0] - 0.09, 0.79), (BIN_BRIM[0], 0.79), (BIN_BRIM[0] + 0.015, 0.765), (BIN_BRIM[0] + 0.015, 0.72), (BIN_BRIM[0] - 0.12, 0.70)], BIN, 0.6, 72, 0.005)
    for s in (-1, 1):  # the sides of the chute
        part.solid(plate([(-0.80, 1.96), (-0.80, 1.52), (-1.42, 1.36), (-1.42, 1.62)], 0.04, 0.008), (s * 0.31, 0, 0), SIDE, 0.6)
    return part.build()


def catcher_steel(material):
    part = Big("Steel", material)
    # the funnel, and what the stone falls on: two rollers with teeth
    hoop(part, [(1.36, 0.50), (2.00, 0.90), (2.045, 0.90), (2.045, 1.00), (2.03, 1.00), (1.96, 0.94), (1.36, 0.56), (1.36, 0.50)], (0, 0, 0), 0.7, 72, 0.005)
    for s in (-1, 1):
        part.grid(moved(lathe([(-0.44, 0.0001), (-0.44, 0.215), (0.44, 0.215), (0.44, 0.0001)], 32, 0.005), (0, s * 0.255, 1.42)), 0.7, ring=True)
        for row in range(7):
            for k in range(8):
                a = math.radians(k * 45 + row * 22 + (22 if s > 0 else 0))
                part.solid(block((0.075, 0.07, 0.11), 0.010, 1), (-0.36 + row * 0.12, s * 0.255 + 0.225 * math.sin(a), 1.42 + 0.225 * math.cos(a)), (-math.degrees(a), 0, 0), 0.9)
    # the bin: a round tub that is wider above
    z0, r0 = BIN_LOW
    z1, r1 = BIN_BRIM
    part.grid(standing([(z0, 0.0001), (z0, r0 + 0.03), (z0 + 0.05, r0 + 0.045), (z1 - 0.05, r1), (z1, r1), (z1, r1 - 0.03), (z0 + 0.08, r0), (z0 + 0.08, 0.0001)], BIN, 72, 0.005), 0.5, ring=True)
    part.solid(block((0.58, 0.78, 0.025), 0.004), (0, -1.09, 1.455), (14, 0, 0), 0.9)  # the floor of the chute
    for a in CLAWS:
        for d in (-0.24, 0.24):
            t = math.radians(a)
            x, y, z = out_at(1.135, a, 1.72)
            screwed(part, 0.026, (x - d * math.sin(t), y + d * math.cos(t), z), (0, 0, a))
    for a in SIDES:
        for d in (-0.62, 0.62):
            n = math.radians(a + 22.5)
            r = EDGE + 0.036
            screwed(part, 0.022, (r * math.cos(n) - d * math.sin(n), r * math.sin(n) + d * math.cos(n), FLOOR - 0.10), (0, 0, a + 22.5))
    # the dish, which looks up for stones
    x, y, _ = out_at(1.66, 150)
    part.grid(moved(lathe([(0.0, 0.0001), (0.012, 0.13), (0.055, 0.27), (0.125, 0.385), (0.145, 0.385), (0.075, 0.265), (0.032, 0.125), (0.022, 0.0001)], 56, 0.003), (x, y, 3.14), (0, -64, 200)), 0.4, ring=True)
    # the tank of the hydraulics
    part.grid(moved(lathe([(-0.40, 0.0001), (-0.40, 0.17), (-0.36, 0.215), (0.36, 0.215), (0.40, 0.17), (0.40, 0.0001)], 40, 0.006), out_at(1.42, 180, FLOOR + 0.30), (0, 0, 90)), 0.4, ring=True)
    return part.build()


def catcher_teal(material):
    part = Big("Teal", material)
    # the motor of the crusher, with its gear box, and the cabinet with the pump
    part.grid(moved(lathe([(-0.36, 0.0001), (-0.36, 0.20), (-0.32, 0.25), (0.26, 0.25), (0.30, 0.20), (0.30, 0.0001)], 48, 0.006), out_at(1.40, 0, FLOOR + 0.34), (0, 0, 90)), 0.35, ring=True)
    part.solid(block((0.34, 0.50, 0.62), 0.024), out_at(1.06, 0, FLOOR + 0.36), (0, 0, 0), 0.35)
    part.solid(block((0.62, 0.36, 0.86), 0.024), out_at(1.46, 90, FLOOR + 0.43), (0, 0, 0), 0.35)
    return part.build()


def catcher_copper(material):
    part = Big("Copper", material)
    for n in range(5):  # windings that slow a stone down
        z, r = 0.72 + n * 0.095, 0.93 + n * 0.006
        hoop(part, [(z, 0.80), (z, r), (z + 0.034, r + 0.022), (z + 0.068, r), (z + 0.068, 0.80), (z, 0.80)], (0, 0, 0), 0.5, 72, 0.005)
    return part.build()


def catcher_warning(material):
    part = Big("Stripes", material)
    for a in SIDES:
        flat(part, (0.030, 2 * EDGE * math.tan(math.pi / 8) - 0.02, 0.075), EDGE + 0.004, a + 22.5, FLOOR - 0.245, 0.004)
    return part.build()


def catcher_dark(material):
    part = Big("Dark", material)
    round_up(part, [(1.17, 0.58), (1.20, 0.58)], sides=40)  # the dark under the rollers
    for n in range(5):  # cooling fins of the motor
        part.grid(moved(lathe([(-0.012, 0.0001), (-0.012, 0.275), (0.012, 0.275), (0.012, 0.0001)], 40, 0.003), (1.40, -0.22 + n * 0.095, FLOOR + 0.34), (0, 0, 90)), 0.3, ring=True)
    for a in CLAWS:  # hoses from the cabinet and the tank up to the hinges
        for s in (-1, 1):
            t = math.radians(a + s * 11)
            line = [(1.02 * math.cos(t), 1.02 * math.sin(t), FLOOR + 0.12), (1.10 * math.cos(t), 1.10 * math.sin(t), 0.90), (1.10 * math.cos(t), 1.10 * math.sin(t), 1.42), (1.20 * math.cos(t), 1.20 * math.sin(t), 1.78), (1.24 * math.cos(t), 1.24 * math.sin(t), 2.02)]
            part.grid(closed(pipe(line, 0.026, 36, 12, 8)), 0.3, ring=True)
    x, y, _ = out_at(1.66, 150)
    part.grid(moved(lathe([(0.02, 0.0001), (0.02, 0.016), (0.20, 0.013), (0.20, 0.034), (0.25, 0.026), (0.25, 0.0001)], 20, 0.002), (x, y, 3.14), (0, -64, 200)), 0.3, ring=True)
    for n in range(6):  # the grille of the cabinet
        part.solid(block((0.40, 0.016, 0.016), 0.003, 1), out_at(1.645, 90, FLOOR + 0.52 + n * 0.045))
    return part.build()


def bin_lamp(n):
    """One lamp for each stone that is in the bin, on its front."""
    def make(material):
        part = Big("Lights", material)
        a = -90 + (n - 1) * 20
        x, y, _ = out_at(0.786, a)
        part.grid(moved(lathe([(0, 0.0001), (0, 0.044), (0.020, 0.040), (0.032, 0.024), (0.036, 0.0001)], 28, 0.002), (x, BIN[1] + y, BIN_BRIM[0] - 0.050), (0, 0, a)), ring=True)
        return part.build()
    return make


def catcher_light(material):
    """What draws the stone in: a ring of light on the collar."""
    part = Big("Lights", material)
    hoop(part, [(1.89, 1.052), (1.89, 1.070), (1.95, 1.070), (1.95, 1.052), (1.89, 1.052)], (0, 0, 0), 0, 80, 0.002)
    for a in (-90, 30, 150):
        x, y, _ = out_at(0.955, a)
        part.grid(standing([(2.04, 0.0001), (2.04, 0.050), (2.07, 0.044), (2.085, 0.0001)], (x, y, 0), 24, 0.002), ring=True)
    return part.build()


# ---------------------------------------------------------------- its claw
LINE = [(0, 0.0), (-0.10, 0.30), (-0.12, 0.62), (-0.02, 1.02), (0.26, 1.42), (0.60, 1.68), (0.80, 1.72)]  # Y and Z, from the hinge to the tip


def claw_path(first, last, count):
    path = smooth_path([(0, y, z) for y, z in LINE], 60, 14)
    return path[int(first * 59):int(last * 59) + 1][:: max(1, int((last - first) * 59 / count))]


def claw_shape(path, wide, deep, from_, to):
    """The same outline all the way, narrower towards the tip."""
    share = np.linspace(from_, to, len(path))
    return np.array([squared(deep * (1 - 0.50 * t), wide * (1 - 0.62 * t ** 1.4), 5.0, 24) for t in share])


def claw_orange(material):
    part = Big("Orange", material)
    path = claw_path(0.05, 0.80, 30)
    part.grid(closed(sweep(path, claw_shape(path, 0.215, 0.085, 0.05, 0.80), (1, 0, 0))), 0.5, ring=True)
    return part.build()


def claw_steel(material):
    part = Big("Steel", material)
    path = claw_path(0.76, 1.0, 14)
    shape = np.array([squared(0.064 * (1 - 0.75 * t), 0.105 * (1 - 0.80 * t), 3.0, 24) for t in np.linspace(0, 1, len(path))])
    part.grid(closed(sweep(path, shape, (1, 0, 0))), 0.9, ring=True)
    part.grid(moved(lathe([(-0.40, 0.0001), (-0.40, 0.062), (0.40, 0.062), (0.40, 0.0001)], 32, 0.005), (0, 0, 0)), 0.8, ring=True)  # its pin
    for z, y in ((0.40, -0.215), (0.66, -0.215)):
        for s in (-1, 1):
            screwed(part, 0.022, (s * 0.12, y, z), (0, 0, -90))
    return part.build()


def claw_iron(material):
    part = Big("Iron", material)
    part.grid(moved(lathe([(-0.295, 0.0001), (-0.295, 0.150), (-0.275, 0.165), (0.275, 0.165), (0.295, 0.150), (0.295, 0.0001)], 40, 0.006), (0, 0, 0)), 0.5, ring=True)  # the barrel of the hinge
    # the back of the claw, a rib that takes the load
    path = claw_path(0.10, 0.70, 22) + np.array([0, -0.075, 0.02])
    shape = np.array([squared(0.090 * (1 - 0.6 * t), 0.045, 5.0, 16) for t in np.linspace(0, 1, len(path))])
    part.grid(closed(sweep(path, shape, (1, 0, 0))), 0.5, ring=True)
    # the pads that hold the stone
    for y, z, lean in ((0.085, 0.92, 14), (0.285, 1.27, 42)):
        part.solid(block((0.30, 0.10, 0.22), 0.020), (0, y, z), (-lean, 0, 0), 0.8)
    return part.build()


def claw_teal(material):
    part = Big("Teal", material)
    for s in (-1, 1):  # what turns it
        part.grid(moved(lathe([(0, 0.0001), (0, 0.125), (0.075, 0.125), (0.105, 0.095), (0.105, 0.0001)], 36, 0.005), (s * 0.375, 0, 0), (0, 0, 0 if s > 0 else 180)), 0.4, ring=True)
    return part.build()


# ---------------------------------------------------------------- the stone
def meteor(material):
    """A stone out of the sky, about 1.4 metres across: cut flat here and there, with the thumb marks that the heat leaves."""
    part = Big("Meteor", material)
    rng = np.random.default_rng(5)
    cuts = rng.normal(size=(13, 3))
    cuts /= np.linalg.norm(cuts, axis=1, keepdims=True)
    deep = rng.uniform(0.52, 0.70, 13)
    marks = rng.normal(size=(34, 3))
    marks /= np.linalg.norm(marks, axis=1, keepdims=True)
    wide, low = rng.uniform(0.12, 0.30, 34), rng.uniform(0.02, 0.055, 34)
    t, a = np.linspace(0.0005, math.pi - 0.0005, 56)[:, None], (np.arange(84) / 84 * 2 * math.pi)[None]
    way = np.stack([np.sin(t) * np.cos(a), np.sin(t) * np.sin(a), np.cos(t) * np.ones_like(a)], -1)
    far = np.where(way @ cuts.T > 0.05, deep / np.maximum(way @ cuts.T, 0.05), 9)
    far = np.minimum(np.sort(far, -1)[..., 0], 0.74)
    far = -np.log(np.exp(-far * 22) + np.exp(-0.72 * 22)) / 22  # softer where two cuts meet
    for m, w, d in zip(marks, wide, low):
        off = np.arccos(np.clip(way @ m, -1, 1)) / w
        far = far - d * np.clip(1 - off ** 2, 0, 1) ** 1.5
    part.grid(way * far[..., None], ring=True)
    return part.build()


def meteor_paint():
    p = Paint("Meteor")
    big, fine, grit = p.noise(12, detail=8, rough=0.65), p.noise(60, detail=8, rough=0.7), p.noise(240, detail=4)
    colour = p.mix(p.band(big, 0.32, 0.70), (0.030, 0.026, 0.030), (0.115, 0.075, 0.060))
    rust = p.band(fine, 0.56, 0.72)
    colour = p.mix(rust, colour, (0.27, 0.090, 0.030))
    bright = p.band(p.noise(34, detail=9, rough=0.8, shift=(3, 7, 2)), 0.615, 0.655)  # where the iron comes through
    colour, shine = p.mix(bright, colour, (0.50, 0.46, 0.42)), p.math("MULTIPLY", bright, 0.95)
    rough = p.mix(bright, p.mix(big, 0.62, 0.88), 0.34)
    p.end(colour, rough, shine, p.math("ADD", p.math("MULTIPLY", fine, 1.2), p.math("ADD", p.math("MULTIPLY", grit, 0.45), big)), 0.0020)
    return p


# ---------------------------------------------------------------- the post of the laser
GEM = 1.40


def post_iron(material):
    part = Big("Iron", material)
    round_up(part, [(0.40, 0.10), (0.44, 0.125), (0.56, 0.125), (0.60, 0.095)], sides=40, b=0.004)
    for a in (-90, 30, 150):
        bar(part, out_at(0.09, a, 0.50), out_at(0.275, a, 0.055), 0.050, 0.040)
        part.grid(standing([(0, 0.0001), (0, 0.062), (0.018, 0.062), (0.040, 0.034), (0.060, 0.0001)], out_at(0.285, a), 24, 0.003), 0.4, ring=True)
    round_up(part, [(1.10, 0.062), (1.16, 0.085), (1.20, 0.085), (1.225, 0.050)], sides=32, b=0.004)
    for a in (0, 180):  # the fork that holds the glass
        line = [out_at(0.03, a, 1.20), out_at(0.165, a, 1.25), out_at(0.200, a, GEM - 0.02), out_at(0.185, a, GEM + 0.05)]
        path = smooth_path(line, 20, 4)
        part.grid(closed(sweep(path, np.array([squared(0.020, 0.028, 4.0, 14)] * 20), (0, 1, 0))), 0.5, ring=True)
    return part.build()


def post_orange(material):
    part = Big("Orange", material)
    round_up(part, [(0.60, 0.115), (0.62, 0.128), (0.80, 0.128), (0.82, 0.118)], sides=48, b=0.005)
    round_up(part, [(1.02, 0.118), (1.04, 0.128), (1.09, 0.122), (1.12, 0.080)], sides=48, b=0.005)
    return part.build()


def post_steel(material):
    part = Big("Steel", material)
    spoke(part, (0, 0, 0.02), (0, 0, 1.12), 0.038, 0.6, 20)
    for a in (0, 180):
        part.grid(moved(lathe([(0, 0.0001), (0, 0.030), (0.050, 0.030), (0.050, 0.0001)], 20, 0.003), out_at(0.165, a, GEM), (0, 0, a)), 0.6, ring=True)
    hoop(part, [(GEM - 0.012, 0.140), (GEM - 0.012, 0.160), (GEM + 0.012, 0.160), (GEM + 0.012, 0.140), (GEM - 0.012, 0.140)], (0, 0, 0), 0.7, 48, 0.003)
    spoke(part, (0.10, 0.06, 1.08), (0.13, 0.08, 1.68), 0.006, 0.6)
    ball(part, (0.13, 0.08, 1.68), 0.014)
    for a in (-90, 30, 150):
        screwed(part, 0.012, out_at(0.126, a, 0.50), (0, 0, a))
        screwed(part, 0.012, out_at(0.128, a + 60, 0.71), (0, 0, a + 60))
    return part.build()


def post_copper(material):
    part = Big("Copper", material)
    for n in range(6):
        z = 0.835 + n * 0.030
        hoop(part, [(z, 0.05), (z, 0.098), (z + 0.012, 0.106), (z + 0.024, 0.098), (z + 0.024, 0.05), (z, 0.05)], (0, 0, 0), 0.5, 36, 0.002)
    return part.build()


def post_teal(material):
    part = Big("Teal", material)
    part.solid(block((0.15, 0.09, 0.17), 0.012), (0, 0.155, 0.71), (0, 0, 0), 0.4)
    return part.build()


def post_light(material):
    """The glass that the satellite aims at, and a line of light on the body."""
    part = Big("Lights", material)
    rows = [(GEM - 0.150, 0.0001), (GEM - 0.055, 0.112), (GEM + 0.055, 0.112), (GEM + 0.150, 0.0001)]
    part.grid(standing(rows, (0, 0, 0), 8, 0.004), ring=True)
    hoop(part, [(0.755, 0.120), (0.755, 0.1315), (0.775, 0.1315), (0.775, 0.120), (0.755, 0.120)], (0, 0, 0), 0, 48, 0.001)
    return part.build()


# ---------------------------------------------------------------- the satellite
def satellite_gold(material):
    part = Big("Gold", material)
    part.grid(standing([(-0.70, 0.0001), (-0.70, 0.78), (0.80, 0.86), (0.80, 0.0001)], (0, 0, 0), 8, 0.03), 0.4, ring=True)
    part.grid(standing([(1.05, 0.0001), (1.05, 0.40), (1.20, 1.10), (1.62, 2.02), (1.95, 2.42), (2.02, 2.42), (1.70, 2.00), (1.30, 1.10), (1.16, 0.40), (1.14, 0.0001)], (0, 0, 0), 48, 0.02), 0.2, ring=True)  # the mirror that gathers the sun
    return part.build()


def satellite_iron(material):
    part = Big("Iron", material)
    round_up(part, [(-0.95, 0.62), (-0.70, 0.70)], sides=32, b=0.02)
    round_up(part, [(-1.95, 0.50), (-1.90, 0.56), (-1.10, 0.44), (-0.95, 0.44)], sides=40, b=0.02)
    round_up(part, [(0.80, 0.42), (1.06, 0.36)], sides=24, b=0.02)
    for s in (-1, 1):
        bar(part, (s * 0.70, 0, 0.10), (s * 4.60, 0, 0.10), 0.14, 0.14, 0.02)
        for x in (1.25, 2.38, 3.50, 4.60):
            bar(part, (s * x, -0.98, 0.16), (s * x, 0.98, 0.16), 0.08, 0.08, 0.01)
    for a in range(45, 405, 90):  # what holds the eye over the mirror
        bar(part, out_at(1.95, a, 1.80), out_at(0.12, a, 3.05), 0.06, 0.06, 0.01)
    round_up(part, [(2.95, 0.20), (3.20, 0.26)], sides=20, b=0.02)
    return part.build()


def satellite_dark(material):
    part = Big("Dark", material)
    for s in (-1, 1):  # its wings
        for x in (1.82, 2.94, 4.05):
            for y in (-0.49, 0.49):
                part.solid(block((1.02, 0.90, 0.04), 0.008, 1), (s * x, y, 0.20), (0, 0, 0), 0.1)
    return part.build()


def satellite_light(material):
    part = Big("Lights", material)
    round_up(part, [(-1.99, 0.40), (-1.94, 0.44)], sides=32, b=0.01)
    return part.build()


# ---------------------------------------------------------------- all of them
PAINTS = COATS | {"copper": lambda: metal("Copper", (0.62, 0.27, 0.13), (0.24, 0.42), soil=0.10), "gold": lambda: metal("Foil", (0.86, 0.50, 0.15), (0.20, 0.40), soil=0.04), "meteor": meteor_paint}
AMBER, TURQUOISE, SUN = (1.0, 0.62, 0.20), (0.06, 0.75, 0.62), (1.0, 0.60, 0.12)
MODELS = {  # what it is made of, what shines on it, how small it is built, how wide its picture is, what it is looked at from, and where the lamp is
    "Catcher": (((catcher_iron, "iron"), (catcher_orange, "orange"), (catcher_steel, "steel"), (catcher_teal, "teal"), (catcher_copper, "copper"), (catcher_warning, "warning"), (catcher_dark, "dark")),
        tuple((bin_lamp(n), (f"M_CatcherLamp{n + 1}", AMBER, 5.0)) for n in range(3)) + ((catcher_light, ("M_CatcherLight", TURQUOISE, 5.0)),), 1 / 6, 2048,
        (("catcher_front", (1.6, -7.6, 2.4), (0, 0, 1.45), 38), ("catcher_above", (4.0, -4.4, 5.2), (0, -0.2, 1.2), 38), ("catcher_back", (-4.2, 5.6, 2.8), (0, 0, 1.4), 38), ("catcher_near", (1.1, -4.0, 2.2), (0, -1.2, 1.2), 34)), (1.6, -3.6, 3.6)),
    "CatcherClaw": (((claw_orange, "orange"), (claw_steel, "steel"), (claw_iron, "iron"), (claw_teal, "teal")), (), 1 / 4, 1024,
        (("claw_side", (3.6, -0.6, 1.3), (0, 0.2, 0.85), 42), ("claw_back", (1.4, -3.2, 1.5), (0, 0.2, 0.85), 42), ("claw_inside", (-1.4, 3.2, 1.2), (0, 0.2, 0.85), 42)), (1.6, -2.6, 2.6)),
    "SkyStone": (((meteor, "meteor"),), (), 1 / 3, 1024, (("stone_front", (1.2, -3.0, 0.8), (0, 0, 0), 46), ("stone_back", (-1.6, 2.8, 0.4), (0, 0, 0), 46)), (1.0, -2.0, 2.4)),
    "LaserPost": (((post_iron, "iron"), (post_orange, "orange"), (post_steel, "steel"), (post_copper, "copper"), (post_teal, "teal")), ((post_light, ("M_LaserPostLight", SUN, 6.0)),), 1 / 3, 1024,
        (("post_front", (0.8, -3.0, 1.25), (0, 0, 0.86), 42), ("post_back", (-0.9, 1.7, 1.5), (0, 0, 0.95), 38), ("post_near", (0.3, -1.1, 1.5), (0, 0, 1.2), 40)), (1.0, -1.6, 2.2)),
    "Satellite": (((satellite_gold, "gold"), (satellite_iron, "iron"), (satellite_dark, "dark")), ((satellite_light, ("M_SatelliteLight", SUN, 8.0)),), 1 / 12, 1024,
        (("satellite_below", (5.5, -10.0, -5.0), (0, 0, 0.5), 40), ("satellite_side", (4.0, -13.0, 2.0), (0, 0, 0.5), 40)), (3, -6, -5)),
}

for name, (body, shining, small, side, views, lamp) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    if arguments()[1] == "look" and name in ("SkyStone", "Satellite"):  # they hang in the air
        high = 1.2 if name == "SkyStone" else 6
        for o in parts + plain:
            o.location = (0, 0, high * small)
        views = [(view, (x, y, z + high), (a, b, c + high), lens) for view, (x, y, z), (a, b, c), lens in views]
    machine(name, parts, plain, [paints[key] for _, key in body], views, ((1.0, 0.72, 0.40), 14 if name != "Satellite" else 200, lamp), side)
