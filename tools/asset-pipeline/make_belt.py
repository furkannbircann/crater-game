"""Models the belt that carries the hoists' loads to the furnace, in Blender.

blender -b --factory-startup -P tools/asset-pipeline/make_belt.py -- <folder> look|bake

Metres. Every piece runs along X towards the furnace: a metre of it, its legs, the corner, the climb with the motor at the furnace,
and the end behind the last hoist. The rubber itself is drawn by the game, which moves it: see KraterBelt.cpp for the line it follows.
It has to pass under the hopper of the hoist in make_hoist.py: over the skids at 0.30, under the gate at 0.485, between the legs.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

LOW, HIGH = 0.312, 0.440  # the frame's underside and top
BEAM, SKIRT = 0.385, 0.352  # how far the side beams and the plates that keep the soil in are from the middle
BELT, HALF = 0.375, 0.325  # the height of the rubber and half its width
MIDDLE = (LOW + HIGH) / 2
CLIMB, RISE = 2.40, 0.27  # how long the climb is and how far up it goes
END = 1.20  # where the last roller is, behind the last hoist's hopper


def climb(x):
    """How much higher the belt is this far along the climb. The game follows the same curve."""
    return RISE * step(0.2, 2.1, x)


def beam(side):
    """The outline of a side beam, open to the outside, with broken edges, as Y and Z from its middle."""
    b, w, f, t = (HIGH - LOW) / 2, 0.018, 0.034, 0.009
    corners = [(-w, -b), (f, -b), (f, -b + t), (-w + t, -b + t), (-w + t, b - t), (f, b - t), (f, b), (-w, b)]
    out = []
    for k, c in enumerate(corners):
        c, a, d = np.array(c), np.array(corners[k - 1]), np.array(corners[(k + 1) % len(corners)])
        out += [c + (a - c) / np.linalg.norm(a - c) * 0.002, c + (d - c) / np.linalg.norm(d - c) * 0.002]
    out = np.array(out) * (side, 1)
    return out if side > 0 else out[::-1]


def strip(wide, tall):
    b = min(wide, tall) * 0.2
    return np.array([(-wide + b, -tall), (wide - b, -tall), (wide, -tall + b), (wide, tall - b), (wide - b, tall), (-wide + b, tall), (-wide, tall - b), (-wide, -tall + b)])


def run(part, line, outline, wear=0.2, shut=False):
    """Draws an outline along a line that lies flat or climbs, and can shut its last end."""
    line = np.array(line, float)
    part.grid(sweep(line, outline, (0, 0, 1)), wear, ring=True)
    if shut:
        points, faces = plate(outline, 0.002, 0)
        part.solid((moved(points, (0, 0, 0), (90, 0, 90)), faces), line[-1], wear=wear)


def bolt(part, radius, place, turn=(0, 0, 0), wear=0.4):
    """A hexagon head that looks along X, with as few points as it can have."""
    part.grid(moved(lathe([(0, radius), (radius * 0.75, radius), (radius * 0.75, 0.0001)], 6, 0.1 * radius, light=True), place, turn), wear, ring=True)


def bolts(part, xs, side, z, radius=0.011, y=None):
    for x in xs:
        bolt(part, radius, (x, side * (BEAM - 0.009 if y is None else y), z), (0, 0, 90 * side))


def roller(part, x, z, radius, half, sides=16, wear=0.6):
    part.grid(moved(lathe([(-half, 0.0001), (-half, radius), (half, radius), (half, 0.0001)], sides, 0.004, light=True), (x, 0, z), (0, 0, 90)), wear, ring=True)


def post(part, x, y, low, high, size=0.06):
    part.solid(block((size, size, high - low), 0.007), (x, y, (low + high) / 2), wear=0.2)


def foot(part, x, y, high):
    """The plates under and over a post."""
    part.solid(block((0.17, 0.15, 0.018), 0.004), (x, y, 0.009))
    part.solid(block((0.12, 0.10, 0.014), 0.003), (x, y, high - 0.007))


def crossed(part, x, y0, z0, y1, z1):
    for a, b, off in (((y0, z0), (y1, z1), 0.012), ((y0, z1), (y1, z0), -0.012)):
        bar(part, (x + off, *a), (x + off, *b), 0.008, 0.038)


def bar(part, start, to, wide, tall, bevel=0.002, wear=0.2):
    a, b = np.array(start, float), np.array(to, float)
    d = b - a
    long = np.linalg.norm(d)
    part.solid(block((long, wide, tall), bevel, 1), (a + b) / 2, (0, -math.degrees(math.asin(d[2] / long)), math.degrees(math.atan2(d[1], d[0]))), wear)


# ---------------------------------------------------------------- a metre of it
def splice(part, x):
    """This piece's half of the plates that hold two pieces together. Every piece brings its own, so that they fit whichever way round they lie."""
    for side in (-1, 1):
        part.solid(block((0.094, 0.010, 0.082), 0.002, 1), (x, side * (BEAM - 0.004), MIDDLE))


def spliced(part, x):
    for side in (-1, 1):
        for z in (MIDDLE - 0.022, MIDDLE + 0.022):
            bolts(part, (x - 0.019, x + 0.018), side, z, y=BEAM + 0.001)


def run_orange(material):
    part = Big("Orange", material)
    for side in (-1, 1):
        run(part, [(x, side * BEAM, MIDDLE) for x in (0, 0.5, 1)], beam(side))
        run(part, [(x, side * SKIRT, 0.428) for x in (0, 0.5, 1)], strip(0.004, 0.046), 0.7)
    return part.build()


def run_iron(material):
    part = Big("Iron", material)
    run(part, [(x, 0, LOW + 0.006) for x in (0, 0.5, 1)], strip(BEAM - 0.02, 0.004))
    splice(part, 0.047)
    splice(part, 0.953)
    for side in (-1, 1):
        for x in (0.25, 0.75):  # what the rollers turn in, and what holds the side plates
            part.solid(block((0.085, 0.020, 0.074), 0.004, 1), (x, side * (BEAM - 0.002), MIDDLE))
            part.solid(block((0.050, 0.055, 0.008), 0.002, 1), (x, side * (BEAM - 0.004), HIGH + 0.004))
            part.solid(block((0.050, 0.008, 0.036), 0.002, 1), (x, side * (SKIRT + 0.008), HIGH + 0.016))
    return part.build()


def run_steel(material):
    part = Big("Steel", material)
    for x in (0.25, 0.75):
        roller(part, x, BELT - 0.036, 0.030, BEAM - 0.024)
        for side in (-1, 1):
            bolt(part, 0.017, (x, side * (BEAM + 0.008), MIDDLE), (0, 0, 90 * side), 0.7)
            bolt(part, 0.009, (x, side * (BEAM + 0.012), HIGH + 0.008), UP)
    spliced(part, 0.047)
    spliced(part, 0.953)
    return part.build()


# ---------------------------------------------------------------- its legs
def leg_orange(material):
    part = Big("Orange", material)
    for side in (-1, 1):
        post(part, 0, side * 0.345, 0.015, LOW - 0.010)
    return part.build()


def leg_iron(material):
    part = Big("Iron", material)
    for side in (-1, 1):
        foot(part, 0, side * 0.345, LOW)
    crossed(part, 0, -0.31, 0.055, 0.31, LOW - 0.055)
    return part.build()


def leg_steel(material):
    part = Big("Steel", material)
    for side in (-1, 1):
        for x in (-0.062, 0.062):
            bolt(part, 0.012, (x, side * 0.345, 0.018), UP)
        bolt(part, 0.012, (0.018, side * 0.27, 0.075), (0, 0, 0))
    bolt(part, 0.014, (0.018, 0, (0.055 + LOW - 0.055) / 2))
    return part.build()


# ---------------------------------------------------------------- the corner: from the origin round to (1, 1)
def bend(r, z, n=25, start=0.0, end=90.0):
    a = np.radians(np.linspace(start, end, n))
    return np.stack([r * np.sin(a), 1 - r * np.cos(a), np.full(n, z)], -1)


def on_bend(a, off=0.0):
    a = math.radians(a)
    return np.array([(1 - off) * math.sin(a), 1 - (1 - off) * math.cos(a)])


def turn_orange(material):
    part = Big("Orange", material)
    for side in (-1, 1):
        run(part, bend(1 - side * BEAM, MIDDLE), beam(side))
        run(part, bend(1 - side * SKIRT, 0.428), strip(0.004, 0.046), 0.7)
        x, y = on_bend(45, side * 0.345)
        part.solid(block((0.06, 0.06, LOW - 0.025), 0.007), (x, y, (0.015 + LOW - 0.010) / 2), (0, 0, 45), 0.2)
    return part.build()


def turn_iron(material):
    part = Big("Iron", material)
    run(part, bend(1, LOW + 0.006), strip(BEAM - 0.02, 0.004))
    for side in (-1, 1):
        for a in (3.4, 86.6):  # on the outer beam they are longer than on the inner one
            r = 1 - side * (BEAM - 0.004)
            part.solid(block((0.112 * r, 0.010, 0.082), 0.002, 1), (*on_bend(a, side * (BEAM - 0.004)), MIDDLE), (0, 0, a))
        for a in (22.5, 67.5):
            for size, off, z in (((0.085, 0.020, 0.074), BEAM - 0.002, MIDDLE), ((0.050, 0.055, 0.008), BEAM - 0.004, HIGH + 0.004), ((0.050, 0.008, 0.036), SKIRT + 0.008, HIGH + 0.016)):
                part.solid(block(size, 0.003, 1), (*on_bend(a, side * off), z), (0, 0, a))
        x, y = on_bend(45, side * 0.345)
        for size, z in (((0.17, 0.15, 0.018), 0.009), ((0.12, 0.10, 0.014), LOW - 0.007)):
            part.solid(block(size, 0.003), (x, y, z), (0, 0, 45))
    a, b = on_bend(45, -0.31), on_bend(45, 0.31)
    bar(part, (*a, 0.055), (*b, LOW - 0.055), 0.008, 0.038)
    bar(part, (*a, LOW - 0.055), (*b, 0.055), 0.008, 0.038)
    return part.build()


def turn_steel(material):
    part = Big("Steel", material)
    for a in (22.5, 67.5):
        m = lathe([(-BEAM + 0.024, 0.0001), (-BEAM + 0.024, 0.030), (BEAM - 0.024, 0.030), (BEAM - 0.024, 0.0001)], 16, 0.004, light=True)
        part.grid(moved(m, (*on_bend(a), BELT - 0.036), (0, 0, 90 + a)), 0.6, ring=True)
        for side in (-1, 1):
            bolt(part, 0.017, (*on_bend(a, side * (BEAM + 0.008)), MIDDLE), (0, 0, a + 90 * side), 0.7)
            bolt(part, 0.009, (*on_bend(a, side * (BEAM + 0.012)), HIGH + 0.008), UP)
    for side in (-1, 1):
        for z in (MIDDLE - 0.022, MIDDLE + 0.022):
            for a in (2.3, 4.7, 85.3, 87.7):
                bolt(part, 0.011, (*on_bend(a, side * (BEAM + 0.001)), z), (0, 0, a + 90 * side))
        x, y = on_bend(45, side * 0.345)
        for d in (-0.062, 0.062):
            bolt(part, 0.012, (x + d * 0.707, y + d * 0.707, 0.018), UP)
    return part.build()


# ---------------------------------------------------------------- the climb to the furnace
LAST = 2.34  # where the frame ends, inside the furnace's own
DRIVE = (1.93, -0.64, 0.50)


def slope(y, z, n=33, start=0.0, end=LAST):
    x = np.linspace(start, end, n)
    return np.stack([x, np.full(n, y), z + climb(x)], -1)


def climb_orange(material):
    part = Big("Orange", material)
    for side in (-1, 1):
        run(part, slope(side * BEAM, MIDDLE), beam(side), shut=True)
        run(part, slope(side * SKIRT, 0.428), strip(0.004, 0.046), 0.7)
        for x in (0.85, 1.72):
            post(part, x, side * 0.345, 0.015, LOW + climb(x) - 0.006)
    # the motor stands on a bracket of its own
    post(part, DRIVE[0] - 0.18, DRIVE[1], 0.015, DRIVE[2] - 0.16)
    post(part, 0.55, -0.62, 0.015, 1.02, 0.05)
    return part.build()


def climb_iron(material):
    part = Big("Iron", material)
    run(part, slope(0, LOW + 0.006), strip(BEAM - 0.02, 0.004))
    splice(part, 0.047)
    for side in (-1, 1):
        for x in (0.85, 1.72):
            foot(part, x, side * 0.345, LOW + climb(x) + 0.004)
        bar(part, (0.85, side * 0.345, 0.10), (1.72, side * 0.345, LOW + climb(1.72) - 0.10), 0.010, 0.045)
        bar(part, (0.85, side * 0.345, 0.075), (1.72, side * 0.345, 0.075), 0.010, 0.045)
        for x in (0.25, 0.65, 1.05, 1.45, 2.15):
            up, tilt = climb(x), -math.degrees(math.atan((climb(x + 0.01) - climb(x - 0.01)) / 0.02))
            part.solid(block((0.085, 0.020, 0.074), 0.004, 1), (x, side * (BEAM - 0.002), MIDDLE + up), (0, tilt, 0))
            part.solid(block((0.050, 0.055, 0.008), 0.002, 1), (x, side * (BEAM - 0.004), HIGH + 0.004 + up), (0, tilt, 0))
            part.solid(block((0.050, 0.008, 0.036), 0.002, 1), (x, side * (SKIRT + 0.008), HIGH + 0.016 + up), (0, tilt, 0))
    for x in (0.85, 1.72):
        crossed(part, x, -0.31, 0.055, 0.31, LOW + climb(x) - 0.055)
    x, y, z = DRIVE
    part.solid(block((0.62, 0.24, 0.016), 0.004), (x - 0.17, y, z - 0.150))
    part.solid(block((0.17, 0.17, 0.018), 0.004), (x - 0.18, y, 0.009))
    for side in (-1, 1):  # the bracket's arms to the frame
        bar(part, (x - 0.17 + side * 0.24, y, z - 0.170), (x - 0.17 + side * 0.24, -0.36, z - 0.170), 0.05, 0.026)
    part.solid(block((0.15, 0.15, 0.018), 0.004), (0.55, -0.62, 0.009))
    return part.build()


def climb_steel(material):
    part = Big("Steel", material)
    for side in (-1, 1):
        for x in (0.25, 0.65, 1.05, 1.45, 2.15):
            bolt(part, 0.017, (x, side * (BEAM + 0.008), MIDDLE + climb(x)), (0, 0, 90 * side), 0.7)
            bolt(part, 0.009, (x, side * (BEAM + 0.012), HIGH + 0.008 + climb(x)), UP)
        for x in (0.85, 1.72):
            for d in (-0.062, 0.062):
                bolt(part, 0.012, (x + d, side * 0.345, 0.018), UP)
    spliced(part, 0.047)
    x, y, z = DRIVE
    spoke(part, (x, y + 0.10, z), (x, -0.36, z), 0.026, 0.8)
    part.grid(moved(lathe([(-0.02, 0.0001), (-0.02, 0.062), (0.02, 0.062), (0.02, 0.0001)], 20, 0.004, light=True), (x, -0.424, z), (0, 0, 90)), 0.5, ring=True)
    for dx in (-0.42, -0.30, 0.09):
        for dy in (-0.09, 0.09):
            bolt(part, 0.013, (x + dx, y + dy, z - 0.142), UP)
    return part.build()


def climb_teal(material):
    part = Big("Teal", material)
    x, y, z = DRIVE
    part.solid(plate(box(-0.13, 0.13, -0.105, 0.105, 0.03), 0.27, 0.012, 2), (x, y, z - 0.005))  # the gears
    part.solid(plate(box(-0.10, 0.10, -0.085, 0.085, 0.02), 0.03, 0.006, 2), (x, y, z + 0.143))
    fins = []
    for k in range(13):
        a = -0.33 + k * 0.022
        fins += [(a, 0.088), (a, 0.108), (a + 0.008, 0.108), (a + 0.008, 0.088)]
    part.grid(moved(lathe([(-0.345, 0.0001), (-0.345, 0.088)] + fins + [(-0.045, 0.088), (-0.045, 0.118), (0.0, 0.118), (0.0, 0.0001)], 32, 0.002, light=True), (x - 0.12, y, z)), 0.2, ring=True)
    part.solid(block((0.12, 0.10, 0.07), 0.010), (x - 0.29, y, z + 0.125))
    return part.build()


def climb_dark(material):
    part = Big("Dark", material)
    x, y, z = DRIVE
    part.grid(moved(lathe([(-0.085, 0.0001), (-0.085, 0.060), (-0.075, 0.098), (0.0, 0.114), (0.012, 0.114), (0.012, 0.0001)], 28, 0.004), (x - 0.465, y, z)), 0.3, ring=True)
    part.grid(pipe([(x - 0.29, y - 0.05, z + 0.12), (x - 0.32, y - 0.14, z + 0.09), (x - 0.42, y - 0.16, 0.20), (x - 0.62, y - 0.10, 0.03), (0.95, -0.66, 0.02), (0.60, -0.66, 0.03), (0.57, -0.655, 0.12), (0.56, -0.655, 0.80)], 0.012, 60, 10), ring=True)
    return part.build()


def climb_cream(material):
    """The switch box."""
    part = Big("Cream", material)
    part.solid(plate(box(-0.11, 0.11, -0.15, 0.15, 0.02), 0.11, 0.010, 2), (0.55, -0.655, 1.03), FRONT)
    return part.build()


def climb_red(material):
    part = Big("Red", material)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.022), (0.020, 0.022), (0.022, 0.040), (0.038, 0.042), (0.050, 0.030), (0.054, 0.0001)], 24, 0.003), (0.55, -0.710, 0.965), LOOK), 0.4, ring=True)
    return part.build()


def climb_warning(material):
    """The guard over the shaft."""
    part = Big("Warning", material)
    x, y, z = DRIVE
    part.solid(plate(box(-0.085, 0.085, -0.10, 0.10, 0.02), 0.085, 0.006, 2), (x, -0.478, z + 0.01), FRONT)
    return part.build()


def climb_status(material):
    part = Big("Status", material)
    part.grid(moved(lathe([(0, 0.0001), (0, 0.026), (0.018, 0.026), (0.030, 0.018), (0.034, 0.0001)], 20, 0.002), (0.55, -0.710, 1.10), LOOK), ring=True)
    return part.build()


# ---------------------------------------------------------------- the end behind the last hoist
def end_orange(material):
    part = Big("Orange", material)
    for side in (-1, 1):
        run(part, [(x, side * BEAM, MIDDLE) for x in (0, 0.6, END + 0.09)], beam(side), shut=True)
        run(part, [(x, side * SKIRT, 0.428) for x in (0, 0.3, 0.60)], strip(0.004, 0.046), 0.7, shut=True)
        post(part, END - 0.02, side * 0.345, 0.015, LOW - 0.010)
    part.solid(block((0.010, 2 * SKIRT, 0.080), 0.002, 1), (0.60, 0, 0.434), wear=0.7)  # keeps the soil from running off the back
    return part.build()


def end_iron(material):
    part = Big("Iron", material)
    run(part, [(x, 0, LOW + 0.006) for x in (0, 0.5, 1.06)], strip(BEAM - 0.02, 0.004))
    splice(part, 0.047)
    for side in (-1, 1):
        for x in (0.25, 0.75):
            part.solid(block((0.085, 0.020, 0.074), 0.004, 1), (x, side * (BEAM - 0.002), MIDDLE))
        part.solid(block((0.15, 0.030, 0.088), 0.010), (END, side * (BEAM + 0.006), MIDDLE))  # the bearing slides in the beam
        foot(part, END - 0.02, side * 0.345, LOW)
    crossed(part, END - 0.02, -0.31, 0.055, 0.31, LOW - 0.055)
    return part.build()


def end_steel(material):
    part = Big("Steel", material)
    for x in (0.25, 0.75):
        roller(part, x, BELT - 0.036, 0.030, BEAM - 0.024)
        for side in (-1, 1):
            bolt(part, 0.017, (x, side * (BEAM + 0.008), MIDDLE), (0, 0, 90 * side), 0.7)
    roller(part, END, BELT - 0.058, 0.052, BEAM - 0.024, 28)
    spliced(part, 0.047)
    for side in (-1, 1):
        part.grid(moved(lathe([(0, 0.0001), (0, 0.030), (0.016, 0.030), (0.016, 0.0001)], 20, 0.003, light=True), (END, side * (BEAM + 0.020), MIDDLE), (0, 0, 90 * side)), 0.7, ring=True)
        spoke(part, (END + 0.07, side * (BEAM + 0.010), MIDDLE), (END + 0.21, side * (BEAM + 0.010), MIDDLE), 0.010, 0.8, 10)  # they pull the belt tight
        bolt(part, 0.020, (END + 0.118, side * (BEAM + 0.010), MIDDLE))
        for x in (-0.062, 0.062):
            bolt(part, 0.012, (END - 0.02 + x, side * 0.345, 0.018), UP)
    return part.build()


def end_warning(material):
    """The guard round the last roller."""
    part = Big("Warning", material)
    for side in (-1, 1):
        part.solid(plate([(-0.12, 0.0), (0.150, 0.0), (0.150, 0.045), (0.10, 0.095), (-0.12, 0.095)], 0.008, 0.002, 1), (END, side * (BEAM - 0.024), HIGH - 0.020), (90, 0, 0))
        part.solid(block((0.046, 0.030, 0.150), 0.004, 1), (END + 0.112, side * (BEAM + 0.010), MIDDLE))
    part.solid(block((0.010, 2 * BEAM - 0.05, 0.150), 0.003, 1), (END + 0.140, 0, MIDDLE + 0.030))
    return part.build()


# ---------------------------------------------------------------- all of it
ORANGE, TEAL = (0.78, 0.200, 0.020), (0.040, 0.095, 0.130)
PAINTS = {
    "orange": lambda: painted("Orange coat", ORANGE), "teal": lambda: painted("Teal coat", TEAL, gloss=0.42), "red": lambda: painted("Red coat", (0.40, 0.030, 0.018), chipped=0.5),
    "cream": lambda: painted("Cream coat", (0.52, 0.42, 0.28)), "warning": lambda: painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=1.4),
    "iron": lambda: metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True), "steel": lambda: metal("Steel", (0.42, 0.41, 0.395), (0.24, 0.46)), "dark": lambda: rubber("Rubber")}
STATUS = ("M_BeltStatus", (0.15, 1.0, 0.35), 5.0)
MODELS = {  # what each model is made of, what shines on it, and how wide its picture is
    "BeltRun": (((run_orange, "orange"), (run_iron, "iron"), (run_steel, "steel")), (), 1024),
    "BeltLeg": (((leg_orange, "orange"), (leg_iron, "iron"), (leg_steel, "steel")), (), 1024),
    "BeltTurn": (((turn_orange, "orange"), (turn_iron, "iron"), (turn_steel, "steel")), (), 2048),
    "BeltClimb": (((climb_orange, "orange"), (climb_iron, "iron"), (climb_steel, "steel"), (climb_teal, "teal"), (climb_dark, "dark"), (climb_cream, "cream"), (climb_red, "red"), (climb_warning, "warning")), ((climb_status, STATUS),), 2048),
    "BeltEnd": (((end_orange, "orange"), (end_iron, "iron"), (end_steel, "steel"), (end_warning, "warning")), (), 1024)}
VIEWS = (("whole", (0.6, -5.4, 2.2), (-0.4, 0, 0.3), 24), ("climb", (1.5, -3.3, 1.5), (2.7, -0.1, 0.45), 26), ("motor", (2.5, -2.3, 1.1), (2.95, -0.5, 0.45), 34), ("run", (0.35, -1.3, 0.95), (-0.35, 0, 0.36), 28),
    ("end", (-4.5, -1.7, 1.2), (-3.0, 0, 0.32), 32), ("turn", (-3.6, 4.0, 2.2), (-2.6, 2.6, 0.3), 28), ("under", (0.3, -1.5, 0.12), (-0.2, 0, 0.25), 28))
LAMP = ((1.0, 0.80, 0.52), 25, (0.5, -2.2, 3.0))


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    light_up()


def built(name, paints):
    body, shining, _ = MODELS[name]
    for _, key in body:
        paints.setdefault(key, PAINTS[key]())
    return [make(paints[key].m) for make, key in body], [make(glowing(*light)) for make, light in shining]


def rubber_line(material, line, name):
    """Stands in for what the game draws."""
    part = Big(name, material)
    run(part, line, strip(HALF, 0.004))
    return part.build()


if arguments()[1] == "look":
    fresh()
    paints, parts, plain = {}, [], []
    where = {"BeltRun": [((x, 0, 0), 0) for x in (-2, -1, 0, 1)], "BeltLeg": [((x, 0, 0), 0) for x in (-1, 1)], "BeltClimb": [((2, 0, 0), 0)], "BeltEnd": [((-2, 0, 0), 180)], "BeltTurn": [((-3.4, 2, 0), 0)]}
    for name in MODELS:
        body, shining = built(name, paints)
        for n, (at, turn) in enumerate(where[name]):
            for o in body + shining:
                here = o if n == 0 else o.copy()
                if n:
                    bpy.context.collection.objects.link(here)
                here.location, here.rotation_euler = [c * Big.small for c in at], (0, 0, math.radians(turn))
                (plain if o in shining else parts).append(here)
    dark = PAINTS["dark"]().m
    parts.append(rubber_line(dark, [(-2 - END, 0, BELT)] + [(x, 0, BELT + float(climb(max(0, x - 2)))) for x in np.linspace(-3, 4.45, 60)], "Line"))
    parts.append(rubber_line(dark, bend(1, BELT) + [-3.4, 2, 0], "Bend"))
    machine("Belt", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("MODELS", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(name, paints)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
