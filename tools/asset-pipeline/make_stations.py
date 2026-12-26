"""Models the fuel pump and the charging station of the camp, and what is plugged into a robot there: a nozzle and a plug.

blender -b --factory-startup -P make_stations.py -- <out dir> [look | bake]

MODEL=FuelPump, FuelNozzle, Charger or ChargePlug makes one of them.

Metres. Whoever fills up stands on the stations' -Y side, X is to their right and Z is up; a station stands on the origin. A nozzle and a
plug point along X: their tip, which goes into the robot, is at the origin, and the hose comes out of them at -0.21.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

SIGN = 2.02  # the height of the middle of both signs
# KraterStation.cpp has these places too, with Y turned round: the tip of the hanging nozzle (0.415, -0.068, 0.925) and of the hanging plug
# (0.385, -0.055, 0.930), both pointing down, and where the hose (0.505, -0.060, 1.660) and the cable (0.385, -0.030, 0.560) leave


def closed(tube):
    """A pipe or a sweep with both of its ends shut."""
    lid = lambda ring: [ring.mean(0) + (ring - ring.mean(0)) * share for share in (0.0001, 0.8)]
    return np.concatenate([lid(tube[0]), tube, lid(tube[-1])[::-1]])


def board(part, wide, deep, thick, x, y, z, bevel=0.008, wear=0.0):
    part.solid(block((wide, deep, thick), bevel), (x, y, z), wear=wear)


def upright(part, stations, y=0.0, sides=72, b=0.005, wear=0.1):
    """A body along Z from heights, half depths, half widths and how square it is."""
    part.grid(moved(loft([(z, deep, wide, 0, n) for z, deep, wide, n in stations], sides, b), (0, y, 0), UP), wear, ring=True)


def bolts(part, xs, zs, y, r=0.011):
    for x in xs:
        for z in zs:
            screwed(part, r, (x, y, z), LOOK)


def sign(iron, black, steel, wide):
    """A dark board on two posts over the station, for the game to write on."""
    board(black, wide, 0.045, 0.30, 0, 0.0, SIGN, 0.004)
    for z in (SIGN - 0.165, SIGN + 0.165):
        board(iron, wide + 0.06, 0.075, 0.034, 0, 0, z)
    for s in (-1, 1):
        board(iron, 0.034, 0.075, 0.31, s * (wide / 2 + 0.013), 0, SIGN)
        bolts(steel, (s * (wide / 2 + 0.005),), (SIGN - 0.165, SIGN + 0.165), -0.041, 0.010)


# ---------------------------------------------------------------- the fuel pump: an old petrol pump with a drum behind it
def pump_iron(material):
    part = Big("Iron", material)
    part.solid(plate(box(-0.46, 0.46, -0.34, 0.60, 0.05), 0.10, 0.012), (0, 0, 0.05), wear=0.3)
    upright(part, [(0.10, 0.0001, 0.0001, 6), (0.10, 0.215, 0.310, 6), (0.20, 0.205, 0.300, 6), (0.22, 0.190, 0.285, 6), (0.22, 0.0001, 0.0001, 6)])
    # the shelf between the body and the head, and the cap
    upright(part, [(1.225, 0.0001, 0.0001, 6), (1.225, 0.200, 0.292, 6), (1.265, 0.212, 0.306, 6), (1.290, 0.200, 0.292, 6), (1.290, 0.0001, 0.0001, 6)])
    for x in (-0.19, 0.19):
        spoke(part, (x, 0, 1.60), (x, 0, SIGN - 0.15), 0.020)
    # the cradle of the drum
    for y in (0.27, 0.52):
        for s in (-1, 1):
            bar(part, (s * 0.24, y, 0.10), (s * 0.30, y, 0.44), 0.045, 0.045)
        a = np.radians(np.linspace(200, 340, 20))
        part.grid(closed(sweep(np.stack([0.322 * np.cos(a), np.full(20, y), 0.62 + 0.322 * np.sin(a)], -1), squared(0.010, 0.026, 5, 14), (0, 1, 0))), 0.3, ring=True)
    # the holster on its right side, and the swan neck that carries the hose
    board(part, 0.030, 0.17, 0.30, 0.300, -0.055, 0.985)
    part.solid(plate([(-0.075, 0), (0.075, 0), (0.075, 0.125), (0.055, 0.150), (-0.075, 0.150)], 0.022, 0.004, 1), (0.415, -0.128, 0.830), FRONT)
    for x in (0.345, 0.485):
        board(part, 0.016, 0.125, 0.150, x, -0.070, 0.905, 0.004)
    board(part, 0.155, 0.125, 0.016, 0.415, -0.070, 0.834, 0.004)
    line = [(-0.02, 0.10, 1.64), (0.10, 0.10, 1.80), (0.26, 0.06, 1.86), (0.42, -0.02, 1.82), (0.50, -0.06, 1.70)]
    part.grid(closed(pipe(line, 0.024, 40, 16, 8)), 0.3, ring=True)
    part.grid(moved(lathe([(-0.028, 0.0001), (-0.028, 0.036), (0.028, 0.036), (0.028, 0.0001)], 24, 0.004), (0.500, -0.060, 1.690), (0, 78, 0)), 0.5, ring=True)
    # a hand valve on the drum's pipe
    part.grid(closed(pipe([(0, 0.46, 0.92), (0, 0.46, 1.02), (0, 0.38, 1.10), (0, 0.18, 1.10)], 0.022, 30, 16, 6)), 0.3, ring=True)
    return part.build()


def pump_red(material):
    part = Big("Red", material)
    upright(part, [(0.21, 0.0001, 0.0001, 7), (0.21, 0.178, 0.275, 7), (0.23, 0.185, 0.282, 7), (1.20, 0.185, 0.282, 7), (1.23, 0.175, 0.272, 7), (1.23, 0.0001, 0.0001, 7)])
    # the head: a broad round shape with a window in it
    a = np.linspace(0, math.pi, 25)
    head = [(0.262, 0.0), (0.262, 0.25)] + [(0.262 * math.cos(t), 0.25 + 0.165 * math.sin(t)) for t in a[1:-1]] + [(-0.262, 0.25), (-0.262, 0.0)]
    part.solid(plate(head, 0.310, 0.018, 3), (0, 0, 1.285), FRONT, 0.1)
    return part.build()


def pump_cream(material):
    part = Big("Cream", material)
    part.solid(plate(box(-0.205, 0.205, 0.300, 1.125, 0.045), 0.016, 0.005), (0, -0.188, 0), FRONT, 0.2)
    a = np.linspace(0, math.pi, 25)  # the ring round the dial
    part.grid(moved(lathe([(0.0, 0.125), (0.0, 0.170), (0.022, 0.170), (0.030, 0.158), (0.030, 0.136), (0.018, 0.125), (0.0, 0.125)], 56, 0.004), (0, -0.150, 1.480), LOOK), 0.3, ring=True)
    return part.build()


def pump_teal(material):
    """The drum that it pumps out of."""
    part = Big("Teal", material)
    long, r = 0.60, 0.300
    ribs = [(-long / 2, 0.0001), (-long / 2 + 0.018, 0.0001), (-long / 2 + 0.018, r - 0.022), (-long / 2, r - 0.020), (-long / 2, r), (-long / 2 + 0.02, r)]
    middle = [(-0.115, r), (-0.105, r + 0.012), (-0.090, r + 0.012), (-0.080, r), (0.080, r), (0.090, r + 0.012), (0.105, r + 0.012), (0.115, r)]
    part.grid(moved(lathe(ribs + middle + [(-x, y) for x, y in ribs[::-1]], 56, 0.004), (0, 0.395, 0.62), (0, 0, 0)), 0.3, ring=True)
    return part.build()


def pump_warning(material):
    part = Big("Stripes", material)
    board(part, 0.80, 0.020, 0.062, 0, -0.342, 0.052, 0.004)
    upright(part, [(1.135, 0.0001, 0.0001, 7), (1.135, 0.189, 0.286, 7), (1.205, 0.189, 0.286, 7), (1.205, 0.0001, 0.0001, 7)])
    return part.build()


def pump_steel(material):
    part = Big("Steel", material)
    bolts(part, (-0.18, 0.18), (0.330, 1.095), -0.198, 0.012)
    for x in (-0.40, 0.40):
        for y in (-0.27, 0.53):
            screwed(part, 0.016, (x, y, 0.102), UP)
    # a gauge with its hand, and a crank handle on the left
    part.grid(moved(lathe([(0, 0.052), (0, 0.068), (0.026, 0.068), (0.026, 0.056), (0.012, 0.052), (0, 0.052)], 36, 0.003), (-0.085, -0.196, 0.985), LOOK), 0.5, ring=True)
    spoke(part, (-0.27, -0.02, 0.86), (-0.345, -0.02, 0.86), 0.022, 0.5)
    bar(part, (-0.340, -0.02, 0.86), (-0.340, -0.10, 1.02), 0.018, 0.034, 0.005, 0.5)
    spoke(part, (-0.335, -0.10, 1.02), (-0.430, -0.10, 1.02), 0.013, 0.7)
    # a filler cap on the drum, and the bands of the pipe
    part.grid(standing([(0.905, 0.0001), (0.905, 0.040), (0.935, 0.040), (0.945, 0.030), (0.945, 0.0001)], (0, 0.46, 0), 28, 0.003), 0.5, ring=True)
    for x, y, z, turn in ((0.095, 0.10, 1.795, (0, -35, 0)), (0.420, -0.020, 1.820, (0, 30, 0))):
        part.grid(moved(lathe([(-0.014, 0.0001), (-0.014, 0.030), (0.014, 0.030), (0.014, 0.0001)], 20, 0.002), (x, y, z), turn), 0.6, ring=True)
    # the hand of the dial
    bar(part, (0.030, -0.168, 1.450), (-0.062, -0.168, 1.545), 0.004, 0.012, 0.002)
    disc(part, (0, -0.170, 1.480), 0.016, 0.014, LOOK, 20, 0.003)
    return part.build()


def pump_dark(material):
    part = Big("Dark", material)
    part.grid(moved(lathe([(-0.375, 0.0001), (-0.375, 0.019), (-0.42, 0.019), (-0.43, 0.0001)][::-1], 18, 0.003), (0, -0.10, 1.02)), 0.3, ring=True)  # the crank's grip
    disc(part, (-0.085, -0.199, 0.985), 0.054, 0.010, LOOK, 32, 0.002)
    for n in range(4):  # vents
        board(part, 0.220, 0.010, 0.014, 0.02, -0.194, 0.400 + n * 0.034, 0.003)
    for n in range(9):  # the marks of the dial
        a = math.radians(-20 + n * 27.5)
        bar(part, (0.098 * math.cos(a), -0.164, 1.480 + 0.098 * math.sin(a)), (0.116 * math.cos(a), -0.164, 1.480 + 0.116 * math.sin(a)), 0.006, 0.006, 0.001)
    return part.build()


def sign_black(wide):
    def make(material):
        part = Big("Black", material)
        sign(Big("None", material), part, Big("None", material), wide)
        return part.build()
    return make


def with_sign(make, wide, which):
    """The iron and the steel of a station with those of its sign."""
    def made(material):
        built_before = Big.build
        spare = Big("None", material)

        def build(part, *more):
            sign(part if which == "iron" else spare, spare, part if which == "steel" else spare, wide)
            return built_before(part, *more)
        Big.build = build
        try:
            return make(material)
        finally:
            Big.build = built_before
    return made


def pump_light(material):
    part = Big("Lights", material)
    disc(part, (0, -0.156, 1.480), 0.128, 0.012, LOOK, 48, 0.002)  # the dial, lit from behind
    for n in range(5):
        disc(part, (0.055 + (n % 3) * 0.052, -0.198, 1.012 - (n // 3) * 0.052), 0.013, 0.014, LOOK, 18, 0.003)
    return part.build()


# ---------------------------------------------------------------- the nozzle
def nozzle_steel(material):
    part = Big("Steel", material)
    part.grid(lathe([(0.055, 0.0001), (0.055, 0.0125), (0.000, 0.0165), (-0.055, 0.0165), (-0.060, 0.0001)], 28, 0.002), 0.6, ring=True)
    part.grid(moved(lathe([(-0.012, 0.0001), (-0.012, 0.026), (0.010, 0.026), (0.010, 0.0001)], 28, 0.002), (-0.050, 0, 0)), 0.6, ring=True)
    # the lever under its guard
    part.grid(closed(sweep(smooth_path([(-0.075, 0, -0.026), (-0.105, 0, -0.050), (-0.165, 0, -0.056)], 24, 6), squared(0.009, 0.004, 3, 12), (0, 1, 0))), 0.6, ring=True)
    return part.build()


def nozzle_red(material):
    part = Big("Red", material)
    part.grid(loft([(-0.040, 0.0001, 0.0001, 0, 2.4), (-0.040, 0.024, 0.026, 0, 2.4), (-0.070, 0.028, 0.032, 0.002, 2.6), (-0.110, 0.026, 0.026, 0.006, 2.6), (-0.185, 0.022, 0.022, 0.002, 2.4), (-0.190, 0.0001, 0.0001, 0, 2.4)], 40, 0.003), 0.4, ring=True)
    return part.build()


def nozzle_dark(material):
    part = Big("Dark", material)
    part.grid(closed(sweep(smooth_path([(-0.062, 0, -0.020), (-0.080, 0, -0.072), (-0.130, 0, -0.086), (-0.180, 0, -0.070), (-0.186, 0, -0.012)], 40, 10), squared(0.010, 0.0055, 3, 12), (0, 1, 0))), 0.4, ring=True)  # the guard
    part.grid(lathe([(-0.178, 0.0001), (-0.178, 0.027), (-0.200, 0.027), (-0.222, 0.021), (-0.222, 0.0001)][::-1], 28, 0.002), 0.3, ring=True)
    return part.build()


# ---------------------------------------------------------------- the charging station: a power box with a coil on it
def charger_iron(material):
    part = Big("Iron", material)
    part.solid(plate(box(-0.42, 0.42, -0.32, 0.32, 0.05), 0.10, 0.012), (0, 0, 0.05), wear=0.3)
    for s in (-1, 1):  # corner posts of the case
        for y in (-0.185, 0.185):
            board(part, 0.048, 0.048, 1.22, s * 0.295, y, 0.71)
        board(part, 0.030, 0.40, 0.040, s * 0.295, 0, 1.31)
    for z in (0.125, 1.300):
        for y in (-0.185, 0.185):
            board(part, 0.60, 0.044, 0.050, 0, y, z)
    # fins at its sides, to cool it
    for n in range(7):
        board(part, 0.052, 0.300, 0.012, -0.330, 0, 0.40 + n * 0.075, 0.003, 0.3)
    # what the coil stands on
    part.grid(standing([(1.32, 0.0001), (1.32, 0.150), (1.352, 0.142), (1.352, 0.0001)], (0, 0.02, 0), 40, 0.004), 0.3, ring=True)
    for x in (-0.24, 0.24):
        spoke(part, (x, 0.10, 1.32), (x, 0.03, SIGN - 0.15), 0.018)
    # the hook for the plug
    board(part, 0.030, 0.150, 0.220, 0.330, -0.055, 1.020)
    for z in (0.985, 1.045):
        board(part, 0.090, 0.022, 0.016, 0.385, -0.108, z, 0.004)
        board(part, 0.090, 0.022, 0.016, 0.385, -0.002, z, 0.004)
    # where the cable comes out
    part.grid(moved(lathe([(0, 0.0001), (0, 0.046), (0.030, 0.046), (0.044, 0.030), (0.070, 0.028), (0.070, 0.0001)], 28, 0.003), (0.318, -0.030, 0.560), (0, 0, 0)), 0.4, ring=True)
    return part.build()


def charger_orange(material):
    part = Big("Orange", material)
    for s in (-1, 1):  # front and back doors
        part.solid(plate(box(-0.268, 0.268, 0.155, 1.272, 0.025), 0.020, 0.006), (0, s * 0.190, 0), FRONT, 0.2)
    part.solid(plate(box(-0.165, 0.165, 0.155, 1.272, 0.02), 0.020, 0.006), (0.302, 0, 0), SIDE, 0.2)
    part.solid(plate(box(-0.165, 0.165, 0.155, 1.272, 0.02), 0.020, 0.006), (-0.302, 0, 0), SIDE, 0.2)
    board(part, 0.56, 0.35, 0.020, 0, 0, 1.318)
    return part.build()


def charger_teal(material):
    part = Big("Teal", material)
    part.solid(plate(box(-0.205, 0.205, 0.775, 1.215, 0.03), 0.020, 0.006), (0, -0.205, 0), FRONT, 0.2)
    return part.build()


def charger_warning(material):
    part = Big("Stripes", material)
    board(part, 0.74, 0.020, 0.062, 0, -0.322, 0.052, 0.004)
    part.solid(plate(box(-0.225, 0.225, 0.655, 0.720, 0.008), 0.012, 0.004), (0, -0.203, 0), FRONT)
    return part.build()


def charger_steel(material):
    part = Big("Steel", material)
    bolts(part, (-0.245, 0.245), (0.180, 0.71, 1.248), -0.202, 0.011)
    bolts(part, (-0.182, 0.182), (0.798, 1.192), -0.217, 0.009)
    for x in (-0.36, 0.36):
        for y in (-0.26, 0.26):
            screwed(part, 0.016, (x, y, 0.102), UP)
    # the caps of the coil, and a ball on top of it
    for z, r in ((1.352, 0.118), (1.610, 0.096)):
        part.grid(standing([(z, 0.0001), (z, r), (z + 0.022, r), (z + 0.026, 0.0001)], (0, 0.02, 0), 36, 0.003), 0.5, ring=True)
    spoke(part, (0, 0.02, 1.63), (0, 0.02, 1.70), 0.016, 0.6)
    ball(part, (0, 0.02, 1.725), 0.048)
    # the lever of the main switch, and the hinges of the door
    bar(part, (0.120, -0.225, 0.470), (0.120, -0.300, 0.560), 0.022, 0.014, 0.004, 0.6)
    for z in (0.30, 0.56, 1.10):
        spoke(part, (-0.262, -0.205, z - 0.040), (-0.262, -0.205, z + 0.040), 0.012, 0.6)
    # the frame of the meter
    part.grid(moved(lathe([(0, 0.070), (0, 0.088), (0.024, 0.088), (0.024, 0.074), (0.010, 0.070), (0, 0.070)], 40, 0.003), (0, -0.213, 1.085), LOOK), 0.5, ring=True)
    bar(part, (0.010, -0.228, 1.045), (0.040, -0.228, 1.130), 0.004, 0.008, 0.001)
    return part.build()


def charger_copper(material):
    """The winding of the coil."""
    part = Big("Copper", material)
    turns = 11
    a = np.linspace(0, turns * 2 * math.pi, turns * 26)
    z = np.linspace(1.392, 1.596, len(a))
    r = np.linspace(0.094, 0.078, len(a))
    part.grid(closed(sweep(np.stack([r * np.cos(a), 0.02 + r * np.sin(a), z], -1), squared(0.0098, 0.0098, 2.0, 10), (0, 0, 1))), 0.5, ring=True)
    return part.build()


def charger_dark(material):
    part = Big("Dark", material)
    part.grid(standing([(1.378, 0.0001), (1.378, 0.086), (1.610, 0.070), (1.610, 0.0001)], (0, 0.02, 0), 32, 0.003), ring=True)  # inside the winding
    board(part, 0.090, 0.022, 0.200, 0.120, -0.206, 0.500, 0.006)  # behind the switch
    ball(part, (0.120, -0.306, 0.567), 0.022, 0.3)
    for n in range(5):
        board(part, 0.180, 0.010, 0.014, -0.100, -0.198, 0.260 + n * 0.034, 0.003)
    # a cable along its side, from the coil into the case
    part.grid(closed(pipe([(0.02, 0.13, 1.62), (0.14, 0.17, 1.58), (0.19, 0.15, 1.45), (0.17, 0.08, 1.33)], 0.014, 40, 12, 12)), 0.3, ring=True)
    return part.build()


def charger_light(material):
    part = Big("Lights", material)
    disc(part, (0, -0.214, 1.085), 0.071, 0.010, LOOK, 40, 0.002)  # the meter
    # a battery of five bars under it
    for n in range(5):
        part.solid(plate(box(-0.024, 0.024, -0.030, 0.030, 0.006), 0.012, 0.003), (-0.124 + n * 0.062, -0.217, 0.900), FRONT)
    # rings of light on the coil's cap
    part.grid(standing([(1.3740, 0.0001), (1.3740, 0.106), (1.3820, 0.106), (1.3820, 0.0001)], (0, 0.02, 0), 36, 0.002), ring=True)
    return part.build()


# ---------------------------------------------------------------- the plug
def plug_steel(material):
    part = Big("Steel", material)
    part.grid(lathe([(-0.052, 0.0001), (-0.052, 0.030), (0.000, 0.030), (0.004, 0.026), (0.004, 0.0001)], 32, 0.002), 0.6, ring=True)
    for turn, c, s in around(3, 0.5):
        part.grid(moved(lathe([(0.0, 0.0001), (0.0, 0.0062), (0.034, 0.0055), (0.036, 0.0001)], 12, 0.001, light=True), (0, 0.015 * c, 0.015 * s)), 0.6, ring=True)
    part.solid(block((0.052, 0.020, 0.008), 0.002), (-0.052, 0, 0.044), wear=0.7)  # its latch
    return part.build()


def plug_orange(material):
    part = Big("Orange", material)
    part.grid(loft([(-0.040, 0.0001, 0.0001, 0, 2.6), (-0.040, 0.038, 0.038, 0, 2.6), (-0.075, 0.040, 0.040, 0, 2.6), (-0.120, 0.031, 0.031, 0, 2.4), (-0.165, 0.031, 0.031, 0, 2.4), (-0.165, 0.0001, 0.0001, 0, 2.4)], 40, 0.003), 0.4, ring=True)
    return part.build()


def plug_dark(material):
    part = Big("Dark", material)
    for n in range(4):  # ribs for the hand, and the sleeve of the cable
        part.grid(moved(lathe([(-0.005, 0.0001), (-0.005, 0.0345), (0.005, 0.0345), (0.005, 0.0001)], 30, 0.002, light=True), (-0.112 - n * 0.015, 0, 0)), 0.3, ring=True)
    part.grid(lathe([(-0.162, 0.0001), (-0.162, 0.026), (-0.222, 0.015), (-0.222, 0.0001)][::-1], 26, 0.002), 0.3, ring=True)
    return part.build()


# ---------------------------------------------------------------- all of it
PAINTS = COATS | {"black": lambda: painted("Black coat", (0.016, 0.013, 0.016), gloss=0.5, soil=0.12, chipped=0.6), "copper": lambda: metal("Copper", (0.62, 0.27, 0.13), (0.24, 0.42), soil=0.10)}
AMBER, BLUE = (1.0, 0.62, 0.20), (0.35, 0.85, 1.0)
NEAR = (("near", (-0.42, -0.42, 0.20), (-0.09, 0, 0), 60), ("side", (-0.09, -0.62, 0.02), (-0.09, 0, 0), 60))
MODELS = {  # what it is made of, what shines on it, how small it is built, how wide its picture is and what it is looked at from
    "FuelPump": (((with_sign(pump_iron, 0.62, "iron"), "iron"), (pump_red, "red"), (pump_cream, "cream"), (pump_teal, "teal"), (pump_warning, "warning"), (with_sign(pump_steel, 0.62, "steel"), "steel"), (pump_dark, "dark"), (sign_black(0.62), "black")),
        ((pump_light, ("M_FuelPumpLight", AMBER, 5.0)),), 1 / 4, 2048,
        (("pump_front", (0, -3.6, 1.45), (0, 0, 1.12), 36), ("pump_right", (2.4, -2.4, 1.7), (0, 0, 1.08), 36), ("pump_left", (-2.6, -1.9, 1.5), (0, 0, 1.08), 36), ("pump_back", (1.9, 2.9, 1.9), (0, 0.1, 1.0), 36))),
    "Charger": (((with_sign(charger_iron, 0.56, "iron"), "iron"), (charger_orange, "orange"), (charger_teal, "teal"), (charger_warning, "warning"), (with_sign(charger_steel, 0.56, "steel"), "steel"), (charger_copper, "copper"), (charger_dark, "dark"), (sign_black(0.56), "black")),
        ((charger_light, ("M_ChargerLight", BLUE, 5.0)),), 1 / 4, 2048,
        (("charger_front", (0, -3.6, 1.45), (0, 0, 1.12), 36), ("charger_right", (2.4, -2.4, 1.7), (0, 0, 1.08), 36), ("charger_left", (-2.6, -1.9, 1.5), (0, 0, 1.08), 36), ("charger_back", (1.9, 2.9, 1.9), (0, 0, 1.0), 36))),
    "FuelNozzle": (((nozzle_steel, "steel"), (nozzle_red, "red"), (nozzle_dark, "dark")), (), 1, 1024, tuple(("nozzle_" + n, *v) for n, *v in NEAR)),
    "ChargePlug": (((plug_steel, "steel"), (plug_orange, "orange"), (plug_dark, "dark")), (), 1, 1024, tuple(("plug_" + n, *v) for n, *v in NEAR)),
}

for name, (body, shining, small, side, views) in MODELS.items():
    if os.environ.get("MODEL", name) != name:
        continue
    fresh()
    Big.small = small
    paints = {}
    parts, plain = built((body, shining), paints, PAINTS)
    if small == 1 and arguments()[1] == "look":  # in the air, and not half in the ground
        for o in parts + plain:
            o.location = (0, 0, 0.14)
        views = [(view, (x, y, z + 0.14), (a, b, c + 0.14), lens) for view, (x, y, z), (a, b, c), lens in views]
    machine(name, parts, plain, [paints[key] for _, key in body], views, ((1.0, 0.72, 0.40), 14 if small < 1 else 3, (0.6, -1.4, 2.2) if small < 1 else (0.5, -0.6, 0.7)), side)
