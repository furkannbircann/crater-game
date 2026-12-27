"""Models the parts of the bridge crane that the bucket hoist has not got, and bakes them.

blender -b --factory-startup -P make_bridge.py -- <folder> look|bake     ONLY="BridgeSpan BridgePanel" picks models, or views when looking

Metres. Like the hoist it looks along -Y. Its girder keeps the lower tubes and the rail of the hoist's boom, so that the same trolley
runs under it, and is made of equal pieces with a deck on top to walk on.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

FOOT, HEAD, PLATE = 0.30, 4.60, 4.70  # the legs of the other foot, as those of the hoist's tower
CHORD, HALF, RAIL = 5.30, 0.34, 5.275  # the girder's lower tubes and the rail, as on the hoist's boom
TOP, WIDE = 6.42, 0.66  # its upper tubes
DECK, HANDRAIL = 6.62, 7.62  # KraterBridge.cpp has them too
SECTION, ROOT = 2.5, -0.90
WINCH = (0, 0.95, 5.55)


def leg(a, b, z):
    h = 0.98 - 0.26 * (z - FOOT) / (HEAD - FOOT)
    return np.array([a * h, b * h, z])


# ---------------------------------------------------------------- a piece of the girder, from its start along -Y
def rails(part, start, end, posts):
    """The handrails to both sides of the deck."""
    for a in (-1, 1):
        for y in posts:
            bar(part, (a * 0.76, y, DECK - 0.10), (a * 0.76, y, HANDRAIL), 0.040, 0.040, 0.005, 0.4)
        for z in (HANDRAIL, (DECK + HANDRAIL) / 2):
            spoke(part, (a * 0.76, start, z), (a * 0.76, end, z), 0.021, 0.7, 10)


def span_orange(material):
    part = Big("Orange", material)
    for a in (-1, 1):
        bar(part, (a * HALF, 0, CHORD), (a * HALF, -SECTION, CHORD), 0.090, 0.090, 0.008, 0.3)
        bar(part, (a * WIDE, 0, TOP), (a * WIDE, -SECTION, TOP), 0.100, 0.120, 0.010, 0.3)
        for n in (0, 1):  # a zigzag up each side
            y, half = -n * SECTION / 2, SECTION / 4
            bar(part, (a * HALF, y - 0.03, CHORD + 0.03), (a * WIDE, y - half, TOP - 0.05), 0.055, 0.055, 0.006)
            bar(part, (a * WIDE, y - half - 0.02, TOP - 0.05), (a * HALF, y - 2 * half + 0.03, CHORD + 0.03), 0.055, 0.055, 0.006)
    for n in (0, 1):
        y = -0.05 - n * SECTION / 2
        spoke(part, (-HALF, y, CHORD), (HALF, y, CHORD), 0.026, 0.2, 10)
        bar(part, (-WIDE, y, TOP), (WIDE, y, TOP), 0.060, 0.080, 0.006)
    spoke(part, (-HALF, -0.10, CHORD), (HALF, -SECTION / 2 + 0.05, CHORD), 0.018, 0.2, 10)
    spoke(part, (HALF, -SECTION / 2 - 0.10, CHORD), (-HALF, -SECTION + 0.05, CHORD), 0.018, 0.2, 10)
    rails(part, 0, -SECTION, (-0.06, -0.06 - SECTION / 2))
    return part.build()


def deck_of(part, start, end):
    """A grating: flat bars along it on cross bars."""
    for x in np.linspace(-0.62, 0.62, 19):
        part.solid(block((0.010, abs(end - start), 0.045), 0.002, 1), (x, (start + end) / 2, DECK - 0.024), wear=0.9)
    for y in np.arange(min(start, end) + 0.06, max(start, end), 0.1385):
        part.solid(block((1.26, 0.012, 0.016), 0.002, 1), (0, y, DECK - 0.010), wear=0.9)


def span_steel(material):
    part = Big("Steel", material)
    for a in (-1, 1):
        bar(part, (a * 0.425, 0, RAIL - 0.007), (a * 0.425, -SECTION, RAIL - 0.007), 0.095, 0.014, 0.003, 0.9)
        for dy in (-0.03, -SECTION + 0.03):
            for dz in (-0.03, 0.03):
                screwed(part, 0.013, (a * (WIDE + 0.058), dy, TOP + dz), (0, 0, 0 if a > 0 else 180))
    deck_of(part, 0, -SECTION)
    return part.build()


def span_iron(material):
    part = Big("Iron", material)
    for y in (-0.011, -SECTION + 0.011):
        for a in (-1, 1):
            part.solid(plate(box(-0.075, 0.075, -0.058, 0.085, 0.012), 0.020, 0.003, 1), (a * HALF, y, CHORD), FRONT, 0.3)
            part.solid(plate(box(-0.080, 0.080, -0.090, 0.090, 0.012), 0.020, 0.003, 1), (a * WIDE, y, TOP), FRONT, 0.3)
    for a in (-1, 1):  # boards that keep the feet on the deck, and gussets
        part.solid(block((0.012, SECTION - 0.01, 0.13), 0.003, 1), (a * 0.70, -SECTION / 2, DECK + 0.055))
        for n in (0, 1):
            y = -SECTION / 4 - n * SECTION / 2 - 0.01
            part.solid(plate([(-0.17, 0.0), (0.17, 0.0), (0.09, -0.15), (-0.09, -0.15)], 0.014, 0.002, 1), (a * (WIDE + 0.052), y, TOP - 0.03), SIDE)
    return part.build()


# ---------------------------------------------------------------- what stands on the tower with the hopper
def cradle(part, ends):
    """The frames that the girder rests in, on a tower's plate."""
    for y in ends:
        for a in (-1, 1):
            bar(part, (a * 0.62, y, PLATE), (a * 0.80, y, TOP + 0.05), 0.120, 0.120, 0.012, 0.3)
        bar(part, (-0.78, y, TOP - 0.02), (0.78, y, TOP - 0.02), 0.100, 0.120, 0.010, 0.3)
        bar(part, (-0.64, y, 5.12), (0.64, y, 5.12), 0.110, 0.090, 0.010, 0.3)


def girder_end(part, start, end):
    """The tubes of the girder over a tower."""
    for a in (-1, 1):
        bar(part, (a * HALF, start, CHORD), (a * HALF, end, CHORD), 0.090, 0.090, 0.010, 0.3)
        bar(part, (a * WIDE, start, TOP), (a * WIDE, end, TOP), 0.100, 0.120, 0.010, 0.3)
    rails(part, start, end, np.linspace(start * 0.96, end * 0.96, 3))


def head_orange(material):
    part = Big("Orange", material)
    cradle(part, (-0.78, 0.30))
    girder_end(part, 0.90, ROOT)
    for z in (HANDRAIL, (DECK + HANDRAIL) / 2):
        spoke(part, (-0.76, 0.88, z), (0.76, 0.88, z), 0.021, 0.7, 10)
    case = rounded([(-0.21, -0.22, 0.10), (0.62, -0.30, 0.10), (0.62, 0.02, 0.10), (-0.21, 0.22, 0.10)])
    part.solid(plate(case, 0.12, 0.018, 3), (0.505, WINCH[1], WINCH[2]), SIDE)
    return part.build()


def head_iron(material):
    part = Big("Iron", material)
    part.solid(plate(box(-0.86, 0.86, -0.86, 2.00, 0.05), 0.050, 0.008), (0, 0, PLATE + 0.02))
    for a in (-1, 1):
        rolled(part, eye(0.10, 0.18), (a * 0.56, -0.80, PLATE + 0.13), (a * 0.56, 1.96, PLATE + 0.13))
    stand = plate(rounded([(-0.34, 0, 0), (0.34, 0, 0), (0.115, 0.81, 0.0), (-0.115, 0.81, 0.0)]), 0.035, 0.006)
    for x in (-0.405, 0.405):
        part.solid(stand, (x, WINCH[1], PLATE + 0.045), SIDE)
        disc(part, (x, WINCH[1], WINCH[2]), 0.085, 0.080, sides=28)
    for a in (-1, 1):
        part.solid(block((0.012, 1.78, 0.13), 0.003, 1), (a * 0.70, 0, DECK + 0.055))
    part.solid(block((1.40, 0.012, 0.13), 0.003, 1), (0, 0.88, DECK + 0.055))
    return part.build()


def head_teal(material):
    part = Big("Teal", material)
    motor = [(-0.30, 0.0001), (-0.30, 0.105), (-0.27, 0.130), (-0.20, 0.130)] + [(x + d, r) for x in np.arange(-0.18, 0.17, 0.04) for d, r in ((0, 0.150), (0.022, 0.150), (0.024, 0.134), (0.038, 0.134))] + [(0.20, 0.13), (0.24, 0.13), (0.24, 0.0001)]
    part.grid(moved(lathe(motor, 32, 0.003, light=True), (0.20, 1.50, 5.36)), 0.2, ring=True)
    part.solid(block((0.40, 0.22, 0.50), 0.010), (0.18, 1.50, 5.00))
    part.solid(plate(box(-0.26, 0.26, -0.45, 0.45, 0.03), 0.34, 0.014), (-0.44, 1.72, 5.22), FRONT)  # the switch box
    return part.build()


def head_steel(material):
    part = Big("Steel", material)
    deck_of(part, 0.88, ROOT)
    for a in (-1, 1):
        bar(part, (a * 0.425, 0.0, RAIL - 0.007), (a * 0.425, ROOT, RAIL - 0.007), 0.095, 0.014, 0.003, 0.9)
        for y in (-0.62, 0.0, 0.62):
            screwed(part, 0.018, (a * 0.78, y, PLATE + 0.046), UP)
    disc(part, (0.572, WINCH[1], WINCH[2]), 0.060, 0.030, sides=28)
    return part.build()


def head_dark(material):
    part = Big("Dark", material)
    for n in range(6):
        part.solid(block((0.38, 0.030, 0.012), 0.003, 1), (-0.44, 1.895, 5.02 + n * 0.08), (-38, 0, 0))
    part.grid(pipe([(-0.18, 1.72, 5.10), (-0.08, 1.70, 4.90), (0.05, 1.56, 4.85), (0.10, 1.50, 5.10)], 0.022, 50, 10, 10), ring=True)
    return part.build()


def head_warning(material):
    part = Big("Warning", material)
    part.solid(block((1.62, 0.020, 0.20), 0.005), (0, 1.99, PLATE + 0.13))
    part.solid(block((1.50, 0.016, 0.17), 0.004), (0, 0.915, TOP + 0.02))
    return part.build()


def beacon_at(part, y):
    part.grid(standing([(HANDRAIL + 0.03, 0.0001), (HANDRAIL + 0.03, 0.050), (HANDRAIL + 0.12, 0.044), (HANDRAIL + 0.145, 0.0001)], (0, y, 0), 22, 0.006), ring=True)


def head_lights(material):
    part = Big("Lights", material)
    for a in (-1, 1):
        part.solid(plate(box(-0.10, 0.10, -0.05, 0.05, 0.012), 0.014, 0.003), (a * 0.84, -0.70, 6.05), (90, 0, 90 * a))
    return part.build()


def head_beacon(material):
    part = Big("Beacon", material)
    beacon_at(part, 0.88)
    return part.build()


# ---------------------------------------------------------------- the foot on the opposite rim; the girder comes from +Y
def foot_orange(material):
    part = Big("Orange", material)
    for a in (-1, 1):
        for b in (-1, 1):
            points, faces = block((0.17, 0.17, HEAD - FOOT), 0.016)
            middle = np.array([leg(a, b, z)[:2] for z in points[:, 2] + (HEAD + FOOT) / 2])
            points = points + [0, 0, (HEAD + FOOT) / 2]
            points[:, :2] += middle
            part.solid((points, faces), wear=0.3)
        for z in (1.70, 3.20):
            bar(part, leg(a, -1, z), leg(a, 1, z), 0.09, 0.11, 0.008)
            bar(part, leg(-1, a, z), leg(1, a, z), 0.09, 0.11, 0.008)
        for low, high in ((0.42, 1.62), (1.78, 3.12), (3.28, 4.42)):
            for b, off in ((-1, 0.030), (1, -0.030)):
                s, t = leg(a, -b, low + 0.06), leg(a, b, high - 0.06)
                rolled(part, ell(0.070), s + [a * off, 0, 0], t + [a * off, 0, 0], 0 if b < 0 else 180)
                s, t = leg(-b, a, low + 0.06), leg(b, a, high - 0.06)
                rolled(part, ell(0.070), s + [0, a * off, 0], t + [0, a * off, 0], 0 if b < 0 else 180)
        bar(part, (a * 0.80, -0.88, 4.52), (a * 0.80, 0.88, 4.52), 0.10, 0.155, 0.010)
        bar(part, (-0.745, a * 0.80, 4.52), (0.745, a * 0.80, 4.52), 0.10, 0.155, 0.010)
    cradle(part, (-0.55, 0.55))
    girder_end(part, 0.0, -0.90)
    for z in (HANDRAIL, (DECK + HANDRAIL) / 2):
        spoke(part, (-0.76, -0.88, z), (0.76, -0.88, z), 0.021, 0.7, 10)
    return part.build()


def foot_iron(material):
    part = Big("Iron", material)
    for a in (-1, 1):
        rolled(part, eye(0.20, 0.34), (a * 0.98, -1.17, 0.13), (a * 0.98, 1.17, 0.13))
        rolled(part, eye(0.13, 0.24), (-0.972, a * 1.06, 0.15), (0.972, a * 1.06, 0.15))
        for b in (-1, 1):
            part.solid(block((0.27, 0.27, 0.022), 0.004), (a * 0.98, b * 0.98, 0.311))
        for y in (0.0,):
            part.solid(block((0.10, 0.06, 0.10), 0.008), (a * 0.425, -0.30, RAIL + 0.055))
        part.solid(block((0.012, 0.88, 0.13), 0.003, 1), (a * 0.70, -0.44, DECK + 0.055))
    part.solid(block((1.40, 0.012, 0.13), 0.003, 1), (0, -0.88, DECK + 0.055))
    part.solid(plate(box(-0.90, 0.90, -0.90, 0.90, 0.06), 0.09, 0.010), (0, 0, PLATE - 0.050))
    # blocks of cast iron that hold it down
    for a in (-1, 1):
        part.solid(plate(box(-0.36, 0.36, -0.80, 0.80, 0.05), 0.50, 0.020, 2), (a * 0.42, 0, 0.55))
    return part.build()


def foot_steel(material):
    part = Big("Steel", material)
    deck_of(part, 0.0, -0.88)
    for a in (-1, 1):
        bar(part, (a * 0.425, 0, RAIL - 0.007), (a * 0.425, -0.60, RAIL - 0.007), 0.095, 0.014, 0.003, 0.9)
        for b in (-1, 1):
            for dx in (-0.105, 0.105):
                for dy in (-0.105, 0.105):
                    screwed(part, 0.014, (a * 0.98 + dx, b * 0.98 + dy, 0.323), UP)
    return part.build()


def foot_warning(material):
    part = Big("Warning", material)
    for a in (-1, 1):
        part.solid(block((2.16, 0.030, 0.235), 0.006), (0, a * 1.183, 0.14))
        part.solid(block((1.70, 0.030, 0.115), 0.005), (0, a * 0.862, 4.52))
    part.solid(block((1.50, 0.016, 0.17), 0.004), (0, -0.915, TOP + 0.02))
    return part.build()


def foot_beacon(material):
    part = Big("Beacon", material)
    beacon_at(part, -0.88)
    return part.build()


# ---------------------------------------------------------------- the control post, which is read from +Y, the side away from the pit
FACE, LEAN = np.array([0, 0.02, 1.13]), 40  # the middle of its slanting panel, and how far that leans


def on_panel(part, shape, at, turn=(0, 0, 0), wear=0.3):
    """Puts a piece on the panel: X across it, Y up it, Z out of it."""
    part.solid((moved(moved(shape[0], at, turn), FACE, (LEAN, 0, 180)), shape[1]), wear=wear)


def post_iron(material):
    part = Big("Iron", material)
    part.solid(plate(box(-0.24, 0.24, -0.20, 0.20, 0.03), 0.030, 0.005), (0, 0, 0.016))
    bar(part, (0, -0.03, 0.03), (0, -0.03, 1.02), 0.13, 0.10, 0.010, 0.4)
    for a in (-1, 1):
        part.solid(plate([(0, 0), (0.11, 0), (0, 0.20)], 0.012, 0.002, 1), (a * 0.05, -0.03, 0.03), (90, 0, 0 if a > 0 else 180))
    return part.build()


def post_orange(material):
    part = Big("Orange", material)
    on_panel(part, plate(box(-0.33, 0.33, -0.21, 0.21, 0.035), 0.13, 0.014, 3), (0, 0, -0.07))
    return part.build()


def post_dark(material):
    part = Big("Dark", material)
    on_panel(part, plate(box(-0.30, 0.30, -0.18, 0.18, 0.02), 0.012, 0.003), (0, 0, 0.0))
    part.grid(pipe([(0.0, -0.08, 0.98), (0.0, -0.13, 0.80), (0.0, -0.12, 0.40), (0.02, -0.16, 0.05), (0.02, -0.19, 0.02)], 0.018, 50, 10, 10), ring=True)
    return part.build()


def panelled(shape, at, turn=UP):
    """Something round on the panel."""
    return moved(moved(shape, at, turn), FACE, (LEAN, 0, 180))


SWITCH, BUTTON = (-0.15, -0.02), (0.15, -0.02)  # KraterBridge.cpp has both too, and turns the one and pushes the other


def post_steel(material):
    part = Big("Steel", material)
    part.grid(panelled(lathe([(0, 0.0001), (0, 0.082), (0.014, 0.082), (0.018, 0.070), (0.018, 0.0001)], 32, 0.002), (*BUTTON, 0.004)), 0.6, ring=True)
    part.grid(panelled(lathe([(0, 0.0001), (0, 0.055), (0.012, 0.050), (0.012, 0.0001)], 32, 0.002), (*SWITCH, 0.004)), 0.6, ring=True)
    for x in (-0.285, 0.285):
        for y in (-0.165, 0.165):
            part.grid(panelled(big_screw(0.009), (x, y, 0.006)), 0.4, ring=True)
    return part.build()


def post_warning(material):
    part = Big("Warning", material)
    on_panel(part, block((0.22, 0.030, 0.004), 0.001, 1), (BUTTON[0], 0.115, 0.007))
    return part.build()


def arrow(part, y, up):
    outline = [(-0.042, -0.018 * up), (0.042, -0.018 * up), (0, 0.030 * up)]
    on_panel(part, plate(outline if up > 0 else outline[::-1], 0.006, 0.001, 1), (SWITCH[0], SWITCH[1] + y, 0.008))


def post_ahead(material):
    part = Big("Ahead", material)
    arrow(part, 0.125, 1)
    return part.build()


def post_back(material):
    part = Big("Back", material)
    arrow(part, -0.110, -1)
    return part.build()


# ---------------------------------------------------------------- what moves on the panel, each with its origin where it sits
def tilted(shape, at=(0, 0, 0), turn=(0, 0, 0)):
    return moved(moved(shape, at, turn), (0, 0, 0), (LEAN, 0, 180))


def lever_steel(material):
    part = Big("Steel", material)
    part.grid(tilted(lathe([(0.010, 0.0001), (0.010, 0.036), (0.036, 0.032), (0.040, 0.0001)], 28, 0.003), turn=UP), 0.7, ring=True)
    points, faces = block((0.022, 0.095, 0.020), 0.005)
    part.solid((tilted(points, (0, 0.035, 0.038)), faces), wear=0.8)
    return part.build()


def lever_red(material):
    part = Big("Red", material)
    part.grid(tilted(lathe([(-0.022, 0.0001), (-0.022, 0.017), (-0.012, 0.022), (0.014, 0.022), (0.022, 0.014), (0.022, 0.0001)], 24, 0.003), (0, 0.082, 0.046), UP), 0.4, ring=True)
    return part.build()


def button_red(material):
    part = Big("Red", material)
    part.grid(tilted(lathe([(0.006, 0.0001), (0.006, 0.064), (0.040, 0.064), (0.054, 0.050), (0.056, 0.0001)], 36, 0.004), turn=UP), 0.4, ring=True)
    return part.build()


# ---------------------------------------------------------------- all of it
LIGHT, AHEAD, BACK_, BEACON = ("M_BridgeLight", (1.0, 0.80, 0.52), 6.0), ("M_BridgeAhead", (0.15, 1.0, 0.35), 5.0), ("M_BridgeBack", (0.15, 1.0, 0.35), 0.2), ("M_BridgeBeacon", (1.0, 0.10, 0.05), 6.0)
MODELS = {
    "BridgeHead": (((head_orange, "orange"), (head_iron, "iron"), (head_teal, "teal"), (head_steel, "steel"), (head_dark, "dark"), (head_warning, "warning")), ((head_lights, LIGHT), (head_beacon, BEACON)), 2048),
    "BridgeSpan": (((span_orange, "orange"), (span_steel, "steel"), (span_iron, "iron")), (), 2048),
    "BridgeFoot": (((foot_orange, "orange"), (foot_iron, "iron"), (foot_steel, "steel"), (foot_warning, "warning")), ((foot_beacon, BEACON),), 2048),
    "BridgePanel": (((post_iron, "iron"), (post_orange, "orange"), (post_dark, "dark"), (post_steel, "steel"), (post_warning, "warning")), ((post_ahead, AHEAD), (post_back, BACK_)), 1024),
    "BridgeLever": (((lever_steel, "steel"), (lever_red, "red")), (), 512),
    "BridgeButton": (((button_red, "red"),), (), 512)}
VIEWS = (("head", (-3.6, 4.6, 7.2), (0, 0.2, 5.8), 32), ("under", (2.6, -5.0, 3.2), (0, -3.2, 5.9), 30), ("deck", (0.1, 0.9, 8.3), (0, -5.0, 6.4), 24), ("side", (9.5, -3.5, 5.0), (0, -4.0, 5.2), 30),
    ("foot", (4.5, -13.5, 2.4), (0, -8.4, 3.6), 28), ("post", (2.5, 1.1, 1.75), (2.3, 0, 1.08), 42))
LAMP = ((1.0, 0.80, 0.52), 40, (1.6, -1.6, 4.4))


def put(objects, at):
    for o in objects:
        o.location = [c * Big.small for c in at]


if arguments()[1] == "look":
    fresh()
    paints, parts, plain = {}, [], []
    for name in MODELS:
        body, shining = built(MODELS[name], paints, COATS)
        parts, plain = parts + body, plain + shining
        if name == "BridgeSpan":
            put(body, (0, ROOT, 0))
            for n in (1, 2):
                more = [o.copy() for o in body]
                for o in more:
                    bpy.context.collection.objects.link(o)
                put(more, (0, ROOT - n * SECTION, 0))
        elif name == "BridgeFoot":
            put(body + shining, (0, ROOT - 3 * SECTION, 0))
        elif name == "BridgePanel":
            put(body + shining, (2.3, 0, 0))
        elif name in ("BridgeLever", "BridgeButton"):
            put(body, panelled(np.array([[0.0, 0.0, 0.004]]), (*(SWITCH if name == "BridgeLever" else BUTTON), 0), (0, 0, 0))[0] + [2.3, 0, 0])
    machine("Bridge", parts, plain, paints.values(), VIEWS, LAMP)
else:
    for name in os.environ.get("ONLY", " ".join(MODELS)).split():
        fresh()
        paints = {}
        body, shining = built(MODELS[name], paints, COATS)
        machine(name, body, shining, paints.values(), VIEWS, LAMP, MODELS[name][2])
