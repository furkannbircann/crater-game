"""Models the shovels in the player's hand, paints them and exports them for Unreal.

blender -b --factory-startup -P make_shovel.py -- <out dir> [look | bake]

look: quick pictures of the model. bake: textures, a .glb for each shovel and the .blend.
import_models.py then brings the .glb files into the game.
Metres. X runs from the hand to the tip, Z is up out of the hollow side of the blade.
"""
import math
import os
import sys

import bpy
import numpy as np

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
from krater_model import *

MODE = arguments()[1]
HAND = 0.36  # from the hand to the top of the blade
LONG, TOP_HALF, SIDE_AT, SIDE_HALF, THICK = 0.30, 0.101, 0.145, 0.110, 0.003
TUBE = 0.0205  # outside of the socket
SHAFT = 0.0178
POSE = (36, 25, -28), 20, -15, -6


# The shaft lies on X; from the socket on, everything leans up into the blade.
_x = np.linspace(-1.2, 0.6, 3601)
_lean = np.radians(13) * step(-0.02, 0.10, _x)
_cx = np.concatenate([[0], np.cumsum(np.cos(_lean[:-1]) * np.diff(_x))]) + _x[0]
_cz = np.concatenate([[0], np.cumsum(np.sin(_lean[:-1]) * np.diff(_x))])


def lean(p):
    a, cx, cz = np.interp(p[..., 0], _x, _lean), np.interp(p[..., 0], _x, _cx), np.interp(p[..., 0], _x, _cz)
    return np.stack([cx - np.sin(a) * p[..., 2] + HAND, p[..., 1], cz + np.cos(a) * p[..., 2]], -1)


# ---------------------------------------------------------------- blade
def height(x, y):
    s = x / LONG
    a = np.abs(y)
    plate = -0.007 + 0.030 * (a / 0.108) ** 2.1 * (1 - 0.40 * s) + 0.16 * np.clip(x - 0.12, 0, None) ** 2
    plate = plate + 0.0007 * wobble(x * 0.8 + y * 1.3, 3, 40) + 0.0005 * wobble(y - x * 0.4, 4, 70)
    r = TUBE * (1 - 0.50 * step(0, 0.66, s))
    c = -0.034 * step(0.0, 0.66, s)
    bulge = np.where(a < r, c + np.sqrt(np.clip(r * r - a * a, 0, None)), c - (a - r) * 4)
    k = 0.011
    h = np.clip(0.5 + 0.5 * (bulge - plate) / k, 0, 1)
    return plate * (1 - h) + bulge * h + k * h * (1 - h)


def outline():
    """The four edges of the blade seen from above, and the patch between them."""
    n, m = 64, 97
    u, v = np.linspace(-1, 1, m), np.linspace(0, 1, n)
    v = v ** 0.92
    bend = 0.020
    past = np.clip(np.abs(u) * TOP_HALF - (TOP_HALF - bend), 0, bend * 0.985)
    top = np.stack([bend - np.sqrt(bend ** 2 - past ** 2), u * TOP_HALF], -1)
    q = np.sin(u * math.pi / 2)
    tip = np.stack([SIDE_AT + (LONG - SIDE_AT) * (1 - np.abs(q) ** 1.72) ** 0.57, q * SIDE_HALF], -1)
    # worn and nicked where it meets the ground
    chips = 0.0012 * wobble(q, 11, 7) + 0.0004 * wobble(q, 12, 19)
    for where, deep, wide in ((-0.42, 0.0018, 0.045), (0.23, 0.0012, 0.040), (0.61, 0.0020, 0.050)):
        chips = chips - deep * np.exp(-((q - where) / wide) ** 2)
    way = np.stack([np.cos(q * 1.35), np.sin(q * 1.35)], -1)
    tip = tip + way * (chips * (1 - np.abs(u) ** 8))[:, None]
    side = np.stack([top[0, 0] + v * (SIDE_AT - top[0, 0]), TOP_HALF + (SIDE_HALF - TOP_HALF) * np.sin(v * math.pi / 2)], -1)
    left = side * [1, -1]
    p = np.zeros((n, m, 2))
    for i, b in enumerate(v):
        w = (u + 1) / 2
        p[i] = (1 - b) * top + b * tip + np.outer(1 - w, left[i]) + np.outer(w, side[i])
        corners = np.outer((1 - w) * (1 - b), top[0]) + np.outer(w * (1 - b), top[-1]) + np.outer((1 - w) * b, tip[0]) + np.outer(w * b, tip[-1])
        p[i] -= corners
    return p


def blade(material):
    xy = outline()
    x, y = xy[..., 0], xy[..., 1]
    front = np.stack([x, y, height(x, y)], -1)
    # the step: the top edge rolls over to the back, except where the socket comes in
    a = np.abs(front[0, :, 1])
    roll = 0.0150 * step(0.026, 0.042, a) * np.sqrt(np.clip(1 - np.clip((a - 0.080) / (TOP_HALF - 0.080), 0, 1) ** 2, 0, 1))
    roll = np.minimum(roll, 0.0150)
    r, rows = 0.0052, []
    for q in np.linspace(1, 0, 11)[:-1]:
        ang = roll * q / r
        extra = np.clip(ang - 1.75, 0, None) * r
        ang = np.minimum(ang, 1.75)
        rows.append(front[0] + np.stack([-r * np.sin(ang) + extra * 0.17, 0 * a, -r * (1 - np.cos(ang)) - extra], -1))
    front = np.concatenate([np.array(rows), front])
    front = lean(front)
    n = np.cross(np.gradient(front, axis=0), np.gradient(front, axis=1))
    n /= np.linalg.norm(n, axis=2, keepdims=True) + 1e-12
    n[n[..., 2].mean() < 0] *= -1
    if n[len(rows) + 20, 48, 2] < 0:
        n = -n
    s = np.concatenate([np.zeros((len(rows), x.shape[1])), x / LONG])
    thick = (THICK * (1 - 0.45 * step(0.6, 1, s)))[..., None]
    back = front - n * thick

    # how much the ground has polished it: the edge first, then the front half
    rim = np.concatenate([np.stack([x[:, 0], y[:, 0]], -1), np.stack([x[-1], y[-1]], -1), np.stack([x[:, -1], y[:, -1]], -1)])
    d = np.sqrt(((np.stack([x, y], -1)[:, :, None] - rim[None, None]) ** 2).sum(-1)).min(-1)
    polish = np.clip(0.85 * np.exp(-d / 0.012) * step(0.05, 0.35, x / LONG) + 1.0 * step(0.30, 0.95, x / LONG), 0, 1)
    polish = np.concatenate([np.repeat(0.35 * (roll > 0.004)[None], len(rows), 0), polish])

    part = Part("Blade", material)
    part.grid(front, polish)
    part.grid(back, polish * 0.8, flip=True)
    loop = [(i, 0) for i in range(front.shape[0])] + [(front.shape[0] - 1, j) for j in range(1, front.shape[1])] + [(i, front.shape[1] - 1) for i in range(front.shape[0] - 2, -1, -1)] + [(0, j) for j in range(front.shape[1] - 2, 0, -1)]
    f, b = np.array([front[k] for k in loop]), np.array([back[k] for k in loop])
    nn = np.array([n[k] for k in loop])
    along = np.roll(f, -1, 0) - np.roll(f, 1, 0)
    out = np.cross(along, nn)
    out /= np.linalg.norm(out, axis=1, keepdims=True) + 1e-12
    mid = np.array([front[len(front) // 2, front.shape[1] // 2]])
    if ((f - mid) * out).sum() < 0:
        out = -out
    half = np.linalg.norm(f - b, axis=1, keepdims=True) / 2
    rows = [(f + b) / 2 + half * (out * math.sin(t) * 0.9 + nn * math.cos(t)) for t in np.linspace(0, math.pi, 6)]
    w = np.array([polish[k] for k in loop])
    part.grid(np.stack(rows, 1), np.repeat(np.maximum(w, 0.45)[:, None], 6, 1), flip=True)
    return part.build(2e-5)


# ---------------------------------------------------------------- socket, shaft, grip
def fittings(material):
    part = Part("Fittings", material)
    # the socket, whose underside closes against the back of the blade
    xs = np.concatenate([np.linspace(-0.176, -0.168, 5), np.linspace(-0.160, 0.085, 34)])
    rows = []
    for x in xs:
        y, z = ring_of(1, 1, 48, math.pi)
        r = TUBE + 0.0009 * (1 - step(-0.176, -0.164, x)) * 1.6 - 0.0012 * step(-0.02, 0.01, x) + 0.00025 * wobble(x, 21, 30)
        shut = step(-0.005, 0.085, x)
        low = np.where(z < 0, z * (1 - shut) - 0.35 * shut * (1 - np.abs(y)), z)
        under = -0.034 * step(0, 0.66, x / LONG) - 0.002 * step(0, 0.03, x)
        w = r * (1 - 0.45 * shut)
        seam = 1 - 0.10 * np.exp(-((y + 0.0) / 0.10) ** 2) * (z < 0) * (1 - shut)
        rows.append(np.stack([np.full(48, x), y * w, low * r * seam * (1 - 0.35 * shut) + under], -1))
    rows = np.array(rows)
    part.grid(lean(rows), 0.12, ring=True)
    mouth = rows[0]
    inner = mouth * [1, 0.86, 0.86]
    part.grid(lean(np.array([inner + [0.03, 0, 0], inner, mouth])), 0.4, ring=True)
    # the weld where the socket goes into the blade
    y = np.linspace(-0.0275, 0.0275, 60)
    z = height(np.zeros_like(y) + 0.001, y)
    ripple = 0.0021 + 0.00045 * np.abs(np.sin(np.linspace(0, 34, 60))) + 0.0002 * wobble(y, 31, 300)
    ripple = ripple * np.clip(np.minimum(np.arange(60), np.arange(60)[::-1]) / 4, 0.15, 1)
    part.grid(lean(bead(np.stack([0.0006 * wobble(y, 32, 200) - 0.0004, y, z], -1), ripple)), 0.25, ring=True)
    for x in (-0.142, -0.060):
        part.grid(lean(dome([x, 0, TUBE - 0.0006], [0, 0, 1], 0.0058, 0.0030)), 0.7, ring=True)
        part.grid(lean(dome([x, 0, -TUBE + 0.0026], [0, 0, -1], 0.0058, 0.0030)), 0.4, ring=True)

    # the grip's collar and its two arms
    xs = np.concatenate([np.linspace(-0.742, -0.735, 5), np.linspace(-0.728, -0.690, 8), np.linspace(-0.686, -0.680, 5)])
    lip = 0.0012 * (np.exp(-((xs + 0.6815) / 0.004) ** 2) + np.exp(-((xs + 0.7400) / 0.004) ** 2))
    collar = turned(xs, 0.0203 + lip, 48)
    part.grid(lean(collar), 0.3, ring=True)
    part.grid(lean(np.array([collar[-1], collar[-1] * [1, 0.85, 0.85], collar[-1] * [1, 0.85, 0.85] - [0.02, 0, 0]])), 0.3, ring=True)
    part.grid(lean(cap(collar[0])), 0.3, ring=True)
    part.grid(lean(dome([-0.712, 0, 0.0200], [0, 0, 1], 0.0052, 0.0028)), 0.7, ring=True)
    for sign in (-1, 1):
        k = np.array([[-0.700, 0.0195], [-0.728, 0.0215], [-0.752, 0.0330], [-0.772, 0.0500], [-0.796, 0.0580], [-0.825, 0.0590], [-0.861, 0.0590]])
        t = np.linspace(0, len(k) - 1, 46)
        for _ in range(1):
            path = np.stack([np.interp(t, range(len(k)), k[:, c]) for c in (0, 1)], -1)
        for _ in range(14):
            path[1:-1] = (path[:-2] + 2 * path[1:-1] + path[2:]) / 4
        d = np.gradient(path, axis=0)
        d /= np.linalg.norm(d, axis=1, keepdims=True)
        side = np.stack([-d[:, 1], d[:, 0]], -1)
        a = np.arange(28) / 28 * 2 * math.pi
        cy, cz = np.sign(np.cos(a)) * np.abs(np.cos(a)) ** 0.45, np.sign(np.sin(a)) * np.abs(np.sin(a)) ** 0.45
        rows = []
        for i in range(len(path)):
            end = min(1.0, math.sqrt(max(0.02, 1 - max(0, (i - 40) / 5.6) ** 2)))
            wide = (0.0085 + 0.0030 * step(-0.72, -0.78, path[i, 0]) * 1.0) * end
            p = path[i] + np.outer(cy * 0.0021, side[i])
            rows.append(np.stack([p[:, 0], sign * p[:, 1], cz * wide], -1))
        rows = np.array(rows)
        part.grid(lean(rows), 0.35, ring=True)
        part.grid(lean(cap(rows[-1])), 0.35, ring=True)
        part.grid(lean(dome([-0.845, sign * 0.0608, 0], [0, sign, 0], 0.0062, 0.0030)), 0.7, ring=True)
    return part.build()


def wood(material):
    part = Part("Wood", material)
    xs = np.concatenate([np.linspace(-0.715, -0.68, 4), np.linspace(-0.672, -0.176, 60), np.linspace(-0.17, -0.150, 3)])
    radii = SHAFT + 0.0008 * step(-0.45, -0.68, xs) + 0.0004 * wobble(xs, 41, 9) - 0.0010 * step(-0.20, -0.172, xs)
    part.grid(lean(turned(xs, radii, 40, lambda x: (0.0011 * wobble(x, 42, 4) * step(-0.17, -0.25, x), 0.0011 * wobble(x, 43, 4) * step(-0.17, -0.25, x)))), 0.5 * step(-0.25, -0.40, xs)[:, None] * np.ones((1, 40)), ring=True)
    ys = np.linspace(-0.0572, 0.0572, 30)
    r = 0.0148 - 0.0016 * (ys / 0.057) ** 2 - 0.0012 * np.clip(np.abs(ys) - 0.053, 0, None) / 0.0042
    bar = turned(ys, r, 36)
    bar = np.stack([bar[..., 1] - 0.845, bar[..., 0], bar[..., 2]], -1)
    part.grid(lean(bar), 0.9, ring=True, along_y=True)
    part.grid(lean(cap(bar[0])), 0.4, ring=True, along_y=True)
    part.grid(lean(cap(bar[-1])), 0.4, ring=True, along_y=True)
    return part.build()


# ---------------------------------------------------------------- paint
def steel(name, fresh):
    """Forged steel: a dark skin that the ground has worn off, rust in what is left, dried soil in the corners."""
    p = Paint(name)
    wear, big, fine = p.wear(), p.noise(16, detail=8), p.noise(95, detail=6, rough=0.7)
    drag = p.noise(6, (0.55, 26, 26), 10, 0.72, 0.15)  # scratches run the way the blade is pushed
    thin = p.noise(9, (0.35, 90, 90), 6, 0.8)
    cross = p.noise(7, (30, 1.2, 30), 6, 0.75, 0.6, (3, 1, 2))
    edge, corner = p.band(p.corner(0.0022), 0.004, 0.06), p.hollow(0.022)
    bare = p.math("ADD", p.math("MULTIPLY", wear, 1.05 if not fresh else 1.3), p.math("MULTIPLY", p.math("SUBTRACT", big, 0.5), 1.1))
    bare = p.math("ADD", bare, p.math("MULTIPLY", p.math("SUBTRACT", drag, 0.5), 0.9))
    bare = p.math("MAXIMUM", p.band(bare, 0.34 if not fresh else 0.10, 0.60 if not fresh else 0.34), p.math("MULTIPLY", edge, 0.9))
    shine = p.mix(p.band(thin, 0.35, 0.68), (0.36, 0.345, 0.33) if not fresh else (0.50, 0.51, 0.53), (0.58, 0.56, 0.53) if not fresh else (0.74, 0.75, 0.77))
    shine = p.mix(p.math("MULTIPLY", p.band(cross, 0.60, 0.70), 0.35), shine, (0.22, 0.20, 0.19))
    skin = p.mix(p.band(big, 0.35, 0.7), (0.040, 0.037, 0.038), (0.085, 0.076, 0.072)) if not fresh else p.mix(p.band(big, 0.35, 0.7), (0.115, 0.125, 0.14), (0.19, 0.20, 0.22))
    colour = p.mix(bare, skin, shine)
    rough = p.mix(bare, p.mix(fine, 0.46, 0.68), p.math("ADD", 0.20, p.math("MULTIPLY", p.math("ADD", drag, thin), 0.22)))
    metal = p.mix(bare, 0.75, 1.0)
    patches = p.noise(24, detail=10, rough=0.72, shift=(5, 5, 5))
    rust = p.math("ADD", p.math("SUBTRACT", patches, 0.5), p.math("SUBTRACT", p.math("MULTIPLY", corner, 0.40), p.math("MULTIPLY", wear, 0.16)))
    rust = p.band(rust, 0.085 if not fresh else 0.24, 0.17 if not fresh else 0.33)
    specks = p.band(p.noise(240, detail=3), 0.66, 0.72)
    rust = p.math("MAXIMUM", rust, p.math("MULTIPLY", specks, 0.55 if not fresh else 0.12))
    rusty = p.mix(p.band(fine, 0.35, 0.65), (0.055, 0.020, 0.010), (0.21, 0.068, 0.020))
    colour, rough, metal = p.mix(rust, colour, rusty), p.mix(rust, rough, 0.86), p.mix(rust, metal, 0.05)
    cake = p.noise(38, detail=9, rough=0.66, shift=(9, 2, 4))
    soil = p.math("ADD", p.math("MULTIPLY", p.math("SUBTRACT", cake, 0.5), 1.6), p.math("MULTIPLY", corner, 0.95))
    smear = p.math("MULTIPLY", p.math("SUBTRACT", p.noise(5, (0.9, 9, 9), 8, 0.7, 0.4, (1, 7, 3)), 0.5), 1.1)
    soil = p.band(p.math("ADD", soil, smear), 0.20 if not fresh else 0.36, 0.44 if not fresh else 0.60)
    dust = p.math("MULTIPLY", p.band(p.noise(11, detail=8, shift=(2, 2, 8)), 0.40, 0.70), 0.34 if not fresh else 0.14)
    soil = p.math("MAXIMUM", soil, dust)
    soily = p.mix(p.band(fine, 0.3, 0.7), tuple(c * 0.55 for c in SOIL), SOIL)
    colour, rough, metal = p.mix(soil, colour, soily), p.mix(soil, rough, 0.95), p.mix(soil, metal, 0.0)
    bump = p.math("ADD", p.math("MULTIPLY", drag, 0.10), p.math("MULTIPLY", thin, 0.05))
    bump = p.math("ADD", bump, p.math("ADD", p.math("MULTIPLY", rust, p.math("MULTIPLY", fine, 0.55)), p.math("MULTIPLY", soil, p.math("ADD", 0.45, p.math("MULTIPLY", p.math("ADD", fine, cake), 0.9)))))
    bump = p.math("SUBTRACT", bump, p.math("MULTIPLY", p.band(cross, 0.62, 0.70), 0.08))
    p.end(colour, rough, metal, bump, 0.0011)
    return p


def timber(name, painted):
    """An ash shaft gone dark where the hands and the dirt have been. Painted, the wood shows only where it is rubbed off."""
    p = Paint(name)
    wear = p.wear()
    rings = p.noise(3.6, (0.45, 17, 17), 5, 0.5, 0.7)
    lines = p.n("ShaderNodeMath", operation="FRACT")
    p.put(lines.inputs[0], p.math("MULTIPLY", rings, 7.0))
    late = p.band(lines.outputs[0], 0.15, 0.95)
    fibre, pores = p.noise(7, (1.1, 75, 75), 6, 0.75), p.noise(16, (0.9, 60, 60), 4, 0.7, 0.0, (4, 4, 1))
    big, fine = p.noise(9, detail=8, shift=(1, 5, 3)), p.noise(130, detail=5)
    colour = p.mix(late, (0.285, 0.150, 0.066), (0.155, 0.072, 0.029))
    colour = p.mix(p.math("MULTIPLY", p.band(fibre, 0.42, 0.72), 0.45), colour, (0.37, 0.215, 0.105))
    colour = p.mix(p.math("MULTIPLY", p.band(pores, 0.60, 0.70), 0.75), colour, (0.075, 0.032, 0.014))
    grime = p.math("ADD", p.math("MULTIPLY", wear, 0.34), p.math("MULTIPLY", p.band(big, 0.40, 0.72), 0.55))
    colour = p.mix(p.math("MULTIPLY", grime, 0.80, True), colour, (0.062, 0.030, 0.015))
    rough = p.mix(wear, p.mix(fibre, 0.52, 0.74), p.mix(fibre, 0.30, 0.48))
    bump = p.math("SUBTRACT", p.math("ADD", p.math("MULTIPLY", fibre, 0.32), p.math("MULTIPLY", late, 0.12)), p.math("MULTIPLY", p.band(pores, 0.58, 0.70), 0.42))
    scar = p.band(p.noise(13, (0.5, 5, 5), 3, 0.5, 0.8, (7, 1, 1)), 0.665, 0.70)
    colour, bump = p.mix(p.math("MULTIPLY", scar, 0.5), colour, (0.40, 0.25, 0.135)), p.math("SUBTRACT", bump, p.math("MULTIPLY", scar, 0.55))
    if painted:
        chip = p.math("ADD", p.math("MULTIPLY", wear, 0.30), p.math("ADD", p.math("MULTIPLY", p.math("SUBTRACT", big, 0.5), 1.0), p.math("MULTIPLY", p.math("SUBTRACT", p.noise(20, (0.6, 7, 7), 8, 0.75), 0.5), 1.1)))
        coat = p.band(chip, 0.17, 0.13)
        orange = p.mix(p.band(big, 0.3, 0.75), (0.80, 0.205, 0.022), (0.56, 0.125, 0.015))
        colour, rough = p.mix(coat, colour, orange), p.mix(coat, rough, p.mix(fine, 0.34, 0.50))
        bump = p.mix(coat, bump, p.math("ADD", 0.75, p.math("MULTIPLY", fibre, 0.08)))
    corner = p.hollow(0.014)
    soil = p.band(p.math("ADD", p.math("MULTIPLY", p.math("SUBTRACT", p.noise(34, detail=9, rough=0.7), 0.5), 1.5), p.math("MULTIPLY", corner, 1.3)), 0.40, 0.66)
    soil = p.math("MAXIMUM", soil, p.math("MULTIPLY", p.band(p.noise(14, detail=8, shift=(3, 3, 3)), 0.42, 0.72), 0.34))
    colour, rough = p.mix(soil, colour, tuple(c * 0.8 for c in SOIL)), p.mix(soil, rough, 0.95)
    bump = p.math("ADD", bump, p.math("MULTIPLY", soil, p.math("MULTIPLY", fine, 0.7)))
    p.end(colour, rough, 0.0, bump, 0.0008)
    return p


bpy.ops.wm.read_factory_settings(use_empty=True)
light_up()
SHOVELS = {"Shovel": (steel("Worn steel", False), timber("Ash", False)), "SteelShovel": (steel("New steel", True), timber("Painted ash", True))}
for only, (name, (metal, shaft)) in enumerate(SHOVELS.items()):
    parts = [blade(metal.m), fittings(metal.m), wood(shaft.m)]
    if MODE == "look":
        bpy.context.view_layer.update()
        picture(name + "_top", (0.36, -0.42, 0.62), (0.40, 0, 0.0), 50, (960, 540))
        picture(name + "_grip", (-0.62, -0.30, 0.34), (-0.38, 0, 0), 50, (960, 540))
        held(name + "_view", parts, *POSE)
    else:
        whole = join(parts, name)
        print("TRIS", name, sum(len(f.vertices) - 2 for f in whole.data.polygons))
        ready = bake(whole, (metal, shaft), name)
        whole.hide_render = True
        bpy.context.scene.cycles.samples = 32
        bpy.context.scene.cycles.use_denoising = True
        held(name + "_baked", [ready], *POSE)
        parts = [whole]
        bpy.data.objects.remove(ready)
    for o in parts:
        o.hide_render = True
        o.hide_set(True)
if MODE == "bake":
    for image in list(bpy.data.images):  # they can be baked again, and would only make the file heavy
        bpy.data.images.remove(image)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out(), "shovel.blend"), compress=True)
