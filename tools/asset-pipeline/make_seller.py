"""Models the machine seller's stand: a shipping container cut open, its clerk, and the grille that keeps the machine on show locked up.

blender -b --factory-startup -P make_seller.py -- <out dir> [look | bake]

Metres. Customers stand on its -Y side, X is to their right and Z is up; it stands on the origin. The clerk stands on the container's floor,
and the grille's piece and the padlock hang from the middle of their lower edge.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

Big.small = 1 / 4
FLOOR, TOP, SILL = 0.31, 1.04, 0.70  # of the container, of the counter and under the grille
SHOW = 1.18  # the middle of the window with the machine
SECTION, GUIDE = 0.28, -1.06  # how tall a piece of the grille is, and where it runs
SIDE = (90, 0, 90)  # turns an outline of Y and Z to its place, drawn out along X


def corrugated(long, tall, deep=0.036, thick=0.010):
    """Folded sheet steel that runs along X and stands up along Z."""
    fold = 0.28
    n = round(long / fold)
    line = [((k * fold + x) * long / (n * fold) - long / 2, d * deep) for k in range(n)
            for x, d in ((0.010, 0), (0.090, 0), (0.108, 0.12), (0.132, 0.88), (0.150, 1), (0.230, 1), (0.248, 0.88), (0.272, 0.12))]
    return plate(line + [(x, y + thick) for x, y in line[::-1]], tall, 0)


def gear(part, r, thick, teeth, place, turn=(0, 0, 0)):
    t = thick / 2
    web = [(-1.3 * t, 0.0001), (-1.3 * t, 0.24 * r), (-0.4 * t, 0.27 * r), (-0.4 * t, 0.72 * r), (-t, 0.76 * r), (-t, 0.90 * r)]
    part.grid(moved(lathe(web + [(-x, y) for x, y in web[::-1]], 40, 0.03 * r), place, turn), 0.3, ring=True)
    points, faces = block((thick * 0.96, 0.105 * r * 36 / teeth, 0.17 * r), 0.012 * r, 1)
    for n in range(teeth):
        part.solid((moved(moved(points, (0, 0, 0.95 * r)), (0, 0, 0), (n * 360 / teeth, 0, 0)), faces), place, turn, 0.3)


def drum(part, x, y):
    side = [(0.0, 0.0001), (0.0, 0.275), (0.012, 0.292), (0.030, 0.285), (0.275, 0.285), (0.290, 0.297), (0.305, 0.285), (0.575, 0.285), (0.590, 0.297), (0.605, 0.285), (0.850, 0.285), (0.868, 0.292), (0.880, 0.280), (0.862, 0.270), (0.858, 0.0001)]
    part.grid(standing(side, (x, y, 0), 48, 0.004), ring=True)


def board_of(part, wide, deep, thick, x, y, z, bevel=0.008):
    part.solid(block((wide, deep, thick), bevel), (x, y, z))


# ---------------------------------------------------------------- the container
def shell_coat(material):
    part = Big("Container", material)
    part.solid(corrugated(5.10, 2.66), (0, 1.065, 1.63))
    part.solid(corrugated(2.02, 2.66), (2.665, 0, 1.63), (0, 0, 90))
    part.solid(corrugated(2.02, 2.66), (-2.62, 0, 1.63), (0, 0, 90))
    part.solid(corrugated(2.02, 2.62, 0.024, 0.008), (-0.235, 0, 1.62), (0, 0, 90))
    part.solid(corrugated(5.24, 2.12), (0, 0, 2.995), (90, 0, 0))
    for y in (-1.10, 1.10):
        board_of(part, 5.10, 0.10, 0.13, 0, y, 2.99, 0.010)
        board_of(part, 5.10, 0.10, 0.17, 0, y, 0.225, 0.010)
        for x in (-2.625, 2.625):
            board_of(part, 0.15, 0.15, 2.80, x, math.copysign(1.075, y), 1.61, 0.012)
    for x in (-2.65, 2.65):
        board_of(part, 0.10, 2.02, 0.13, x, 0, 2.99, 0.010)
        board_of(part, 0.10, 2.02, 0.17, x, 0, 0.225, 0.010)
    board_of(part, 0.12, 0.12, 2.64, -0.25, -1.09, 1.62, 0.010)
    return part.build()


def shell_iron(material):
    part = Big("Floor", material)
    board_of(part, 5.20, 2.12, 0.03, 0, 0, FLOOR - 0.015, 0.004)
    for x in (-2.625, 2.625):
        for y in (-1.075, 1.075):
            for z in (0.20, 3.02):
                part.solid(block((0.19, 0.19, 0.15), 0.020, 3), (x, y, z))
    # what the antenna stands on, and the cooler's feet and fan
    part.solid(block((0.24, 0.24, 0.03), 0.006), (-1.95, 0.45, 3.065))
    for x in (1.15, 1.95):
        board_of(part, 0.07, 0.74, 0.06, x, 0.35, 3.07)
    part.grid(standing([(3.50, 0.30), (3.545, 0.30), (3.545, 0.265), (3.515, 0.255), (3.515, 0.0001)], (1.55, 0.35, 0), 40, 0.004), ring=True)
    return part.build()


def shell_dark(material):
    part = Big("Dark", material)
    slot = plate([(0.045 * math.cos(a) + math.copysign(0.022, math.cos(a)), 0.030 * math.sin(a)) for a in np.linspace(0.02, 2 * math.pi + 0.02, 24, endpoint=False)], 0.006, 0.001, 1)
    for x in (-2.625, 2.625):
        for y in (-1.075, 1.075):
            for z in (0.20, 3.02):
                part.solid(slot, (x, y + math.copysign(0.096, y), z), FRONT)
                part.solid(slot, (x + math.copysign(0.096, x), y, z), SIDE)
    for n in range(6):  # the cooler's blades and its slots
        part.solid(block((0.21, 0.085, 0.006), 0.001), moved(np.array([0.135, 0, 0]), (1.55, 0.35, 3.532), (0, 0, n * 60)), (22, 0, n * 60))
        board_of(part, 0.80, 0.012, 0.020, 1.55, -0.004, 3.18 + n * 0.045, 0.003)
    part.grid(pipe([(-1.95, 0.45, 3.10), (-1.85, 0.42, 3.075), (-0.6, 0.75, 3.075), (0.6, 0.70, 3.075), (1.12, 0.45, 3.12)], 0.013, 70, 10, 12), ring=True)
    return part.build()


def shell_orange(material):
    part = Big("Cooler", material)
    part.solid(plate(box(-0.50, 0.50, -0.35, 0.35, 0.04), 0.40, 0.016, 3), (1.55, 0.35, 3.30))
    # the dish that hears the world
    bowl = [(0.055 + 0.17 * (r / 0.42) ** 2, r) for r in np.linspace(0.0001, 0.42, 9)]
    part.grid(moved(lathe(bowl + [(x - 0.012, r) for x, r in bowl[::-1]], 40, 0.003), (-1.95, 0.45, 3.86), (0, -38, -65)), ring=True)
    return part.build()


def shell_steel(material):
    part = Big("Steel", material)
    part.grid(standing([(3.07, 0.030), (3.84, 0.030), (3.84, 0.0001)], (-1.95, 0.45, 0), 20, 0.004), ring=True)
    way = moved(np.array([[0.05, 0, 0], [0.36, 0, 0]]), (-1.95, 0.45, 3.86), (0, -38, -65))
    spoke(part, way[0], way[1], 0.010)
    ball(part, way[1], 0.030)
    for a in (0, 120, 240):
        rim = moved(np.array([0.215, 0.40 * math.cos(math.radians(a)), 0.40 * math.sin(math.radians(a))]), (-1.95, 0.45, 3.86), (0, -38, -65))
        spoke(part, rim, way[1], 0.006)
    for x in (-2.625, 2.625):
        for z in (0.55, 1.20, 1.85, 2.50):
            screwed(part, 0.016, (x, -1.152, z), LOOK)
    for a in range(5):  # over the fan
        spoke(part, (1.55 - 0.29, 0.35 - 0.20 + a * 0.10, 3.552), (1.55 + 0.29, 0.35 - 0.20 + a * 0.10, 3.552), 0.005)
    return part.build()


def shell_wood(material):
    part = Big("Sleepers", material)
    for n in range(5):
        along(part, block((2.40, 0.24, 0.142), 0.010), (-2.30 + n * 1.15, 0, 0.071), (0, 0, 90), 0.2)
    return part.build()


# ---------------------------------------------------------------- the shop front
def front_iron(material):
    part = Big("Iron", material)
    # round the counter
    board_of(part, 2.46, 0.022, 0.085, -1.425, -1.551, TOP - 0.040, 0.004)
    for x in (-2.645, -0.205):
        board_of(part, 0.022, 0.76, 0.085, x, -1.18, TOP - 0.040, 0.004)
    gusset = plate([(0, 0), (0, -0.30), (-0.05, -0.30), (-0.36, -0.05), (-0.36, 0)], 0.022, 0.003, 1)
    for x in (-2.46, -1.425, -0.39):
        part.solid(gusset, (x, -1.150, TOP - 0.080), SIDE)
    for z in (0.345, 0.925):
        board_of(part, 2.24, 0.06, 0.06, -1.42, -1.115, z)
    for x in (-2.52, -1.79, -1.05, -0.33):
        board_of(part, 0.055, 0.054, 0.56, x, -1.115, 0.635)
    # the sill under the grille, what the grille runs in
    board_of(part, 2.70, 0.20, 0.045, SHOW, -1.09, SILL - 0.0225)
    for x in (SHOW - 1.355, SHOW + 1.355):
        for y in (GUIDE - 0.032, GUIDE + 0.032):
            board_of(part, 0.07, 0.010, 1.98, x, y, SILL + 0.98, 0.002)
        board_of(part, 0.010, 0.07, 1.98, x + math.copysign(0.032, x - SHOW), GUIDE, SILL + 0.98, 0.002)
    # the awning's bones
    slope = math.degrees(math.atan2(0.30, 0.92))
    for x in (-2.66, -1.45, -0.26):
        part.solid(block((0.05, 0.99, 0.055), 0.006), (x, -1.62, 2.775), (slope, 0, 0))
    for x in (-2.66, -0.26):
        spoke(part, (x, -1.16, 2.20), (x, -1.96, 2.64), 0.018)
    board_of(part, 2.50, 0.05, 0.05, -1.46, -2.045, 2.640)
    # the sign's frame and what holds it up
    for z in (3.205, 3.915):
        board_of(part, 3.96, 0.12, 0.075, 0, -1.19, z)
    for x in (-1.945, 1.945):
        board_of(part, 0.075, 0.112, 0.70, x, -1.19, 3.56)
    for x in (-1.35, 0, 1.35):
        spoke(part, (x, -0.25, 3.07), (x, -1.12, 3.82), 0.020)
        board_of(part, 0.09, 0.09, 0.14, x, -1.14, 3.11)
    # shelves behind the clerk
    for z in (1.46, 2.06):
        board_of(part, 2.10, 0.34, 0.024, -1.42, 0.88, z, 0.004)
        for x in (-2.36, -1.42, -0.48):
            part.solid(plate([(0, 0), (0, -0.20), (-0.28, 0)], 0.016, 0.002, 1), (x, 1.05, z - 0.012), SIDE)
    # the housings of the lights, the clerk's foot and the register's base
    for x, wide in ((-1.42, 1.60), (SHOW, 1.90)):
        board_of(part, wide, 0.13, 0.055, x, -0.60, 2.925)
    part.grid(standing([(FLOOR, 0.0001), (FLOOR, 0.24), (FLOOR + 0.03, 0.24), (FLOOR + 0.05, 0.15), (FLOOR + 0.40, 0.095), (FLOOR + 0.43, 0.095), (FLOOR + 0.43, 0.054)], (-1.65, -0.20, 0), 40, 0.006), ring=True)
    board_of(part, 0.42, 0.40, 0.095, -2.22, -1.10, TOP + 0.050, 0.008)
    board_of(part, 0.36, 0.014, 0.066, -2.22, -1.305, TOP + 0.050, 0.004)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.052), (0.022, 0.052), (0.022, 0.040), (0.010, 0.036), (0.010, 0.0001)], 28, 0.002), (SHOW + 1.12, -1.262, 2.81), LOOK), ring=True)
    part.grid(standing([(3.06, 0.0001), (3.06, 0.085), (3.10, 0.080), (3.12, 0.066), (3.12, 0.0001)], (2.42, -0.80, 0), 28, 0.003), ring=True)
    gear(part, 0.40, 0.085, 26, (2.90, -0.76, 0.405), (0, -12, 0))
    gear(part, 0.17, 0.05, 20, (-2.20, 0.94, 2.06 + 0.012 + 0.180), (0, -14, 90))
    gear(part, 0.12, 0.05, 16, (-0.62, 0.92, 1.46 + 0.012 + 0.130), (0, -12, 82))
    return part.build()


def front_orange(material):
    part = Big("Orange", material)
    for x in (-2.155, -1.42, -0.69):  # under the counter
        part.solid(plate(box(-0.335, 0.335, -0.255, 0.255, 0.03), 0.030, 0.010), (x, -1.110, 0.635), FRONT)
    # the grille's box, the awning, the ring of the plinth
    part.solid(plate(rounded([(-1.29, 2.655, 0.05), (-0.92, 2.655, 0), (-0.92, 2.985, 0), (-1.29, 2.985, 0.10)]), 2.76, 0.006), (SHOW, 0, 0), SIDE)
    slope = math.degrees(math.atan2(0.30, 0.92))
    part.solid(corrugated(2.54, 1.02, 0.030, 0.008), (-1.46, -1.60, 2.815), (90 + slope, 0, 0))
    part.grid(standing([(0.555, 0.85), (0.555, 0.945), (0.625, 0.945), (0.625, 0.85), (0.555, 0.85)], (SHOW, 0, 0), 72, 0.006), ring=True)
    crate_of(part, -1.80, 0.88, 1.476)
    crate_of(part, -1.02, 0.88, 1.476)
    part.grid(moved(lathe([(-0.15, 0.0001), (-0.15, 0.070), (-0.13, 0.085), (0.10, 0.085), (0.13, 0.070), (0.13, 0.0001)], 32, 0.004), (-1.42, 0.90, 2.160)), ring=True)
    return part.build()


def front_red(material):
    part = Big("Red", material)
    # the register, a mug, a drum and a bin
    part.solid(plate(rounded([(-0.170, 0.0, 0.0), (0.180, 0.0, 0.0), (0.180, 0.250, 0.0), (0.030, 0.262, 0.0), (-0.045, 0.150, 0.0), (-0.170, 0.050, 0.0)]), 0.36, 0.012, 3), (-2.22, -1.10, TOP + 0.098), SIDE)
    part.solid(block((0.31, 0.10, 0.115), 0.016, 3), (-2.22, -1.000, TOP + 0.415))
    part.grid(standing([(TOP, 0.0001), (TOP, 0.036), (TOP + 0.008, 0.040), (TOP + 0.092, 0.040), (TOP + 0.092, 0.035), (TOP + 0.030, 0.034), (TOP + 0.030, 0.0001)], (-0.42, -1.02, 0), 28, 0.002), ring=True)
    a = np.linspace(-1.5, 1.5, 14)
    part.grid(sweep(np.stack([-0.42 + 0.034 + 0.034 * np.cos(a), np.full(14, -1.02), TOP + 0.048 + 0.028 * np.sin(a)], -1), squared(0.0055, 0.0075, 2.4, 10), (0, 1, 0)), 0.3, ring=True)
    drum(part, 3.10, 0.02)
    crate_of(part, -1.41, 0.88, 1.476)
    return part.build()


def front_teal(material):
    part = Big("Teal", material)
    drum(part, 3.12, 0.66)
    crate_of(part, -1.82, 0.88, 2.076)
    crate_of(part, -0.95, 0.88, 2.076)
    return part.build()


def front_warning(material):
    part = Big("Warning", material)
    part.solid(plate(box(-1.36, 1.36, -0.150, 0.150, 0.02), 0.020, 0.005), (SHOW, -1.150, 0.495), FRONT)
    part.solid(plate(box(-1.28, 1.28, -0.095, 0.095, 0.02), 0.022, 0.006), (-1.46, -2.085, 2.625), FRONT)
    return part.build()


def front_black(material):
    part = Big("Black", material)
    board_of(part, 3.84, 0.05, 0.66, 0, -1.185, 3.56, 0.004)
    return part.build()


def front_wood(material):
    part = Big("Wood", material)
    for n in range(3):
        along(part, block((2.42, 0.246, 0.062), 0.007), (-1.425, -1.417 + n * 0.25, TOP - 0.031), wear=0.4)
    along(part, block((0.235, 0.320, 0.010), 0.003), (-1.62, -1.26, TOP + 0.006), (0, 0, 90 + 14), 0.3)  # a clipboard
    return part.build()


def front_steel(material):
    part = Big("Steel", material)
    part.grid(standing([(0.560, 0.0001), (0.630, 0.0001), (0.630, 0.30), (0.622, 0.31), (0.622, 0.34), (0.630, 0.35), (0.630, 0.60), (0.622, 0.61), (0.622, 0.64), (0.630, 0.65), (0.630, 0.858), (0.560, 0.858)], (SHOW, 0, 0), 72, 0.002), 0.2, ring=True)
    # a bell to call the clerk
    part.grid(standing([(TOP + 0.014, 0.0001), (TOP + 0.014, 0.052), (TOP + 0.020, 0.054), (TOP + 0.038, 0.047), (TOP + 0.054, 0.030), (TOP + 0.060, 0.010), (TOP + 0.074, 0.008), (TOP + 0.078, 0.013), (TOP + 0.084, 0.0001)], (-1.32, -1.36, 0), 32, 0.002), 0.4, ring=True)
    # the drawer's pull, the clipboard's clip, the motor's shaft
    spoke(part, (-2.30, -1.330, TOP + 0.050), (-2.14, -1.330, TOP + 0.050), 0.006)
    for x in (-2.285, -2.155):
        spoke(part, (x, -1.330, TOP + 0.050), (x, -1.305, TOP + 0.050), 0.005)
    part.solid(block((0.10, 0.030, 0.012), 0.003), moved(np.array([0.142, 0, 0]), (-1.62, -1.26, TOP + 0.018), (0, 0, 14)), (0, 0, 104), 0.4)
    part.grid(moved(lathe([(0.12, 0.020), (0.23, 0.020), (0.23, 0.0001)], 20, 0.002), (-1.42, 0.90, 2.160)), 0.3, ring=True)
    # screws
    for x in np.linspace(SHOW - 1.28, SHOW + 1.28, 6):
        for z in (0.385, 0.605):
            screwed(part, 0.014, (x, -1.161, z), LOOK)
        screwed(part, 0.014, (x, -1.292, 2.80), LOOK)
    for x in np.linspace(-2.66, -0.26, 5):
        screwed(part, 0.014, (x, -2.097, 2.625), LOOK)
    for x in (-2.155, -1.42, -0.69):
        for a, b in ((-0.29, -0.21), (0.29, -0.21), (-0.29, 0.21), (0.29, 0.21)):
            screwed(part, 0.012, (x + a, -1.126, 0.635 + b), LOOK)
    for x in np.linspace(-2.45, -0.40, 7):
        screwed(part, 0.012, (x, -1.563, TOP - 0.040), LOOK)
    for bin in ((-1.80, 1.476), (-1.41, 1.476), (-1.02, 1.476), (-1.82, 2.076), (-0.95, 2.076)):
        for n in range(6):
            r = 0.016 + 0.004 * (n % 3)
            nut = lathe([(-0.5 * r, 0.5 * r), (-0.5 * r, r), (0.5 * r, r), (0.5 * r, 0.5 * r), (-0.5 * r, 0.5 * r)], 6, 0.001, light=True)
            part.grid(moved(nut, (bin[0] - 0.05 + 0.05 * (n % 3), 0.84 + 0.07 * (n // 3), bin[1] + 0.045 + 0.012 * (n % 2)), (n * 50, n * 77, n * 31)), 0.5, ring=True)
    return part.build()


def front_dark(material):
    part = Big("Dark", material)
    part.grid(standing([(FLOOR, 0.0001), (FLOOR, 0.93), (0.44, 0.90), (0.555, 0.90), (0.555, 0.0001)], (SHOW, 0, 0), 72, 0.006), ring=True)
    for n in range(12):  # the register's keys
        down = (n // 4) * 0.036
        part.solid(block((0.050, 0.027, 0.018), 0.005), (-2.22 - 0.105 + (n % 4) * 0.070, -1.253 + down * 0.78, TOP + 0.098 + 0.090 + down * 0.625), (38.7, 0, 0))
    part.grid(standing([(TOP, 0.0001), (TOP, 0.058), (TOP + 0.013, 0.058), (TOP + 0.013, 0.0001)], (-1.32, -1.36, 0), 32, 0.003), ring=True)
    for x in (-2.155, -0.69):  # vents
        for n in range(5):
            board_of(part, 0.36, 0.010, 0.018, x, -1.124, 0.535 + n * 0.045, 0.003)
    return part.build()


def front_paper(material):
    part = Big("Paper", material)
    for n in range(3):
        part.solid(block((0.21, 0.28, 0.002), 0), moved(np.array([-0.012, 0, 0]), (-1.62, -1.26, TOP + 0.0125 + n * 0.0022), (0, 0, 14)), (0, 0, 104 + (n - 1) * 1.5))
    return part.build()


def front_lights(material):
    """Everything that shines warm."""
    part = Big("Lights", material)
    board_of(part, 1.50, 0.075, 0.016, -1.42, -0.60, 2.892, 0.004)
    board_of(part, 1.80, 0.075, 0.016, SHOW, -0.60, 2.892, 0.004)
    bulb = lathe([(0, 0.021), (0.012, 0.025), (0.028, 0.018), (0.036, 0.0001)], 10, 0.002, light=True)
    for x in np.linspace(-1.945, 1.945, 19):
        for z in (3.205, 3.915):
            part.grid(moved(bulb, (x, -1.250, z), LOOK), ring=True)
    for z in np.linspace(3.205, 3.915, 5)[1:-1]:
        for x in (-1.945, 1.945):
            part.grid(moved(bulb, (x, -1.250, z), LOOK), ring=True)
    part.grid(standing([(0.478, 0.880), (0.478, 0.912), (0.500, 0.912), (0.500, 0.880), (0.478, 0.880)], (SHOW, 0, 0), 72, 0.003), ring=True)
    board_of(part, 0.25, 0.006, 0.060, -2.22, -1.052, TOP + 0.418, 0.002)
    return part.build()


def front_status(material):
    """Says whether the grille is locked."""
    part = Big("Status", material)
    part.grid(moved(lathe([(0.004, 0.0385), (0.020, 0.036), (0.034, 0.022), (0.040, 0.0001)], 20, 0.002), (SHOW + 1.12, -1.262, 2.81), LOOK), ring=True)
    part.grid(standing([(3.12, 0.058), (3.20, 0.052), (3.235, 0.034), (3.245, 0.0001)], (2.42, -0.80, 0), 24, 0.003), ring=True)
    return part.build()


# ---------------------------------------------------------------- the clerk
def clerk_orange(material):
    part = Big("Orange", material)
    chest = [(0.84, 0.001, 0.001), (0.84, 0.140, 0.185), (0.93, 0.158, 0.215), (1.16, 0.195, 0.305), (1.34, 0.195, 0.315), (1.42, 0.155, 0.250), (1.445, 0.110, 0.160), (1.445, 0.001, 0.001)]
    part.grid(moved(loft([(x, y, z, 0, 4.0) for x, y, z in chest], 64, 0.010), (0, 0, 0), UP), 0.2, ring=True)
    for s in (-1, 1):
        a, b = ARMS[s][:2]
        sleeve(part, a, b, 0.30, 0.84, 0.058)
        a, b = ARMS[s][1:]
        sleeve(part, a, b, 0.22, 0.78, 0.062, 0.050)
    part.grid(moved(moved(lathe([(0.030, 0.150), (0.030, 0.169), (0.062, 0.168), (0.062, 0.150), (0.030, 0.150)], 40, 0.004), (0, 0, 0), UP), *HAT), ring=True)
    return part.build()


# the shoulders, elbows and hands; X and Z are as the customer sees them
ARMS = {-1: ((-0.385, -0.01, 1.315), (-0.520, -0.130, 1.045), (-0.300, -0.435, 1.085)), 1: ((0.385, -0.01, 1.315), (0.530, -0.060, 1.035), (0.445, -0.350, 1.190))}
HAT = ((0.0, 0.005, 1.845), (4, 7, 0))


def sleeve(part, a, b, start, end, r, r_end=None):
    a, b = np.array(a), np.array(b)
    way = b - a
    long = np.linalg.norm(way)
    turn = (0, -math.degrees(math.asin(way[2] / long)), math.degrees(math.atan2(way[1], way[0])))
    s, e, q = start * long, end * long, r_end or r
    part.grid(moved(lathe([(s, 0.0001), (s, r * 0.86), (s + 0.012, r), (e - 0.012, q), (e, q * 0.86), (e, 0.0001)], 28, 0.004), a, turn), 0.3, ring=True)


def clerk_cream(material):
    part = Big("Cream", material)
    head = [(1.535, 0.001, 0.001), (1.535, 0.105, 0.125), (1.565, 0.140, 0.160), (1.68, 0.150, 0.170), (1.82, 0.150, 0.168), (1.865, 0.125, 0.145), (1.865, 0.001, 0.001)]
    part.grid(moved(loft([(x, y, z, 0, 4.2) for x, y, z in head], 64, 0.008), (0, 0, 0), UP), 0.2, ring=True)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.040), (0.004, 0.040), (0.004, 0.0001)], 28, 0.001), (-0.080, -0.2165, 1.225), LOOK), ring=True)  # the gauge's face
    return part.build()


def clerk_iron(material):
    part = Big("Iron", material)
    part.grid(standing([(0.755, 0.0001), (0.755, 0.150), (0.775, 0.170), (0.835, 0.170), (0.855, 0.150), (0.855, 0.0001)], (0, 0, 0), 40, 0.005), ring=True)
    part.solid(plate(box(-0.165, 0.165, -0.105, 0.105, 0.025), 0.030, 0.007), (0, -0.196, 1.215), FRONT)  # the panel on the chest
    for s in (-1, 1):
        shoulder, elbow, hand = (np.array(p) for p in ARMS[s])
        ball(part, shoulder, 0.092, 0.2)
        ball(part, elbow, 0.062, 0.3)
        ball(part, hand, 0.044, 0.5)
        part.grid(moved(lathe([(0, 0.0001), (0, 0.070), (0.030, 0.070), (0.040, 0.050), (0.040, 0.0001)], 28, 0.004), (s * 0.160, 0.0, 1.71), (0, 0, 0 if s > 0 else 180)), ring=True)  # ears
        part.solid(block((0.092, 0.022, 0.034), 0.006), (s * 0.074, -0.172, 1.773), (0, s * 3, 0))  # eyelids
    # a moustache of iron wire
    for s in (-1, 1):
        line = smooth_path([(0.004 * s, -0.176, 1.652), (0.050 * s, -0.190, 1.640), (0.105 * s, -0.184, 1.630), (0.150 * s, -0.172, 1.650), (0.160 * s, -0.166, 1.686), (0.142 * s, -0.166, 1.700)], 30, 6)
        thick = np.interp(np.linspace(0, 1, 30), [0, 0.12, 0.45, 0.85, 1], [0.012, 0.022, 0.020, 0.008, 0.002])
        part.grid(sweep(line, np.array([squared(r, r * 1.05, 2.0, 12) for r in thick]), (0, 1, 0)), 0.5, ring=True)
    return part.build()


def clerk_steel(material):
    part = Big("Steel", material)
    part.grid(standing([(0.28, 0.0001), (0.28, 0.050), (0.66, 0.050), (0.66, 0.0001)], (0, 0, 0), 28, 0.003), 0.3, ring=True)
    part.grid(standing([(1.43, 0.050), (1.55, 0.050)], (0, 0, 0), 28), 0.3, ring=True)
    for s in (-1, 1):
        shoulder, elbow, hand = (np.array(p) for p in ARMS[s])
        spoke(part, shoulder, elbow, 0.034)
        spoke(part, elbow + (hand - elbow) * 0.05, hand, 0.030)  # off the other's end, or the two would grow together
    part.grid(moved(lathe([(0, 0.036), (0, 0.048), (0.014, 0.048), (0.014, 0.040), (0.004, 0.036), (0, 0.036)], 32, 0.002), (-0.080, -0.211, 1.225), LOOK), 0.4, ring=True)
    for n, x in enumerate((0.020, 0.070, 0.120)):  # switches
        spoke(part, (x, -0.210, 1.180), (x, -0.236, 1.180 + (0.012 if n != 1 else -0.012)), 0.005)
    for x in (-0.145, 0.145):
        for z in (-0.085, 0.085):
            screwed(part, 0.009, (x, -0.211, 1.215 + z), LOOK)
    for n in range(5):  # the mouth
        board_of(part, 0.008, 0.012, 0.040, -0.044 + n * 0.022, -0.150, 1.592, 0.002)
    spoke(part, (0.185, 0, 1.72), (0.215, 0.02, 1.985), 0.0055)  # the aerial on its ear
    ball(part, (0.215, 0.02, 1.985), 0.017)
    # the wrench in its hand
    x, y, z = ARMS[1][2]
    long, r, t = 0.44, 0.045, 0.016
    turn, foot = (90, -14, 0), moved(np.array([0, 0, -0.13]), (x, y - 0.035, z), (0, -14, 0))
    part.solid(plate(box(-0.017, 0.017, 0, long), t, 0.004), foot, turn, 0.4)
    a = np.radians(np.linspace(118, 422, 24))
    head = plate([(r * math.cos(c), long + r * math.sin(c)) for c in a] + [(r * 0.46, long + r * 0.1), (-r * 0.46, long + r * 0.1)], t * 1.35, 0.003)
    part.solid(head, foot, turn, 0.4)
    part.solid(plate([(r * 0.9 * math.cos(c), r * 0.9 * math.sin(c)) for c in np.linspace(0, 2 * math.pi, 24, endpoint=False)], t * 1.35, 0.003), foot, turn, 0.4)
    part.solid(block((0.080, 0.020, 0.012), 0.003), moved(np.array([0, 0.135, 0.012]), BOARD_AT, BOARD_TURN), BOARD_TURN, 0.4)
    return part.build()


BOARD_AT, BOARD_TURN = (-0.215, -0.475, 1.130), (-32, 12, 0)  # the clipboard in its other hand


def clerk_dark(material):
    part = Big("Dark", material)
    bellows = [(0.60, 0.056)] + [(0.61 + 0.0135 * n, 0.112 if n % 2 else 0.086) for n in range(11)] + [(0.765, 0.080)]
    part.grid(standing(bellows, (0, 0, 0), 32, 0.004), ring=True)
    for z in (1.465, 1.490, 1.515):
        part.grid(standing([(z - 0.010, 0.050), (z - 0.006, 0.066), (z + 0.006, 0.066), (z + 0.010, 0.050)], (0, 0, 0), 28, 0.002), ring=True)
    part.solid(plate(box(-0.150, 0.150, -0.056, 0.056, 0.030), 0.026, 0.008, 3), (0, -0.150, 1.742), FRONT)  # the visor
    part.solid(plate(box(-0.062, 0.062, -0.024, 0.024, 0.012), 0.012, 0.003), (0, -0.142, 1.592), FRONT)
    # a bowler hat
    hat = [(0.0, 0.0001), (0.0, 0.235), (0.010, 0.252), (0.024, 0.256), (0.026, 0.248), (0.014, 0.225), (0.014, 0.166), (0.080, 0.166), (0.130, 0.148), (0.160, 0.108), (0.174, 0.050), (0.177, 0.0001)]
    part.grid(moved(moved(lathe(hat, 48, 0.006), (0, 0, 0), UP), *HAT), 0.2, ring=True)
    spoke(part, (-0.080, -0.2175, 1.225), (-0.062, -0.2175, 1.250), 0.0022)
    for s in (-1, 1):  # fingers
        hand = np.array(ARMS[s][2])
        to = np.array(BOARD_AT) if s < 0 else hand + (0, -0.06, 0)
        for n in (-1, 0, 1):
            side = np.array([0, 0, n * 0.026]) if s > 0 else np.array([0, n * 0.026, 0])
            tip = hand + side + (to - hand) / np.linalg.norm(to - hand) * 0.075
            spoke(part, hand + side, tip, 0.011)
    return part.build()


def clerk_red(material):
    part = Big("Red", material)
    for s in (-1, 1):  # a bow tie
        part.solid(plate([(0.010 * s, -0.018), (0.090 * s, -0.048), (0.098 * s, 0.0), (0.090 * s, 0.048), (0.010 * s, 0.018)], 0.034, 0.010, 3), (0, -0.176, 1.400), FRONT)
    ball(part, (0, -0.184, 1.400), 0.024, 0.2)
    return part.build()


def clerk_wood(material):
    part = Big("Wood", material)
    part.solid(block((0.235, 0.320, 0.010), 0.003), BOARD_AT, BOARD_TURN, 0.3)
    return part.build()


def clerk_paper(material):
    part = Big("Paper", material)
    part.solid(block((0.205, 0.275, 0.003), 0), moved(np.array([0, -0.012, 0.0072]), BOARD_AT, BOARD_TURN), BOARD_TURN)
    return part.build()


def clerk_eyes(material):
    part = Big("Eyes", material)
    for s in (-1, 1):
        part.solid(plate(box(-0.036, 0.036, -0.032, 0.030, 0.014), 0.010, 0.003), (s * 0.074, -0.164, 1.738), FRONT)
    return part.build()


# ---------------------------------------------------------------- the grille and its lock
def grille_steel(material):
    part = Big("Grille", material)
    wide, rows = 2.68, 2
    high = SECTION / rows
    for n in range(rows):
        z = (n + 0.5) * high
        part.grid(moved(lathe([(-wide / 2, 0.0001), (-wide / 2, 0.0075), (wide / 2, 0.0075), (wide / 2, 0.0001)], 8, 0.001, light=True), (0, 0, z)), 0.4, ring=True)
        for k in range(15 - n % 2):  # each link holds on to the next rod up
            part.solid(block((0.024, 0.0190, high + 0.022), 0.003, 1), (-wide / 2 + 0.07 + (k + 0.5 * (n % 2)) * 0.1814, 0, z + high / 2), wear=0.4)
    return part.build()


def lock_orange(material):
    part = Big("Orange", material)
    part.solid(plate(rounded([(-0.135, 0, 0.045), (0.135, 0, 0.045), (0.135, 0.215, 0.030), (-0.135, 0.215, 0.030)]), 0.085, 0.014, 3), (0, -0.085, 0.020), FRONT, 0.3)
    return part.build()


def lock_steel(material):
    part = Big("Steel", material)
    a = np.linspace(0, math.pi, 17)
    bow = [(0.078, 0.20)] + [(0.078 * math.cos(t), 0.300 + 0.078 * math.sin(t)) for t in a] + [(-0.078, 0.20)]
    part.grid(sweep(np.array([(x, -0.085, z) for x, z in bow]), squared(0.017, 0.017, 2.0, 16), (0, 1, 0)), 0.5, ring=True)
    part.solid(block((0.070, 0.150, 0.016), 0.004), (0, -0.030, 0.315), wear=0.4)  # the hasp it goes through
    part.solid(plate(box(-0.055, 0.055, -0.075, 0.075, 0.012), 0.012, 0.003), (0, -0.006, 0.315), FRONT)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.036), (0.006, 0.036), (0.006, 0.0001)], 28, 0.002), (0, -0.1275, 0.130), LOOK), 0.4, ring=True)
    for x in (-0.110, 0.110):
        for z in (0.045, 0.210):
            screwed(part, 0.008, (x, -0.1275, z), LOOK)
    return part.build()


def lock_dark(material):
    part = Big("Dark", material)
    hole = [(0.011 * math.cos(t), 0.008 + 0.011 * math.sin(t)) for t in np.radians(np.linspace(-50, 230, 14))] + [(-0.009, -0.024), (0.009, -0.024)]
    part.solid(plate(hole, 0.004, 0), (0, -0.1345, 0.130), FRONT)
    return part.build()


# ---------------------------------------------------------------- all of it
ORANGE, TEAL = (0.78, 0.200, 0.020), (0.040, 0.095, 0.130)
PAINTS = {
    "orange": lambda: painted("Orange coat", ORANGE), "teal": lambda: painted("Teal coat", TEAL, gloss=0.42), "red": lambda: painted("Red coat", (0.40, 0.030, 0.018)),
    "cream": lambda: painted("Cream coat", (0.52, 0.42, 0.28)), "black": lambda: painted("Black coat", (0.016, 0.013, 0.016), gloss=0.5, soil=0.12, chipped=0.6),
    "warning": lambda: painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=2.0), "iron": lambda: metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True),
    "steel": lambda: metal("Steel", (0.42, 0.41, 0.395), (0.24, 0.46)), "dark": lambda: rubber("Rubber"), "wood": lambda: timber("Oak", False), "paper": lambda: rubber("Paper", 0.33, 0.06)}
WARM, STATUS, EYES = ("M_SellerLight", (1.0, 0.78, 0.48), 6.0), ("M_SellerStatus", (1.0, 0.10, 0.05), 6.0), ("M_ClerkLight", (1.0, 0.72, 0.25), 6.0)
MODELS = {  # what each model is made of, what shines on it, and how wide its picture is
    "Clerk": (((clerk_orange, "orange"), (clerk_cream, "cream"), (clerk_iron, "iron"), (clerk_steel, "steel"), (clerk_dark, "dark"), (clerk_red, "red"), (clerk_wood, "wood"), (clerk_paper, "paper")), ((clerk_eyes, EYES),), 2048),
    "Grille": (((grille_steel, "steel"),), (), 1024),
    "Padlock": (((lock_orange, "orange"), (lock_steel, "steel"), (lock_dark, "dark")), (), 1024),
    "SellerFront": (((front_iron, "iron"), (front_orange, "orange"), (front_red, "red"), (front_teal, "teal"), (front_warning, "warning"), (front_black, "black"), (front_wood, "wood"), (front_steel, "steel"), (front_dark, "dark"), (front_paper, "paper")), ((front_lights, WARM), (front_status, STATUS)), 4096),
    "Seller": (((shell_coat, "teal"), (shell_iron, "iron"), (shell_dark, "dark"), (shell_orange, "orange"), (shell_steel, "steel"), (shell_wood, "wood")), (), 4096)}
VIEWS = (("front", (0, -6.6, 1.75), (0, 0, 2.05), 32), ("far", (-4.4, -5.6, 1.9), (0, 0, 1.75), 32), ("right", (5.6, -4.2, 2.3), (0.4, 0, 1.6), 32), ("back", (4.6, 5.0, 3.6), (0, 0, 1.7), 32),
    ("counter", (-1.35, -3.0, 1.75), (-1.45, 0, 1.60), 30), ("clerk", (-1.45, -1.75, 1.85), (-1.62, -0.2, 1.72), 34), ("desk", (-1.75, -2.35, 1.80), (-1.75, -1.1, 1.10), 32), ("show", (1.2, -3.2, 1.75), (1.2, 0, 1.55), 30),
    ("roof", (-3.4, -4.4, 4.6), (0, -0.2, 3.2), 34), ("lock", (0.9, -1.95, 1.2), (1.18, -1.06, 0.90), 36), ("hand", (-2.35, -1.15, 1.62), (-1.95, -0.62, 1.40), 40))


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    light_up()


def built(name, paints):
    body, shining, _ = MODELS[name]
    for _, key in body:
        paints.setdefault(key, PAINTS[key]())
    return [make(paints[key].m) for make, key in body], [make(glowing(*light)) for make, light in shining]


def place(objects, at):
    for o in objects:
        o.location = [c * Big.small for c in at]


LAMP = ((1.0, 0.80, 0.52), 60, (-1.4, -0.7, 2.6))
if arguments()[1] == "look":
    fresh()
    paints, parts, plain = {}, [], []
    for name in MODELS:
        body, shining = built(name, paints)
        parts, plain = parts + body, plain + shining
        if name == "Clerk":
            place(body + shining, (-1.65, -0.20, FLOOR))
        elif name == "Padlock":
            place(body, (SHOW, GUIDE, SILL))
        elif name == "Grille":
            place(body, (SHOW, GUIDE, SILL))
            for n in range(1, 7):
                more = body[0].copy()
                bpy.context.collection.objects.link(more)
                place([more], (SHOW, GUIDE, SILL + n * SECTION))
    machine("Seller", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("ONLY", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(name, paints)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
