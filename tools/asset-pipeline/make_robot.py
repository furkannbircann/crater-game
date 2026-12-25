"""Models the robot that a player is in the eyes of the others.

blender -b --factory-startup -P make_robot.py -- <out dir> look [tool.glb ...]
blender -b --factory-startup -P make_robot.py -- <out dir> bake
    ONLY picks some of the pictures, or some of the designs

Metres. It looks along -Y, its left is +X and Z is up. Every piece hangs on one bone and does not bend. The bones are where those of a grown
person are: robot_bones.json has them at rest, and in a few poses for the pictures. In the game KraterRobot.cpp moves them.

A design is a set of pieces and a set of coats, baked into one model. The bones have the same names in all of them, so the game can put any
design on. bake: the textures, and SKM_Robot<design>.glb for import_robot.py.
"""
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.append(HERE)
import krater_model
from krater_model import *

Big.small = 1 / 4
_crisp = krater_model.crisp
krater_model.crisp = lambda profile, b=0.0009, light=False: _crisp(profile, b, True)  # others see it from some metres away: fewer points do
POSES = {pose: {bone: (np.array(v[0]), np.array(v[1:])) for bone, v in bones.items()} for pose, bones in json.load(open(os.path.join(HERE, "robot_bones.json"))).items()}
REST = POSES["rest"]
BACKWARDS = (0, 0, 90)  # turns a round piece to look along +Y


def at(bone):
    return REST[bone][0].copy()


class Kit(dict):
    """The parts of one piece, one for each coat that it needs."""

    def __missing__(self, coat):
        self[coat] = Big(coat, None)
        return self[coat]


def upright(part, stations, y=0.0, sides=72, b=0.010, wear=0.2):
    """A body from heights, half depths, half widths and how square it is."""
    part.grid(moved(loft([(z, deep, wide, 0, n) for z, deep, wide, n in stations], sides, b), (0, y, 0), UP), wear, ring=True)


def facing(ahead, across):
    """The turn that brings X to one direction, and Y as near as can be to another."""
    x = ahead / np.linalg.norm(ahead)
    z = np.cross(x, across)
    z /= np.linalg.norm(z)
    return [math.degrees(a) for a in Matrix(np.stack([x, np.cross(z, x), z], 1).tolist()).to_euler("XYZ")]


def round_plate(part, w, h, r, thick, place, turn=FRONT, bevel=0.005, wear=0.2):
    part.solid(plate(box(-w, w, -h, h, r), thick, bevel, 3), place, turn, wear)


# ---------------------------------------------------------------- the pieces
def head(k):
    y = -0.010
    upright(k["face"], [(1.600, 0.001, 0.001, 4), (1.600, 0.108, 0.122, 4), (1.632, 0.140, 0.156, 4.2), (1.740, 0.150, 0.170, 4.2), (1.835, 0.144, 0.164, 4.2), (1.850, 0.120, 0.140, 4), (1.850, 0.001, 0.001, 4)], y)
    round_plate(k["iron"], 0.146, 0.074, 0.060, 0.030, (0, y - 0.146, 1.742), bevel=0.008)
    round_plate(k["dark"], 0.132, 0.060, 0.050, 0.020, (0, y - 0.156, 1.742))
    for s in (-1, 1):
        round_plate(k["eyes"], 0.0235, 0.036, 0.0232, 0.010, (s * 0.058, y - 0.1655, 1.742), bevel=0.003)
        ear = [(0.0, 0.0001), (0.0, 0.076), (0.022, 0.076), (0.030, 0.062), (0.030, 0.0001)]
        side = (0, 0, 0 if s > 0 else 180)
        k["iron"].grid(moved(lathe(ear, 40, 0.003), (s * 0.160, y, 1.735), side), 0.3, ring=True)
        k["second"].grid(moved(lathe([(0.0, 0.0001), (0.0, 0.050), (0.018, 0.047), (0.026, 0.034), (0.026, 0.0001)], 36, 0.004), (s * 0.186, y, 1.735), side), 0.3, ring=True)
    round_plate(k["dark"], 0.058, 0.020, 0.010, 0.012, (0, y - 0.142, 1.640), bevel=0.003)
    for n in range(5):
        k["steel"].solid(block((0.007, 0.012, 0.030), 0.002), (-0.040 + n * 0.020, y - 0.148, 1.640))
    # a hard hat with ribs, and the lamp on it
    tilt = (5, 0, 0)
    hat = lambda points: moved(points, (0, y + 0.006, 1.812), tilt)
    dome = [(0.0, 0.0001), (0.0, 0.205), (0.010, 0.214), (0.020, 0.208), (0.026, 0.186), (0.052, 0.181), (0.084, 0.160), (0.108, 0.120), (0.121, 0.068), (0.125, 0.0001)]
    k["second"].grid(hat(moved(lathe(dome, 64, 0.004), (0, 0, 0), UP)), 0.35, ring=True)
    for x in (-0.055, 0, 0.055):
        a = np.linspace(0.24, math.pi - 0.10, 26)
        far = math.sqrt(0.183 ** 2 - x * x)
        k["second"].grid(hat(sweep(np.stack([np.full(26, x), far * np.cos(a), 0.022 + 0.108 * far / 0.183 * np.sin(a)], -1), squared(0.011, 0.008, 3, 12), (1, 0, 0))), 0.5, ring=True)
    k["iron"].solid(block((0.085, 0.050, 0.030), 0.006), (0, y - 0.180, 1.862), (12, 0, 0))
    k["iron"].grid(moved(lathe([(0.0, 0.0001), (0.0, 0.034), (0.020, 0.048), (0.058, 0.052), (0.064, 0.048), (0.064, 0.040), (0.050, 0.038), (0.050, 0.0001)], 40, 0.003), (0, y - 0.178, 1.884), (0, 6, -90)), 0.3, ring=True)
    k["lamp"].grid(moved(lathe([(0.048, 0.0001), (0.048, 0.039), (0.056, 0.036), (0.064, 0.022), (0.066, 0.0001)], 32, 0.002), (0, y - 0.178, 1.884), (0, 6, -90)), ring=True)
    spoke(k["steel"], (0.196, y + 0.030, 1.770), (0.226, y + 0.050, 1.930), 0.0055)
    ball(k["eyes"], (0.226, y + 0.050, 1.935), 0.016)


def neck(k):
    for n in range(5):
        z = 1.478 + n * 0.028
        k["dark"].grid(standing([(z - 0.015, 0.058), (z - 0.006, 0.078), (z + 0.006, 0.078), (z + 0.015, 0.058)], (0, 0.004, 0), 32, 0.003), ring=True)
    k["steel"].grid(standing([(1.44, 0.0001), (1.44, 0.055), (1.63, 0.055), (1.63, 0.0001)], (0, 0.004, 0), 24, 0.003), ring=True)


def chest(k):
    y = 0.0
    upright(k["main"], [(1.120, 0.001, 0.001, 3.4), (1.120, 0.112, 0.150, 3.4), (1.165, 0.142, 0.186, 3.6), (1.290, 0.160, 0.208, 3.6), (1.400, 0.150, 0.186, 3.6), (1.452, 0.116, 0.140, 3.2), (1.452, 0.001, 0.001, 3)], y)
    k["iron"].grid(standing([(1.440, 0.0001), (1.440, 0.102), (1.474, 0.096), (1.482, 0.080), (1.482, 0.0001)], (0, 0.004, 0), 48, 0.004), 0.3, ring=True)
    for s in (-1, 1):
        k["iron"].grid(moved(lathe([(0.0, 0.0001), (0.0, 0.082), (0.030, 0.074), (0.030, 0.0001)], 40, 0.004), (s * 0.150, 0.020, 1.415), (0, -18, 0 if s > 0 else 180)), 0.3, ring=True)
    # its plate: a strip of lights, a gauge and vents
    round_plate(k["second"], 0.128, 0.094, 0.026, 0.040, (0, -0.152, 1.312), bevel=0.010, wear=0.3)
    round_plate(k["dark"], 0.030, 0.060, 0.010, 0.012, (0.066, -0.172, 1.318), bevel=0.003)
    for n in range(4):
        round_plate(k["eyes"], 0.020, 0.0095, 0.004, 0.008, (0.066, -0.179, 1.279 + n * 0.0262), bevel=0.002)
    k["steel"].grid(moved(lathe([(0, 0.036), (0, 0.048), (0.014, 0.048), (0.014, 0.040), (0.004, 0.036), (0, 0.036)], 36, 0.002), (-0.048, -0.171, 1.336), LOOK), 0.4, ring=True)
    k["face"].grid(moved(lathe([(0, 0.0001), (0, 0.040), (0.005, 0.040), (0.005, 0.0001)], 32, 0.001), (-0.048, -0.170, 1.336), LOOK), ring=True)
    spoke(k["dark"], (-0.048, -0.1768, 1.336), (-0.024, -0.1768, 1.356), 0.0028)
    for n in range(3):
        k["dark"].solid(block((0.078, 0.010, 0.009), 0.003), (-0.048, -0.172, 1.250 + n * 0.018))
    for x in (-0.110, 0.110):
        for z in (-0.076, 0.076):
            screwed(k["steel"], 0.0095, (x, -0.172, 1.312 + z), LOOK)
    k["stripes"].solid(plate(box(-0.128, 0.128, -0.020, 0.020, 0.008), 0.022, 0.005), (0, -0.147, 1.186), FRONT)


def pack(k):
    """The bag with the ore, and the jetpack under it."""
    y = 0.248
    upright(k["main"], [(1.130, 0.001, 0.001, 5), (1.130, 0.086, 0.150, 5), (1.160, 0.098, 0.168, 6), (1.440, 0.106, 0.180, 6), (1.440, 0.001, 0.001, 5)], y)
    k["iron"].grid(moved(loft([(1.425, 0.100, 0.172, 0, 6), (1.425, 0.116, 0.190, 0, 6), (1.470, 0.120, 0.194, 0, 6), (1.470, 0.098, 0.172, 0, 6), (1.436, 0.096, 0.170, 0, 6)], 72, 0.004), (0, y, 0), UP), 0.4, ring=True)
    k["stripes"].grid(moved(loft([(1.190, 0.096, 0.166, 0, 6), (1.190, 0.106, 0.176, 0, 6), (1.236, 0.108, 0.178, 0, 6), (1.236, 0.098, 0.168, 0, 6)], 72, 0.003), (0, y, 0), UP), 0.4, ring=True)
    r = np.random.default_rng(5)
    for n in range(26):  # the ore: lumps, and a crystal here and there
        x, d = r.uniform(-0.135, 0.135), r.uniform(-0.065, 0.065)
        size = r.uniform(0.036, 0.062)
        high = 1.452 + 0.050 * (1 - (x / 0.15) ** 2) * (1 - (d / 0.09) ** 2)
        bright = n % 7 == 3
        k["crystal" if bright else "ore"].solid(block((size * (0.55 if bright else 1), size * (0.55 if bright else 0.9), size * (1.7 if bright else 0.8)), size * 0.22, 1), (x, y + d, high), r.uniform(-40, 40, 3), 0.4)
    round_plate(k["second"], 0.090, 0.058, 0.018, 0.026, (0, y + 0.104, 1.340), bevel=0.008, wear=0.3)
    for s in (-1, 1):
        round_plate(k["eyes"], 0.0125, 0.070, 0.0122, 0.018, (s * 0.128, y + 0.102, 1.335), bevel=0.003)
        k["second"].grid(standing([(1.030, 0.0001), (1.030, 0.040), (1.044, 0.056), (1.128, 0.056), (1.142, 0.044), (1.142, 0.0001)], (s * 0.098, y + 0.006, 0), 36, 0.005), 0.3, ring=True)
        k["iron"].grid(standing([(1.040, 0.030), (1.036, 0.036), (0.960, 0.066), (0.955, 0.060), (1.010, 0.028), (1.010, 0.0001)][::-1], (s * 0.098, y + 0.006, 0), 36, 0.002), 0.5, ring=True)
        k["iron"].grid(standing([(1.000, 0.0001), (1.000, 0.044), (1.036, 0.036), (1.036, 0.0001)], (s * 0.098, y + 0.006, 0), 30, 0.002), ring=True)
        # the straps that carry it
        line = [(s * 0.112, 0.180, 1.420), (s * 0.108, 0.120, 1.470), (s * 0.106, 0.030, 1.484), (s * 0.106, -0.080, 1.462), (s * 0.108, -0.142, 1.415), (s * 0.110, -0.166, 1.370)]
        k["dark"].grid(sweep(smooth_path(line, 40, 12), squared(0.021, 0.0075, 4, 16), (1, 0, 0)), 0.5, ring=True)


def waist(k):
    for n in range(5):
        z = 1.012 + n * 0.027
        k["dark"].grid(standing([(z - 0.014, 0.096), (z - 0.006, 0.122), (z + 0.006, 0.122), (z + 0.014, 0.096)], (0, 0.004, 0), 40, 0.003), ring=True)
    k["steel"].grid(standing([(0.98, 0.0001), (0.98, 0.092), (1.16, 0.092), (1.16, 0.0001)], (0, 0.004, 0), 24, 0.003), ring=True)


def hips(k):
    upright(k["iron"], [(0.850, 0.001, 0.001, 3), (0.850, 0.070, 0.060, 3), (0.890, 0.104, 0.118, 3.2), (0.950, 0.118, 0.156, 3.4), (1.004, 0.112, 0.150, 3.2), (1.004, 0.001, 0.001, 3)], 0.002)
    k["second"].grid(moved(loft([(0.956, 0.112, 0.150, 0, 3.4), (0.956, 0.126, 0.166, 0, 3.4), (0.998, 0.126, 0.166, 0, 3.4), (0.998, 0.108, 0.146, 0, 3.4)], 72, 0.004), (0, 0.002, 0), UP), 0.3, ring=True)
    round_plate(k["steel"], 0.034, 0.026, 0.008, 0.016, (0, -0.128, 0.977), bevel=0.004, wear=0.5)
    round_plate(k["dark"], 0.018, 0.012, 0.004, 0.006, (0, -0.137, 0.977), bevel=0.002)
    for s in (-1, 1):
        k["main"].solid(block((0.080, 0.050, 0.095), 0.014, 3), (s * 0.075, 0.140, 0.940), wear=0.3)


def thigh(k, s, side):
    a, b = at("thigh" + side), at("calf" + side)
    ball(k["iron"], a, 0.078, 0.3)
    tapered(k["steel"], a, b, [(0, 0.0001), (0, 0.036), (1, 0.036), (1, 0.0001)], 20)
    tapered(k["main"], a, b, [(0.17, 0.0001), (0.17, 0.074), (0.21, 0.088), (0.60, 0.084), (0.80, 0.071), (0.83, 0.060), (0.83, 0.0001)], 36, 0.2)
    tapered(k["iron"], a, b, [(0.52, 0.0001), (0.52, 0.0885), (0.57, 0.0885), (0.57, 0.0001)], 36, 0.4)


def shin(k, s, side):
    a, b = at("calf" + side), at("foot" + side)
    ball(k["iron"], a, 0.068, 0.3)
    k["second"].grid(moved(lathe([(0.0, 0.0001), (0.0, 0.066), (0.026, 0.062), (0.044, 0.040), (0.048, 0.0001)], 32, 0.004), a + (0, -0.044, 0), LOOK), 0.4, ring=True)
    tapered(k["steel"], a, b, [(0, 0.0001), (0, 0.034), (1, 0.034), (1, 0.0001)], 20)
    tapered(k["main"], a, b, [(0.15, 0.0001), (0.15, 0.062), (0.20, 0.076), (0.55, 0.097), (0.72, 0.105), (0.72, 0.0001)], 40, 0.2)
    tapered(k["stripes"], a, b, [(0.71, 0.0001), (0.71, 0.111), (0.83, 0.114), (0.83, 0.0001)], 40, 0.4)
    tapered(k["dark"], a, b, [(0.82, 0.0001), (0.82, 0.096), (0.90, 0.088), (1.02, 0.088), (1.02, 0.0001)], 32)


def foot(k, s, side):
    a = at("foot" + side)
    turn = (0, 0, -90 + s * 6)
    place = (a[0], a[1], 0)
    put = lambda stations: moved(loft([(x, w, h, 0.024 + h, n) for x, w, h, n in stations], 48, 0.006), place, turn)
    k["main"].grid(put([(-0.106, 0.001, 0.001, 3), (-0.106, 0.066, 0.038, 3), (-0.078, 0.086, 0.058, 3.4), (0.040, 0.096, 0.060, 3.4), (0.130, 0.098, 0.048, 3.4), (0.130, 0.001, 0.001, 3)]), 0.4, ring=True)
    k["iron"].grid(put([(0.105, 0.001, 0.001, 3), (0.105, 0.103, 0.056, 3.4), (0.170, 0.103, 0.049, 3.2), (0.226, 0.084, 0.037, 3), (0.246, 0.056, 0.024, 2.8), (0.246, 0.001, 0.001, 3)]), 0.6, ring=True)
    points, faces = plate(box(-0.112, 0.250, -0.105, 0.105, 0.065), 0.030, 0.006)
    k["dark"].solid((points, faces), (a[0], a[1], 0.015), turn, 0.4)


def shoulder(k, s, side):
    """The cap over the joint. It stays with the shoulder and not with the arm, or a raised arm would leave the joint bare."""
    k["second"].grid(moved(lathe([(-0.012, 0.0001), (-0.012, 0.100), (0.004, 0.104), (0.050, 0.092), (0.084, 0.060), (0.098, 0.0001)], 48, 0.006), at("upperarm" + side), (0, -38, 0 if s > 0 else 180)), 0.4, ring=True)


def upper_arm(k, s, side):
    a, b = at("upperarm" + side), at("lowerarm" + side)
    ball(k["iron"], a, 0.072, 0.3)
    tapered(k["steel"], a, b, [(0, 0.0001), (0, 0.031), (1, 0.031), (1, 0.0001)], 20)
    tapered(k["main"], a, b, [(0.36, 0.0001), (0.36, 0.053), (0.41, 0.062), (0.76, 0.058), (0.82, 0.049), (0.82, 0.0001)], 32, 0.3)


def forearm(k, s, side):
    a, b = at("lowerarm" + side), at("hand" + side)
    ball(k["iron"], a, 0.062, 0.3)
    tapered(k["steel"], a, b, [(0, 0.0001), (0, 0.030), (0.98, 0.030), (0.98, 0.0001)], 20)
    tapered(k["second"], a, b, [(0.16, 0.0001), (0.16, 0.052), (0.22, 0.066), (0.60, 0.082), (0.60, 0.0001)], 40, 0.3)
    tapered(k["stripes"], a, b, [(0.59, 0.0001), (0.59, 0.086), (0.73, 0.088), (0.73, 0.0001)], 40, 0.4)
    tapered(k["iron"], a, b, [(0.72, 0.0001), (0.72, 0.076), (0.86, 0.070), (0.92, 0.052), (0.92, 0.0001)], 36, 0.4)


BIGGER = 1.32  # a robot's hand is larger than a mannequin's


def grip(side, *names):
    """Bones of the hand as they close round a handle, at the place of the hand at rest."""
    (home, still), (hand, turn) = REST["hand" + side], POSES["idle"]["hand" + side]
    return [home + BIGGER * (still @ turn.T @ (POSES["idle"][n + side][0] - hand)) for n in names]


def hand(k, s, side):
    wrist = at("hand" + side)
    ball(k["iron"], wrist, 0.040, 0.5)
    first, last, middle = grip(side, "index_01", "pinky_01", "middle_01")
    ahead, across = middle - wrist, last - first
    k["iron"].solid(block((np.linalg.norm(ahead) * 0.98, 0.108, 0.050), 0.012, 3), wrist + ahead * 0.54, facing(ahead, across), 0.5)
    k["second"].solid(block((np.linalg.norm(ahead) * 0.66, 0.084, 0.064), 0.010, 3), wrist + ahead * 0.52, facing(ahead, across), 0.5)
    for finger in ("index", "middle", "ring", "pinky", "thumb"):
        a, b, c = grip(side, *(f"{finger}_0{n}" for n in (1, 2, 3)))
        for p, q, r in ((a, b, 0.0175), (b, c, 0.0165), (c, c + (c - b) * 0.75, 0.0155)):
            spoke(k["dark"], p, q, r, 0.5, 12)
            ball(k["steel"], p, r + 0.0015)


SIDES = ((-1, "_r"), (1, "_l"))
PIECES = {"Head": ("head", head), "Neck": ("neck_01", neck), "Chest": ("spine_05", chest), "Pack": ("spine_05", pack), "Waist": ("spine_02", waist), "Hips": ("pelvis", hips)}
for name, bone, make in (("Thigh", "thigh", thigh), ("Shin", "calf", shin), ("Foot", "foot", foot), ("Shoulder", "clavicle", shoulder), ("UpperArm", "upperarm", upper_arm), ("Forearm", "lowerarm", forearm), ("Hand", "hand", hand)):
    for s, side in SIDES:
        PIECES[name + side] = (bone + side, lambda k, make=make, s=s, side=side: make(k, s, side))

# ---------------------------------------------------------------- the designs
DESIGNS = {  # the coat of the body, of what stands out on it, of the face, and the colour that the player's lights have
    "miner": ("petrol", "orange", "cream", (0.10, 0.80, 1.0)), "foreman": ("cream", "red", "cream", (1.0, 0.50, 0.06)), "night": ("black", "purple", "steel", (1.0, 0.16, 0.70))}
MORE = {"petrol": lambda: painted("Petrol coat", (0.050, 0.165, 0.200), gloss=0.40), "black": lambda: painted("Black coat", (0.022, 0.019, 0.024), gloss=0.42, soil=0.16, chipped=0.7), "purple": lambda: painted("Purple coat", (0.115, 0.030, 0.230)),
    "stripes": lambda: painted("Bands", ORANGE, (-9, 9), flat=True, chipped=2.0), "ore": lambda: painted("Ore", (0.085, 0.045, 0.040), gloss=0.7, soil=0.5)}


def pieces_of(design, paints):
    """Every piece of the robot in the coats of a design, as objects by the name of the piece."""
    main, second, face, lights = DESIGNS[design]
    coats = {"main": main, "second": second, "face": face}
    its = "M_Robot" + design.capitalize()
    shining = {"eyes": glowing(its + "Light", lights, 2.6), "lamp": glowing(its + "Lamp", (1.0, 0.82, 0.55), 9.0), "crystal": glowing(its + "Ore", (0.08, 0.85, 0.75), 1.2)}
    out = {}
    for name, (_, make) in PIECES.items():
        kit = Kit()
        make(kit)
        out[name] = []
        for coat, part in kit.items():
            key = coats.get(coat, coat)
            if coat not in shining and key not in paints:
                paints[key] = {**COATS, **MORE}[key]()
            part.name, part.material = f"{name} {coat}", shining[coat] if coat in shining else paints[key].m
            out[name].append(part.build())
    return out


# ---------------------------------------------------------------- pictures
def turn_to(way, to):
    return np.array(Vector(way.tolist()).rotation_difference(Vector(to.tolist())).to_matrix())


def hold(pose, side, place, turn):
    """Bends an arm so that the hand is there. The elbow goes out, down and back."""
    s = -1 if side == "_r" else 1
    a, e, h = (REST[n + side][0] for n in ("upperarm", "lowerarm", "hand"))
    upper, lower = np.linalg.norm(e - a), np.linalg.norm(h - e)
    shoulder = pose["upperarm" + side][0]
    way = place - shoulder
    far = min(np.linalg.norm(way), (upper + lower) * 0.995)
    way /= np.linalg.norm(way)
    along = (upper ** 2 - lower ** 2 + far ** 2) / (2 * far)
    out = np.array([s * 0.55, 0.35, -0.85])
    out -= way * (out @ way)
    elbow = shoulder + way * along + out / np.linalg.norm(out) * math.sqrt(max(0, upper ** 2 - along ** 2))
    wrist = shoulder + way * far
    pose["upperarm" + side] = shoulder, turn_to(e - a, elbow - shoulder) @ REST["upperarm" + side][1]
    pose["lowerarm" + side] = elbow, turn_to(h - e, wrist - elbow) @ REST["lowerarm" + side][1]
    pose["hand" + side] = wrist, turn @ REST["hand" + side][1]


def with_tool(pose, place, turn, back=(-0.246, 0, -0.005), front=(0.205, 0.140, 0.055)):
    """Both hands on the handles of a drill or a cutter: the loop at its back, and the bar that stands off its left side."""
    pose = dict(pose)
    for side, spot, across, ahead in (("_r", back, (0, 0.25, -1), (1, 0, -0.25)), ("_l", front, (0, 0.94, 0.34), (1, 0, -0.25))):
        wrist = REST["hand" + side][0]
        first, last, middle, end, thumb = grip(side, "index_01", "pinky_01", "middle_01", "middle_03", "thumb_02")
        frame = lambda a, b: np.array(Matrix.Identity(3) if a is None else Matrix.Rotation(0, 3, "X")) @ np.stack([(x := a / np.linalg.norm(a)), (z := np.cross(x, b) / np.linalg.norm(np.cross(x, b))), np.cross(x, z)], 1)
        own, wanted = frame(middle - wrist, last - first), turn @ frame(np.array(ahead, float), np.array(across, float))
        bend = wanted @ own.T
        hold(pose, side, place + turn @ np.array(spot) - bend @ ((middle + end + thumb) / 3 - wrist), bend)
    return pose


def upright_head(pose):
    """The aim of the animation brings the eye down to a rifle. In the game the head looks where the player looks."""
    neck_, head_ = pose["neck_01"][0], REST["head"][0] - REST["neck_01"][0]
    return {**pose, "neck_01": (neck_, REST["neck_01"][1]), "head": (neck_ + head_, REST["head"][1])}


def put(objects, pose, spot=(0, 0, 0), round_=0.0):
    """Moves every piece with its bone, and the whole robot to a place, turned by degrees."""
    whole = Matrix.Translation(Vector(spot) * Big.small) @ Matrix.Rotation(math.radians(round_), 4, "Z")
    for name, (bone, _) in PIECES.items():
        (a, still), (b, turn) = REST[bone], pose[bone]
        bend = turn @ still.T
        move = Matrix(bend.tolist()).to_4x4()
        move.translation = Vector(((b - bend @ a) * Big.small).tolist())
        for o in objects[name]:
            o.matrix_world = whole @ move


def tool(files, place, turn, spot=(0, 0, 0), round_=0.0):
    whole = Matrix.Translation(Vector(spot) * Big.small) @ Matrix.Rotation(math.radians(round_), 4, "Z")
    move = Matrix(turn.tolist()).to_4x4()
    move.translation = Vector((place * Big.small).tolist())
    for n, file in enumerate(files):
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=file)
        for o in set(bpy.data.objects) - before:
            if o.type == "MESH":
                o.parent = None
                o.matrix_world = whole @ move @ Matrix.Translation((0.28 * Big.small if n else 0, 0, 0)) @ Matrix.Scale(Big.small, 4)


# ---------------------------------------------------------------- the game's model
TREE = {"pelvis": "root", "spine_02": "pelvis", "spine_05": "spine_02", "neck_01": "spine_05", "head": "neck_01"}
for _, side in SIDES:
    for bone, above in (("clavicle", "spine_05"), ("upperarm", "clavicle"), ("lowerarm", "upperarm"), ("hand", "lowerarm"), ("grip", "hand"), ("thigh", "pelvis"), ("calf", "thigh"), ("foot", "calf")):
        TREE[bone + side] = above if above in TREE else above + side
MIRROR, SWAP = np.diag((1.0, -1.0, 1.0)), np.array(((1, 0, 0), (0, 0, 1), (0, 1, 0)), float)  # the way to the engine's left-handed space, and through a .glb into it
AHEAD = np.array(((0, -1, 0), (1, 0, 0), (0, 0, 1)), float)  # the engine's actors look along X


def bone_frames():
    """Where each bone is in the game, and the directions of its axes there: those of the robot itself, so that a bone's turn in the game is its
    turn from rest. Only a grip has its own: X out of the palm along the knuckles, and Y along the handle, from the index finger to the little one."""
    frames = {"root": (np.zeros(3), np.identity(3))}
    for bone in TREE:
        if bone.startswith("grip"):
            side = bone[4:]
            wrist = at("hand" + side)
            first, last, middle, end, thumb = grip(side, "index_01", "pinky_01", "middle_01", "middle_03", "thumb_02")
            x, y = (MIRROR @ AHEAD @ v for v in (middle - wrist, last - first))
            x /= np.linalg.norm(x)
            z = np.cross(x, y)
            z /= np.linalg.norm(z)
            frames[bone] = AHEAD @ ((middle + end + thumb) / 3), np.stack([x, np.cross(z, x), z], 1)
        else:
            frames[bone] = AHEAD @ at(bone), np.identity(3)
    return frames


def export(name, objects):
    """Hangs the baked model on its bones and writes it down."""
    rig = bpy.data.objects.new("Rig", bpy.data.armatures.new("Rig"))
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    for bone, (place, axes) in bone_frames().items():
        new = rig.data.edit_bones.new(bone)
        new.length = 0.05
        new.matrix = Matrix.Translation(place.tolist()) @ Matrix((MIRROR @ axes @ SWAP).tolist()).to_4x4()
        new.length = 0.05
        if bone in TREE:
            new.parent = rig.data.edit_bones[TREE[bone]]
    bpy.ops.object.mode_set(mode="OBJECT")
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for o in objects:
        o.data.transform(Matrix(AHEAD.tolist()).to_4x4())
        o.parent = rig
        o.modifiers.new("Rig", "ARMATURE").object = rig
        o.select_set(True)
    rig.select_set(True)
    bpy.ops.export_scene.gltf(filepath=os.path.join(out(), name + ".glb"), export_format="GLB", use_selection=True, export_tangents=True, export_animations=False, export_skins=True)


def bake_design(design):
    fresh()
    paints, name = {}, "Robot" + design.capitalize()
    body, plain = [], []
    for piece, objects in pieces_of(design, paints).items():
        for o in objects:
            o.vertex_groups.new(name=PIECES[piece][0]).add(range(len(o.data.vertices)), 1.0, "REPLACE")
            (plain if o.data.materials[0].name.startswith("M_") else body).append(o)
    ready = bake(join(body, name, True, 0.0015), tuple(paints.values()), name, 2048, plain, 1 / Big.small)
    ready.name = ready.data.name = "SKM_" + name
    export("SKM_" + name, [ready])
    print("TRIS", name, sum(len(f.vertices) - 2 for f in ready.data.polygons), [m.name for m in ready.data.materials])


if __name__ == "__main__" and arguments()[1] == "bake":
    for design in os.environ.get("ONLY", " ".join(DESIGNS)).split():
        bake_design(design)
elif __name__ == "__main__":
    files = sys.argv[sys.argv.index("--") + 3:]
    wanted = os.environ.get("ONLY", "front back work crew").split()
    AIM = np.array(Matrix.Rotation(math.radians(-90 + 12), 3, "Z") @ Matrix.Rotation(math.radians(10), 3, "Y"))
    AT = np.array([-0.265, -0.150, 1.185])
    look = lambda view, eye, target, lens, size=(960, 960): picture(view, [c * Big.small for c in eye], [c * Big.small for c in target], lens, size)

    def scene_of(crew):
        fresh()
        bpy.ops.mesh.primitive_plane_add(size=8)
        ground = bpy.data.materials.new("Ground")
        ground.use_nodes = True
        next(n for n in ground.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Base Color"].default_value = (*SOIL, 1)
        bpy.context.object.data.materials.append(ground)
        paints = {}
        for design, pose, spot, round_, holds in crew:
            body = pieces_of(design, paints)
            put(body, upright_head(with_tool(POSES[pose], AT, AIM) if holds else POSES[pose]), spot, round_)
            if holds and files:
                tool(files, AT, AIM, spot, round_)
        print("TRIS", sum(len(f.vertices) - 2 for name in body for o in body[name] for f in o.data.polygons), "in", len(PIECES), "pieces")

    if {"front", "back"} & set(wanted):
        scene_of([("miner", "rest", (0, 0, 0), 0, False)])
        for view, eye in (("front", (-1.5, -3.6, 1.75)), ("back", (1.9, 3.4, 2.0))):
            if view in wanted:
                look(view, eye, (0, 0, 0.98), 62)
    if "work" in wanted:
        scene_of([("miner", "idle", (0, 0, 0), 0, True)])
        look("work", (-2.2, -2.9, 1.65), (0, -0.1, 1.00), 60)
    if "crew" in wanted:
        scene_of([("miner", "idle", (-0.95, 0, 0), 12, True), ("foreman", "jog", (0.15, 0.35, 0), -28, False), ("night", "fall", (1.25, 0.10, 0.30), -20, False)])
        look("crew", (0.1, -5.2, 1.55), (0.1, 0, 1.13), 40, (1600, 900))
