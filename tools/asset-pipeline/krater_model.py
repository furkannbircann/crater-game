"""What the scripts that model the tools and machines share: building meshes out of sheets, painting them, pictures and the bake.

Metres. X runs from the hand to the tip and Z is up.
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Euler, Matrix


def arguments():
    """The folder to write to and what to do: look or bake."""
    return (sys.argv[sys.argv.index("--") + 1:] + ["look"])[:2]


def out():
    os.makedirs(arguments()[0], exist_ok=True)
    return arguments()[0]


def step(a, b, x):
    t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def wobble(x, seed, scale):
    """Smooth noise along a line, about -1 to 1."""
    r = np.random.default_rng(seed)
    return sum(np.sin(np.asarray(x) * scale * f + r.uniform(0, 6.3)) / f ** 0.7 for f in (1, 1.9, 3.3, 5.7)) / 2.2


class Part:
    def __init__(self, name, material):
        self.name, self.material, self.points, self.faces, self.uvs, self.count = name, material, [], [], [], 0
        self.wear, self.grain = [], []

    def grid(self, p, wear=0.0, ring=False, flip=False, along_y=False):
        """A sheet of points, rows by columns. A ring closes on itself along the columns. Its grain runs along X, or Y."""
        wear = np.broadcast_to(np.asarray(wear, float), p.shape[:2])
        n, m = p.shape[:2]
        if ring:
            p, wear = np.concatenate([p, p[:, :1]], 1), np.concatenate([wear, wear[:, :1]], 1)
            m += 1
        across = np.concatenate([np.zeros((n, 1)), np.cumsum(np.linalg.norm(np.diff(p, axis=1), axis=2), 1)], 1)
        across -= across[:, -1:] / 2
        along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=2).mean(1))])
        uv = np.stack([np.repeat(along[:, None], m, 1), across], -1).reshape(-1, 2)
        base = self.count
        self.points.append(p.reshape(-1, 3))
        self.wear.append(wear.reshape(-1))
        self.grain.append((p[..., [1, 0, 2]] + [3, 0, 0] if along_y else p).reshape(-1, 3))
        self.count += n * m
        for i in range(n - 1):
            for j in range(m - 1):
                a = base + i * m + j
                f = (a, a + 1, a + m + 1, a + m)
                f = f[::-1] if flip else f
                self.faces.append(f)
                self.uvs.append([uv[k - base] for k in f])

    def solid(self, shape, place=(0, 0, 0), turn=(0, 0, 0), wear=0.0):
        """Any mesh, as points and faces. Each side of it is painted from straight ahead."""
        points, faces = shape
        base = self.count
        for f in faces:
            corners = points[list(f)]
            normal = np.abs(np.cross(corners[1] - corners[0], corners[2] - corners[0]))
            keep = [k for k in range(3) if k != int(normal.argmax())]
            self.faces.append([base + k for k in f])
            self.uvs.append(corners[:, keep])
        placed = moved(points, place, turn)
        self.points.append(placed)
        self.wear.append(np.full(len(points), float(wear)))
        self.grain.append(placed)
        self.count += len(points)

    def build(self, merge=1e-5, flat=False):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(np.concatenate(self.points).tolist(), [], self.faces)
        layer = mesh.uv_layers.new(name="UVMap")
        layer.data.foreach_set("uv", np.concatenate([np.asarray(u, float).reshape(-1, 2) for u in self.uvs]).reshape(-1))
        mesh.attributes.new("wear", "FLOAT", "POINT").data.foreach_set("value", np.concatenate(self.wear))
        mesh.attributes.new("grain", "FLOAT_VECTOR", "POINT").data.foreach_set("vector", np.concatenate(self.grain).reshape(-1))
        mesh.validate()
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(self.material)
        bpy.context.view_layer.objects.active = obj
        for o in bpy.context.selected_objects:
            o.select_set(False)
        obj.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.remove_doubles(threshold=merge)
        bpy.ops.mesh.normals_make_consistent(inside=False)
        bpy.ops.object.mode_set(mode="OBJECT")
        face_out(mesh)
        mesh.shade_flat() if flat else mesh.shade_smooth()
        return obj


def face_out(mesh):
    """Turns every loose piece of a mesh the right way round. Blender guesses, and can be wrong about a tube with open ends."""
    bm = bmesh.new()
    bm.from_mesh(mesh)
    left, wrong = set(bm.faces), []
    while left:
        piece, edge = [], [left.pop()]
        while edge:
            f = edge.pop()
            piece.append(f)
            for e in f.edges:
                for g in e.link_faces:
                    if g in left:
                        left.remove(g)
                        edge.append(g)
        middle = sum((f.calc_center_median() for f in piece), piece[0].normal * 0) / len(piece)
        if sum((f.calc_center_median() - middle).dot(f.normal) * f.calc_area() for f in piece) < 0:
            wrong += piece
    if wrong:
        bmesh.ops.reverse_faces(bm, faces=wrong)
        bm.to_mesh(mesh)
    bm.free()


def moved(points, place=(0, 0, 0), turn=(0, 0, 0)):
    """Points turned by degrees about X, Y and Z, and then put in their place."""
    m = np.array(Euler([math.radians(a) for a in turn], "XYZ").to_matrix())
    return points @ m.T + np.asarray(place, float)


def crisp(profile, b=0.0009, light=False):
    """Breaks the corners of a profile a little, so that they catch the light and stay sharp when shaded smooth.
    Light does it with fewer points, for small things that there are many of."""
    p = [np.asarray(q, float) for q in profile]
    rows = [p[0]]
    for a, c, d in zip(p, p[1:], p[2:]):
        u, v = a - c, d - c
        lu, lv = np.linalg.norm(u[:2]), np.linalg.norm(v[:2])
        u, v = u / lu, v / lv
        if u[:2] @ v[:2] < -0.995:
            rows.append(c)
            continue
        k = min(b, lu * 0.16, lv * 0.16)
        if light:
            rows += [c + u * k, c + v * k]
            continue
        rows += [c + u * k * 2.6, c + u * k, c + (u + v) * k * 0.3, c + v * k, c + v * k * 2.6]
    return rows + [p[-1]]


def loft(stations, sides=72, b=0.0012):
    """A body along X through stations of x, half width, half height, height of the middle, and how square it is (2 is round)."""
    a = np.arange(sides) / sides * 2 * math.pi + math.pi
    rows = []
    for x, y, z, up, n in crisp(stations, b):
        far = (np.abs(np.sin(a)) ** n + np.abs(np.cos(a)) ** n) ** (-1 / n)
        rows.append(np.stack([np.full(sides, x), y * far * np.sin(a), up + z * far * np.cos(a)], -1))
    return np.array(rows)


def lathe(profile, sides=48, b=0.0009, shape=None, light=False):
    """A round piece along X from places x and radii. A shape makes it other than round: a factor for each angle and row."""
    a = np.arange(sides) / sides * 2 * math.pi + math.pi
    rows = []
    for x, r in crisp(profile, b, light):
        r = np.full(sides, max(r, 1e-5)) if shape is None else np.maximum(r * shape(a, x), 1e-5)
        rows.append(np.stack([np.full(sides, x), r * np.sin(a), r * np.cos(a)], -1))
    return np.array(rows)


def block(size, bevel=0.0015, segments=2):
    """A box with broken edges, for Part.solid."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co = [c * s for c, s in zip(v.co, size)]
    if bevel:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bevel, min(size) * 0.45), segments=segments, profile=0.5, affect="EDGES")
    bm.verts.index_update()
    shape = np.array([v.co[:] for v in bm.verts]), [[v.index for v in f.verts] for f in bm.faces]
    bm.free()
    return shape


def screw(radius=0.0045):
    """A cap screw with a hexagonal hole, looking along X."""
    outside = lathe([(-0.002, radius), (radius * 0.75, radius), (radius * 0.75, radius * 0.62)], 24, 0.0005)
    a = np.arange(24) / 24 * 2 * math.pi + math.pi
    six = math.cos(math.pi / 6) / np.cos((a % (math.pi / 3)) - math.pi / 6)
    hole = [np.stack([np.full(24, x), k * radius * six * np.sin(a), k * radius * six * np.cos(a)], -1) for x, k in ((radius * 0.74, 0.60), (radius * 0.70, 0.56), (radius * 0.2, 0.56), (radius * 0.2, 0.01))]
    return np.concatenate([outside, np.array(hole)])


def smooth_path(points, n=60, times=30):
    """A soft line past some points."""
    k = np.asarray(points, float)
    way = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(k, axis=0), axis=1))])
    t = np.linspace(0, way[-1], n)
    p = np.stack([np.interp(t, way, k[:, c]) for c in range(3)], -1)
    for _ in range(times):
        p[1:-1] = (p[:-2] + 2 * p[1:-1] + p[2:]) / 4
    return p


def sweep(path, shape, up=(0, 1, 0)):
    """Draws a shape along a line: points across it, the same all the way or one set for each step."""
    path, shape = np.asarray(path, float), np.asarray(shape, float)
    t = np.gradient(path, axis=0)
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    side = np.cross(up, t)
    side /= np.linalg.norm(side, axis=1, keepdims=True)
    over = np.cross(t, side)
    shape = np.broadcast_to(shape, (len(path),) + shape.shape[-2:])
    return path[:, None] + side[:, None] * shape[..., :1] + over[:, None] * shape[..., 1:]


def squared(half_a, half_b, n=3.0, sides=28):
    """The outline of a rounded rectangle, for sweep."""
    a = np.arange(sides) / sides * 2 * math.pi
    far = (np.abs(np.cos(a)) ** n + np.abs(np.sin(a)) ** n) ** (-1 / n)
    return np.stack([half_a * far * np.cos(a), half_b * far * np.sin(a)], -1)


def back_handle(part):
    """The handle at the back of a machine, a loop that a whole glove fits through."""
    loop = smooth_path([(-0.105, 0, 0.056), (-0.150, 0, 0.074), (-0.205, 0, 0.074), (-0.243, 0, 0.044), (-0.250, 0, -0.010), (-0.240, 0, -0.056), (-0.200, 0, -0.080), (-0.150, 0, -0.080), (-0.105, 0, -0.056)], 90, 40)
    way = np.linspace(0, 1, 90)
    held = step(0.34, 0.38, way) * (1 - step(0.68, 0.72, way))
    ribs = held * (0.0012 * (np.sin(way * 90 / 2.0 * math.pi) > 0))
    part.grid(sweep(loop, np.array([squared(0.0130 + 0.0028 * h + b, 0.0155 + 0.0022 * h + b, 3.0) for h, b in zip(held, ribs)])), 0.15 + 0.75 * held[:, None] * np.ones((1, 28)), ring=True)


def ring_of(radius_y, radius_z, sides, turn=0.0):
    a = np.arange(sides) / sides * 2 * math.pi + turn
    return np.sin(a) * radius_y, np.cos(a) * radius_z


def turned(xs, radii, sides=40, wob=None):
    """A round bar along X."""
    rows = []
    for k, (x, r) in enumerate(zip(xs, radii)):
        y, z = ring_of(r, r, sides, math.pi)
        dy, dz = (0, 0) if wob is None else wob(x)
        rows.append(np.stack([np.full(sides, x), y + dy, z + dz], -1))
    return np.array(rows)


def cap(xs_ring):
    """Closes the end of a ring with a slightly domed lid."""
    c = xs_ring.mean(0)
    return np.array([xs_ring, c + (xs_ring - c) * 0.55, c + (xs_ring - c) * 0.02])


def bead(points, radius, sides=10):
    """A line of weld along points."""
    p = np.asarray(points)
    t = np.gradient(p, axis=0)
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    side = np.cross(t, [1, 0, 0])
    side /= np.linalg.norm(side, axis=1, keepdims=True) + 1e-9
    up = np.cross(side, t)
    a = np.arange(sides) / sides * 2 * math.pi
    radius = np.broadcast_to(radius, len(p))
    return np.array([p[k] + radius[k] * (np.outer(np.cos(a), side[k]) + np.outer(np.sin(a), up[k])) for k in range(len(p))])


def dome(at, up, radius, tall, sides=20):
    """The head of a rivet."""
    up = np.asarray(up, float) / np.linalg.norm(up)
    e = np.cross(up, [1, 0, 0] if abs(up[0]) < 0.9 else [0, 1, 0])
    e /= np.linalg.norm(e)
    g = np.cross(up, e)
    a = np.arange(sides) / sides * 2 * math.pi
    rows = []
    for t in np.linspace(0, 1, 8):
        r, h = radius * math.cos(t * math.pi / 2) ** 0.7 + 1e-5, tall * math.sin(t * math.pi / 2)
        rows.append(np.asarray(at) + up * h + r * (np.outer(np.cos(a), e) + np.outer(np.sin(a), g)))
    return np.array(rows)


# ---------------------------------------------------------------- machines
UP = (0, -90, 0)  # stands a round piece on its end
FRONT = (90, 0, 0)  # turns a plate that lies on the ground to look along -Y
LOOK = (0, 0, -90)  # turns a round piece to look along -Y
SIDE = (90, 0, 90)  # stands a plate up so that its outline is Y and Z


class Big(Part):
    """A part of a machine. It is written down at its real size but built this much smaller, where the paints of the tools fit it, and
    grows back in the bake."""
    small = 1 / 8

    def build(self, merge=1e-5, flat=False):
        self.points, self.grain = [p * Big.small for p in self.points], [g * Big.small for g in self.grain]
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
    if bevel:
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


def closed(tube):
    """A pipe or a sweep with both of its ends shut."""
    lid = lambda ring: [ring.mean(0) + (ring - ring.mean(0)) * share for share in (0.0001, 0.8)]
    return np.concatenate([lid(tube[0]), tube, lid(tube[-1])[::-1]])


def board(part, wide, deep, thick, x, y, z, bevel=0.008, wear=0.0):
    part.solid(block((wide, deep, thick), bevel), (x, y, z), wear=wear)


def arch(half, spring, foot, sides=20):
    """The outline of an arched hole, from its right foot over the top to its left foot."""
    a = np.linspace(0, math.pi, sides)
    return [(half, foot)] + [(half * math.cos(t), spring + half * math.sin(t)) for t in a] + [(-half, foot)]


def along(part, shape, place, turn=(0, 0, 0), wear=0.0):
    """Wood whose grain runs along the piece, however it lies."""
    part.solid(shape, place, turn, wear)
    part.grain[-1] = shape[0] + [place[0] + 7 * place[2], place[1], place[2]]


def spoke(part, start, to, radius, wear=0.2, sides=14):
    """A round bar between two points."""
    a, b = np.array(start, float), np.array(to, float)
    way = b - a
    long = np.linalg.norm(way)
    turn = (0, -math.degrees(math.asin(way[2] / long)), math.degrees(math.atan2(way[1], way[0])))
    part.grid(moved(lathe([(0, 0.0001), (0, radius), (long, radius), (long, 0.0001)], sides, 0.002), a, turn), wear, ring=True)


def ball(part, at, radius, wear=0.6):
    a = np.linspace(0, math.pi, 9)
    part.grid(moved(np.array([np.stack([np.full(16, -radius * math.cos(t)), radius * max(math.sin(t), 1e-4) * np.sin(b), radius * max(math.sin(t), 1e-4) * np.cos(b)], -1) for t in a for b in [np.arange(16) / 8 * math.pi]]), at), wear, ring=True)


def way(start, to):
    """The middle, the length and the turn of a straight piece that is modelled along X."""
    a, b = np.array(start, float), np.array(to, float)
    d = b - a
    long = np.linalg.norm(d)
    return (a + b) / 2, long, -math.degrees(math.asin(d[2] / long)), math.degrees(math.atan2(d[1], d[0]))


def bar(part, start, to, wide, tall, bevel=0.008, wear=0.2, roll=0):
    at, long, up, round_ = way(start, to)
    part.solid(block((long, wide, tall), bevel), at, (roll, up, round_), wear)


def rolled(part, outline, start, to, roll=0, bevel=0.003, wear=0.2):
    """A steel section of this outline between two points."""
    at, long, up, round_ = way(start, to)
    points, faces = plate(outline, long, bevel, 1)
    part.solid((moved(points, (0, 0, 0), SIDE), faces), at, (roll, up, round_), wear)


def ell(s, t=0.012):
    return [(-s / 2, -s / 2), (s / 2, -s / 2), (s / 2, -s / 2 + t), (-s / 2 + t, -s / 2 + t), (-s / 2 + t, s / 2), (-s / 2, s / 2)]


def eye(w, h, f=0.022, t=0.016):
    a, b, c, d = w / 2, h / 2, t / 2, h / 2 - f
    return [(-a, -b), (a, -b), (a, -d), (c, -d), (c, d), (a, d), (a, b), (-a, b), (-a, d), (-c, d), (-c, -d), (-a, -d)]


def disc(part, at, radius, thick, turn=(0, 0, 0), sides=32, b=0.004, wear=0.3):
    part.grid(moved(lathe([(-thick / 2, 0.0001), (-thick / 2, radius), (thick / 2, radius), (thick / 2, 0.0001)], sides, b, light=sides < 24), at, turn), wear, ring=True)


def sheave(part, at, radius, thick=0.05, turn=(0, 0, 0)):
    t = thick / 2
    part.grid(moved(lathe([(-t, 0.0001), (-t, radius), (-t * 0.55, radius), (-t * 0.2, radius - 0.022), (t * 0.2, radius - 0.022), (t * 0.55, radius), (t, radius), (t, 0.0001)], 36, 0.002, light=True), at, turn), 0.6, ring=True)


def crate_of(part, x, y, z):
    """A bin for small parts, open at the top and low at the front."""
    t = 0.009
    part.solid(block((0.166, 0.230, t), 0.002), (x, y, z + t / 2))
    part.solid(block((0.164, t, 0.133), 0.002), (x, y + 0.116, z + 0.0675))
    part.solid(block((0.164, t, 0.058), 0.002), (x, y - 0.116, z + 0.030))
    side = plate([(-0.12, 0), (0.12, 0), (0.12, 0.135), (0.02, 0.135), (-0.12, 0.060)], t, 0.002, 1)
    for a in (-0.0855, 0.0855):
        part.solid(side, (x + a, y, z), (90, 0, 90))


def gear(part, r, thick, teeth, place, turn=(0, 0, 0)):
    t = thick / 2
    web = [(-1.3 * t, 0.0001), (-1.3 * t, 0.24 * r), (-0.4 * t, 0.27 * r), (-0.4 * t, 0.72 * r), (-t, 0.76 * r), (-t, 0.90 * r)]
    part.grid(moved(lathe(web + [(-x, y) for x, y in web[::-1]], 40, 0.03 * r), place, turn), 0.3, ring=True)
    points, faces = block((thick * 0.96, 0.105 * r * 36 / teeth, 0.17 * r), 0.012 * r, 1)
    for n in range(teeth):
        part.solid((moved(moved(points, (0, 0, 0.95 * r)), (0, 0, 0), (n * 360 / teeth, 0, 0)), faces), place, turn, 0.3)

# ---------------------------------------------------------------- what cuts the ground
def around(count, first=0.0):
    for n in range(count):
        a = first + n * 2 * math.pi / count
        yield math.degrees(a), math.cos(a), math.sin(a)


def tapered(part, start, to, profile, sides=12, wear=0.5):
    """A round piece between two points, from shares of the way and radii."""
    a, b = np.array(start, float), np.array(to, float)
    _, long, up, round_ = way(a, b)
    part.grid(moved(lathe([(x * long, r) for x, r in profile], sides, 0.002, light=True), a, (0, up, round_)), wear, ring=True)


def holder(part, start, to, r):
    tapered(part, start, to, [(-0.25, 0.0001), (-0.25, r), (0.42, r * 0.92), (0.50, r * 0.6), (0.50, 0.0001)], 12, 0.4)


def tip(part, start, to, r):
    tapered(part, start, to, [(0.45, 0.0001), (0.45, r * 0.56), (0.72, r * 0.50), (1.0, r * 0.10), (1.0, 0.0001)], 10, 1.0)


# ---------------------------------------------------------------- shared by the machines on the rim
BACK, RIM = 1.80, 1.95  # where the middle of a hopper is behind its machine, and the height of its rim


def corrugated(long, tall, deep=0.036, thick=0.010):
    """Folded sheet steel that runs along X and stands up along Z."""
    fold = 0.28
    n = round(long / fold)
    line = [((k * fold + x) * long / (n * fold) - long / 2, d * deep) for k in range(n)
            for x, d in ((0.010, 0), (0.090, 0), (0.108, 0.12), (0.132, 0.88), (0.150, 1), (0.230, 1), (0.248, 0.88), (0.272, 0.12))]
    return plate(line + [(x, y + thick) for x, y in line[::-1]], tall, 0)


def hopper_orange(part):
    """The hopper over the belt: its legs and the band round its rim."""
    for a in (-1, 1):
        for y in (BACK - 0.52, BACK + 0.52):
            rolled(part, eye(0.12, 0.12, 0.014, 0.012), (a * 0.98, y, 0.30), (a * 0.98, y, RIM - 0.10), 90)
        rolled(part, ell(0.060), (a * 0.98, BACK - 0.48, 0.45), (a * 0.98, BACK + 0.48, 1.50), 0)
        rolled(part, ell(0.060), (a * 0.955, BACK + 0.48, 0.45), (a * 0.955, BACK - 0.48, 1.50), 180)
    band = [(RIM - 0.24, 0.985), (RIM - 0.24, 1.012), (RIM - 0.02, 1.012), (RIM + 0.012, 1.028), (RIM + 0.030, 1.005), (RIM + 0.016, 0.955), (RIM - 0.012, 0.955), (RIM - 0.012, 0.986), (RIM - 0.24, 0.985)]
    part.grid(standing(band, (0, BACK, 0), 72, 0.006), ring=True)


def hopper_iron(part):
    """Its ribs, neck and gate."""
    for n in range(8):
        a = math.radians(n * 45 + 22.5)
        fin = plate([(0.262, 0.62), (0.985, RIM - 0.24), (1.010, RIM - 0.24), (1.010, RIM - 0.34), (0.330, 0.62)], 0.016, 0.002, 1)
        part.solid(fin, (0, BACK, 0), (90, 0, math.degrees(a)))
    for z, r in ((1.14, 0.632),):
        part.grid(standing([(z - 0.035, r - 0.020), (z - 0.035, r + 0.060), (z + 0.035, r + 0.075), (z + 0.035, r + 0.020), (z - 0.035, r - 0.020)], (0, BACK, 0), 48, 0.004), ring=True)
    part.solid(plate(box(-0.36, 0.36, -0.36, 0.36, 0.03), 0.030, 0.004), (0, BACK, 0.575))
    part.solid(plate(box(-0.36, 0.36, -0.36, 0.36, 0.03), 0.030, 0.004), (0, BACK, 0.500))
    for a in (-1, 1):
        for y in (BACK - 0.52, BACK + 0.52):  # they hold the rim
            part.solid(plate([(0, 0), (0.14, 0), (0.14, 0.13), (0, 0.13)], 0.030, 0.004, 1), (a * 0.985, y, RIM - 0.235), (90, 0, 180 if a > 0 else 0))
            part.solid(block((0.17, 0.17, 0.020), 0.004), (a * 0.98, y, RIM - 0.095))


def hopper_steel(part):
    """The cone, the gate that shuts it, and the rod that moves that."""
    cone = [(0.49, 0.20), (0.49, 0.262), (0.62, 0.262), (RIM - 0.24, 0.975), (RIM - 0.01, 0.990), (RIM - 0.01, 0.966), (RIM - 0.24, 0.950), (0.63, 0.236), (0.60, 0.20), (0.49, 0.20)]
    part.grid(standing(cone, (0, BACK, 0), 72, 0.006), 0.4, ring=True)
    part.solid(block((0.50, 0.95, 0.022), 0.003), (0, BACK + 0.20, 0.5375), wear=0.7)  # the gate that shuts it
    spoke(part, (0, BACK + 0.62, 0.5375), (0, BACK + 0.74, 0.5375), 0.018, 0.8)


def hopper_teal(part):
    """What pushes the gate."""
    part.grid(moved(lathe([(0, 0.0001), (0, 0.055), (0.30, 0.055), (0.30, 0.0001)], 24, 0.006), (0, BACK + 0.70, 0.5375), (0, 0, 90)), 0.2, ring=True)


# ---------------------------------------------------------------- paint
class Paint:
    """A material whose colour, roughness, metal and bumps are kept as sockets, so that each can be baked alone."""

    def __init__(self, name):
        self.m = bpy.data.materials.new(name)
        self.m.use_nodes = True
        self.t = self.m.node_tree
        self.t.nodes.clear()
        self.at = self.n("ShaderNodeAttribute", attribute_name="grain").outputs["Vector"]

    def n(self, kind, **settings):
        node = self.t.nodes.new(kind)
        for k, v in settings.items():
            setattr(node, k, v)
        return node

    def put(self, socket, value):
        if isinstance(value, bpy.types.NodeSocket):
            self.t.links.new(value, socket)
        elif isinstance(value, tuple) and len(value) == 3 and socket.type == "RGBA":
            socket.default_value = (*value, 1)
        else:
            socket.default_value = value

    def math(self, op, a, b=0.0, clamp=False):
        node = self.n("ShaderNodeMath", operation=op, use_clamp=clamp)
        self.put(node.inputs[0], a)
        self.put(node.inputs[1], b)
        return node.outputs[0]

    def noise(self, scale, stretch=(1, 1, 1), detail=6.0, rough=0.6, bend=0.0, shift=(0, 0, 0)):
        place = self.n("ShaderNodeMapping")
        self.put(place.inputs["Vector"], self.at)
        place.inputs["Scale"].default_value = stretch
        place.inputs["Location"].default_value = shift
        node = self.n("ShaderNodeTexNoise")
        self.put(node.inputs["Vector"], place.outputs[0])
        for k, v in (("Scale", scale), ("Detail", detail), ("Roughness", rough), ("Distortion", bend)):
            node.inputs[k].default_value = v
        return node.outputs[0]

    def band(self, value, low, high, a=0.0, b=1.0):
        node = self.n("ShaderNodeMapRange", interpolation_type="SMOOTHSTEP")
        for k, v in (("Value", value), ("From Min", low), ("From Max", high), ("To Min", a), ("To Max", b)):
            self.put(node.inputs[k], v)
        return node.outputs[0]

    def mix(self, share, a, b):
        colour = not isinstance(a, float) or not isinstance(b, float)
        if colour and all(isinstance(v, bpy.types.NodeSocket) and v.type == "VALUE" or isinstance(v, float) for v in (a, b)):
            colour = False
        node = self.n("ShaderNodeMix", data_type="RGBA" if colour else "FLOAT")
        self.put(node.inputs[0], share)
        ins = [i for i in node.inputs if i.type == ("RGBA" if colour else "VALUE")]
        ins = ins if colour else ins[1:]
        self.put(ins[0], a)
        self.put(ins[1], b)
        return [o for o in node.outputs if o.type == ("RGBA" if colour else "VALUE")][0]

    def axes(self):
        node = self.n("ShaderNodeSeparateXYZ")
        self.put(node.inputs[0], self.at)
        return node.outputs[0], node.outputs[1], node.outputs[2]

    def line(self, value, places, width):
        """1 on thin lines where a value passes some places."""
        found = 0.0
        for at in places:
            gap = self.math("ABSOLUTE", self.math("SUBTRACT", value, at))
            here = self.band(gap, width, width * 0.55)
            found = here if found == 0.0 else self.math("MAXIMUM", found, here)
        return found

    def wear(self):
        return self.n("ShaderNodeAttribute", attribute_name="wear").outputs["Fac"]

    def hollow(self, distance):
        """1 deep in a corner, 0 in the open."""
        node = self.n("ShaderNodeAmbientOcclusion", samples=8)
        node.inputs["Distance"].default_value = distance
        return self.math("SUBTRACT", 1.0, node.outputs["AO"], True)

    def corner(self, radius):
        """1 on a sharp edge, 0 on a flat face."""
        soft = self.n("ShaderNodeBevel", samples=6)
        soft.inputs["Radius"].default_value = radius
        dot = self.n("ShaderNodeVectorMath", operation="DOT_PRODUCT")
        self.put(dot.inputs[0], soft.outputs[0])
        self.put(dot.inputs[1], self.n("ShaderNodeNewGeometry").outputs["Normal"])
        return self.math("SUBTRACT", 1.0, dot.outputs["Value"], True)

    def end(self, colour, rough, metal, bump, depth):
        self.colour, self.rough, self.metal = colour, rough, metal
        node = self.n("ShaderNodeBump")
        node.inputs["Strength"].default_value = 1.0
        node.inputs["Distance"].default_value = depth
        self.put(node.inputs["Height"], bump)
        self.shader = self.n("ShaderNodeBsdfPrincipled")
        self.put(self.shader.inputs["Base Color"], colour)
        self.put(self.shader.inputs["Roughness"], rough)
        self.put(self.shader.inputs["Metallic"], metal)
        self.put(self.shader.inputs["Normal"], node.outputs[0])
        self.out = self.n("ShaderNodeOutputMaterial")
        if arguments()[1] == "look":  # whatever is seen from behind would be a hole in the game
            seen, wrong, either = self.n("ShaderNodeNewGeometry"), self.n("ShaderNodeEmission"), self.n("ShaderNodeMixShader")
            self.put(wrong.inputs["Color"], (1.0, 0.0, 1.0))
            self.t.links.new(seen.outputs["Backfacing"], either.inputs[0])
            self.t.links.new(self.shader.outputs[0], either.inputs[1])
            self.t.links.new(wrong.outputs[0], either.inputs[2])
            self.t.links.new(either.outputs[0], self.out.inputs[0])
        else:
            self.t.links.new(self.shader.outputs[0], self.out.inputs[0])
        self.light = self.n("ShaderNodeEmission")
        pack = self.n("ShaderNodeCombineColor")
        for k, v in enumerate((self.math("SUBTRACT", 1.0, self.hollow(0.05)), rough, metal)):
            self.put(pack.inputs[k], v)
        self.packed = pack.outputs[0]
        return self.m

    def show(self, what):
        """Shows one channel alone, or the whole paint again."""
        if what is None:
            self.t.links.new(self.shader.outputs[0], self.out.inputs[0])
            return
        self.put(self.light.inputs["Color"], what if isinstance(what, bpy.types.NodeSocket) else (what,) * 3 + (1,))
        self.t.links.new(self.light.outputs[0], self.out.inputs[0])


SOIL = (0.40, 0.105, 0.032)


def dirty(p, colour, rough, metal, bump, soil=0.25, reach=0.014):
    """Old grease in the corners, and the ground's dust over everything."""
    corner, fine = p.hollow(reach), p.noise(120, detail=5, rough=0.7)
    grease = p.band(p.math("ADD", corner, p.math("MULTIPLY", p.math("SUBTRACT", p.noise(30, detail=8, shift=(6, 1, 2)), 0.5), 0.9)), 0.16, 0.55)
    colour, rough = p.mix(p.math("MULTIPLY", grease, 0.80), colour, (0.020, 0.013, 0.010)), p.mix(p.math("MULTIPLY", grease, 0.7), rough, 0.62)
    metal = p.mix(p.math("MULTIPLY", grease, 0.8), metal, 0.0)
    cake = p.band(p.math("ADD", p.math("MULTIPLY", corner, 0.75), p.math("MULTIPLY", p.math("SUBTRACT", p.noise(26, detail=9, rough=0.68, shift=(9, 2, 4)), 0.5), 1.5)), 0.36, 0.62)
    dust = p.math("MAXIMUM", p.math("MULTIPLY", cake, min(1.0, soil * 3)), p.math("MULTIPLY", p.band(p.noise(10, detail=8, shift=(2, 2, 8)), 0.40, 0.72), soil))
    colour, rough, metal = p.mix(dust, colour, p.mix(p.band(fine, 0.3, 0.7), tuple(c * 0.55 for c in SOIL), SOIL)), p.mix(dust, rough, 0.95), p.mix(dust, metal, 0.0)
    return colour, rough, metal, p.math("ADD", bump, p.math("MULTIPLY", cake, p.math("MULTIPLY", fine, 0.5 * min(1.0, soil * 3))))


def painted(name, coat, stripes=None, rings=(), gloss=0.36, soil=0.22, chipped=1.0, flat=False, holes=None):
    """Sheet metal under a coat that is chipped at the edges and scratched. Stripes warn between two places along X; they wind round it, or run
    aslant over flat sides. Holes are so far apart along X and Z, and so wide."""
    p = Paint(name)
    x, y, z = p.axes()
    big, fine = p.noise(14, detail=8), p.noise(140, detail=5)
    colour = p.mix(p.band(big, 0.3, 0.75), coat, tuple(c * 0.72 for c in coat))
    if stripes:
        slant = p.n("ShaderNodeMath", operation="FRACT")
        across = p.math("ADD", y, z) if flat else p.math("MULTIPLY", p.math("ARCTAN2", y, z), 10 * 0.036 / (2 * math.pi))
        p.put(slant.inputs[0], p.math("MULTIPLY", p.math("ADD", x, across), 1 / 0.036))
        black = p.math("GREATER_THAN", slant.outputs[0], 0.5)
        inside = p.math("MULTIPLY", p.math("GREATER_THAN", x, stripes[0]), p.math("LESS_THAN", x, stripes[1]))
        colour = p.mix(inside, colour, p.mix(black, (0.80, 0.235, 0.022), (0.018, 0.014, 0.014)))
    rough = p.mix(fine, gloss, gloss + 0.16)
    edge = p.math("MULTIPLY", p.band(p.corner(0.0030), 0.004, 0.075), p.band(p.noise(34, detail=9, rough=0.75, shift=(4, 4, 4)), 0.38, 0.58))
    knocks = p.band(p.noise(21, detail=10, rough=0.78, shift=(8, 3, 1)), 0.625 / chipped ** 0.12, 0.635 / chipped ** 0.12)
    chip = p.math("MAXIMUM", p.band(edge, 0.30, 0.42), knocks)
    deep = p.math("MULTIPLY", chip, p.band(p.noise(60, detail=6, shift=(1, 8, 5)), 0.36, 0.44))
    colour, rough = p.mix(chip, colour, (0.060, 0.052, 0.050)), p.mix(chip, rough, 0.70)
    colour, rough, metal = p.mix(deep, colour, (0.46, 0.44, 0.42)), p.mix(deep, rough, 0.34), p.math("MULTIPLY", deep, 1.0)
    scratch = p.math("MAXIMUM", p.band(p.noise(8, (0.7, 38, 38), 3, 0.6, 0.5), 0.665, 0.685), p.band(p.noise(8, (30, 1.0, 6), 3, 0.6, 0.7, (2, 9, 4)), 0.67, 0.69))
    colour, rough = p.mix(p.math("MULTIPLY", scratch, 0.55), colour, (0.30, 0.27, 0.25)), p.mix(scratch, rough, 0.6)
    bump = p.math("SUBTRACT", p.math("MULTIPLY", fine, 0.10), p.math("ADD", p.math("MULTIPLY", chip, 0.35), p.math("MULTIPLY", scratch, 0.16)))
    if rings:
        gap = p.line(x, rings, 0.0011)
        colour, rough, bump = p.mix(gap, colour, (0.010, 0.008, 0.008)), p.mix(gap, rough, 0.8), p.math("SUBTRACT", bump, p.math("MULTIPLY", gap, 1.4))
        metal = p.mix(gap, metal, 0.0)
    if holes:
        off = [p.math("SUBTRACT", p.math("FRACT", p.math("DIVIDE", v, holes[0])), 0.5) for v in (x, z)]
        far = p.math("SQRT", p.math("ADD", p.math("MULTIPLY", off[0], off[0]), p.math("MULTIPLY", off[1], off[1])))
        gap = p.band(far, holes[1] / holes[0] * 0.55, holes[1] / holes[0] * 0.45)
        colour, rough, metal, bump = p.mix(gap, colour, (0.006, 0.005, 0.005)), p.mix(gap, rough, 0.9), p.mix(gap, metal, 0.0), p.math("SUBTRACT", bump, p.math("MULTIPLY", gap, 1.6))
    colour, rough, metal, bump = dirty(p, colour, rough, metal, bump, soil)
    p.end(colour, rough, metal, bump, 0.0006)
    return p


def rubber(name, shade=0.018, soil=0.30):
    """Black rubber and plastic, rubbed shiny where it is held."""
    p = Paint(name)
    fine, big = p.noise(420, detail=3), p.noise(18, detail=8)
    colour = p.mix(p.band(big, 0.3, 0.75), (shade, shade * 0.95, shade * 0.95), (shade * 2.1, shade * 1.95, shade * 1.9))
    colour = p.mix(p.math("MULTIPLY", p.band(p.corner(0.0025), 0.01, 0.12), 0.35), colour, (0.11, 0.10, 0.095))
    rough = p.mix(p.wear(), p.mix(big, 0.62, 0.84), p.mix(big, 0.36, 0.52))
    colour, rough, metal, bump = dirty(p, colour, rough, 0.0, p.math("MULTIPLY", fine, 0.5), soil)
    p.end(colour, rough, metal, bump, 0.0005)
    return p


def metal(name, tone=(0.40, 0.385, 0.37), rough=(0.26, 0.46), cast=False, soil=0.20):
    """Bare metal: turned and scratched, or cast with a grainy skin that is only bright on its edges."""
    p = Paint(name)
    big, fine = p.noise(17, detail=8), p.noise(150 if not cast else 230, detail=5, rough=0.7)
    turned = p.noise(9, (90, 1.0, 1.0), 6, 0.8)
    colour = p.mix(p.band(big, 0.3, 0.75), tone, tuple(c * 0.62 for c in tone))
    edge = p.band(p.corner(0.0025), 0.006, 0.09)
    colour = p.mix(p.math("MULTIPLY", edge, 0.75), colour, (0.62, 0.60, 0.57))
    shine = p.mix(p.math("ADD", p.math("MULTIPLY", big, 0.5), p.math("MULTIPLY", turned if not cast else fine, 0.5)), rough[0], rough[1])
    shine = p.mix(p.math("MULTIPLY", edge, 0.8), shine, 0.24)
    stain = p.math("MULTIPLY", p.band(p.noise(23, detail=10, rough=0.74, shift=(5, 5, 5)), 0.60, 0.68), 0.8)
    colour, shine = p.mix(stain, colour, (0.12, 0.045, 0.018)), p.mix(stain, shine, 0.8)
    bump = p.math("MULTIPLY", fine, 0.9) if cast else p.math("MULTIPLY", turned, 0.14)
    colour, shine, bare, bump = dirty(p, colour, shine, p.mix(stain, 1.0, 0.3), bump, soil)
    p.end(colour, shine, bare, bump, 0.0006)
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


def glowing(name, colour, strength):
    """Stands in for a part that the game colours itself."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    shader = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = shader.inputs["Emission Color"].default_value = (*colour, 1)
    shader.inputs["Emission Strength"].default_value, shader.inputs["Roughness"].default_value = strength, 0.35
    return m


ORANGE, TEAL = (0.78, 0.200, 0.020), (0.040, 0.095, 0.130)
COATS = {
    "orange": lambda: painted("Orange coat", ORANGE), "teal": lambda: painted("Teal coat", TEAL, gloss=0.42), "red": lambda: painted("Red coat", (0.40, 0.030, 0.018), soil=0.30, chipped=2.5),
    "cream": lambda: painted("Cream coat", (0.52, 0.42, 0.28)), "warning": lambda: painted("Stripes", ORANGE, (-9, 9), flat=True, chipped=2.0),
    "iron": lambda: metal("Cast", (0.145, 0.14, 0.14), (0.42, 0.66), True), "steel": lambda: metal("Steel", (0.42, 0.41, 0.395), (0.24, 0.46)), "dark": lambda: rubber("Rubber")}


def built(model, paints, coats):
    """Makes the parts of a model: what it is made of with the coat of each, and what shines on it. Coats already in paints are used again."""
    body, shining = model[:2]
    for _, key in body:
        paints.setdefault(key, coats[key]())
    return [make(paints[key].m) for make, key in body], [make(glowing(*light)) for make, light in shining]


# ---------------------------------------------------------------- pictures
def light_up():
    scene = bpy.context.scene
    world = scene.world = bpy.data.worlds.new("Dusk")
    world.use_nodes = True
    t = world.node_tree
    sky = t.nodes.new("ShaderNodeTexGradient")
    co, place, ramp = t.nodes.new("ShaderNodeTexCoord"), t.nodes.new("ShaderNodeMapping"), t.nodes.new("ShaderNodeValToRGB")
    split = t.nodes.new("ShaderNodeSeparateXYZ")
    t.links.new(co.outputs["Generated"], split.inputs[0])
    shift = t.nodes.new("ShaderNodeMapRange")
    shift.inputs["From Min"].default_value, shift.inputs["From Max"].default_value = -1, 1
    t.links.new(split.outputs[2], shift.inputs[0])
    t.links.new(shift.outputs[0], ramp.inputs[0])
    for at, c in ((0.0, (0.30, 0.095, 0.035)), (0.48, (0.42, 0.15, 0.06)), (0.52, (0.95, 0.62, 0.38)), (0.66, (0.34, 0.45, 0.60)), (1.0, (0.13, 0.22, 0.38))):
        e = ramp.color_ramp.elements.new(at)
        e.color = (*c, 1)
    back = [n for n in t.nodes if n.type == "BACKGROUND"][0]
    t.links.new(ramp.outputs[0], back.inputs[0])
    back.inputs[1].default_value = 0.8
    for turn, power, c, size in (((52, 12, -40), 4.2, (1, 0.80, 0.56), 0.03),):
        sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))
        sun.data.energy, sun.data.color, sun.data.angle = power, c, size
        sun.rotation_euler = [math.radians(a) for a in turn]
        scene.collection.objects.link(sun)
    scene.render.engine = "CYCLES"
    scene.cycles.samples, scene.cycles.use_denoising = 32, True
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = "HIP"
    prefs.get_devices()
    for d in prefs.devices:
        d.use = d.type == "HIP"
    scene.cycles.device = "GPU" if any(d.use for d in prefs.devices) else "CPU"
    print("DEVICE", scene.cycles.device, [d.name for d in prefs.devices if d.use])
    scene.view_settings.view_transform = "AgX"
    scene.render.threads_mode, scene.render.threads = "FIXED", 9


def fresh():
    """An empty scene with the light of the crater."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    light_up()


def picture(name, eye, target, lens, size=(1280, 720)):
    from mathutils import Vector
    scene = bpy.context.scene
    cam = bpy.data.objects.new("Eye", bpy.data.cameras.new("Eye"))
    scene.collection.objects.link(cam)
    cam.data.lens, cam.data.clip_start = lens, 0.01
    cam.location = eye
    cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.filepath = os.path.join(out(), name + ".png")
    bpy.ops.render.render(write_still=True)


def held(name, objects, where, pitch, yaw, roll=0.0):
    """The way the game holds it, seen from the player's eye. Takes the place and the turn as the game has them."""
    from mathutils import Euler, Matrix, Vector
    # the game's X, Y (right) and Z are X, -Y and Z here
    turn = Euler((math.radians(roll), math.radians(-pitch), math.radians(-yaw)), "XYZ").to_matrix().to_4x4()
    where = Matrix.Translation(Vector((where[0], -where[1], where[2])) / 100) @ turn
    before = {o: o.matrix_world.copy() for o in objects}
    for o in objects:
        o.matrix_world = where @ before[o]
    picture(name, (0, 0, 0), (1, 0, 0), 36 / 2 / math.tan(math.radians(45)))
    for o in objects:
        o.matrix_world = before[o]


def join(parts, name, weigh=False, gap=0.004):
    """One mesh out of the parts, with the sheets of all of them laid out side by side, this far apart."""
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.name = obj.data.name = name
    if weigh:  # flat faces shade flat right up to their broken edges
        bpy.ops.object.modifier_add(type="WEIGHTED_NORMAL")
        obj.modifiers[-1].weight, obj.modifiers[-1].keep_sharp = 60, True
        bpy.ops.object.modifier_apply(modifier=obj.modifiers[-1].name)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method="SCALED", margin=gap)
    bpy.ops.object.mode_set(mode="OBJECT")
    return obj


def bake(obj, paints, name, side=2048, plain=(), size=1.0):
    """Turns the paints into a texture for the colour, one for occlusion, roughness and metal, and one for the bumps. Plain parts keep
    their own material, for the game to colour. What was modelled small comes out this many times bigger."""
    scene = bpy.context.scene
    scene.cycles.samples, scene.cycles.use_denoising = 12, False
    scene.render.bake.margin = 10
    images = {}
    for what in ("Color", "Surface", "Normal"):
        image = bpy.data.images.new(f"T_{name}_{what}", side, side, alpha=False)
        image.colorspace_settings.name = "sRGB" if what == "Color" else "Non-Color"
        for p in paints:
            node = p.t.nodes.get("Target") or p.n("ShaderNodeTexImage", name="Target")
            node.image = image
            for other in p.t.nodes:
                other.select = other == node
            p.t.nodes.active = node
            p.show({"Color": p.colour, "Surface": p.packed, "Normal": None}[what])
        bpy.ops.object.bake(type="NORMAL" if what == "Normal" else "EMIT", use_clear=True)
        image.filepath_raw, image.file_format = os.path.join(out(), image.name + ".png"), "PNG"
        image.save()
        images[what] = image
    for p in paints:
        p.show(None)

    m = bpy.data.materials.new(f"M_{name}")
    m.use_nodes = True
    t = m.node_tree
    shader = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED")
    tex = {k: t.nodes.new("ShaderNodeTexImage") for k in images}
    for k, n in tex.items():
        n.image = images[k]
    split, bump = t.nodes.new("ShaderNodeSeparateColor"), t.nodes.new("ShaderNodeNormalMap")
    t.links.new(tex["Color"].outputs[0], shader.inputs["Base Color"])
    t.links.new(tex["Surface"].outputs[0], split.inputs[0])
    t.links.new(split.outputs[1], shader.inputs["Roughness"])
    t.links.new(split.outputs[2], shader.inputs["Metallic"])
    t.links.new(tex["Normal"].outputs[0], bump.inputs["Color"])
    t.links.new(bump.outputs[0], shader.inputs["Normal"])
    ready = obj.copy()
    ready.data = obj.data.copy()
    ready.name = ready.data.name = f"SM_{name}"
    bpy.context.collection.objects.link(ready)
    ready.data.materials.clear()
    ready.data.materials.append(m)
    ready.data.polygons.foreach_set("material_index", [0] * len(ready.data.polygons))
    copies = [ready]
    for o in plain:
        copies.append(o.copy())
        copies[-1].data = o.data.copy()
        bpy.context.collection.objects.link(copies[-1])
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for o in copies:
        for extra in ("wear", "grain"):
            o.data.attributes.remove(o.data.attributes[extra])
        o.select_set(True)
    bpy.context.view_layer.objects.active = ready
    if plain:
        bpy.ops.object.join()
    ready.data.transform(Matrix.Scale(size, 4))
    bpy.ops.export_scene.gltf(filepath=os.path.join(out(), f"SM_{name}.glb"), export_format="GLB", use_selection=True, export_tangents=True, export_animations=False)
    return ready


def machine(name, parts, plain, paints, views, lamp, side=4096):
    """Takes pictures of a machine that stands on the ground and has a lamp somewhere, or bakes it for the game and saves it."""
    print("TRIS", {o.name: sum(len(f.vertices) - 2 for f in o.data.polygons) for o in parts + plain})
    if arguments()[1] == "look":
        light = bpy.data.objects.new("Lamp", bpy.data.lights.new("Lamp", "POINT"))
        light.data.color, light.data.energy, light.data.shadow_soft_size, light.location = lamp[0], lamp[1] * Big.small ** 2, 0.2 * Big.small, [c * Big.small for c in lamp[2]]
        bpy.context.scene.collection.objects.link(light)
        bpy.ops.mesh.primitive_plane_add(size=8)
        ground = bpy.data.materials.new("Ground")
        ground.use_nodes = True
        next(n for n in ground.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Base Color"].default_value = (*SOIL, 1)
        bpy.context.object.data.materials.append(ground)
        for view, eye, target, lens in views:
            if not os.environ.get("ONLY") or view in os.environ["ONLY"]:
                picture(view, [c * Big.small for c in eye], [c * Big.small for c in target], lens, (960, 720))
        return
    ready = bake(join(parts, name, True, 0.0015), tuple(paints), name, side, plain, 1 / Big.small)
    print("TRIS", name, sum(len(f.vertices) - 2 for f in ready.data.polygons))
    bpy.data.objects.remove(ready)
    for image in list(bpy.data.images):
        bpy.data.images.remove(image)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out(), name.lower() + ".blend"), compress=True)
