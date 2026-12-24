"""Models the workshop tablet that the crew buys its upgrades on: a tough screen on a stand.

blender -b --factory-startup -P make_tablet.py -- <out dir> [look | bake]

Metres. Whoever reads it is on its -Y side, X is to their right and Z is up; it stands on the origin. The game lays its own
picture over the screen: 0.48 by 0.30, round (0, 0, 0.235), leaning back 30 degrees. AKraterTablet has the same numbers.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

Big.small = 1
LEAN = (60, 0, 0)  # turns what lies flat up to the reader
MIDDLE = np.array((0, 0, 0.235))


def on(part, shape, place, turn=(0, 0, 0), wear=0.0):
    """Puts a solid on the panel: X to the right, Y up the screen, Z out of it."""
    part.solid((moved(shape[0], place, turn), shape[1]), MIDDLE, LEAN, wear)


def ring_on(part, points, place, turn=(0, 0, 0), wear=0.3):
    part.grid(moved(moved(points, place, turn), MIDDLE, LEAN), wear, ring=True)


OUT = (0, -90, 0)  # turns a round piece to look out of the screen


def coat(material):
    part = Big("Coat", material)
    on(part, plate(box(-0.280, 0.280, -0.190, 0.190, 0.035), 0.038, 0.007, 3), (0, 0, -0.008))
    return part.build()


def dark(material):
    part = Big("Dark", material)
    on(part, plate(box(-0.258, 0.258, -0.168, 0.168, 0.014), 0.012, 0.002), (0, 0, 0.0095))  # the glass lies on this
    for x in (-1, 1):
        for y in (-1, 1):  # bumpers
            corner = [(0.292, 0.202), (0.292, 0.120), (0.276, 0.106), (0.262, 0.112), (0.262, 0.160), (0.250, 0.172), (0.196, 0.172), (0.190, 0.186), (0.204, 0.202)]
            outline = [(x * a, y * b) for a, b in corner]
            on(part, plate(outline if x * y < 0 else outline[::-1], 0.056, 0.007, 3), (0, 0, -0.006))
    for n in range(3):  # keys under the screen
        on(part, plate(box(-0.019, 0.019, -0.0055, 0.0055, 0.005), 0.008, 0.002), (0.090 + n * 0.048, -0.1665, 0.0195))
    back = MIDDLE + np.array((0, 0.045, -0.030))
    part.grid(pipe([back + (0.12, 0, 0.03), back + (0.13, 0.05, 0.02), back + (0.13, 0.10, -0.08), (0.12, 0.150, 0.060), (0.085, 0.130, 0.032), (0.05, 0.128, 0.030)], 0.0055, 60, 12, 10), ring=True)
    return part.build()


def iron(material):
    part = Big("Iron", material)
    # the frame round the screen
    for y in (-0.166, 0.166):
        on(part, block((0.520, 0.030, 0.010), 0.0025), (0, y, 0.0150))
    for x in (-0.250, 0.250):
        on(part, block((0.019, 0.306, 0.0092), 0.0025), (x, 0, 0.0150))
    # the foot, the arms up to the panel and the box the cable goes into
    part.solid(plate(box(-0.150, 0.150, -0.075, 0.165, 0.022), 0.014, 0.003), (0, 0, 0.007))
    for x in (-0.055, 0.055):
        part.solid(plate([(-0.030, 0), (0.075, 0), (0.078, 0.060), (0.062, 0.215), (0.036, 0.232), (0.020, 0.215), (0.030, 0.090)], 0.012, 0.002), (x, 0.035, 0.012), (90, 0, 90))
    on(part, block((0.170, 0.120, 0.012), 0.003), (0, 0, -0.032))
    part.solid(block((0.070, 0.045, 0.034), 0.005), (0.020, 0.128, 0.030))
    return part.build()


def steel(material):
    part = Big("Steel", material)
    # the bolt it leans on, with its knobs, and a handle at each side
    axle = (0, 0.077, 0.225)
    part.grid(moved(lathe([(-0.092, 0.0001), (-0.092, 0.017), (-0.070, 0.017), (-0.068, 0.009), (0.068, 0.009), (0.070, 0.017), (0.092, 0.017), (0.092, 0.0001)], 24, 0.002), axle), 0.4, ring=True)
    for x in (-1, 1):
        bar = [(x * 0.276, -0.085, -0.004), (x * 0.300, -0.085, -0.004), (x * 0.317, -0.068, -0.004), (x * 0.317, 0, -0.004), (x * 0.317, 0.068, -0.004), (x * 0.300, 0.085, -0.004), (x * 0.276, 0.085, -0.004)]
        part.grid(moved(sweep(smooth_path(bar, 40, 6), squared(0.0065, 0.0065, 2.0, 14), (0, 0, 1)), MIDDLE, LEAN), 0.4, ring=True)
    for x in (-0.236, 0, 0.236):
        ring_on(part, big_screw(0.0062), (x, 0.166, 0.0200), OUT)
    for x in (-0.236, 0.236):
        ring_on(part, big_screw(0.0062), (x, -0.166, 0.0200), OUT)
    for x in (-0.128, 0.128):
        for y in (-0.052, 0.142):
            screwed(part, 0.0080, (x, y, 0.014), UP)
    return part.build()


def warning(material):
    part = Big("Warning", material)
    on(part, plate(box(-0.205, 0.040, -0.0075, 0.0075, 0.003), 0.004, 0.001), (0, -0.166, 0.0210))
    return part.build()


bpy.ops.wm.read_factory_settings(use_empty=True)
light_up()
ORANGE = (0.78, 0.200, 0.020)
paints = {"coat": painted("Orange coat", ORANGE), "dark": rubber("Rubber"), "iron": metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True), "steel": metal("Steel", (0.42, 0.41, 0.395), (0.24, 0.46)),
    "warning": painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=1.0)}
parts = [make(paints[key].m) for make, key in ((coat, "coat"), (dark, "dark"), (iron, "iron"), (steel, "steel"), (warning, "warning"))]
lights = Big("Lights", glowing("M_TabletLight", (0.35, 1.0, 0.9), 4.0))
lights.grid(moved(moved(lathe([(0, 0.0001), (0, 0.0045), (0.003, 0.0035), (0.0035, 0.0001)], 16, 0.0005), (0.115, 0.166, 0.0198), OUT), MIDDLE, LEAN), ring=True)
machine("Tablet", parts, [lights.build()], paints.values(), (
    ("front", (0, -0.90, 0.75), (0, 0, 0.21), 50), ("side", (0.85, -0.55, 0.50), (0, 0.03, 0.19), 50),
    ("back", (-0.70, 0.85, 0.55), (0, 0.03, 0.18), 50), ("close", (0.35, -0.42, 0.30), (0.17, -0.03, 0.16), 50)), ((1.0, 0.80, 0.52), 8, (0.2, -0.5, 1.2)), 2048)
