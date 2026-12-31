"""Blender 5.3 background render: -b -P tools/asset-pipeline/make_lobby_camp.py [-- draft]."""
import bpy, random, sys
from math import sin, cos, atan2, hypot, radians, pi
from mathutils import Vector
from pathlib import Path

root = Path(__file__).resolve().parents[2]
art = root/'assets/art'
draft = 'draft' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 3 if draft else 16
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 4
scene.cycles.sample_clamp_indirect = 5
scene.render.resolution_x,scene.render.resolution_y = 2560,1440
scene.render.resolution_percentage = 40 if draft else 100
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGB'
scene.render.filepath = str(root/('Saved/camp-draft.png' if draft else 'Content/Krater/Interface/Menu/LobbyLandscape.png'))
rng = random.Random(381)
link = scene.collection.objects.link
cache = {}
def place(name,x,y,z,size,angle=0):
    if name not in cache:
        with bpy.data.libraries.load(str(art/(name+'.blend'))) as (src,dst):
            dst.objects = src.objects
        cache[name] = [o for o in dst.objects if o.type == 'MESH']
    for proto in cache[name]:
        ob = proto.copy()
        ob.parent = None
        link(ob)
        ob.location = (x,y,z)
        ob.rotation_euler = (0,0,radians(angle))
        ob.scale = (size,)*3
        ob.name = name+' • '+proto.name

def light(kind,loc,target,power,color,radius):
    data = bpy.data.lights.new(kind,kind)
    ob = bpy.data.objects.new(kind,data)
    link(ob)
    ob.location = loc
    ob.rotation_euler = (Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
    data.energy,data.color = power,color
    if kind=='SUN': data.angle=radians(radius)
    elif kind=='AREA': data.shape='DISK'; data.size=radius
    else: data.shadow_soft_size=radius

cam = bpy.data.cameras.new('Kamp')
scene.camera = bpy.data.objects.new('Kamp',cam)
link(scene.camera)
lens,horizon,height = 1460,365,1.55
cam.lens = lens*36/1920
cam.shift_y = (horizon-540)/1920
scene.camera.location = (0,0,height)
scene.camera.rotation_euler = (pi/2,0,0)
cam.clip_end = 300
cam.dof.use_dof = True
cam.dof.focus_distance = 6.1
cam.dof.aperture_fstop = .57
world = bpy.data.worlds.new('Krater günbatımı')
scene.world = world
world.use_nodes = True
nodes,wire = world.node_tree.nodes,world.node_tree.links.new
def node(kind): return nodes.new('ShaderNode'+kind)
coord = node('TexCoord')
sep = node('SeparateXYZ')
wire(coord.outputs['Normal'],sep.inputs[0])
sky = node('MapRange')
sky.inputs[1].default_value = -.30
sky.inputs[2].default_value = -.125
wire(sep.outputs['Z'],sky.inputs[0])
ramp = node('ValToRGB')
ramp.color_ramp.elements[0].color = (.11,.29,.62,1)
ramp.color_ramp.elements[1].color = (1.85,.84,.39,1)
ramp.color_ramp.elements.new(.53).color = (.65,.65,.85,1)
wire(sky.outputs[0],ramp.inputs[0])
wire(ramp.outputs[0],nodes.get('Background').inputs[0])
nodes.get('Background').inputs[1].default_value = .42
light('SUN',(7,5,5),(0,0,0),3.1,(1,.61,.32),6)
light('AREA',(-3,1,6),(0,6,0),320,(.55,.72,1),6)
light('AREA',(1,6,5),(0,6,0),155,(1,.72,.48),4)

# FKraterField::CraterHeight, looking from the outer strip across the camp.
def ground(x,y):
    y -= 31
    t = max(0,min(1,(hypot(x,y)-54)/46))
    a = atan2(y,x)
    return t*t*(3-2*t)*(21+5*sin(a*3+1)+3*sin(a*7))+t*(1.6*sin(x*.21)*cos(y*.17)+.8*sin(x*.53+y*.4))
verts = [(x,y,ground(x,y)) for y in range(-3,150) for x in range(-112,113)]
faces = [(i,i+1,i+226,i+225) for i in range(len(verts)-225) if i%225<224]
mesh = bpy.data.meshes.new('Krater')
mesh.from_pydata(verts,[],faces)
land = bpy.data.objects.new('Krater',mesh)
link(land)
sand = bpy.data.materials.new('Kızıl kum')
sand.use_nodes = True
mesh.materials.append(sand)
nodes,wire = sand.node_tree.nodes,sand.node_tree.links.new
bs = nodes.get('Principled BSDF')
bs.inputs['Roughness'].default_value=.87
coord=node('TexCoord')
noise=node('TexNoise')
noise.inputs['Scale'].default_value=2.7
noise.inputs['Detail'].default_value=7
wire(coord.outputs['Object'],noise.inputs[0])
ramp=node('ValToRGB')
ramp.color_ramp.elements[0].position=.22
ramp.color_ramp.elements[0].color=(.17,.041,.018,1)
ramp.color_ramp.elements[1].position=.78
ramp.color_ramp.elements[1].color=(.58,.215,.084,1)
wire(noise.outputs[0],ramp.inputs[0])
wire(ramp.outputs[0],bs.inputs['Base Color'])
bump=node('Bump')
bump.inputs['Distance'].default_value=.028
wire(noise.outputs[0],bump.inputs['Height'])
wire(bump.outputs[0],bs.inputs['Normal'])
for i in range(75):
    x,y = rng.uniform(-65,65),rng.uniform(80,117)
    place('craterspire',x,y,ground(x,y)-1,rng.uniform(4,15),rng.uniform(-180,180))
for i in range(130):
    y = rng.uniform(7,46)
    x = rng.choice([-1,1])*rng.uniform(.35,.78)*y
    place('craterrock',x,y,-.03,rng.uniform(.3,2.5),rng.random()*360)
for i in range(190):
    x,y = rng.uniform(-4,4),rng.uniform(4,11)
    if abs(x)<3.1 and 5.3<y<6.95: continue
    place('craterstone',x,y,0,rng.uniform(.03,.24),rng.random()*360)
place('furnace',-7.3,16,0,6,24)
place('yard',9.5,20,0,7.5,-26)
place('fuelpump',4.9,8.8,0,4,-23)
place('bench',-5.9,8.9,0,2.8,24)
for x in range(-16,17,4):
    place('borderflag',x,25,0,3.2,-24)
for x in [-4.3,4.3]:
    place('soilmound',x,7,0,7)
light('POINT',(-6.65,13.75,1),(0,0,0),650,(1,.16,.025),.65)
# Screen-space centres from AKraterTrio. Keep the seal's original star and clamps.
size = .405
depth = lens*(height-.4*size)/(700-horizon)
for u in [498,840,1176,1532]:
    x = (u-960)*depth/lens
    place('lightseal',x,depth,.25*size,size)
    light('POINT',(x,depth,.38),(0,0,0),9,(1,.39,.07),.29)
for mat in bpy.data.materials:
    if not mat.node_tree: continue
    for prefix, strength in [('M_SealLight',6),('M_FurnaceHot',5),('M_FuelPumpLight',8),('M_BenchLight',5),('M_YardLight',6)]:
        if mat.name.startswith(prefix):
            for n in mat.node_tree.nodes:
                if n.type=='BSDF_PRINCIPLED':
                    n.inputs['Emission Strength'].default_value=strength
                    if prefix=='M_SealLight':
                        n.inputs['Emission Color'].default_value=(1,.42,.06,1)
# A thin layer of sunlit dust across the far rim, behind the equipment.
bpy.ops.mesh.primitive_cube_add(location=(0,86,19))
dust=bpy.context.object
dust.name='Krater tozu'
dust.scale=(110,63,26)
mist=bpy.data.materials.new('Toz')
mist.use_nodes=True
dust.data.materials.append(mist)
nodes,wire=mist.node_tree.nodes,mist.node_tree.links.new
nodes.remove(nodes.get('Principled BSDF'))
fog=node('VolumeScatter')
fog.inputs['Density'].default_value=.003
fog.inputs['Color'].default_value=(1,.61,.37,1)
wire(fog.outputs[0],nodes.get('Material Output').inputs['Volume'])
tree=bpy.data.node_groups.new('Kamp ışıkları','CompositorNodeTree')
scene.compositing_node_group=tree
tree.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
layers=tree.nodes.new('CompositorNodeRLayers')
glare=tree.nodes.new('CompositorNodeGlare')
glare.inputs['Type'].default_value='Fog Glow'
glare.inputs['Threshold'].default_value=1.4
glare.inputs['Strength'].default_value=.8
glare.inputs['Size'].default_value=.26
output=tree.nodes.new('NodeGroupOutput')
layers.location=(-400,0)
output.location=(320,0)
tree.links.new(layers.outputs['Image'],glare.inputs['Image'])
tree.links.new(glare.outputs['Image'],output.inputs[0])
if not draft:
    # A small soft ember for Slate, with a hot centre and transparent falloff.
    ember=bpy.data.images.new('LobbyEmber',64,64,alpha=True)
    pixels=[]
    for y in range(64):
        for x in range(64):
            r=hypot(x-31.5,y-31.5)/32
            hot=max(0,1-r*5)
            pixels.extend((1,.27+.68*hot,.025+.48*hot,min(1,hot*2+.56*max(0,1-r)**3)))
    ember.pixels.foreach_set(pixels)
    ember.filepath_raw=str(root/'Content/Krater/Interface/Menu/LobbyEmber.png')
    ember.file_format='PNG'
    ember.save()
    bpy.data.images.remove(ember)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(art/'lobby_camp.blend'),compress=True)
bpy.ops.render.render(write_still=True)
