"""Models the mole in the pieces that the game moves, and the station it lives in.

blender -b --factory-startup -P make_mole.py -- <folder> look|bake     ONLY="MoleFront MoleRear" picks models, or views when looking

Metres. The mole drives along X. Its cutter and its front have their origin in the middle of the cutter, and the cutter turns about X; the rear hangs
in the joint behind the front, and a wheel turns about Y: see KraterMole.cpp. The station looks along -Y with its hopper behind it, over the belt, as
the hoist's: the mole backs into it and pushes its tail against the elevator.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

JOINT = -1.15  # where the rear hangs, behind the cutter
WHEEL, CANT = (0.66, -0.78), 25.0  # beside and under the middle, and how far a wheel leans to stand on a round wall
FRONT_WHEELS, REAR_WHEELS = (-0.72,), (-0.40, -1.12)
HOME = (0, -2.2, 1.2)  # the middle of the cutter while it rests in the station
HULL = [(-0.80, -0.10), (-0.42, -0.48), (0.42, -0.48), (0.80, -0.10), (0.80, 0.45), (0.50, 0.80), (-0.50, 0.80), (-0.80, 0.45)]


def hull(part, stations, wear=0.3, k=0.012):
    """An armoured body with broken edges, through places along X and its share of the full size there."""
    ring = []
    for n, c in enumerate(HULL):
        c, a, b = np.array(c), np.array(HULL[n - 1]), np.array(HULL[(n + 1) % 8])
        u, v = (a - c) / np.linalg.norm(a - c), (b - c) / np.linalg.norm(b - c)
        ring += [c + u * k * 2.6, c + u * k, c + (u + v) * k * 0.3, c + v * k, c + v * k * 2.6]
    ring = np.array(ring) - (0, 0.10)
    ends = [(stations[0][0], 0.0005)] + list(stations) + [(stations[-1][0], 0.0005)]
    part.grid(np.array([np.concatenate([np.full((len(ring), 1), x), ring * s + (0, 0.10)], 1) for x, s in crisp(ends, 0.010)]), wear, ring=True)


def band(part, x, long, share=1.03, wear=0.5):
    rolled(part, [(y * share, (z - 0.10) * share + 0.10) for y, z in HULL], (x - long / 2, 0, 0), (x + long / 2, 0, 0), 0, 0.006, wear)


def spun(part, shape, at, turn, degrees, wear=0.3):
    """Puts a piece on the arm that points up, and turns that arm about X."""
    points = moved(moved(shape[0], at, turn), (0, 0, 0), (degrees, 0, 0))
    part.solid((points, shape[1]), wear=wear)


def motor(part, at, turn, r, long, wear=0.2):
    """An electric motor with ribs to cool it, along X from its middle."""
    line = [(-long / 2, 0.0001), (-long / 2, r * 0.72), (-long / 2 + r * 0.22, r * 0.94)]
    first, last = -long / 2 + r * 0.45, long / 2 - r * 0.62
    count = max(4, round((last - first) / 0.036))
    for n in range(count):
        x = first + n * (last - first) / count
        line += [(x, r * 0.94), (x + 0.004, r * 1.06), (x + 0.018, r * 1.06), (x + 0.022, r * 0.94)]
    line += [(last + r * 0.10, r * 0.94), (last + r * 0.24, r * 1.18), (long / 2, r * 1.18), (long / 2, 0.0001)]
    part.grid(moved(lathe(line, 32, 0.004, light=True), at, turn), wear, ring=True)


def tube(part, start, to, r, wear=0.3, sides=28):
    tapered(part, start, to, [(0, 0.0001), (0, r), (1, r), (1, 0.0001)], sides, wear)


# ---------------------------------------------------------------- the cutter
ARMS = 6


def arm_picks():
    """Where the picks sit on the arms and point to: forward and into the turn."""
    for n in range(ARMS):
        t = math.radians(n * 360 / ARMS)
        out, on = np.array([0, -math.sin(t), math.cos(t)]), np.array([0, -math.cos(t), -math.sin(t)])
        for r in ((0.40, 0.66, 0.92) if n % 2 else (0.53, 0.79, 1.00)):
            at = np.array([0.15, 0, 0]) + out * r + on * 0.085
            yield at, at + np.array([0.115, 0, 0]) + on * 0.075


def rim_picks():
    for _, a, b in around(18, 0.09):
        yield np.array([-0.03, 1.055 * a, 1.055 * b]), np.array([0.055, 1.165 * a - 0.03 * b, 1.165 * b + 0.03 * a])


def nose_picks():
    for start in range(2):
        for n in range(6):
            s, a = 0.13 + n * 0.055, start * math.pi + n * 0.75
            r = float(np.interp(s, (0.10, 0.34, 0.46), (0.25, 0.17, 0.06)))
            at = np.array([s, r * math.cos(a), r * math.sin(a)])
            yield at, at + 0.095 * np.array([0.72, 0.55 * math.cos(a) - 0.42 * math.sin(a), 0.55 * math.sin(a) + 0.42 * math.cos(a)])


def cutter_iron(material):
    part = Big("Iron", material)
    part.grid(lathe([(-0.24, 0.0001), (-0.24, 0.98), (-0.20, 1.06), (0.01, 1.08), (0.05, 1.04), (0.05, 0.90), (-0.05, 0.86), (-0.05, 0.20)], 96, 0.008), 0.7, ring=True)
    part.grid(lathe([(-0.06, 0.0001), (-0.06, 0.300), (0.08, 0.275), (0.12, 0.240), (0.34, 0.170), (0.46, 0.060), (0.475, 0.0001)], 48, 0.008), 0.7, ring=True)
    for at, to in arm_picks():
        holder(part, at, to, 0.044)
    for at, to in rim_picks():
        holder(part, at, to, 0.040)
    for at, to in nose_picks():
        holder(part, at, to, 0.028)
    for n in range(ARMS):  # the forks that hold the rolling cutters
        for side in (-1, 1):
            spun(part, plate([(-0.06, -0.10), (0.055, -0.065), (0.055, 0.065), (-0.06, 0.10)], 0.030, 0.004, 1), (0.180, 0, (0.70 if n % 2 else 0.42) + side * 0.055), (0, 0, 0), n * 360 / ARMS, 0.6)
    return part.build()


def cutter_orange(material):
    part = Big("Orange", material)
    for n in range(ARMS):
        spun(part, plate([(-0.115, 0.20), (0.115, 0.20), (0.150, 0.98), (0.120, 1.030), (-0.120, 1.030), (-0.150, 0.98)], 0.19, 0.014), (0.045, 0, 0), (90, 0, 90), n * 360 / ARMS, 0.7)
    return part.build()


def cutter_steel(material):
    part = Big("Steel", material)
    for at, to in arm_picks():
        tip(part, at, to, 0.046)
    for at, to in rim_picks():
        tip(part, at, to, 0.040)
    for at, to in nose_picks():
        tip(part, at, to, 0.028)
    for n in range(ARMS):  # rolling cutters: discs that turn about the arm
        rows = moved(lathe([(-0.030, 0.0001), (-0.030, 0.098), (-0.006, 0.135), (0.006, 0.135), (0.030, 0.098), (0.030, 0.0001)], 28, 0.003, light=True), (0.185, 0, 0.70 if n % 2 else 0.42), UP)
        part.grid(moved(rows, (0, 0, 0), (n * 360 / ARMS, 0, 0)), 1.0, ring=True)
    return part.build()


def cutter_dark(material):
    part = Big("Dark", material)
    for n in range(ARMS):  # the mouths between the arms
        t = math.radians(30)
        arc = [(0.80 * math.sin(a), 0.80 * math.cos(a)) for a in np.linspace(-t * 0.66, t * 0.66, 9)] + [(0.38 * math.sin(a), 0.38 * math.cos(a)) for a in np.linspace(t * 0.45, -t * 0.45, 5)]
        spun(part, plate(arc, 0.012, 0), (-0.046, 0, 0), (90, 0, 90), n * 360 / ARMS + 180 / ARMS)
    return part.build()


# ---------------------------------------------------------------- the front: a shield, its paws and the motors that turn the cutter
def wheel_arms(part, places):
    for x in places:
        for b in (-1, 1):
            bar(part, (x, b * 0.36, -0.40), (x, b * 0.505, -0.845), 0.17, 0.075, 0.010, 0.5)
            bar(part, (x, b * 0.470, -0.862), (x, b * 0.60, -0.802), 0.13, 0.110, 0.010, 0.6)


def paw(b, r0, r1, half):
    a = np.radians(np.linspace(-half, half, 13))
    points = [(b * r1 * math.cos(t), r1 * math.sin(t)) for t in a] + [(b * r0 * math.cos(t), r0 * math.sin(t)) for t in a[::-1]]
    return points if b > 0 else points[::-1]


def front_iron(material):
    part = Big("Iron", material)
    part.grid(lathe([(-0.27, 0.0001), (-0.27, 0.99), (-0.30, 1.03), (-0.50, 1.03), (-0.56, 0.96), (-0.56, 0.0001)], 96, 0.008), 0.6, ring=True)
    part.grid(lathe([(-1.00, 0.0001), (-1.00, 0.56), (-1.03, 0.61), (-1.10, 0.61), (-1.12, 0.57), (-1.12, 0.44), (-1.02, 0.40), (-1.02, 0.0001)], 64, 0.006), 0.5, ring=True)
    wheel_arms(part, FRONT_WHEELS)
    for b in (-1, 1):
        rolled(part, paw(b, 1.115, 1.165, 28), (-0.66, 0, 0), (-0.30, 0, 0), 0, 0.010, 0.8)
        for t in (-20, 0, 20):  # ribs across the back of a paw
            c, s = math.cos(math.radians(t)), math.sin(math.radians(t))
            part.solid(block((0.30, 0.07, 0.045), 0.008, 1), (-0.48, b * 1.095 * c, 1.095 * s), (b * t, 0, 0), 0.5)
        part.solid(block((0.16, 0.20, 0.16), 0.014), (-0.66, b * 0.86, 0.12), wear=0.4)
        bar(part, (-0.66, b * 0.90, 0.12), (-0.52, b * 1.08, 0.04), 0.09, 0.13, 0.012, 0.6)
    return part.build()


def front_orange(material):
    part = Big("Orange", material)
    hull(part, [(-0.54, 1.0), (-0.92, 1.0), (-1.05, 0.76)])
    return part.build()


def front_steel(material):
    part = Big("Steel", material)
    for _, a, c in around(28, 0.11):
        if not 0.40 < abs(c) < 0.90:  # the hull's corners are there
            screwed(part, 0.018, (-0.559, 0.935 * a, 0.935 * c), (0, 0, 180))
    for b in (-1, 1):
        for t in (-21, -7, 7, 21):  # claws
            c, s = math.cos(math.radians(t)), math.sin(math.radians(t))
            tapered(part, (-0.34, b * 1.150 * c, 1.150 * s), (-0.02, b * 1.205 * c, 1.205 * s), [(0, 0.0001), (0, 0.052), (0.30, 0.056), (0.72, 0.034), (1.0, 0.007), (1.0, 0.0001)], 12, 1.0)
        spoke(part, (-0.90, b * 0.84, -0.14), (-0.50, b * 1.085, -0.10), 0.022, 1.0)
        for x in (-0.60, -0.86):
            screwed(part, 0.020, (x, b * 0.802, 0.36), (0, 0, 90 * b))
    return part.build()


def front_teal(material):
    part = Big("Teal", material)
    for y in (-0.25, 0.25):
        motor(part, (-0.76, y, 0.905), (0, 0, 180), 0.112, 0.44)
        part.solid(block((0.24, 0.17, 0.05), 0.008), (-0.76, y, 0.812))
    for b in (-1, 1):
        tube(part, (-0.96, b * 0.80, -0.146), (-0.72, b * 0.948, -0.122), 0.042)
    return part.build()


def front_dark(material):
    part = Big("Dark", material)
    for y in (-0.25, 0.25):
        part.grid(pipe([(-0.93, y, 0.90), (-1.00, y, 0.91), (-1.05, y * 0.9, 0.83), (-1.02, y * 0.8, 0.70), (-0.96, y * 0.8, 0.62)], 0.024, 40, 10, 6), ring=True)
    for b in (-1, 1):
        tapered(part, (-0.42, b * 0.55, 0.985), (-0.22, b * 0.55, 0.985), [(0, 0.0001), (0, 0.050), (0.45, 0.088), (1.0, 0.088), (1.0, 0.070), (0.92, 0.0001)], 24, 0.4)
    return part.build()


def front_warning(material):
    part = Big("Warning", material)
    part.grid(lathe([(-0.45, 1.024), (-0.45, 1.037), (-0.35, 1.037), (-0.35, 1.024)], 96, 0.002, light=True), ring=True)
    return part.build()


def front_lights(material):
    part = Big("Lights", material)
    for b in (-1, 1):
        tapered(part, (-0.24, b * 0.55, 0.985), (-0.218, b * 0.55, 0.985), [(0, 0.0001), (0, 0.068), (1.0, 0.060), (1.0, 0.0001)], 24)
    return part.build()


# ---------------------------------------------------------------- the rear: the hold, and the door it is emptied through
TAIL, DOOR = -1.38, -0.05


def rear_orange(material):
    part = Big("Orange", material)
    hull(part, [(-0.12, 0.70), (-0.27, 1.0), (-1.25, 1.0), (-1.35, 0.90)])
    return part.build()


def rear_iron(material):
    part = Big("Iron", material)
    for x in (-0.34, -0.76, -1.19):
        band(part, x, 0.055)
    band(part, TAIL + 0.022, 0.044, 0.93)
    part.grid(lathe([(0.02, 0.0001), (0.02, 0.44), (-0.12, 0.60), (-0.15, 0.60), (-0.15, 0.0001)], 64, 0.006), 0.5, ring=True)
    wheel_arms(part, REAR_WHEELS)
    for b in (-1, 1):  # hooks to pull it out by
        part.grid(pipe([(TAIL + 0.01, b * 0.44, -0.24), (TAIL - 0.07, b * 0.44, -0.24), (TAIL - 0.085, b * 0.44, -0.30), (TAIL - 0.07, b * 0.44, -0.36), (TAIL + 0.01, b * 0.44, -0.36)], 0.020, 40, 12, 4), 0.8, ring=True)
    return part.build()


def rear_steel(material):
    part = Big("Steel", material)
    part.grid(moved(lathe([(0.0, 0.0001), (0.0, 0.300), (0.035, 0.300), (0.035, 0.235), (0.095, 0.235), (0.095, 0.205), (0.050, 0.200), (0.050, 0.0001)], 48, 0.005), (TAIL + 0.002, 0, DOOR), (0, 0, 180)), 0.7, ring=True)
    for turn, a, c in around(12, 0.26):
        screwed(part, 0.014, (TAIL - 0.032, 0.268 * a, DOOR + 0.268 * c), (0, 0, 180))
    for b in (-1, 1):  # rails to hold on to
        rail = smooth_path([(-0.40, b * 0.52, 0.80), (-0.40, b * 0.56, 0.90), (-0.76, b * 0.56, 0.90), (-1.13, b * 0.56, 0.90), (-1.13, b * 0.52, 0.80)], 50, 3)
        part.grid(sweep(rail, squared(0.015, 0.015, 2.0, 10), (0, 1, 0.2)), 0.9, ring=True)
        for x in (-0.42, -1.10):
            for z in (0.02, 0.36):
                screwed(part, 0.016, (x, b * 0.802, z), (0, 0, 90 * b))
    return part.build()


def rear_teal(material):
    part = Big("Teal", material)
    for b in (-1, 1):
        part.solid(plate(box(-0.165, 0.165, -0.17, 0.17, 0.03), 0.10, 0.012), (-0.55, b * 0.815, 0.19), FRONT, 0.4)
        part.solid(plate(box(-0.170, 0.170, -0.17, 0.17, 0.03), 0.10, 0.012), (-0.97, b * 0.815, 0.19), FRONT, 0.4)
    part.grid(standing([(0.79, 0.0001), (0.79, 0.225), (0.865, 0.225), (0.880, 0.205), (0.850, 0.190), (0.850, 0.0001)], (-0.55, 0, 0), 48, 0.005), 0.4, ring=True)
    return part.build()


def rear_cream(material):
    part = Big("Cream", material)
    part.solid(plate(box(-0.13, 0.13, -0.24, 0.24, 0.025), 0.11, 0.012), (-0.975, 0, 0.845), wear=0.4)
    part.solid(plate(box(-0.235, 0.235, -0.085, 0.085, 0.018), 0.035, 0.006), (TAIL - 0.014, 0, 0.520), SIDE, 0.4)
    return part.build()


def rear_dark(material):
    part = Big("Dark", material)
    folds = [(0.17, 0.30)]
    for n in range(5):
        folds += [(0.15 - n * 0.055, 0.47), (0.125 - n * 0.055, 0.40)]
    part.grid(lathe(folds + [(-0.13, 0.30)], 64, 0.008), 0.3, ring=True)
    for b in (-1, 1):
        for x in (-0.55, -0.97):
            for n in range(5):
                part.solid(block((0.24, 0.030, 0.012), 0.003, 1), (x, b * 0.868, 0.08 + n * 0.055), (b * 38, 0, 0))
    for n in range(4):  # the fan behind its grille
        part.solid(block((0.37, 0.022, 0.012), 0.003, 1), (-0.55, 0, 0.862), (0, 0, n * 45), 0.3)
    part.solid(plate(box(-0.205, 0.205, -0.055, 0.055, 0.012), 0.010, 0.002, 1), (TAIL - 0.034, 0, 0.520), SIDE)
    for y in (-0.14, 0.0, 0.14):
        disc(part, (-0.975 + 0.045, y, 0.905), 0.026, 0.024, UP, 16, 0.003)
    return part.build()


def rear_warning(material):
    part = Big("Warning", material)
    for b in (-1, 1):
        part.solid(plate(box(-0.38, 0.38, -0.035, 0.035), 0.016, 0.004, 1), (-0.76, b * 0.806, -0.045), FRONT)
        part.solid(plate(box(-0.10, 0.10, -0.115, 0.115, 0.012), 0.016, 0.004, 1), (TAIL - 0.006, b * 0.52, 0.19), SIDE)
    return part.build()


def gauge(n):
    def make(material):
        part = Big(f"Lamp{n}", material)
        part.solid(plate(box(-0.036, 0.036, -0.036, 0.036, 0.008), 0.016, 0.003, 1), (TAIL - 0.040, -0.144 + n * 0.096, 0.520), SIDE)
        return part.build()
    return make


def rear_lights(material):
    part = Big("Tail", material)
    for b in (-1, 1):
        tapered(part, (TAIL - 0.005, b * 0.52, 0.385), (TAIL - 0.045, b * 0.52, 0.385), [(0, 0.0001), (0, 0.044), (0.7, 0.044), (1.0, 0.030), (1.0, 0.0001)], 20)
    return part.build()


# ---------------------------------------------------------------- a wheel
def wheel_iron(material):
    part = Big("Iron", material)
    part.grid(moved(lathe([(-0.085, 0.10), (-0.100, 0.20), (-0.095, 0.262), (0.095, 0.262), (0.100, 0.20), (0.085, 0.10), (0.020, 0.09), (-0.020, 0.09), (-0.085, 0.10)], 48, 0.005), (0, 0, 0), (0, 0, 90)), 0.6, ring=True)
    points, faces = block((0.205, 0.038, 0.058), 0.008, 1)
    for n in range(16):
        lean = moved(points, (0, 0, 0.276), (0, 0, 14))
        part.solid((moved(moved(lean, (0, 0, 0), (n * 22.5, 0, 0)), (0, 0, 0), (0, 0, 90)), faces), wear=1.0)
    return part.build()


def wheel_orange(material):
    part = Big("Orange", material)
    part.grid(moved(lathe([(-0.075, 0.0001), (-0.075, 0.115), (-0.060, 0.130), (0.060, 0.130), (0.075, 0.115), (0.075, 0.0001)], 32, 0.005), (0, 0, 0), (0, 0, 90)), 0.5, ring=True)
    return part.build()


def wheel_steel(material):
    part = Big("Steel", material)
    for b in (-1, 1):
        for _, a, c in around(6):
            screwed(part, 0.014, (0.085 * a, b * 0.074, 0.085 * c), (0, 0, 90 * b))
        disc(part, (0, b * 0.082, 0), 0.040, 0.030, LOOK, 18, 0.004, 0.8)
    return part.build()


# ---------------------------------------------------------------- the station
LEG, KNEE, RIDGE, TOP = 1.36, 2.15, 0.86, 2.72  # its ribs stand this far out, bend here, and are this wide and high at the top
RIBS = (-1.62, 0.16)
BOX, CASE = 0.61, 3.05  # the middle of the elevator, and its top
DRUM = (1.70, -0.72, 0.72)
DOCK = HOME[2] + DOOR


def station_orange(material):
    part = Big("Orange", material)
    beam = eye(0.13, 0.15, 0.016, 0.012)
    for y in RIBS:
        for a in (-1, 1):
            rolled(part, beam, (a * LEG, y, 0.02), (a * LEG, y, KNEE), 90, 0.003, 0.3)
            rolled(part, beam, (a * LEG, y, KNEE - 0.02), (a * RIDGE, y, TOP + 0.01), 0, 0.003, 0.3)
        rolled(part, beam, (-RIDGE - 0.02, y, TOP), (RIDGE + 0.02, y, TOP), 0, 0.003, 0.3)
    for a in (-1, 1):
        for x, z in ((LEG, KNEE), (RIDGE, TOP)):
            bar(part, (a * (x - 0.01), RIBS[0] - 0.16, z), (a * (x - 0.01), RIBS[1] + 0.16, z), 0.075, 0.090, 0.008, 0.3)
        rolled(part, ell(0.065), (a * (LEG + 0.01), RIBS[0], 1.42), (a * (LEG + 0.01), RIBS[1], 2.06), 0)
        rolled(part, ell(0.065), (a * (LEG - 0.03), RIBS[1], 1.42), (a * (LEG - 0.03), RIBS[0], 2.06), 180)
    # the elevator's case
    part.solid(plate(box(-0.27, 0.27, -0.14, 0.14, 0.03), CASE - 0.24, 0.010), (0, BOX, (CASE + 0.24) / 2), wear=0.4)
    for b in (-1, 1):  # the drum's stand
        bar(part, (DRUM[0] - 0.36, DRUM[1] + b * 0.33, 0.06), (DRUM[0], DRUM[1] + b * 0.33, DRUM[2]), 0.05, 0.09, 0.008, 0.4)
        bar(part, (DRUM[0] + 0.36, DRUM[1] + b * 0.33, 0.06), (DRUM[0], DRUM[1] + b * 0.33, DRUM[2]), 0.05, 0.09, 0.008, 0.4)
    hopper_orange(part)
    return part.build()


def station_iron(material):
    part = Big("Iron", material)
    for a in (-1, 1):
        rolled(part, eye(0.20, 0.34), (a * 0.98, -1.95, 0.13), (a * 0.98, 2.56, 0.13))
        for y in (BACK - 0.52, BACK + 0.52):
            for s in (-1, 1):
                part.solid(block((0.085, 0.016, 0.292), 0.002), (a * 0.98 + s * 0.052, y, 0.13))
            part.solid(block((0.27, 0.27, 0.022), 0.004), (a * 0.98, y, 0.311))
        for y in RIBS:
            part.solid(block((0.34, 0.30, 0.030), 0.005), (a * LEG, y, 0.030))
            bar(part, (a * 1.06, y, 0.17), (a * LEG, y, 0.17), 0.10, 0.10, 0.006)
            part.solid(plate([(-0.18, 0), (0.0, 0), (0.0, 0.34), (-0.05, 0.34)], 0.018, 0.003, 1) if a > 0 else plate([(0.0, 0), (0.18, 0), (0.05, 0.34), (0.0, 0.34)], 0.018, 0.003, 1), (a * (LEG - 0.06), y, 0.045), FRONT)
            for x, z in ((LEG, KNEE), (RIDGE, TOP)):  # plates over the bends
                for s in (-1, 1):
                    part.solid(plate(box(-0.10, 0.10, -0.10, 0.10, 0.03), 0.014, 0.003, 1), (a * (x - 0.02), y + s * 0.074, z - 0.045), (90, a * (24 if z == KNEE else 66), 0), 0.4)
    for y in (-1.78, -0.60, 0.46, 1.06, 2.40):
        rolled(part, eye(0.13, 0.20), (-0.972, y, 0.10), (0.972, y, 0.10))
    for z in (0.62, 1.62, 2.32, CASE - 0.03):  # flanges round the elevator
        part.solid(plate(box(-0.305, 0.305, -0.17, 0.17, 0.03), 0.030, 0.004, 1), (0, BOX, z), wear=0.4)
    part.solid(plate(box(-0.25, 0.25, -0.13, 0.13, 0.03), 0.16, 0.012), (0, BOX, CASE + 0.06), wear=0.4)
    part.grid(moved(lathe([(0, 0.24), (0, 0.33), (0.035, 0.33), (0.050, 0.30), (0.050, 0.24), (0, 0.24)], 48, 0.004), (0, BOX - 0.135, DOCK), LOOK), 0.6, ring=True)
    for b in (-1, 1):  # the drum's cheeks
        part.grid(moved(lathe([(-0.014, 0.0001), (-0.014, 0.10), (-0.012, 0.50), (-0.020, 0.53), (0.0, 0.545), (0.020, 0.53), (0.012, 0.50), (0.014, 0.10), (0.014, 0.0001)], 56, 0.004), (DRUM[0], DRUM[1] + b * 0.235, DRUM[2]), LOOK), 0.6, ring=True)
        for n in range(6):
            t = math.radians(n * 60)
            spoke(part, (DRUM[0] + 0.10 * math.cos(t), DRUM[1] + b * 0.256, DRUM[2] + 0.10 * math.sin(t)), (DRUM[0] + 0.50 * math.cos(t), DRUM[1] + b * 0.256, DRUM[2] + 0.50 * math.sin(t)), 0.018, 0.6, 10)
    hopper_iron(part)
    return part.build()


def station_steel(material):
    part = Big("Steel", material)
    for a in (-1, 1):  # what its wheels stand on
        part.solid(block((0.26, 2.42, 0.026), 0.005), (a * 0.79, -0.74, 0.138), (0, -a * CANT, 0), 1.0)
    # the spout from the elevator into the hopper
    slope = -38.0
    part.solid(plate(box(-0.22, 0.22, 0, 0.74), 0.016, 0.002, 1), (0, BOX + 0.13, CASE - 0.30), (slope, 0, 0), 0.9)
    for a in (-1, 1):
        side = plate([(0, 0), (0.74, 0), (0.74, 0.14), (0, 0.25)], 0.014, 0.002, 1)
        part.solid((moved(moved(side[0], (0, 0, 0), SIDE), (a * 0.222, 0, 0)), side[1]), (0, BOX + 0.13, CASE - 0.30), (slope, 0, 0), 0.7)
    disc(part, DRUM, 0.045, 0.80, LOOK, 20, 0.005, 0.8)
    for a in (-1, 1):
        for z in (0.45, 0.85, 1.40, 1.90, 2.60):
            for y in (-0.10, 0.10):
                screwed(part, 0.012, (a * 0.271, BOX + y, z), (0, 0, 0 if a > 0 else 180))
        for y in RIBS:
            for dx in (-0.12, 0.12):
                for dy in (-0.10, 0.10):
                    screwed(part, 0.016, (a * LEG + dx, y + dy, 0.046), UP)
    for _, c, s in around(10, 0.31):
        screwed(part, 0.013, (0.290 * c, BOX - 0.182, DOCK + 0.290 * s), (0, 0, -90))
    hopper_steel(part)
    return part.build()


def station_teal(material):
    part = Big("Teal", material)
    long = RIBS[1] - RIBS[0] + 0.50
    middle = (RIBS[0] + RIBS[1]) / 2
    part.solid(corrugated(2 * RIDGE + 0.06, long), (0, middle, TOP + 0.115), (90, 0, 0), 0.3)
    across, tilt = math.hypot(LEG - RIDGE, TOP - KNEE), math.degrees(math.atan2(TOP - KNEE, LEG - RIDGE))
    for a in (-1, 1):
        part.solid(corrugated(across + 0.12, long), (a * ((LEG + RIDGE) / 2 + 0.075), middle, (TOP + KNEE) / 2 + 0.075), (90, a * tilt, 0), 0.3)
    motor(part, (0.47, BOX, CASE + 0.02), (0, 0, 180), 0.115, 0.42)
    hopper_teal(part)
    return part.build()


CABINET = (-1.66, -0.70, 0.98)


def station_cream(material):
    part = Big("Cream", material)
    part.solid(plate(box(-0.17, 0.17, -0.46, 0.46, 0.03), 1.36, 0.014), CABINET, wear=0.3)
    part.solid(plate(box(-0.195, 0.195, -0.485, 0.485, 0.03), 0.040, 0.008), (CABINET[0], CABINET[1], 1.675), wear=0.4)
    return part.build()


def station_dark(material):
    part = Big("Dark", material)
    x, y, z = CABINET
    part.solid(plate(box(-0.13, 0.13, -0.50, 0.50), 0.26, 0.006, 1), (x, y, 0.16))
    for b in (-0.225, 0.225):  # its doors, with slits and a handle
        part.solid(plate(eye(0.43, 1.22, 0.010, 0.010), 0.004, 0), (x - 0.1715, y + b, z), SIDE)
        for n in range(6):
            part.solid(block((0.026, 0.30, 0.012), 0.003, 1), (x - 0.172, y + b, 0.50 + n * 0.055), (0, -38, 0))
        spoke(part, (x - 0.195, y + b * 0.28, z - 0.09), (x - 0.195, y + b * 0.28, z + 0.09), 0.012, 0.6, 10)
    part.solid(plate(box(-0.12, 0.12, -0.075, 0.075, 0.010), 0.010, 0.002, 1), (x - 0.174, y + 0.225, 1.40), SIDE)
    # the cable, on its drum and over to the cabinet
    line = [(-0.215, 0.0001), (-0.215, 0.28)]
    for n in range(9):
        q = -0.205 + n * 0.0456
        line += [(q + 0.004, 0.372), (q + 0.0228, 0.398), (q + 0.0416, 0.372)]
    part.grid(moved(lathe(line + [(0.215, 0.28), (0.215, 0.0001)], 48, 0.004, light=True), DRUM, LOOK), 0.3, ring=True)
    part.grid(pipe([(1.50, -0.72, 1.06), (1.42, -0.60, 1.60), (1.40, -0.55, 2.04), (0.92, -0.50, 2.58), (0.0, -0.46, 2.60), (-0.92, -0.50, 2.58), (-1.42, -0.60, 2.04), (-1.62, -0.66, 1.86), (-1.66, -0.70, 1.66)], 0.020, 120, 10, 8), ring=True)
    part.grid(pipe([(0.60, BOX, CASE - 0.10), (0.62, BOX, 2.86), (0.42, BOX, 2.60), (0.32, BOX, 2.30), (0.32, BOX, 0.90), (0.60, 0.40, 0.40), (0.98, 0.30, 0.33)], 0.016, 100, 10, 8), ring=True)
    part.grid(moved(lathe([(-0.012, 0.19), (-0.012, 0.262), (0.040, 0.246), (0.040, 0.206), (-0.012, 0.19)], 40, 0.004), (0, BOX - 0.180, DOCK), LOOK), 0.6, ring=True)
    for a in (-1, 1):  # the lamps' housings
        part.solid(plate(box(-0.15, 0.15, -0.085, 0.085, 0.02), 0.11, 0.010), (a * 0.58, RIBS[0] - 0.15, TOP - 0.15), (90 - 24, 0, 0), 0.4)
    part.grid(standing([(TOP + 0.13, 0.0001), (TOP + 0.13, 0.085), (TOP + 0.20, 0.080), (TOP + 0.20, 0.0001)], (0, RIBS[0] + 0.04, 0), 24, 0.004), ring=True)
    return part.build()


def station_warning(material):
    part = Big("Warning", material)
    part.solid(block((2 * RIDGE - 0.10, 0.022, 0.13), 0.005), (0, RIBS[0] - 0.085, TOP))
    for a in (-1, 1):
        part.solid(block((0.135, 0.022, 0.62), 0.005), (a * LEG, RIBS[0] - 0.085, 0.80))
        part.solid(block((0.19, 0.030, 0.30), 0.005), (a * 0.98, -1.965, 0.13))
    return part.build()


def station_status(material):
    part = Big("Status", material)
    part.grid(standing([(1.690, 0.0001), (1.690, 0.040), (1.765, 0.036), (1.785, 0.0001)], (CABINET[0], CABINET[1], 0), 20, 0.004), ring=True)
    return part.build()


def station_lights(material):
    part = Big("Lights", material)
    for a in (-1, 1):
        part.solid(plate(box(-0.125, 0.125, -0.062, 0.062, 0.015), 0.012, 0.003, 1), (a * 0.58, RIBS[0] - 0.202, TOP - 0.173), (90 - 24, 0, 0))
    return part.build()


def station_beacon(material):
    part = Big("Beacon", material)
    part.grid(standing([(TOP + 0.19, 0.0001), (TOP + 0.19, 0.062), (TOP + 0.30, 0.056), (TOP + 0.335, 0.030), (TOP + 0.34, 0.0001)], (0, RIBS[0] + 0.04, 0), 24, 0.005), ring=True)
    return part.build()


AMBER, WHITE, RED, GREEN = (1.0, 0.45, 0.09), (1.0, 0.80, 0.52), (1.0, 0.10, 0.05), (0.15, 1.0, 0.35)
MODELS = {  # what each model is made of, what shines on it, and how wide its picture is
    "MoleCutter": (((cutter_iron, "iron"), (cutter_orange, "orange"), (cutter_steel, "steel"), (cutter_dark, "dark")), (), 1024),
    "MoleFront": (((front_iron, "iron"), (front_orange, "orange"), (front_steel, "steel"), (front_teal, "teal"), (front_dark, "dark"), (front_warning, "warning")), ((front_lights, ("M_MoleLight", WHITE, 6.0)),), 2048),
    "MoleRear": (((rear_iron, "iron"), (rear_orange, "orange"), (rear_steel, "steel"), (rear_teal, "teal"), (rear_cream, "cream"), (rear_dark, "dark"), (rear_warning, "warning")),
        tuple((gauge(n), (f"M_MoleLamp{n + 1}", AMBER, 5.0)) for n in range(4)) + ((rear_lights, ("M_MoleTail", RED, 5.0)),), 2048),
    "MoleWheel": (((wheel_iron, "iron"), (wheel_orange, "orange"), (wheel_steel, "steel")), (), 512),
    "MoleStation": (((station_iron, "iron"), (station_orange, "orange"), (station_steel, "steel"), (station_teal, "teal"), (station_cream, "cream"), (station_dark, "dark"), (station_warning, "warning")),
        ((station_status, ("M_MoleStatus", GREEN, 5.0)), (station_lights, ("M_MoleFlood", WHITE, 6.0)), (station_beacon, ("M_MoleBeacon", AMBER, 5.0))), 4096)}
VIEWS = (("pit", (2.6, -7.0, 1.7), (0.1, -1.2, 1.35), 30), ("side", (6.0, -2.4, 2.2), (0, -0.3, 1.4), 30), ("back", (-4.4, 4.6, 2.9), (0, 0.4, 1.5), 28),
    ("mole", (6.6, -8.4, 2.2), (4.75, -5.2, 1.05), 32), ("belly", (6.9, -6.6, 0.5), (4.7, -5.2, 0.95), 32), ("tail", (1.4, -7.6, 1.9), (4.0, -5.2, 1.1), 32), ("face", (8.8, -5.6, 1.5), (5.6, -5.2, 1.2), 34), ("spout", (-2.4, 3.6, 3.8), (0, 0.9, 2.5), 36))
LAMP = ((1.0, 0.80, 0.52), 25, (0.4, -2.4, 2.2))


def put(objects, m):
    for o in objects:
        o.matrix_world = m


if arguments()[1] == "look":
    from mathutils import Matrix
    fresh()
    paints, parts, plain = {}, [], []
    S = Big.small
    home = Matrix.Translation([c * S for c in HOME]) @ Matrix.Rotation(math.radians(-90), 4, "Z")
    beside = Matrix.Translation([5.6 * S, -5.2 * S, 1.12 * S])  # another one that stands in front of it
    for name in MODELS:
        body, shining = built(MODELS[name], paints, COATS)
        parts, plain = parts + body, plain + shining
        everything = body + shining
        if name == "MoleStation":
            continue
        joint = Matrix.Translation([JOINT * S, 0, 0])
        places = [Matrix.Identity(4)] if name in ("MoleCutter", "MoleFront") else [joint] if name == "MoleRear" else [
            Matrix.Translation([x * S, b * WHEEL[0] * S, WHEEL[1] * S]) @ Matrix.Rotation(math.radians(b * CANT), 4, "X") for x in FRONT_WHEELS + tuple(JOINT + x for x in REAR_WHEELS) for b in (-1, 1)]
        here = [root @ place for root in (home, beside) for place in places]
        for n, m in enumerate(here):
            these = everything if n == 0 else [o.copy() for o in everything]
            for o in these if n else ():
                bpy.context.collection.objects.link(o)
            put(these, m)
    machine("Mole", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("ONLY", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(MODELS[name], paints, COATS)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
