"""blender -b --factory-startup -P tools/asset-pipeline/make_lobby.py -- Saved look
Export the same rig at metre scale for every lobby seat. Separate the skull at the head bone.
"""
import sys, struct
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import make_robot as robot
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

folder = Path(__file__).resolve().parents[2] / "Content/Krater/Interface/Menu/Robots"
robot.fresh()
parts = robot.pieces_of("miner", {})
pivot = robot.at("head")
colors = dict(dark="1a1720", iron="493733", steel="897568", lamp="fff6df",
              crystal="77fff1", ore="6d4537", stripes="f69829")
skins = [("397986","f97a20","ebd1a5","abffff"), ("e9d9ba","da3927","ffdbaa","ffce69"),
         ("392e41","8449bb","907474","ffabdf"), ("284461","399ce6","ccdfea","90fff7")]
origins = [np.zeros(3),pivot]+[robot.at(b+s) for s in ("_r","_l") for b in ("upperarm","lowerarm")]
def joint(name):
    if name == "Head":
        return 1
    if name.startswith(("UpperArm","Forearm","Hand")):
        return (2 if name.endswith("_r") else 4) + int(not name.startswith("UpperArm"))
    return 0

# Bake short-range contact shadows from neighbouring parts in rest space.
points, triangles = [], []
for objects in parts.values():
    for obj in objects:
        mesh = obj.data
        mesh.calc_loop_triangles()
        start = len(points)
        triangles.extend(tuple(start+j for j in t.vertices) for t in mesh.loop_triangles)
        points.extend(v.co/robot.Big.small for v in mesh.vertices)
tree = BVHTree.FromPolygons(points,triangles,all_triangles=True)
rays = [Vector((np.cos(i*2.4),np.sin(i*2.4),(i+.5)/16-1)).normalized() for i in range(32)]
def shade(p,n):
    normal = Vector(n)
    start = Vector(p)+normal*.001
    obscured = 0
    for ray in rays:
        weight = normal.dot(ray)
        if weight <= 0:
            continue
        distance = tree.ray_cast(start,ray,.18)[3]
        if distance is not None:
            obscured += weight*(1-distance/.18)
    return max(.36,1-obscured*.095)

groups = []
for index, origin in enumerate(origins):
    verts, faces = [], []
    offset = 0
    for name, objects in parts.items():
        if joint(name) != index:
            continue
        for obj in objects:
            mesh = obj.data
            coat = obj.name.split()[1].split(".")[0]
            slot = list(colors).index(coat) if coat in colors else len(colors)+["main","second","face","eyes"].index(coat)
            xyz = np.array([v.co[:] for v in mesh.vertices])/robot.Big.small
            normals = np.array([v.normal[:] for v in mesh.vertices])
            ao = np.array([shade(p,n) for p,n in zip(xyz,normals)])
            light = (.58 + .54*np.maximum(0, normals @ [-.48,-.62,.62]))*ao
            light += .7*np.maximum(0,normals @ [-.28,-.89,.36])**38 * ao
            light += 1.1*np.maximum(0,normals @ [.84,.32,.438])**4*ao
            light += .12*np.maximum(0,-normals[:,2])*ao
            uv = np.column_stack((np.clip(light/2,.01,.99),np.full(len(xyz),(slot+.5)/16)))
            verts.append(np.column_stack((xyz-origin,uv)))
            mesh.calc_loop_triangles()
            faces.append(np.array([t.vertices[:] for t in mesh.loop_triangles])+offset)
            offset += len(xyz)
    groups.append((np.vstack(verts).astype("<f4"),np.vstack(faces).astype("<i4")))
with (folder/"Lobby.bin").open("wb") as out:
    out.write(struct.pack("<ii",len(groups),1))
    for (v,f), origin in zip(groups,origins):
        print("Lobby",v.shape,f.shape,v[:,:3].min(0),v[:,:3].max(0))
        out.write(struct.pack("<ii",len(v),f.size))
        out.write(v.tobytes())
        out.write(f.tobytes())
        out.write(struct.pack("<10f",*origin,0,0,0,1,1,1,1))
for i, skin in enumerate(skins):
    image = bpy.data.images.new("Lobby",256,128,alpha=True)
    pixels = np.ones((128,256,4),np.float32)
    for row, code in enumerate([*colors.values(),*skin]):
        rgb = np.array(list(bytes.fromhex(code)))/255
        value = np.linspace(0,2,256)[:,None]
        strip = rgb if row in (3,4,11) else rgb*value + np.maximum(0,value-.86)*[.62,.46,.31]
        pixels[120-row*8:128-row*8,:,:3] = np.clip(strip,0,1)
    image.pixels.foreach_set(pixels.ravel())
    image.filepath_raw = str(folder/f"Lobby{i}.png")
    image.file_format = "PNG"
    image.save()
