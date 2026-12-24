"""Models the workbench beside the furnace.

blender -b --factory-startup -P make_bench.py -- <out dir> [look | bake]

Metres. Whoever works at it stands on its -Y side, X is to their right and Z is up; it stands on the origin.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

Big.small = 1 / 4
rng = np.random.default_rng(11)
LOOK = (0, 0, -90)  # turns a round piece to look along -Y
TOP = 0.98  # the table
BOARD = 0.555  # where the tools hang, before the board
SLOPE = 8  # of the roof, up towards the front


def hung(part, shape, x, z, angle=0.0, y=BOARD, wear=0.0):
    """A flat thing on the board, turned in the board's plane."""
    part.solid(shape, (x, y, z), (90, -angle, 0), wear)
    return part


def along(part, shape, place, turn=(0, 0, 0), wear=0.0):
    """Wood whose grain runs along the piece, however it lies."""
    part.solid(shape, place, turn, wear)
    part.grain[-1] = shape[0] + [place[0] + 7 * place[2], place[1], place[2]]


def spoke(part, start, to, radius, wear=0.2, sides=14):
    """A round bar between two points."""
    a, b = np.array(start, float), np.array(to, float)
    way = b - a
    long = np.linalg.norm(way)
    turn = (0, -math.degrees(math.asin(way[2] / long)), math.degrees(math.atan2(way[1], way[0])))
    part.grid(moved(lathe([(0, 0.0001), (0, radius), (long, radius), (long, 0.0001)], sides, 0.002), a, turn), wear, ring=True)


def ball(part, at, radius, wear=0.6):
    a = np.linspace(0, math.pi, 9)
    part.grid(moved(np.array([np.stack([np.full(16, -radius * math.cos(t)), radius * max(math.sin(t), 1e-4) * np.sin(b), radius * max(math.sin(t), 1e-4) * np.cos(b)], -1) for t in a for b in [np.arange(16) / 8 * math.pi]]), at), wear, ring=True)


# ---------------------------------------------------------------- the bench
def iron(material):
    part = Big("Iron", material)
    for x in (-1.36, 1.36):
        for y in (-0.52, 0.52):
            part.solid(block((0.09, 0.09, 0.90), 0.008), (x, y, 0.45))
            part.solid(block((0.18, 0.18, 0.025), 0.006), (x, y, 0.0125))
        part.solid(block((0.055, 1.0, 0.09), 0.007), (x, 0, 0.845))
        part.solid(block((0.055, 1.0, 0.07), 0.007), (x, 0, 0.20))
        part.solid(block((0.014, 1.36, 0.095), 0.004), (math.copysign(1.546, x), 0, 0.935))
    for y in (-0.52, 0.52):
        part.solid(block((2.66, 0.055, 0.09), 0.007), (0, y, 0.845))
        part.solid(block((2.66, 0.055, 0.07), 0.007), (0, y, 0.20))
    part.solid(block((2.66, 1.0, 0.02), 0.004), (0, 0, 0.235))
    part.solid(block((3.10, 0.014, 0.095), 0.004), (0, -0.674, 0.935))
    # the posts, and what carries the roof
    for x in (-1.62, 0, 1.62):
        part.solid(block((0.07, 2.16, 0.09), 0.008), (x, -0.27, 3.02), (-SLOPE, 0, 0))
        if x:
            part.solid(block((0.10, 0.10, 2.90), 0.010), (x, 0.70, 1.45))
            part.solid(block((0.26, 0.26, 0.03), 0.007), (x, 0.70, 0.015))
            part.solid(block((0.055, 1.45, 0.055), 0.007), (x, 0.055, 2.635), (-32.5, 0, 0))
            part.solid(block((0.24, 0.05, 0.07), 0.007), (math.copysign(1.50, x), 0.665, 0.86))
    for y in (0.66, -0.27, -1.20):
        part.solid(block((3.60, 0.05, 0.05), 0.006), (0, y, 3.086 - (y + 0.27) * math.tan(math.radians(SLOPE))), (-SLOPE, 0, 0))
    part.solid(block((3.28, 0.08, 0.10), 0.008), (0, 0.70, 2.80))
    for z in (1.30, 2.74):  # round the board
        part.solid(block((3.20, 0.055, 0.06), 0.007), (0, 0.605, z))
    for x in (-1.575, 1.575):
        part.solid(block((0.050, 0.048, 1.40), 0.007), (x, 0.605, 2.02))
    # the drill's foot and its table
    part.solid(plate(box(-0.15, 0.15, -0.23, 0.23, 0.05), 0.05, 0.010), (-1.05, 0.23, TOP + 0.025))
    part.grid(standing([(1.18, 0.0001), (1.18, 0.12), (1.205, 0.135), (1.225, 0.135), (1.225, 0.03), (1.20, 0.028), (1.20, 0.0001)], (-1.05, 0.06, 0), 40, 0.003), 0.3, ring=True)
    part.solid(block((0.07, 0.24, 0.045), 0.010), (-1.05, 0.24, 1.185))
    part.grid(standing([(1.13, 0.030), (1.13, 0.056), (1.24, 0.056), (1.24, 0.030)], (-1.05, 0.36, 0), 32, 0.004), ring=True)
    # the grinder's foot, covers and rests
    part.solid(plate(box(-0.11, 0.11, -0.13, 0.13, 0.03), 0.04, 0.008), (0.98, 0.26, TOP + 0.02))
    part.solid(block((0.10, 0.13, 0.14), 0.012), (0.98, 0.26, 1.08))
    turn = np.radians(np.linspace(-75, 125, 22))
    for side in (-1, 1):
        x = 0.98 + side * 0.205
        band = [(0.118 * math.cos(a), 0.118 * math.sin(a)) for a in turn] + [(0.106 * math.cos(a), 0.106 * math.sin(a)) for a in turn[::-1]]
        part.solid(plate(band, 0.052, 0.002, 1), (x, 0.26, 1.21), (90, 0, 90))
        part.solid(plate([(0.118 * math.cos(a), 0.118 * math.sin(a)) for a in turn], 0.006, 0.001, 1), (x + side * 0.024, 0.26, 1.21), (90, 0, 90))
        part.solid(block((0.055, 0.05, 0.010), 0.002), (x, 0.125, 1.18), (12, 0, 0))
        part.solid(block((0.012, 0.14, 0.014), 0.002), (x - side * 0.034, 0.19, 1.172))
    # the lamp's shade
    part.grid(standing([(2.68, 0.0001), (2.68, 0.06), (2.63, 0.155), (2.555, 0.248), (2.50, 0.262), (2.50, 0.270), (2.56, 0.258), (2.64, 0.166), (2.70, 0.07), (2.78, 0.055), (2.80, 0.0001)], (0, -0.45, 0), 56, 0.004), ring=True)
    part.solid(block((0.36, 0.045, 0.03), 0.005), (0.36, 0.565, 1.86))  # what the screwdrivers stand in
    return part.build()


def coat(material):
    part = Big("Coat", material)
    # the cabinet with its drawers
    part.solid(block((0.98, 0.94, 0.585), 0.012), (-0.80, 0.02, 0.5375))
    for n in range(4):
        part.solid(block((0.90, 0.035, 0.128), 0.008), (-0.80, -0.465, 0.325 + n * 0.142))
    # the corrugated roof
    x = np.linspace(-1.90, 1.90, 201)
    wave = 0.022 * np.sin(x * 2 * math.pi / 0.158)
    part.solid(plate([(a, b) for a, b in zip(x, wave)] + [(a, b + 0.007) for a, b in zip(x[::-1], wave[::-1])], 2.32, 0), (0, -0.25, 3.13), (90 - SLOPE, 0, 0))
    # the drill's head
    part.solid(plate(box(-0.105, 0.105, -0.25, 0.25, 0.06), 0.25, 0.016, 3), (-1.05, 0.19, 1.72))
    part.solid(plate(box(-0.118, 0.118, -0.27, 0.27, 0.112), 0.085, 0.018, 3), (-1.05, 0.19, 1.895))
    # the grinder's motor
    part.grid(moved(lathe([(-0.135, 0.0001), (-0.135, 0.078), (-0.115, 0.090), (0.115, 0.090), (0.135, 0.078), (0.135, 0.0001)], 40, 0.006), (0.98, 0.26, 1.21)), ring=True)
    for n in (0, 2, 4):
        crate_of(part, -0.60 + n * 0.20)
    return part.build()


def crate_of(part, x):
    """A bin for small parts, open at the top and low at the front."""
    y, z, t = 0.40, TOP + 0.004, 0.009
    part.solid(block((0.166, 0.230, t), 0.002), (x, y, z + t / 2))
    part.solid(block((0.164, t, 0.133), 0.002), (x, y + 0.116, z + 0.0675))
    part.solid(block((0.164, t, 0.058), 0.002), (x, y - 0.116, z + 0.030))
    side = plate([(-0.12, 0), (0.12, 0), (0.12, 0.135), (0.02, 0.135), (-0.12, 0.060)], t, 0.002, 1)
    for a in (-0.0855, 0.0855):
        part.solid(side, (x + a, y, z), (90, 0, 90))


def red(material):
    part = Big("Red", material)
    # the vise
    part.solid(plate(box(-0.065, 0.065, -0.16, 0.16, 0.03), 0.09, 0.014, 3), (1.05, -0.41, 1.065))
    part.solid(block((0.20, 0.060, 0.115), 0.012, 3), (1.05, -0.355, 1.155))
    part.solid(block((0.20, 0.060, 0.115), 0.012, 3), (1.05, -0.505, 1.155))
    part.solid(block((0.11, 0.10, 0.06), 0.012, 3), (1.05, -0.535, 1.105))
    # a can of fuel on the shelf
    part.solid(plate(box(-0.17, 0.17, 0, 0.40, 0.05), 0.15, 0.022, 3), (1.12, -0.22, 0.247), FRONT)
    for angle in (-47, 47):
        part.solid(block((0.36, 0.018, 0.028), 0.008), (1.12, -0.297, 0.44), (0, angle, 0))
    for x in (-0.06, 0.06):
        part.solid(block((0.022, 0.03, 0.055), 0.006), (1.12 + x, -0.22, 0.668))
    part.solid(block((0.17, 0.034, 0.022), 0.008), (1.12, -0.22, 0.695))
    for n in (0, 2, 3):
        driver(part, n)
    for n in (1, 3):
        crate_of(part, -0.60 + n * 0.20)
    return part.build()


def driver(part, n):
    """The handle of a screwdriver."""
    six = lambda a, x: 1 - 0.10 * (np.cos(6 * a) > 0.3)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.012), (0.012, 0.0175), (0.085, 0.0175), (0.098, 0.011), (0.112, 0.011), (0.112, 0.0001)], 36, 0.002, six), (0.22 + n * 0.07, 0.56, 1.985), (0, 90, 0)), 0.3, ring=True)


def warning(material):
    part = Big("Warning", material)
    part.solid(plate(box(-1.93, 1.93, -0.115, 0.115, 0.03), 0.03, 0.008), (0, -1.405, 3.19), FRONT)
    part.solid(plate(box(-0.085, 0.085, -0.035, 0.035, 0.01), 0.010, 0.002), (-1.05, -0.062, 1.76), FRONT)
    return part.build()


def wood(material):
    part = Big("Wood", material)
    for n in range(5):  # the table
        along(part, block((3.07 + rng.uniform(-0.01, 0.01), 0.262, 0.085), 0.007, 2), (0, -0.532 + n * 0.266, 0.9375 + rng.uniform(-0.002, 0.002)), (rng.uniform(-0.3, 0.3), 0, 0), 0.35)
    # a crate on the shelf
    for side in (-1, 1):
        for n in range(3):
            along(part, block((0.62, 0.018, 0.098), 0.004), (0.40, -0.10 + side * 0.25, 0.30 + n * 0.110))
            along(part, block((0.50, 0.018, 0.098), 0.004), (0.40 + side * 0.30, -0.10, 0.30 + n * 0.110), (0, 0, 90))
        for x in (-0.28, 0.28):
            along(part, block((0.33, 0.05, 0.016), 0.004), (0.40 + x, -0.10 + side * 0.268, 0.41), (90, -90, 0))
    along(part, block((0.60, 0.48, 0.02), 0.0), (0.40, -0.10, 0.258))
    # handles of the hammer and the saw
    grip = loft([(0, 0.001, 0.001, 0, 2.4), (0, 0.015, 0.020, 0, 2.4), (0.10, 0.0135, 0.017, 0, 2.4), (0.22, 0.010, 0.013, 0, 2.4), (0.375, 0.012, 0.016, 0, 2.4), (0.375, 0.001, 0.001, 0, 2.4)], 28, 0.003)
    part.grid(moved(grip, (-1.34, BOARD, 2.12), (0, -84, 0)), 0.5, ring=True)
    shaft = loft([(0, 0.001, 0.001, 0, 2.4), (0, 0.017, 0.022, 0, 2.4), (0.15, 0.014, 0.018, 0, 2.4), (0.60, 0.015, 0.020, 0, 2.4), (0.82, 0.020, 0.030, 0, 2.4), (0.82, 0.001, 0.001, 0, 2.4)], 28, 0.004)
    part.grid(moved(shaft, (-0.66, BOARD, 1.60), (0, -7, 0)), 0.5, ring=True)
    along(part, plate(arch(0.080, 0.0, -0.055, 16) + arch(0.046, 0.0, -0.055, 16)[::-1], 0.026, 0.006), (0.215, BOARD - 0.004, 2.455), (90, -78, 0), 0.6)
    along(part, block((0.156, 0.040, 0.031), 0.006), (0.268, BOARD - 0.004, 2.443), (90, 78, 0), 0.6)
    return part.build()


def wrench(part, long, x, z):
    """Open at the top, a ring at the foot."""
    half, r, t, b = 0.034 * long, 0.095 * long, 0.012, 0.006 * long
    hung(part, plate(box(-half, half, 0, long), t, b), x, z)
    a = np.radians(np.linspace(118, 422, 24))  # all round but for the mouth
    mouth = [(r * 0.46, r * 0.1), (-r * 0.46, r * 0.1)]
    hung(part, plate([(r * math.cos(c), r * math.sin(c)) for c in a] + mouth, t * 1.35, b), x, z + long)
    ring = [(-0.55 * t, 0.62 * r), (-0.55 * t, 0.98 * r), (0.55 * t, 0.98 * r), (0.55 * t, 0.62 * r), (-0.55 * t, 0.62 * r)]
    part.grid(moved(lathe(ring, 24, 0.002), (x, BOARD, z), LOOK), 0.4, ring=True)


def steel(material):
    part = Big("Steel", material)
    # the drill: column, spindle, chuck, bit and the wheel that lowers it
    part.grid(standing([(1.02, 0.034), (1.97, 0.034), (1.985, 0.022), (1.985, 0.0001)], (-1.05, 0.36, 0), 32, 0.004), 0.3, ring=True)
    part.grid(standing([(1.40, 0.0001), (1.40, 0.014), (1.445, 0.026), (1.485, 0.034), (1.545, 0.034), (1.545, 0.022), (1.62, 0.022)], (-1.05, 0.06, 0), 32, 0.002), 0.3, ring=True)
    part.grid(standing([(1.262, 0.0001), (1.275, 0.009), (1.42, 0.009)], (-1.05, 0.06, 0), 20, 0.001, lambda a, x: 1 - 0.30 * (np.cos(2 * (a + x * 90)) > 0.5)), 0.6, ring=True)
    part.grid(moved(lathe([(-0.02, 0.0001), (-0.02, 0.034), (0.045, 0.034), (0.045, 0.0001)], 28, 0.004), (-0.925, 0.12, 1.69)), 0.3, ring=True)
    for n in range(3):
        a = math.radians(n * 120 + 20)
        spoke(part, (-0.90, 0.12, 1.69), (-0.90, 0.12 + 0.19 * math.cos(a), 1.69 + 0.19 * math.sin(a)), 0.008)
    # the vise: jaws, slide, screw and bar, and the bolt it holds
    for y in (-0.3885, -0.4715):
        part.solid(block((0.185, 0.013, 0.055), 0.003), (1.05, y, 1.178))
    part.solid(block((0.060, 0.30, 0.040), 0.005), (1.05, -0.45, 1.105))
    part.grid(moved(lathe([(0, 0.0001), (0, 0.017), (0.10, 0.017), (0.10, 0.030), (0.145, 0.030), (0.145, 0.0001)], 28, 0.004), (1.05, -0.575, 1.105), LOOK), 0.4, ring=True)
    spoke(part, (0.93, -0.697, 1.075), (1.17, -0.697, 1.135), 0.0085)
    for x, z in ((0.93, 1.075), (1.17, 1.135)):
        ball(part, (x, -0.697, z), 0.016)
    part.grid(standing([(1.02, 0.0001), (1.02, 0.12), (1.032, 0.12), (1.040, 0.10), (1.040, 0.0001)], (1.05, -0.40, -0.042), 32, 0.003), 0.3, ring=True)
    part.grid(moved(lathe([(1.13, 0.0001), (1.13, 0.034)] + [(1.135 + n * 0.007, 0.034 - 0.004 * (n % 2)) for n in range(18)] + [(1.262, 0.034), (1.262, 0.030), (1.30, 0.030)], 28, 0.001, light=True), (1.05, -0.43, 0), UP), 0.3, ring=True)
    part.grid(standing([(1.295, 0.0001), (1.295, 0.056), (1.338, 0.056), (1.338, 0.0001)], (1.05, -0.43, 0), 6, 0.003), 0.4, ring=True)
    # the grinder's shaft ends
    for side in (-1, 1):
        part.grid(moved(lathe([(0.10, 0.012), (0.232, 0.012), (0.232, 0.030), (0.240, 0.030), (0.240, 0.018), (0.254, 0.018), (0.254, 0.0001)], 6 * 4, 0.002), (0.98, 0.26, 1.21), (0, 0, 0 if side > 0 else 180)), 0.3, ring=True)
    # on the board: a hammer, a saw's blade, one for the round saw, and wrenches
    head, turn = np.array((-1.34 + 0.345 * math.cos(math.radians(84)), BOARD, 2.12 + 0.345 * math.sin(math.radians(84)))), (0, 6, 0)
    part.grid(moved(lathe([(-0.085, 0.0001), (-0.085, 0.024), (-0.080, 0.027), (-0.056, 0.027), (-0.048, 0.019), (-0.030, 0.022), (0.030, 0.022), (0.045, 0.018), (0.092, 0.006), (0.092, 0.0001)], 28, 0.002), head, turn), 0.5, ring=True)
    part.solid(block((0.058, 0.040, 0.050), 0.007), head, turn, 0.4)
    t = np.linspace(-1, 1, 41)  # the pickaxe's head, a point at one end and a blade at the other
    curve = np.stack([0.78 - 0.085 * t * t, np.full(41, 0.0), 0.29 * t], -1)
    thick = np.interp(t, [-1, -0.15, 0.15, 0.93, 1], [0.0025, 0.024, 0.024, 0.006, 0.0015])
    wide = np.interp(t, [-1, -0.15, 0.15, 1], [0.0025, 0.026, 0.026, 0.036])
    head = sweep(curve, np.array([squared(b, a, 3.2, 20) for a, b in zip(thick, wide)]), (0, 1, 0))
    head = np.concatenate([head[:1] * 0 + head[0].mean(0), head, head[:1] * 0 + head[-1].mean(0)])
    part.grid(moved(head, (-0.66, BOARD, 1.60), (0, -7, 0)), (0.2 + 0.8 * np.abs(np.concatenate([[-1], t, [1]])) ** 3)[:, None] * np.ones((1, 20)), ring=True)
    teeth = [(0.03 + n * 0.0065, -0.004 * (n % 2) + 0.028 + n * 0.0065 * 0.10) for n in range(78)]
    hung(part, plate(teeth + [(0.545, 0.155), (0.03, 0.185)], 0.005, 0), 0.245, 2.36, -8)
    a = np.arange(96) / 96 * 2 * math.pi
    hung(part, plate([((0.172 if n % 4 == 0 else 0.150 if n % 4 == 1 else 0.158) * math.cos(b), (0.172 if n % 4 == 0 else 0.150 if n % 4 == 1 else 0.158) * math.sin(b)) for n, b in enumerate(a)], 0.006, 0), -0.98, 2.40)
    part.grid(moved(lathe([(-0.012, 0.0001), (-0.012, 0.045), (0.012, 0.045), (0.012, 0.018), (0.020, 0.018), (0.020, 0.0001)], 32, 0.002), (-0.98, BOARD, 2.40), LOOK), 0.4, ring=True)
    for n, long in enumerate((0.46, 0.40, 0.35, 0.30, 0.26)):
        wrench(part, long, -0.62 + n * 0.125, 2.60 - long)
    for n in range(4):  # screwdrivers
        part.grid(moved(lathe([(0.10, 0.0048), (0.235 + 0.02 * (n % 3), 0.0048), (0.262 + 0.02 * (n % 3), 0.0015), (0.262 + 0.02 * (n % 3), 0.0001)], 12, 0.001), (0.22 + n * 0.07, 0.56, 1.985), (0, 90, 0)), 0.3, ring=True)
    for x, z in ((-1.31, 2.42), (-1.31, 2.14), (1.18, 2.40), (0.55, 2.50), (-0.42, 1.60), (0.02, 1.655)) + tuple((-0.62 + n * 0.125, 2.60 - k) for n, k in enumerate((0.46, 0.40, 0.35, 0.30, 0.26))):
        part.grid(moved(lathe([(-0.03, 0.007), (0.060, 0.007), (0.060, 0.0001)], 12, 0.002), (x, 0.565, z), LOOK), 0.3, ring=True)
    # the drawers' pulls
    for n in range(4):
        z = 0.335 + n * 0.142
        spoke(part, (-0.94, -0.515, z), (-0.66, -0.515, z), 0.0085)
        for x in (-0.92, -0.68):
            spoke(part, (x, -0.515, z), (x, -0.475, z), 0.0075)
    # screws
    for x in np.linspace(-1.45, 1.45, 7):
        screwed(part, 0.014, (x, -0.681, 0.935), LOOK)
    for x in np.linspace(-1.80, 1.80, 9):
        screwed(part, 0.016, (x, -1.420, 3.19), LOOK)
    for x in (-1.45, -0.72, 0.02, 0.76, 1.45):
        for z in (1.30, 2.74):
            screwed(part, 0.014, (x, 0.578, z), LOOK)
    for x in (-1.62, 1.62):
        for a, b in ((-0.09, -0.09), (0.09, -0.09), (-0.09, 0.09), (0.09, 0.09)):
            screwed(part, 0.014, (x + a, 0.70 + b, 0.030), UP)
    for a, b in ((-0.115, 0.03), (0.115, 0.03), (-0.115, 0.42), (0.115, 0.42)):
        screwed(part, 0.012, (-1.05 + a, b, TOP + 0.05), UP)
    for a, b in ((-0.085, 0.16), (0.085, 0.16)):
        screwed(part, 0.011, (0.98 + a, b, TOP + 0.04), UP)
    # nuts in the bins, and pipes in the crate
    for bin in range(5):
        for n in range(12):
            r = rng.uniform(0.013, 0.021)
            nut = lathe([(-0.5 * r, 0.5 * r), (-0.5 * r, r), (0.5 * r, r), (0.5 * r, 0.5 * r), (-0.5 * r, 0.5 * r)], 6, 0.001, light=True)
            part.grid(moved(nut, (-0.60 + bin * 0.20 + rng.uniform(-0.062, 0.062), 0.40 + rng.uniform(-0.085, 0.085), TOP + 0.030 + rng.uniform(0, 0.030)), rng.uniform(0, 360, 3)), 0.5, ring=True)
    for n in range(6):
        x, y = 0.22 + n * 0.07, -0.10 + rng.uniform(-0.12, 0.12)
        lean = rng.uniform(-0.05, 0.05, 2)
        part.grid(moved(lathe([(0, 0.016), (0, 0.022), (0.40 + 0.03 * (n % 3), 0.022), (0.40 + 0.03 * (n % 3), 0.017), (0.10, 0.016)], 16, 0.002), (x, y, 0.27), (0, -90 + lean[0] * 120, lean[1] * 90)), 0.3, ring=True)
    # a ruler on the plan
    part.solid(block((0.42, 0.034, 0.003), 0.0008, 1), (0.30, -0.44, TOP + 0.0045), (0, 0, 4))
    return part.build()


def dark(material):
    """Everything of rubber and plastic."""
    part = Big("Dark", material)
    driver(part, 1)
    for n in range(3):
        a = math.radians(n * 120 + 20)
        ball(part, (-0.90, 0.12 + 0.20 * math.cos(a), 1.69 + 0.20 * math.sin(a)), 0.024)
    t = np.linspace(0, 2 * math.pi + 0.2, 42)  # its ends lie in each other
    for n in range(5):  # a coil of hose
        r, y = 0.165 + rng.uniform(-0.012, 0.016), 0.572 - n * 0.022
        part.grid(sweep(np.stack([1.18 + r * np.cos(t), np.full(42, y), 2.235 + r * 1.06 * np.sin(t)], -1), squared(0.0135, 0.0135, 2.0, 12), (0, 1, 0)), 0.2, ring=True)
    # the lamp's cable, down to its switch
    part.grid(pipe([(0, -0.45, 2.79), (0, -0.45, 3.03)], 0.009, 8, 10, 0), ring=True)
    part.grid(pipe([(0.01, -0.47, 3.04), (0.05, -0.40, 3.00), (0.05, 0.55, 2.865), (0.10, 0.64, 2.82), (1.42, 0.64, 2.82), (1.60, 0.635, 2.70), (1.62, 0.635, 1.70)], 0.009, 110, 10, 12), ring=True)
    part.solid(block((0.13, 0.07, 0.20), 0.014, 3), (1.62, 0.625, 1.62))
    return part.build()


def stone(material):
    part = Big("Stone", material)
    for side in (-1, 1):
        part.grid(moved(lathe([(-0.017, 0.012), (-0.017, 0.098), (0.017, 0.098), (0.017, 0.012)], 48, 0.003), (0.98 + side * 0.205, 0.26, 1.21)), ring=True)
    return part.build()


def board(material):
    part = Big("Board", material)
    part.solid(plate(box(-1.56, 1.56, 1.32, 2.73), 0.024, 0.003), (0, 0.605, 0), FRONT)
    return part.build()


# ---------------------------------------------------------------- the plan of the next tool
def sheet(part, ink, place, turn, wide, tall):
    """A blue sheet with a drawing on it: a tool from the side, and its measures."""
    paper = block((wide, tall, 0.002), 0)
    part.solid(paper, place, turn)
    part.grain[-1] = paper[0] + [3, 0, 0]
    k, high = wide / 0.80, iter(range(10000))

    def line(points, thick=0.0060):
        p = np.asarray(points, float) * k
        for a, b in zip(p, p[1:]):
            way = b - a
            piece = moved(block((np.linalg.norm(way) + thick * k * 0.8, thick * k, 0.0014), 0)[0], (*(a + b) / 2, 0.0013 + next(high) % 7 * 0.0001), (0, 0, math.degrees(math.atan2(way[1], way[0]))))
            ink.solid((piece, block((1, 1, 1), 0)[1]), place, turn)

    a = np.linspace(0, 2 * math.pi, 25)
    line([(-0.37, -0.25), (0.37, -0.25), (0.37, 0.25), (-0.37, 0.25), (-0.37, -0.25)], 0.0042)
    line([(-0.16, -0.06), (0.05, -0.06), (0.07, -0.045), (0.07, 0.045), (0.05, 0.06), (-0.16, 0.06), (-0.18, 0.045), (-0.18, -0.045), (-0.16, -0.06)])  # the drill's case
    line([(0.07, -0.035), (0.12, -0.028), (0.12, 0.028), (0.07, 0.035)])
    line([(0.12, -0.050), (0.29, 0), (0.12, 0.050), (0.12, -0.050)])
    for n in range(4):
        line([(0.135 + n * 0.035, -0.045 + n * 0.0103), (0.155 + n * 0.035, 0.040 - n * 0.0103)], 0.0042)
    line([(-0.18, 0.045), (-0.25, 0.045), (-0.28, 0.02), (-0.28, -0.05), (-0.25, -0.075), (-0.16, -0.075), (-0.16, -0.06)])
    line([(-0.02, -0.06), (-0.04, -0.14), (-0.01, -0.14), (0.01, -0.06)])
    line([(-0.28, 0.125), (0.29, 0.125)], 0.0042)
    for x in (-0.28, 0.07, 0.29):
        line([(x, 0.11), (x, 0.14)], 0.0042)
    line(np.stack([-0.27 + 0.050 * np.cos(a), -0.165 + 0.050 * np.sin(a)], -1), 0.0042)
    line(np.stack([-0.27 + 0.022 * np.cos(a), -0.165 + 0.022 * np.sin(a)], -1), 0.0042)
    for n in range(4):  # what is written in the corner
        line([(0.17, -0.225 + n * 0.022), (0.35 - 0.05 * (n % 2), -0.225 + n * 0.022)], 0.0050)
    line([(0.15, -0.25), (0.15, -0.135), (0.37, -0.135)], 0.0042)


def blue(name):
    """Paper for plans, with its squares, creased and handled."""
    p = Paint(name)
    x, y, _ = p.axes()
    big, fine = p.noise(14, detail=8), p.noise(200, detail=4)
    squares = 0.0
    for v in (x, y):
        gap = p.math("ABSOLUTE", p.math("SUBTRACT", p.math("FRACT", p.math("DIVIDE", v, 0.04 * Big.small)), 0.5))
        squares = p.math("MAXIMUM", squares, p.band(gap, 0.44, 0.48))
    colour = p.mix(p.band(big, 0.3, 0.75), (0.020, 0.070, 0.190), (0.028, 0.090, 0.225))
    colour = p.mix(p.math("MULTIPLY", squares, 0.22), colour, (0.40, 0.55, 0.75))
    colour, rough, bare, bump = dirty(p, colour, p.mix(fine, 0.72, 0.9), 0.0, fine, 0.05)
    p.end(colour, rough, bare, bump, 0.0002)
    return p


bpy.ops.wm.read_factory_settings(use_empty=True)
light_up()
ORANGE = (0.78, 0.200, 0.020)
paints = {
    "coat": painted("Orange coat", ORANGE), "red": painted("Red coat", (0.40, 0.030, 0.018)), "warning": painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=2.0),
    "board": painted("Blue coat", (0.040, 0.095, 0.130), gloss=0.42, holes=(0.075 * Big.small, 0.012 * Big.small)), "iron": metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True),
    "steel": metal("Steel", (0.42, 0.41, 0.395), (0.24, 0.46)), "dark": rubber("Rubber"), "stone": rubber("Stone", 0.13, 0.08), "wood": timber("Oak", False), "paper": blue("Plan"), "ink": rubber("Ink", 0.33, 0.04)}
bulb = glowing("M_BenchLight", (1.0, 0.78, 0.48), 6.0)
plans, ink = Big("Plans", paints["paper"].m), Big("Ink", paints["ink"].m)
sheet(plans, ink, (0.14, -0.26, TOP + 0.0015), (0, 0, 5), 0.80, 0.54)
sheet(plans, ink, (0.86, 0.590, 1.72), (90, 3, 0), 0.44, 0.297)
parts = [make(paints[key].m) for make, key in ((coat, "coat"), (red, "red"), (warning, "warning"), (board, "board"), (iron, "iron"), (steel, "steel"), (dark, "dark"), (stone, "stone"), (wood, "wood"))] + [plans.build(), ink.build()]
lights = Big("Lights", bulb)
ball(lights, (0, -0.45, 2.605), 0.052)
lights.grid(moved(lathe([(0, 0.0001), (0, 0.016), (0.010, 0.014), (0.010, 0.0001)], 20, 0.002), (1.62, 0.590, 1.66), LOOK), ring=True)
machine("Bench", parts, [lights.build()], paints.values(), (
    ("stand", (0.1, -2.5, 1.75), (0.0, 0.3, 1.55), 20), ("far", (-3.6, -5.2, 1.9), (0, 0, 1.7), 30),
    ("left", (-0.35, -1.5, 1.75), (-0.85, 0.3, 1.55), 24), ("right", (0.45, -1.6, 1.75), (0.85, 0.3, 1.45), 24),
    ("plan", (0.45, -0.95, 1.65), (0.45, -0.10, 1.05), 26), ("back", (3.4, 3.6, 2.0), (0, 0.4, 1.6), 28)), ((1.0, 0.80, 0.52), 60, (0, -0.45, 2.45)))
