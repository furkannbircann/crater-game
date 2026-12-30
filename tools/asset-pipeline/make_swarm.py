"""Blender -b assets/art/concepts/kazici/kazici.blend -P make_swarm.py -- output
Merge the study into parts with one palette lookup per face. Keep common foot origin.
"""
import bpy
import math
import os
import sys
import random
from mathutils import Vector
from mathutils.noise import noise

out = sys.argv[-1]
random.seed(12)
parts = {}
col = next(c for c in bpy.data.collections if 'Kazıcı' in c.name)
bpy.context.view_layer.update()
objects = list(col.objects)
for obj in objects:
    if obj.type != 'MESH':
        continue
    name = obj.name.split('.')[0]
    p = obj.data.vertices[0].co if not obj.location.length else obj.location
    side = 'R' if p.x > 0 else 'L'
    if name in ('Kıl','Sakal','Kirpik','Kaş kılı','Kum izi','İkinci ışık','Diken') or name=='Çil' and random.random()>.15:
        continue
    if name.startswith('Üst kol'):
        key = 'Arm'+side
    elif name.startswith('Ön kol') or name in ('Bilek','Avuç','Parmak','Kazıcı uç','Başparmak'):
        key = 'Hand'+side
    elif name in ('Arka bacak','Arka bacak • mafsal','Baldır','Baldır • mafsal','Ayak','Ayak parmağı'):
        key = 'Legs'
    else:
        key = 'Body'
    parts.setdefault(key, []).append(obj)

scene = bpy.context.scene
scene.collection.children.link(col)
bpy.context.view_layer.update()
for key, group in parts.items():
    name = "Swarm"+key
    verts, faces, uv = [], [], []
    palette = {}
    for o in group:
        me=o.data
        start=len(verts)
        for vert in me.vertices:
            verts.append((o.rotation_euler.to_matrix() @ vert.co+o.location)*(.32/3.85))
        for f in me.polygons:
            mat=me.materials[f.material_index]
            tone=tuple(mat.diffuse_color[:3])
            ix=palette.setdefault(tone,len(palette))
            faces.append([start+i for i in f.vertices])
            uv.append(ix)
    me=bpy.data.meshes.new('SM_'+name)
    me.from_pydata(verts,[],faces)
    me.update()
    tex=me.uv_layers.new()
    for f,idx in zip(me.polygons,uv):
        f.use_smooth=True
        for i in f.loop_indices:
            tex.data[i].uv=((idx+.5)/32,.5)
    obj=bpy.data.objects.new('SM_'+name,me)
    scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    image=bpy.data.images.new("T_"+name,128,4,alpha=False)
    row=[]
    for tone in list(palette)+[(0,0,0)]*(32-len(palette)):
        row.extend([min(1,max(0,x)**(1/2.2)) for x in tone]+[1.0])
    image.pixels=[v for y in range(4) for j in range(32) for x in range(4) for v in row[j*4:j*4+4]]
    image.pack()
    mat=bpy.data.materials.new('M_'+name)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    texture=nodes.new('ShaderNodeTexImage')
    texture.image=image
    bs=nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=.43
    mat.node_tree.links.new(texture.outputs[0],bs.inputs['Base Color'])
    me.materials.append(mat)
    weld=obj.modifiers.new('Close seams','WELD')
    weld.merge_threshold=.00003
    bpy.ops.object.modifier_apply(modifier=weld.name)
    dec=obj.modifiers.new('Game mesh','DECIMATE')
    dec.ratio=min(1, (9400 if key=='Body' else 1700 if key=='Legs' else 980)/max(1,len(me.polygons)*2))
    bpy.ops.object.modifier_apply(modifier=dec.name)
    tri=obj.modifiers.new('Triangles','TRIANGULATE')
    bpy.ops.object.modifier_apply(modifier=tri.name)
    tex=me.uv_layers.active
    for face in me.polygons:
        x=sum(tex.data[i].uv.x for i in face.loop_indices)/3
        for i,(dx,y) in zip(face.loop_indices,[(-.002,.33),(.002,.33),(0,.66)]):
            tex.data[i].uv=(x+dx,y)
    bpy.ops.export_scene.gltf(filepath=os.path.join(out,'SM_'+name+'.glb'),export_format='GLB',use_selection=True,export_animations=False,export_tangents=True)
    print('MESH',name,len(me.polygons),len(palette))
