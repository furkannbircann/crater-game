"""Models the furnace on the crater's rim.

blender -b --factory-startup -P make_furnace.py -- <out dir> [look | bake]

Metres. The mouth looks along -Y, X is to its right and Z is up; it stands on the origin.
Everything is written down at its real size but built at an eighth of it, where the paints of the tools fit it, and grows back in the bake.
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

MODE = arguments()[1]
SMALL = 1 / 8
UP = (0, -90, 0)  # stands a round piece on its end
FRONT = (90, 0, 0)  # turns a plate that lies on the ground to look forward
rng = np.random.default_rng(7)


class Big(Part):
    def build(self, merge=1e-5, flat=False):
        self.points, self.grain = [p * SMALL for p in self.points], [g * SMALL for g in self.grain]
        return super().build(merge, flat)


def plate(outline, thick, bevel=0.02, segments=2, without=()):
    """A slab with this outline in X and Y and broken edges. Sides that nobody sees are left out."""
    bm = bmesh.new()
    face = bm.faces.new([bm.verts.new((x, y, -thick / 2)) for x, y in outline])
    side = bmesh.ops.extrude_face_region(bm, geom=[face])
    bmesh.ops.translate(bm, verts=[v for v in side["geom"] if isinstance(v, bmesh.types.BMVert)], vec=(0, 0, thick))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.normal_update()
    sharp = [e for e in bm.edges if e.calc_face_angle(0) > math.radians(35)]
    bmesh.ops.bevel(bm, geom=sharp, offset=bevel, segments=segments, profile=0.5, affect="EDGES")
    bm.normal_update()
    for way in without:
        far = max(sum(a * b for a, b in zip(f.calc_center_median(), way)) for f in bm.faces)
        gone = [f for f in bm.faces if sum(a * b for a, b in zip(f.normal, way)) > 0.99 and sum(a * b for a, b in zip(f.calc_center_median(), way)) > far - 0.02]
        bmesh.ops.delete(bm, geom=gone, context="FACES")
    bm.verts.index_update()
    shape = np.array([v.co[:] for v in bm.verts]), [[v.index for v in f.verts] for f in bm.faces]
    bm.free()
    return shape


def rounded(corners, sides=7):
    """An outline through (x, y, radius) corners."""
    out = []
    for k, (x, y, r) in enumerate(corners):
        at = np.array([x, y], float)
        if r <= 0:
            out.append(at)
            continue
        a, b = np.array(corners[k - 1][:2]) - at, np.array(corners[(k + 1) % len(corners)][:2]) - at
        a, b = a / np.linalg.norm(a), b / np.linalg.norm(b)
        for t in np.linspace(0, math.pi / 2, sides):  # right angles only
            out.append(at + a * r * (1 - math.sin(t)) + b * r * (1 - math.cos(t)))
    return out


def box(x0, x1, y0, y1, r=0.0):
    return rounded([(x0, y0, r), (x1, y0, r), (x1, y1, r), (x0, y1, r)])


def big_screw(radius):
    """The tools' cap screw with fewer points, as there are many of them."""
    outside = lathe([(-0.3 * radius, radius), (0.75 * radius, radius), (0.75 * radius, 0.6 * radius)], 12, 0.1 * radius, light=True)
    a = np.arange(12) / 12 * 2 * math.pi + math.pi
    six = math.cos(math.pi / 6) / np.cos((a % (math.pi / 3)) - math.pi / 6)
    hole = [np.stack([np.full(12, x * radius), k * radius * six * np.sin(a), k * radius * six * np.cos(a)], -1) for x, k in ((0.72, 0.58), (0.25, 0.56), (0.25, 0.01))]
    return np.concatenate([outside, np.array(hole)])


def screwed(part, radius, place, turn=(0, 0, 0)):
    part.grid(moved(big_screw(radius), place, turn), 0.4, ring=True)


def standing(profile, at, sides=48, b=0.010, shape=None):
    """A round piece from heights and radii."""
    return moved(lathe(profile, sides, b, shape), at, UP)


def pipe(points, radius, n=60, sides=24, times=30, ribs=None):
    line = smooth_path(points, n, times)
    r = np.full(n, float(radius)) if ribs is None else radius + ribs * np.sin(np.arange(n) * 2.1)
    return sweep(line, np.array([squared(q, q, 2.0, sides) for q in r]), (0.13, 0.97, 0.2))


# ---------------------------------------------------------------- the pieces
MOUTH, SPRING = 0.98, 1.32  # half the width of the hole in the front plate, and where its arch begins
BACK = 0.10


def arch(half, spring, foot, sides=20):
    """The outline of an arched hole, from its right foot over the top to its left foot."""
    a = np.linspace(0, math.pi, sides)
    return [(half, foot)] + [(half * math.cos(t), spring + half * math.sin(t)) for t in a] + [(-half, foot)]


def coat_parts(material):
    part = Big("Coat", material)
    low, high = 0.42, 2.78
    for side in (-1, 1):  # the cheeks beside the mouth, round at the outside
        outline = rounded([(side * 1.16, -1.10, 0), (side * 2.0, -1.10, 0.32), (side * 2.0, 1.30, 0.32), (side * 1.16, 1.30, 0)])
        part.solid(plate(outline, high - low, 0.022, 2, ((-side, 0, 0), (0, 0, -1), (0, 0, 1))), (0, 0, (low + high) / 2))
    part.solid(plate(box(-1.16, 1.16, 0.6, 1.30), high - low, 0.022, 2, ((1, 0, 0), (-1, 0, 0), (0, -1, 0), (0, 0, -1), (0, 0, 1))), (0, 0, (low + high) / 2))
    # the hood that leads up to the chimneys
    part.grid(moved(loft([(2.80, 1.24, 2.02, 0, 7), (3.02, 1.24, 2.02, 0, 7), (3.42, 1.04, 1.82, 0, 6), (3.50, 1.04, 1.82, 0, 6), (3.54, 0.98, 1.76, 0, 6), (3.54, 0.01, 0.01, 0, 4)], 96, 0.02), (0, 0.10, 0), UP), ring=True)
    for side in (-1, 1):  # the roofs of the two ways in for a belt
        part.solid(plate([(-0.74, 0), (0.74, 0), (0.74, 0.16), (0.66, 0.34), (-0.66, 0.34), (-0.74, 0.16)], 1.10, 0.02, 2, ((0, 0, -side),)), (side * 2.11, -0.40, 1.24), (90, 0, 90))
    part.grid(standing([(5.18, 0.60), (5.18, 0.675), (5.50, 0.675), (5.50, 0.60)], (-0.90, 0.26, 0)), ring=True)  # a coloured band round the chimney
    return part.build()


def warning(material):
    part = Big("Warning", material)
    part.grid(moved(loft([(2.70, 1.16, 1.96, 0, 8), (2.70, 1.27, 2.07, 0, 8), (2.90, 1.27, 2.07, 0, 8), (2.90, 1.16, 1.96, 0, 8)], 120, 0.012), (0, 0.10, 0), UP), ring=True)
    part.solid(plate(box(-1.10, 1.10, -0.10, 0.10, 0.03), 0.05, 0.010), (0, -1.545, 2.44), FRONT)  # along the foot of the door
    part.solid(plate(box(-2.42, 2.42, -0.075, 0.075, 0.03), 0.04, 0.010), (0, -1.56, 0.29), FRONT)
    return part.build()


def iron(material):
    part = Big("Iron", material)
    # what it stands on
    part.solid(plate(box(-2.52, 2.52, -1.52, 1.52, 0.10), 0.12, 0.02, 2, ((0, 0, -1),)), (0, 0, 0.38))
    for y in (-1.46, 0, 1.46):
        part.solid(block((4.9, 0.10, 0.24), 0.012), (0, y, 0.21))
        part.solid(block((4.9, 0.22, 0.05), 0.012), (0, y, 0.10))
    for x in (-2.44, 2.44):
        part.solid(block((0.10, 2.9, 0.24), 0.012), (x, 0, 0.21))
    for x in (-2.22, 2.22):
        for y in (-1.22, 1.22):
            part.grid(standing([(0, 0.0001), (0, 0.24), (0.05, 0.24), (0.07, 0.12), (0.33, 0.12)], (x, y, 0), 28), ring=True)
    # the front plate with its arch, and a lip round the hole
    hole = arch(MOUTH, SPRING, 0.44)
    part.solid(plate([(1.52, 0.44), (1.52, 2.76), (-1.52, 2.76), (-1.52, 0.44)] + hole[::-1], 0.20, 0.022), (0, -1.20, 0), FRONT)
    part.solid(plate(arch(MOUTH + 0.17, SPRING, 0.44, 24) + arch(MOUTH, SPRING, 0.44, 24)[::-1], 0.10, 0.018), (0, -1.33, 0), FRONT)
    part.solid(plate(box(-1.18, 1.18, -0.10, 0.10, 0.02), 0.36, 0.02), (0, -1.36, 0.46))  # the sill
    # rails, and the door that hangs above the mouth
    for side in (-1, 1):
        part.solid(block((0.10, 0.14, 2.96), 0.014), (side * 1.36, -1.37, 1.92))
        part.solid(block((0.22, 0.05, 2.96), 0.012), (side * 1.36, -1.445, 1.92))
    part.solid(block((3.06, 0.22, 0.20), 0.022), (0, -1.40, 3.46))
    part.solid(plate(box(-1.21, 1.21, 2.30, 3.02, 0.05), 0.10, 0.018), (0, -1.47, 0), FRONT)
    for z in (2.66, 2.92):
        part.solid(block((2.30, 0.06, 0.07), 0.014), (0, -1.54, z))
    for x in (-0.62, 0, 0.62):
        part.solid(block((0.07, 0.055, 0.36), 0.014), (x, -1.535, 2.78))
    # straps round the body
    for z in (0.62, 2.42):
        for side in (-1, 1):
            part.solid(block((0.05, 1.86, 0.13), 0.012), (side * 2.015, 0.10, z))
        part.solid(block((3.40, 0.05, 0.13), 0.012), (0, 1.315, z))
    for x in (-1.0, 1.0):
        part.solid(block((0.16, 0.10, 2.2), 0.016), (x, 1.33, 1.55))
    # the frames of the two ways in
    for side in (-1, 1):
        x = side * 2.60
        for y in (-1.07, 0.27):
            part.solid(block((0.16, 0.12, 0.78), 0.016), (x, y, 0.82))
        part.solid(block((0.19, 1.50, 0.14), 0.016), (x, -0.40, 1.24))
        part.solid(block((1.10, 1.34, 0.12), 0.016), (side * 2.12, -0.40, 0.50))
        for y in (-1.05, 0.25):
            part.solid(block((1.02, 0.05, 0.76), 0.012), (side * 2.09, y, 0.87))
    # feet and collars of the chimneys, and the pipe across the hood
    for at, r in (((-0.90, 0.26, 0), 0.64), ((1.0, 0.30, 0), 0.37)):
        part.grid(standing([(3.50, r), (3.50, r + 0.17), (3.60, r + 0.17), (3.60, r + 0.05), (3.78, r + 0.012), (3.78, r - 0.02)], at), ring=True)
        for n in range(8):
            a = n * 45 + 22.5
            part.solid(block((0.13, 0.035, 0.20), 0.010), (at[0] + (r + 0.065) * math.cos(math.radians(a)), at[1] + (r + 0.065) * math.sin(math.radians(a)), 3.68), (0, 0, a))
    part.grid(standing([(5.72, 0.60), (5.72, 0.76), (5.80, 0.80), (6.02, 0.80), (6.06, 0.74), (6.06, 0.60), (5.60, 0.585), (5.60, 0.001)], (-0.90, 0.26, 0), 56), ring=True)
    part.grid(standing([(4.86, 0.33), (4.86, 0.43), (4.94, 0.43), (4.94, 0.001)], (1.0, 0.30, 0), 40), ring=True)
    part.grid(standing([(5.12, 0.001), (5.12, 0.52), (5.16, 0.54), (5.36, 0.10), (5.40, 0.001)], (1.0, 0.30, 0), 40), ring=True)
    for n in range(4):
        a = math.radians(n * 90 + 45)
        part.solid(block((0.045, 0.045, 0.34), 0.008, 1), (1.0 + 0.38 * math.cos(a), 0.30 + 0.38 * math.sin(a), 5.02))
    for n in range(7):  # the grate under the fire
        part.solid(block((0.10, 1.30, 0.10), 0.014, 1), (-0.72 + n * 0.24, -0.55, 0.60))
    return part.build()


def steel(material):
    """Pipes, chimneys and everything that is screwed on."""
    part = Big("Steel", material)
    part.grid(standing([(3.70, 0.62), (4.42, 0.62), (4.42, 0.66), (4.50, 0.66), (4.50, 0.62), (5.75, 0.62)], (-0.90, 0.26, 0), 64), ring=True)
    part.grid(standing([(3.70, 0.35), (4.22, 0.35), (4.22, 0.385), (4.29, 0.385), (4.29, 0.35), (4.90, 0.35)], (1.0, 0.30, 0), 48), ring=True)
    # the hot air's way from the back of the body up into the hood
    part.grid(pipe([(1.45, 1.20, 1.05), (1.45, 1.62, 1.05), (1.45, 1.72, 1.35), (1.45, 1.72, 2.70), (1.45, 1.60, 3.18), (1.45, 0.95, 3.22)], 0.17, 70), ring=True)
    for x, y, z, turn in ((1.45, 1.36, 1.05, (0, 0, 90)), (1.45, 1.72, 2.00, UP), (1.45, 1.20, 3.215, (0, 0, 90))):
        part.grid(moved(lathe([(-0.05, 0.15), (-0.05, 0.245), (0.05, 0.245), (0.05, 0.15)], 32, 0.010), (x, y, z), turn), 0.2, ring=True)
    look = (0, 0, -90)  # screws that look forward
    for side in (-1, 1):
        for z in (0.62, 0.98, 1.34, 1.70, 2.06):
            screwed(part, 0.036, (side * 1.225, -1.30, z), look)
        for z in (0.80, 1.60, 2.40, 3.20):
            screwed(part, 0.028, (side * 1.36, -1.47, z), look)
        for x, z in ((1.06, 2.80), (0.31, 2.80)):
            screwed(part, 0.034, (side * x, -1.52, z), look)
        screwed(part, 0.030, (side * 1.02, -1.565, 2.44), look)
        for x in (0.75, 2.30):
            screwed(part, 0.026, (side * x, -1.575, 0.29), look)
        for y in (-0.60, 0.10, 0.80):
            for z in (0.62, 2.42):
                part.grid(dome((side * 2.038, y, z), (side, 0, 0), 0.040, 0.026), 0.3, ring=True)
        for y in (-0.95, -0.40, 0.15):
            screwed(part, 0.030, (side * 2.68, y, 1.24), (0, 0, 0 if side > 0 else 180))
        # pulleys that the door's chains run over
        part.grid(moved(lathe([(-0.05, 0.0001), (-0.05, 0.17), (-0.02, 0.13), (0.02, 0.13), (0.05, 0.17), (0.05, 0.0001)], 32, 0.008), (side * 0.86, -1.56, 3.46)), 0.4, ring=True)
        part.grid(moved(lathe([(-0.09, 0.0001), (-0.09, 0.045), (0.09, 0.045), (0.09, 0.0001)], 20, 0.006), (side * 0.86, -1.56, 3.46)), 0.4, ring=True)
        for n in range(8):  # chain, every other link turned
            part.grid(moved(sweep(np.array([(0.032 * math.cos(t), 0, 0.055 * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 15)]), squared(0.013, 0.013, 2.0, 7), (0, 1, 0)), (side * 0.86, -1.715, 3.40 - n * 0.078), (0, 0, 90 * (n % 2))), 0.5, ring=True)
        part.solid(block((0.09, 0.20, 0.09), 0.014), (side * 0.86, -1.63, 2.80))
    for x in (-1.0, 1.0):
        for z in (0.80, 1.55, 2.25):
            part.grid(dome((x, 1.38, z), (0, 1, 0), 0.040, 0.026), 0.3, ring=True)
    for at, r in (((-0.90, 0.26), 0.75), ((1.0, 0.30), 0.48)):
        for n in range(8):
            a = math.radians(n * 45)
            screwed(part, 0.030, (at[0] + r * math.cos(a), at[1] + r * math.sin(a), 3.60), UP)
    # the dial's rim, and what the hose ends in
    part.grid(moved(lathe([(0, 0.13), (0, 0.165), (0.06, 0.165), (0.06, 0.135), (0.035, 0.130)], 40, 0.006), (1.74, -1.215, 1.90), look), 0.3, ring=True)
    for at, turn in (((1.74, -1.17, 1.02), (0, 90, 0)), ((1.80, -0.98, 3.10), (0, -40, -60))):
        part.grid(moved(lathe([(-0.02, 0.0001), (-0.02, 0.085), (0.06, 0.085), (0.075, 0.07), (0.12, 0.07), (0.12, 0.0001)], 6, 0.006), at, turn), 0.3, ring=True)
    return part.build()


def dark(material):
    """Everything of rubber and plastic."""
    part = Big("Dark", material)
    part.solid(plate(box(-0.23, 0.23, -0.52, 0.52, 0.06), 0.14, 0.022), (1.74, -1.14, 1.58), FRONT)  # the panel beside the mouth
    part.solid(plate(box(-0.17, 0.17, -0.27, 0.27, 0.03), 0.05, 0.012), (1.74, -1.225, 1.42), FRONT)
    part.grid(moved(lathe([(0.03, 0.0001), (0.03, 0.135)], 32, 0.004), (1.74, -1.215, 1.90), (0, 0, -90)), ring=True)
    hose = [(1.74, -1.17, 1.00), (1.74, -1.30, 0.72), (2.02, -1.42, 0.62), (2.22, -1.34, 1.10), (2.20, -1.22, 2.20), (2.10, -1.12, 2.95), (1.80, -0.96, 3.10)]
    part.grid(pipe(hose, 0.058, 130, 16, 40, 0.006), 0.1, ring=True)
    for side in (-1, 1):  # strips that keep the heat in where the belt goes through
        for n in range(8):
            y = -0.40 + (n - 3.5) * 0.158
            part.solid(block((0.022, 0.150, 0.62), 0.006, 1), (side * (2.60 + 0.012 * (n % 2)), y, 0.865), (rng.uniform(-2, 2), side * rng.uniform(-3, 6), 0), 0.3)
        part.solid(block((0.03, 1.26, 0.70), 0.0), (side * 2.50, -0.40, 0.86))
    for x0, y, turn in ((-1.72, -1.10, 0), (0, 1.30, 180)):  # vents: in the left cheek and at the back
        wide = 0.40 if turn == 0 else 1.10
        way = -1 if turn == 0 else 1
        part.solid(block((wide, 0.05, 0.78), 0.016), (x0, y, 1.72))
        for n in range(8):
            part.solid(block((wide - 0.09, 0.075, 0.030), 0.008, 1), (x0, y + way * 0.028, 1.43 + n * 0.083), (way * -28, 0, 0))
    return part.build()


def bricks(material):
    """The lining of the mouth, laid brick by brick, and the wall behind the fire."""
    part = Big("Bricks", material)
    inner, thick, deep = 0.80, 0.19, 0.44
    for row in range(3):
        y = -1.10 + row * deep
        for side in (-1, 1):
            for n in range(3):
                part.solid(block((thick, deep - 0.02, 0.262), 0.018), (side * (inner + thick / 2 + rng.uniform(-0.010, 0.010)), y + rng.uniform(-0.012, 0.012), 0.62 + n * 0.28), wear=rng.random())
        count = 11
        for n in range(count):
            a = 180 * (n + 0.5) / count
            r = inner + thick / 2 + rng.uniform(-0.010, 0.010)
            low, high = math.pi * inner / count / 2 - 0.009, math.pi * (inner + thick) / count / 2 - 0.009
            wedge = plate([(-low, -thick / 2), (low, -thick / 2), (high, thick / 2), (-high, thick / 2)], deep - 0.02, 0.018)
            points = moved(moved(wedge[0], (0, 0, 0), (90, 0, 0)), (0, 0, 0), (0, 90 - a, 0))
            part.solid((points, wedge[1]), (r * math.cos(math.radians(a)), y + rng.uniform(-0.012, 0.012), SPRING + r * math.sin(math.radians(a))), wear=rng.random())
    for n in range(7):  # courses of the wall at the back
        for k in range(-3, 4):
            x = (k + 0.5 * (n % 2)) * 0.36
            if abs(x) < 1.05:
                part.solid(block((0.345, 0.12, 0.225), 0.016), (x, BACK + rng.uniform(-0.012, 0.012), 0.60 + n * 0.24), wear=rng.random())
    return part.build()


def lump(size):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=1, radius=size)
    for v in bm.verts:
        v.co *= rng.uniform(0.72, 1.18)
    bm.verts.index_update()
    shape = np.array([v.co[:] for v in bm.verts]) * [1, 1, 0.78], [[v.index for v in f.verts] for f in bm.faces]
    bm.free()
    return shape


def heap(x, y):
    """How high the fire's bed lies."""
    return 0.60 + step(-1.24, -0.70, y) * (0.12 + 0.13 * (1 - (x / 0.8) ** 2)) + 0.12 * (y + 1.1)


def coal(material):
    """Black lumps on the bed, and the soot behind the bricks."""
    part = Big("Coal", material)
    for x in np.arange(-0.74, 0.76, 0.115):
        for y in np.arange(-1.10, 0.04, 0.115):
            x0, y0 = x + rng.uniform(-0.05, 0.05), y + rng.uniform(-0.05, 0.05)
            part.solid(lump(rng.uniform(0.060, 0.098)), (x0, y0, heap(x0, y0) + rng.uniform(-0.01, 0.04)), rng.uniform(0, 360, 3))
    part.solid(plate(arch(1.04, SPRING, 0.44) + arch(0.85, SPRING, 0.44)[::-1], 1.40, 0.0), (0, -0.55, 0), FRONT)
    part.solid(block((2.2, 0.06, 2.0), 0.0), (0, BACK + 0.06, 1.40))
    return part.build(flat=True)


def embers(material):
    """What glows between the lumps, and a few that lie on top."""
    part = Big("Embers", material)
    x, y = np.meshgrid(np.linspace(-0.79, 0.79, 26), np.linspace(-1.20, 0.05, 20))
    part.grid(np.stack([x, y, heap(x, y) + rng.uniform(-0.035, 0.015, x.shape)], -1))
    for n in range(16):
        x, y = rng.uniform(-0.62, 0.62), rng.uniform(-0.90, -0.10)
        part.solid(lump(rng.uniform(0.045, 0.070)), (x, y, heap(x, y) + 0.05), rng.uniform(0, 360, 3))
    return part.build(flat=True)


def lights(material):
    part = Big("Lights", material)
    for n in range(4):
        part.solid(block((0.25, 0.035, 0.080), 0.010), (1.74, -1.255, 1.245 + n * 0.115))
    part.solid(block((0.014, 0.012, 0.115), 0.003, 1), (1.765, -1.255, 1.935), (0, 32, 0))  # the dial's hand
    return part.build()


def clay(name):
    """Fire bricks: no two of one colour, black with soot in the joints and above the fire."""
    p = Paint(name)
    big, fine = p.noise(12, detail=7), p.noise(90, detail=6, rough=0.7)
    colour = p.mix(p.wear(), (0.36, 0.125, 0.052), (0.56, 0.27, 0.125))
    colour = p.mix(p.band(big, 0.35, 0.75), colour, (0.24, 0.085, 0.045))
    soot = p.math("MULTIPLY", p.band(p.math("ADD", p.axes()[2], p.math("MULTIPLY", big, 0.09)), 0.20, 0.33), 0.72)
    colour = p.mix(soot, colour, (0.026, 0.020, 0.018))
    colour, rough, bare, bump = dirty(p, colour, p.mix(fine, 0.80, 0.98), 0.0, fine, 0.10)
    p.end(colour, rough, bare, bump, 0.0012)
    return p


bpy.ops.wm.read_factory_settings(use_empty=True)
light_up()
ORANGE = (0.78, 0.200, 0.020)
paints = {
    "coat": painted("Orange coat", ORANGE), "warning": painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=2.0), "iron": metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True),
    "steel": metal("Steel", (0.30, 0.29, 0.285), (0.28, 0.52), soil=0.26), "dark": rubber("Rubber"), "clay": clay("Clay"), "coal": rubber("Coal", 0.012, 0.04)}
hot = glowing("M_FurnaceHot", (1.0, 0.20, 0.02), 1.5)
parts = [coat_parts(paints["coat"].m), warning(paints["warning"].m), iron(paints["iron"].m), steel(paints["steel"].m), dark(paints["dark"].m), bricks(paints["clay"].m), coal(paints["coal"].m)]
plain = [embers(hot), lights(hot)]
print("TRIS", {o.name: sum(len(f.vertices) - 2 for f in o.data.polygons) for o in parts + plain})
if MODE == "look":
    fire = bpy.data.objects.new("Fire", bpy.data.lights.new("Fire", "POINT"))
    fire.data.energy, fire.data.color, fire.data.shadow_soft_size, fire.location = 1.6, (1.0, 0.42, 0.12), 0.03, [c * SMALL for c in (0, -0.75, 1.35)]
    bpy.context.scene.collection.objects.link(fire)
    bpy.ops.mesh.primitive_plane_add(size=8)
    ground = bpy.data.materials.new("Ground")
    ground.use_nodes = True
    next(n for n in ground.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Base Color"].default_value = (*SOIL, 1)
    bpy.context.object.data.materials.append(ground)
    for name, eye, target, lens in (("front", (-2.6, -6.6, 1.8), (0.0, 0, 2.55), 26), ("side", (6.2, -4.6, 2.3), (0, 0, 2.5), 26), ("back", (-5.6, 5.8, 2.6), (0, 0, 2.5), 26), ("mouth", (0.5, -3.7, 1.7), (0.25, 0, 1.5), 30)):
        if not os.environ.get("ONLY") or name in os.environ["ONLY"]:
            picture(name, [c * SMALL for c in eye], [c * SMALL for c in target], lens, (960, 720))
else:
    whole = join(parts, "Furnace", True, 0.0015)
    ready = bake(whole, tuple(paints.values()), "Furnace", 4096, plain, 1 / SMALL)
    print("TRIS Furnace", sum(len(f.vertices) - 2 for f in ready.data.polygons))
    bpy.data.objects.remove(ready)
    for image in list(bpy.data.images):
        bpy.data.images.remove(image)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out(), "furnace.blend"), compress=True)
