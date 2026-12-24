"""Models the shaker that breaks up the ground: its frame, and the weight that the game winds up and drops.

blender -b --factory-startup -P make_shaker.py -- <folder> look|bake     ONLY="ShakerFrame" picks models, or views when looking; UP=1.05 lifts the weight

Metres. It stands on the origin and is 1.30 wide. The weight lies on the anvil at rest and rises 1.05 along Z: see KraterShaker.cpp.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

RAIL, CROWN = 0.345, 2.10  # how far the guide rods are from the middle, and where the crown begins
REST = 0.36  # the anvil's top, where the weight lies
TALL = 0.62  # the weight without its rod


def corners():
    return [(a, b) for a in (-1, 1) for b in (-1, 1)]


def eight(r, cut):
    """The outline of a square with its corners cut off."""
    return [(r, -r + cut), (r, r - cut), (r - cut, r), (-r + cut, r), (-r, r - cut), (-r, -r + cut), (-r + cut, -r), (r - cut, -r)]


# ---------------------------------------------------------------- what stands still
def frame_iron(material):
    part = Big("Iron", material)
    part.solid(plate(eight(0.645, 0.09), 0.075, 0.012), (0, 0, 0.0375), wear=0.5)
    part.solid(plate(eight(0.47, 0.15), 0.30, 0.02), (0, 0, -0.14), wear=0.3)  # sunk into the ground, so that no light comes through under it on a slope
    for n in range(8):  # ribs between the foot and the anvil
        a = math.radians(n * 45 + 22.5)
        part.solid(plate([(0.20, 0.07), (0.46, 0.07), (0.46, 0.10), (0.25, 0.24), (0.20, 0.24)], 0.022, 0.003, 1), (0, 0, 0), (90, 0, math.degrees(a)))
    part.grid(standing([(0.07, 0.0001), (0.07, 0.235), (0.235, 0.215), (0.255, 0.235), (0.300, 0.235), (0.312, 0.20), (0.312, 0.0001)], (0, 0, 0), 48, 0.006), 0.5, ring=True)
    # the crown that holds the rods together
    part.solid(plate(eight(0.47, 0.10), 0.045, 0.008), (0, 0, CROWN + 0.022))
    part.solid(plate(eight(0.47, 0.10), 0.040, 0.008), (0, 0, CROWN + 0.250))
    for a, b in corners():
        part.grid(standing([(0.075, 0.0001), (0.075, 0.075), (0.150, 0.070), (0.165, 0.052), (0.165, 0.0001)], (a * RAIL, b * RAIL, 0), 24, 0.005), 0.4, ring=True)
    # what the gears turn in
    for x in (-0.115, 0.115):
        cheek = plate(rounded([(-0.20, 0, 0), (0.17, 0, 0), (0.17, 0.27, 0.10), (-0.20, 0.27, 0.10)]), 0.028, 0.005)
        part.solid(cheek, (x, 0, CROWN + 0.268), SIDE)
    # the motor's bracket
    part.solid(block((0.16, 0.24, 0.022), 0.004), (0.255, -0.135, CROWN + 0.280))
    return part.build()


def frame_orange(material):
    part = Big("Orange", material)
    for a, b in corners():  # four raking legs outside the rods
        bar(part, (a * 0.535, b * 0.535, 0.10), (a * 0.425, b * 0.425, CROWN + 0.03), 0.075, 0.075, 0.010, 0.4)
        part.solid(block((0.17, 0.17, 0.022), 0.004), (a * 0.52, b * 0.52, 0.086))
    for a in (-1, 1):
        at = lambda z: 0.535 - 0.11 * (z - 0.10) / (CROWN - 0.07)
        for z in (0.62, 1.52):  # rungs on the two sides, the front and the back stay open
            bar(part, (a * at(z), -at(z), z), (a * at(z), at(z), z), 0.045, 0.065, 0.006, 0.4)
        for s, off in ((-1, 0.012), (1, -0.012)):
            rolled(part, ell(0.046, 0.008), (a * (at(0.68) + off), -s * (at(0.68) - 0.04), 0.68), (a * (at(1.46) + off), s * (at(1.46) - 0.04), 1.46), 0 if s < 0 else 180)
        rolled(part, ell(0.046, 0.008), (a * at(0.14), -at(0.14) + 0.04, 0.14), (a * at(0.58), at(0.58) - 0.04, 0.58), 0)
        rolled(part, ell(0.046, 0.008), (a * at(1.56), -at(1.56) + 0.04, 1.56), (a * at(2.04), at(2.04) - 0.04, 2.04), 0)
    # handles to carry it by
    for a in (-1, 1):
        loop = smooth_path([(a * 0.44, -0.15, CROWN + 0.15), (a * 0.56, -0.15, CROWN + 0.15), (a * 0.56, 0.15, CROWN + 0.15), (a * 0.44, 0.15, CROWN + 0.15)], 40, 12)
        part.grid(sweep(loop, squared(0.018, 0.018, 2.0, 14), (0, 0, 1)), 0.9, ring=True)
    return part.build()


def frame_warning(material):
    part = Big("Warning", material)
    part.solid(plate(eight(0.445, 0.09), 0.180, 0.006, 1), (0, 0, CROWN + 0.137))
    return part.build()


def frame_steel(material):
    part = Big("Steel", material)
    part.grid(standing([(0.312, 0.0001), (0.312, 0.155), (REST - 0.010, 0.155), (REST, 0.145), (REST, 0.0001)], (0, 0, 0), 48, 0.004), 1.0, ring=True)
    for a, b in corners():
        spoke(part, (a * RAIL, b * RAIL, 0.10), (a * RAIL, b * RAIL, CROWN + 0.02), 0.030, 0.9, 20)
        part.grid(standing([(CROWN + 0.270, 0.0001), (CROWN + 0.270, 0.040), (CROWN + 0.300, 0.040), (CROWN + 0.305, 0.0001)], (a * RAIL, b * RAIL, 0), 6, 0.003), 0.5, ring=True)
        for dx, dy in ((-0.055, -0.055), (0.055, -0.055), (0.055, 0.055), (-0.055, 0.055)):
            screwed(part, 0.013, (a * 0.52 + dx, b * 0.52 + dy, 0.098), UP)
    # the pinion that winds the rod up, on its shaft, and the small one on the motor
    gear(part, 0.115, 0.055, 18, (0, 0.150, CROWN + 0.385), (0, 0, 0))
    disc(part, (0, 0.150, CROWN + 0.385), 0.024, 0.30, sides=18, wear=0.6)
    gear(part, 0.085, 0.030, 16, (0.160, 0.150, CROWN + 0.385))
    # the collar the rod slides through
    part.grid(standing([(CROWN + 0.268, 0.062), (CROWN + 0.268, 0.095), (CROWN + 0.315, 0.090), (CROWN + 0.330, 0.062), (CROWN + 0.268, 0.062)], (0, 0, 0), 28, 0.003), 0.7, ring=True)
    return part.build()


def frame_teal(material):
    part = Big("Teal", material)
    motor = [(-0.185, 0.0001), (-0.185, 0.060), (-0.165, 0.082)]
    for n in range(7):  # with cooling ribs
        x = -0.145 + n * 0.036
        motor += [(x, 0.082), (x + 0.004, 0.096), (x + 0.018, 0.096), (x + 0.022, 0.082)]
    motor += [(0.120, 0.082), (0.135, 0.105), (0.160, 0.105), (0.160, 0.0001)]
    part.grid(moved(lathe(motor, 32, 0.003, light=True), (0.262, -0.080, CROWN + 0.385), (0, 0, 90)), 0.2, ring=True)
    part.solid(block((0.090, 0.110, 0.060), 0.008), (0.262, -0.120, CROWN + 0.490))
    return part.build()


def frame_cream(material):
    part = Big("Cream", material)
    part.solid(plate(box(-0.105, 0.105, -0.150, 0.150, 0.016), 0.105, 0.008, 2), (-0.490, -0.585, 1.18), FRONT)
    return part.build()


def frame_dark(material):
    part = Big("Dark", material)
    part.solid(plate(box(-0.082, 0.082, -0.050, 0.050, 0.008), 0.008, 0.002, 1), (-0.490, -0.640, 1.255), FRONT)
    for x in (-0.535, -0.490, -0.445):
        disc(part, (x, -0.642, 1.125), 0.014, 0.020, LOOK, 14, 0.002)
    part.grid(pipe([(-0.490, -0.575, 1.32), (-0.480, -0.545, 1.42), (-0.468, -0.485, 1.60), (-0.440, -0.440, 1.95), (-0.400, -0.400, 2.12)], 0.011, 60, 8, 8), ring=True)
    part.grid(pipe([(0.262, -0.120, CROWN + 0.515), (0.262, -0.260, CROWN + 0.50), (0.240, -0.330, CROWN + 0.36), (0.220, -0.330, CROWN + 0.262)], 0.012, 40, 8, 8), ring=True)
    # what the lamps sit on, and between them
    x, y, z = POST
    part.grid(standing([(CROWN + 0.268, 0.0001), (CROWN + 0.268, 0.060), (CROWN + 0.285, 0.060), (CROWN + 0.295, 0.030), (z - 0.012, 0.030), (z - 0.012, 0.044), (z, 0.044), (z, 0.0001)], (x, y, 0), 24, 0.003), ring=True)
    for n in range(1, 5):
        low = z + n * 0.072 - 0.010
        part.grid(standing([(low, 0.0001), (low, 0.044), (low + 0.010, 0.044), (low + 0.010 + (0.012 if n == 4 else 0), 0.0001 if n < 4 else 0.030), (low + 0.022, 0.0001)][:4 if n < 4 else 5], (x, y, 0), 24, 0.002), ring=True)
    return part.build()


POST = (-0.300, 0.300, CROWN + 0.335)  # the lamps stand on each other from here up


def lamp(n):
    def make(material):
        part = Big(f"Lamp{n}", material)
        x, y, z = POST
        part.grid(standing([(z + n * 0.072, 0.0001), (z + n * 0.072, 0.040), (z + n * 0.072 + 0.062, 0.040), (z + n * 0.072 + 0.062, 0.0001)], (x, y, 0), 24, 0.004), ring=True)
        return part.build()
    return make


# ---------------------------------------------------------------- the weight
def weight_red(material):
    part = Big("Red", material)
    part.solid(plate(eight(0.262, 0.070), 0.300, 0.018, 3), (0, 0, REST + 0.300), wear=0.5)
    return part.build()


def weight_iron(material):
    part = Big("Iron", material)
    part.solid(plate(eight(0.240, 0.070), 0.150, 0.014, 2), (0, 0, REST + 0.085), wear=0.9)
    part.solid(plate(eight(0.240, 0.070), 0.090, 0.014, 2), (0, 0, REST + 0.490), wear=0.5)
    for a, b in corners():  # it runs on the rods with these
        for z in (REST + 0.155, REST + 0.470):
            part.grid(standing([(z - 0.045, 0.031), (z - 0.045, 0.056), (z + 0.045, 0.056), (z + 0.045, 0.031), (z - 0.045, 0.031)], (a * RAIL, b * RAIL, 0), 24, 0.004), 0.6, ring=True)
            bar(part, (a * 0.195, b * 0.195, z), (a * 0.315, b * 0.315, z), 0.055, 0.060, 0.005, 0.4)
    part.grid(standing([(REST + 0.530, 0.0001), (REST + 0.530, 0.130), (REST + 0.560, 0.125), (REST + 0.600, 0.085), (TALL + REST, 0.080), (TALL + REST, 0.0001)], (0, 0, 0), 32, 0.005), 0.4, ring=True)
    return part.build()


def weight_steel(material):
    part = Big("Steel", material)
    part.grid(standing([(REST + 0.002, 0.0001), (REST + 0.002, 0.135), (REST + 0.012, 0.145), (REST + 0.020, 0.145), (REST + 0.020, 0.0001)], (0, 0, 0), 40, 0.003), 1.0, ring=True)
    # the rod, with teeth for the pinion on its back
    top = CROWN + 0.62
    part.solid(block((0.080, 0.062, top - REST - 0.58), 0.006), (0, -0.006, (top + REST + 0.58) / 2), wear=0.7)
    for n in range(int((top - 1.02) / 0.040)):
        part.solid(plate([(-0.012, 0), (0.012, 0), (0.006, 0.018), (-0.006, 0.018)], 0.066, 0.001, 1), (0, 0.024, 1.02 + n * 0.040), (0, 90, 90), 0.9)
    disc(part, (0, -0.006, top - 0.045), 0.020, 0.100, sides=14)
    for a in (-1, 1):
        for b in (-1, 1):
            screwed(part, 0.016, (a * 0.165, b * 0.165, REST + 0.536), UP)
    return part.build()


def weight_warning(material):
    part = Big("Warning", material)
    part.solid(plate(eight(0.2665, 0.071), 0.090, 0.005, 1), (0, 0, REST + 0.300))
    return part.build()


AMBER = (1.0, 0.45, 0.09)
MODELS = {  # what each model is made of, what shines on it, and how wide its picture is
    "ShakerFrame": (((frame_iron, "iron"), (frame_orange, "orange"), (frame_steel, "steel"), (frame_teal, "teal"), (frame_cream, "cream"), (frame_dark, "dark"), (frame_warning, "warning")),
        tuple((lamp(n), (f"M_ShakerLamp{n + 1}", AMBER, 5.0)) for n in range(4)), 2048),
    "ShakerWeight": (((weight_red, "red"), (weight_iron, "iron"), (weight_steel, "steel"), (weight_warning, "warning")), (), 1024)}
VIEWS = (("front", (-2.0, -4.2, 1.7), (0, 0, 1.30), 32), ("back", (2.4, 3.4, 1.9), (0, 0, 1.35), 32), ("crown", (-0.9, -1.9, 3.1), (0, 0, 2.35), 38), ("behind", (0.9, 1.6, 3.0), (0, 0, 2.45), 36), ("foot", (-1.3, -1.9, 1.0), (0, 0, 0.40), 34))
LAMP = ((1.0, 0.80, 0.52), 25, (1.6, -2.2, 3.0))

if arguments()[1] == "look":
    fresh()
    paints, parts, plain = {}, [], []
    for name in MODELS:
        body, shining = built(MODELS[name], paints, COATS)
        parts, plain = parts + body, plain + shining
        if name == "ShakerWeight":
            for o in body:
                o.location = (0, 0, float(os.environ.get("UP", 0)) * Big.small)
    machine("Shaker", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("ONLY", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(MODELS[name], paints, COATS)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
