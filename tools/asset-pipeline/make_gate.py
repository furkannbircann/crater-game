"""Models the teleport gate: a ring to walk through, on a foot that stands level on uneven ground. The game puts the light into the ring.

blender -b --factory-startup -P make_gate.py -- <out dir> [look | bake]

Metres. Whoever builds it stands on its -Y side, X is to their right and Z is up; the ring stands across the way, and the ground is at 0.
KraterGateWork.h and KraterGate.cpp have these places too: the middle of the ring, how wide it is, and the signs on both sides.
"""
import math
import os
import sys

import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

MIDDLE, INSIDE, OUTSIDE = 1.15, 1.0, 1.24
DECK = 0.15  # what one walks on in the ring
SIGN = 2.33  # the height of the middle of the signs
PLATES = [90 + n * 45 for n in range(8)]  # the plates on the ring sit at these degrees, the windings between them
LAMPS = (135, 45)  # the first and the second opening


def on_ring(angle, r, y=0.0):
    a = math.radians(angle)
    return r * math.cos(a), y, MIDDLE + r * math.sin(a)


def hoop(part, profile, wear=0.2, sides=128, b=0.004):
    """All the way round the ring, from places across it and radii."""
    part.grid(moved(lathe(profile, sides, b), (0, 0, MIDDLE), LOOK), wear, ring=True)


def arc(part, middle, half, r, half_r, half_y, n=4.0, steps=9, sides=24, wear=0.2):
    """A piece of the ring over some degrees, with both ends shut."""
    path = [on_ring(a, r) for a in np.linspace(middle - half, middle + half, steps)]
    part.grid(closed(sweep(path, squared(half_r, half_y, n, sides), (0, 1, 0))), wear, ring=True)


def iron(material):
    part = Big("Iron", material)
    hoop(part, [(-0.125, 1.045), (-0.125, OUTSIDE - 0.03), (0.125, OUTSIDE - 0.03), (0.125, 1.045), (-0.125, 1.045)])
    # the foot, and the posts under it that stand on whatever is there
    part.solid(plate(box(-1.20, 1.20, -0.47, 0.47, 0.06), 0.12, 0.014), (0, 0, 0.06), wear=0.3)
    for x in (-1.0, 1.0):
        for y in (-0.33, 0.33):
            board(part, 0.12, 0.12, 0.62, x, y, -0.31)
            board(part, 0.20, 0.20, 0.05, x, y, -0.625)
    for s in (-1, 1):  # the struts that hold the ring, and the shoe it stands in
        for y in (-1, 1):
            bar(part, (s * 1.12, y * 0.36, 0.10), on_ring(90 - s * 97, 1.17, y * 0.12), 0.060, 0.060)
            bar(part, (s * 0.62, y * 0.40, 0.10), on_ring(90 - s * 128, 1.17, y * 0.12), 0.050, 0.050)
        board(part, 0.34, 0.40, 0.20, s * 0.86, 0, 0.20, 0.014, 0.3)
        board(part, 0.10, 0.34, 0.30, s * 1.10, 0, 0.26, 0.012, 0.3)
    for y in (-1, 1):  # the frames of the signs
        for z in (SIGN - 0.135, SIGN + 0.135):
            board(part, 0.76, 0.050, 0.026, 0, y * 0.205, z)
        for x in (-0.367, 0.367):
            board(part, 0.026, 0.050, 0.27, x, y * 0.205, SIGN)
        for x in (-0.25, 0.25):
            board(part, 0.05, 0.06, 0.20, x, y * 0.165, SIGN - 0.03)
    return part.build()


def orange(material):
    part = Big("Orange", material)
    for angle in PLATES:
        if angle % 360 != 270:  # that one would be in the foot
            arc(part, angle, 14.5, 1.155, 0.092, 0.168, 7.0, 11, 32)
    return part.build()


def copper(material):
    part = Big("Copper", material)
    for angle in PLATES:
        for n in range(5):
            at = angle + 22.5 + (n - 2) * 2.35
            if on_ring(at, 1.0)[2] > 0.30:
                arc(part, at, 0.85, 1.135, 0.098, 0.152, 5.0, 3, 24, 0.5)
    return part.build()


def steel(material):
    part = Big("Steel", material)
    for s in (-1, 1):  # the lips of the ring, on both sides of its light
        hoop(part, [(s * 0.060, INSIDE), (s * 0.140, INSIDE), (s * 0.140, INSIDE + 0.060), (s * 0.060, INSIDE + 0.060), (s * 0.060, INSIDE)][::s], 0.5)
    for angle in PLATES:
        if angle % 360 == 270:
            continue
        for d in (-11.5, 11.5):
            for y in (-1, 1):
                if angle % 360 != 90:
                    screwed(part, 0.014, on_ring(angle + d, 1.155, y * 0.164), (0, 0, -90 * -y))
    for angle in LAMPS:  # round the lamps
        for y in (-1, 1):
            part.grid(moved(lathe([(0, 0.050), (0, 0.072), (0.030, 0.072), (0.030, 0.056), (0.012, 0.050), (0, 0.050)], 36, 0.003), on_ring(angle, 1.155, y * 0.162), (0, 0, -90 * -y)), 0.5, ring=True)
    # the tread
    part.solid(plate(box(-0.70, 0.70, -0.44, 0.44, 0.02), 0.024, 0.005), (0, 0, DECK - 0.018), wear=0.5)
    for n in range(9):
        board(part, 1.30, 0.018, 0.010, 0, -0.36 + n * 0.09, DECK, 0.003, 0.8)
    for x in (-1.12, 1.12):
        for y in (-0.40, 0.40):
            screwed(part, 0.018, (x, y, 0.122), UP)
    for s in (-1, 1):  # the caps of the capacitors
        for y in (-0.31, 0.31):
            for z in (0.13, 0.60):
                part.grid(standing([(z, 0.0001), (z, 0.083), (z + 0.030, 0.083), (z + 0.036, 0.0001)], (s * 0.93, y, 0), 28, 0.003), 0.5, ring=True)
            spoke(part, (s * 0.93, y, 0.63), (s * 0.93, y, 0.69), 0.016, 0.6)
    return part.build()


def teal(material):
    """Four capacitors on the foot."""
    part = Big("Teal", material)
    for s in (-1, 1):
        for y in (-0.31, 0.31):
            part.grid(standing([(0.14, 0.0001), (0.14, 0.074), (0.36, 0.074), (0.37, 0.079), (0.39, 0.079), (0.40, 0.074), (0.61, 0.074), (0.61, 0.0001)], (s * 0.93, y, 0), 36, 0.004), 0.3, ring=True)
    return part.build()


def warning(material):
    part = Big("Stripes", material)
    for y in (-1, 1):
        board(part, 2.20, 0.020, 0.075, 0, y * 0.472, 0.062, 0.004)
    return part.build()


def dark(material):
    part = Big("Dark", material)
    for s in (-1, 1):  # cables from the capacitors into the ring
        for y in (-1, 1):
            end = on_ring(90 - s * 82, 1.20, y * 0.14)
            line = [(s * 0.93, y * 0.31, 0.68), (s * 0.95, y * 0.32, 0.80), (s * 1.10, y * 0.30, 0.95), (s * 1.24, y * 0.22, 1.10), (end[0] + s * 0.02, y * 0.15, end[2])]
            part.grid(closed(pipe(line, 0.016, 40, 12, 10)), 0.3, ring=True)
    return part.build()


def black(material):
    part = Big("Black", material)
    for y in (-1, 1):
        board(part, 0.72, 0.030, 0.25, 0, y * 0.202, SIGN, 0.003)
    return part.build()


def lamp(angle):
    def make(material):
        part = Big("Lights", material)
        for y in (-1, 1):
            part.grid(moved(lathe([(0, 0.0001), (0, 0.052), (0.014, 0.050), (0.026, 0.036), (0.032, 0.0001)], 32, 0.002), on_ring(angle, 1.155, y * 0.160), (0, 0, -90 * -y)), ring=True)
        return part.build()
    return make


def band(material):
    """The light all round the inside of the ring."""
    part = Big("Lights", material)
    hoop(part, [(-0.062, INSIDE + 0.018), (0.062, INSIDE + 0.018), (0.062, INSIDE + 0.050), (-0.062, INSIDE + 0.050), (-0.062, INSIDE + 0.018)], 0, 128, 0.002)
    return part.build()


PAINTS = COATS | {"black": lambda: painted("Black coat", (0.016, 0.013, 0.016), gloss=0.5, soil=0.12, chipped=0.6), "copper": lambda: metal("Copper", (0.62, 0.27, 0.13), (0.24, 0.42), soil=0.10)}
AMBER, TURQUOISE = (1.0, 0.62, 0.20), (0.06, 0.75, 0.62)
BODY = ((iron, "iron"), (orange, "orange"), (copper, "copper"), (steel, "steel"), (teal, "teal"), (warning, "warning"), (dark, "dark"), (black, "black"))
SHINING = ((lamp(LAMPS[0]), ("M_GateLamp1", AMBER, 5.0)), (lamp(LAMPS[1]), ("M_GateLamp2", AMBER, 5.0)), (band, ("M_GateBand", TURQUOISE, 6.0)))
VIEWS = (("gate_front", (0, -4.6, 1.5), (0, 0, 1.16), 30), ("gate_side", (3.2, -2.9, 1.7), (0, 0, 1.12), 32), ("gate_back", (-2.6, 3.4, 2.1), (0, 0, 1.10), 32), ("gate_near", (-0.2, -1.9, 1.62), (-0.75, 0, 1.55), 30))

fresh()
Big.small = 1 / 4
paints = {}
parts, plain = built((BODY, SHINING), paints, PAINTS)
machine("Gate", parts, plain, [paints[key] for _, key in BODY], VIEWS, ((0.25, 1.0, 0.85), 16, (0.0, -0.6, 1.3)), 2048)
