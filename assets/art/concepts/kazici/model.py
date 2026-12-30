"""Blender character study. Run with --factory-startup -b -P this_file -- output_dir [draft]."""
import bpy, math, os, random, sys
from math import sin, cos, pi, sqrt
from mathutils import Vector, Euler
from mathutils.geometry import interpolate_bezier

args = sys.argv[sys.argv.index('--')+1:]
out = args[0]
draft = 'draft' in args
os.makedirs(out, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
random.seed(35)
body = bpy.data.collections.new("01   /   Kazıcı")
scene.collection.children.link(body)
studio = bpy.data.collections.new("02   /   Sunum")
scene.collection.children.link(studio)
unit = .32/3.85
root = bpy.data.objects.new("Kazıcı  •  32 cm", None)
body.objects.link(root)
root.scale = (unit,)*3

def paint(name, color, gloss=.4, variance=0, coat=.0, metal=0):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*color,1)
    m.use_nodes=True
    t=m.node_tree
    bs=next(n for n in t.nodes if n.type=='BSDF_PRINCIPLED')
    def node(k,x,y):
        a=t.nodes.new('ShaderNode'+k)
        a.location=(x,y)
        return a
    bs.inputs['Base Color'].default_value=(*color,1)
    bs.inputs['Roughness'].default_value=gloss
    bs.inputs['Coat Weight'].default_value=coat
    bs.inputs['Coat Roughness'].default_value=.27
    bs.inputs['Metallic'].default_value=metal
    if variance:
        variance *= .64
        uv=node('TexCoord',-1150,100)
        texture=node('TexNoise',-900,350)
        texture.inputs['Scale'].default_value=16
        texture.inputs['Detail'].default_value=6
        t.links.new(uv.outputs['Object'],texture.inputs[0])
        ramp=node('ValToRGB',-545,340)
        cr=ramp.color_ramp
        for a,b in zip(cr.elements,[.29,.49]):
            a.position=b
        cr.elements[0].color=(*(v*(1-variance) for v in color),1)
        cr.elements[1].color=(*(v*(1+variance*.46) for v in color),1)
        cr.elements.new(.352).color=(*(v*(1-variance*.48) for v in color),1)
        t.links.new(texture.outputs[0],ramp.inputs[0])
        t.links.new(ramp.outputs[0],bs.inputs['Base Color'])
        fine=node('TexNoise',-890,-100)
        fine.inputs['Scale'].default_value=115
        fine.inputs['Detail'].default_value=3
        t.links.new(uv.outputs['Object'],fine.inputs[0])
        bump=node('Bump',-490,-100)
        bump.inputs['Strength'].default_value=.29
        bump.inputs['Distance'].default_value=.00045
        t.links.new(fine.outputs[0],bump.inputs['Height'])
        t.links.new(bump.outputs[0],bs.inputs['Normal'])
    return m

walnut=paint("Kestane",(.164,.046,.017),.385,.68,.24)
amber=paint("Kehribar",(.27,.091,.035),.40,.74,.17)
honey=paint("Bal",(.43,.205,.081),.42,.85,.12)
tan=paint("Kum",(.41,.206,.098),.43,.72,.14)
chin=paint("Çene",(.26,.102,.043),.47,.7)
rim=paint("Tarçın",(.08,.019,.008),.42,.5,.12)
umber=paint("Koyu kabuk",(.034,.009,.004),.37,.36,.18)
mouth=paint("Ağız",(.021,.004,.003),.65)
white=paint("Göz",(.91,.814,.66),.25,0,.28)
tooth=paint("Diş",(.895,.702,.431),.32)
iris=paint("İris",(.26,.145,.042),.32,.82,.26)
black=paint("Göz bebeği",(.004,.002,.0015),.19,0,.44)
spark=paint("Parıltı",(1,.98,.9),.15)
sp=next(n for n in spark.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
sp.inputs['Emission Color'].default_value=(1,.94,.85,1)
sp.inputs['Emission Strength'].default_value=1.5
hair=paint("Kirpik",(.059,.016,.007),.55)
fleck=paint("Çil",(.171,.061,.019),.58)
wing=paint("Kanat",(.135,.030,.01),.34,.77,.31)
vein=paint("Kanat damarı",(.354,.095,.021),.41,.41,.12)
nail=paint("Kazıcı tırnak",(.112,.041,.017),.35,.58,.21)

def mesh(name,verts,faces,mat,smooth=True):
    me=bpy.data.meshes.new(name)
    me.from_pydata(verts,[],faces)
    me.materials.append(mat)
    me.update()
    for f in me.polygons: f.use_smooth=smooth
    o=bpy.data.objects.new(name,me)
    body.objects.link(o)
    o.parent=root
    return o

def grid(name,f,m,n,mat,loop=True,flip=False):
    verts=[f(i/m,j/n) for j in range(n+1) for i in range(m if loop else m+1)]
    faces=[]
    w=m if loop else m+1
    for j in range(n):
        for i in range(m):
            a=j*w+i
            b=j*w+(i+1)%w
            p=(a,b,b+w,a+w)
            faces.append(p[::-1] if flip else p)
    return mesh(name,verts,faces,mat)

def egg(name,where,size,mat,tilt=(0,0,0),q=1,steps=28):
    def power(t):
        return math.copysign(abs(t)**q,t)
    def f(u,v):
        a=2*pi*u
        b=(v-.5)*pi
        return (size[0]*power(cos(a)*cos(b)),size[1]*power(sin(a)*cos(b)),size[2]*power(sin(b)))
    o=grid(name,f,steps,steps//2,mat)
    o.location=where
    o.rotation_euler=tilt
    return o

def tube(name,points,radii,mat,sides=10,sub=2):
    pts=list(map(Vector,points))
    for _ in range(sub):
        def chaikin(arr):
            return [arr[0]]+[a*(1-k)+b*k for a,b in zip(arr,arr[1:]) for k in (.25,.75)]+[arr[-1]]
        pts=chaikin(pts)
        radii=chaikin(radii)
    verts=[]
    faces=[]
    n=Vector((0,1,0))
    for i,(p,r) in enumerate(zip(pts,radii)):
        z=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        if abs(z.dot(n))>.97: n=Vector((1,0,0))
        x=n.cross(z).normalized()
        n=z.cross(x).normalized()
        for j in range(sides):
            a=2*pi*j/sides
            verts.append(p+r*(x*cos(a)+n*sin(a)))
            if i:
                h=(i-1)*sides
                k=h+j
                l=h+(j+1)%sides
                faces.append((k,l,l+sides,k+sides))
    faces.extend([tuple(reversed(range(sides))),tuple(range(len(verts)-sides,len(verts)))])
    return mesh(name,verts,faces,mat)

def cubic(name,p,r,mat,sides=12,count=18):
    pts=interpolate_bezier(*map(Vector,p),count)
    def rad(t):
        return sum(a*b for a,b in zip(r,((1-t)**3,3*t*(1-t)**2,3*t*t*(1-t),t**3)))
    return tube(name,pts,[rad(i/(count-1)) for i in range(count)],mat,sides,0)

def link(name,a,b,r,mat):
    d=Vector(b)-Vector(a)
    p=Vector(a)
    tube(name,[p+d*t for t in (0,.08,.28,.82,1)],[r*.56,r*.98,r,r*.60,r*.54],mat,14)
    egg(name+' • mafsal',a,(r*.84,)*3,rim,steps=18)

# Paired wing cases wrap a continuous dark underbody. The ventral plates overlap like scale armour.
egg("Gövde",(0,.053,1.66),(.735,.529,1.17),rim)
for i,(z,w,h,d) in enumerate([(2.306,.60,.256,.448),(1.947,.708,.25,.515),(1.596,.763,.243,.545),(1.269,.706,.211,.508),(.995,.587,.17,.441),(.783,.403,.128,.358),(.626,.265,.10,.236)]):
    egg("Karın %d"%i,(0,-.018,z),(w,d,h),honey if i<4 else amber,q=.78)
    for s in (-1,1):
        egg("Yan plak",(s*w*.86,.036,z),(.155,d*.64,h*.84),walnut,q=.87)
    if i<5:
        for k in range(14):
            a=random.choice([-1,1])*random.uniform(.21,.82)
            zz=random.uniform(-.53,.53)
            yy=max(.01,1-abs(a)**(2/.78)-abs(zz)**(2/.78))**(.78/2)
            r=random.uniform(.006,.019)
            egg("Kum izi",(a*w,-.018-yy*d,z+h*zz),(r,r*.52,r*.8),fleck,steps=8)
for s in (-1,1):
    egg("Göğüs zırhı",(s*.252,-.328,2.32),(.278,.165,.233),tan,(0,-s*.12,0),.79)
    egg("Omuz kabuğu",(s*.507,.244,2.433),(.291,.395,.457),wing,(.24,s*.17,0))
    egg("Kanat kını",(s*.385,.433,1.625),(.433,.347,1.235),wing,(.25,s*.113,0),.9)
    for k in range(4):
        a=.22+k*.37
        def back(u):
            b=-1.22+u*2.47
            p=Vector((s*.476*cos(a)*cos(b),.35*sin(a)*cos(b),1.236*sin(b)))
            return Euler((.25,s*.113,0)).to_matrix()@p+Vector((s*.385,.433,1.625))
        tube("Damar",[back(j/16) for j in range(17)],[.009]*17,vein,7,0)
egg("Boyun",(0,0,2.546),(.50,.455,.242),umber)
egg("Yaka",(0,-.044,2.549),(.555,.487,.144),amber)
# A face built in two patches with a real curved mouth opening.
Z=3.146
def grin(a):
    return 2.858+.136*min(1,(abs(a)/.91)**2)
def lip(a,up):
    g=max(0,1-(a/.91)**2)
    return grin(a)+(.036 if up else -.111)*g**1.22
def face(a,z):
    dz=(z-Z)/.717
    span=max(0,1-dz*dz)**.47
    x=.686*sin(a)*span
    y=-.115-.567*cos(a)*span
    if abs(a)<1.57:
        y-=math.exp(-((z-2.97)/.145)**2)*(.10+.115*math.exp(-(a/.235)**2))*cos(a)
        y-=.07*math.exp(-((z-2.65)/.19)**2)*cos(a)
    return Vector((x,y,z))
def skin(u,v,up):
    a=(u-.5)*2*pi
    z=lip(a,up)
    return face(a,z+(Z+.717-z)*v if up else Z-.717+(z-Z+.717)*v)
for up in (True,False):
    o=grid("Maske" if up else "Çene",lambda u,v:skin(u,v,up),136,40 if up else 19,tan if up else chin)
    if not up:
        # Fall off from the cheek to darker stubble under the chin.
        b=next(n for n in chin.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        t=chin.node_tree
        sep=t.nodes.new("ShaderNodeSeparateXYZ")
        sep.location=(-730,600)
        t.links.new(next(n for n in t.nodes if n.type=='TEX_COORD').outputs['Object'],sep.inputs[0])
        height=t.nodes.new("ShaderNodeMapRange")
        height.location=(-510,600)
        height.inputs[1].default_value=2.61
        height.inputs[2].default_value=2.84
        t.links.new(sep.outputs['Z'],height.inputs[0])
        mix=t.nodes.new("ShaderNodeMixRGB")
        mix.location=(-210,420)
        mix.blend_type='MULTIPLY'
        mix.inputs[2].default_value=(1.577,2.02,2.28,1)
        t.links.new(b.inputs['Base Color'].links[0].from_socket,mix.inputs[1])
        t.links.new(height.outputs[0],mix.inputs[0])
        t.links.new(mix.outputs[0],b.inputs['Base Color'])
    o.data.materials.append(walnut)
    for p in o.data.polygons:
        if p.center.y>.25:
            p.material_index=1
def cavity(u,v):
    a=(u-.5)*1.82
    p=face(a,lip(a,False)*(1-v)+lip(a,True)*v)
    p.y+=sin(pi*v)*.052*max(0,1-(a/.91)**2)
    return p
grid("Gülüş",cavity,56,10,mouth,False)
for up in (True,False):
    pts=[face(a,lip(a,up)) for a in [-.915+i*1.83/50 for i in range(51)]]
    tube("Dudak",pts,[.012+(.011 if up else .022)*sin(pi*i/50) for i in range(51)],rim if up else amber,12,0)
for x,z,w,h,angle in [(-.182,2.846,.066,.052,-.055),(.148,2.845,.068,.047,.082),(.274,2.875,.037,.031,-.045)]:
    p=face(x/.64,z)
    egg("Diş",(p.x,p.y+.013,z),(w,.04,h),tooth,(0,angle,x),.39,24)
# A scalloped forehead plate with a folded rim.
def hood(u,v):
    a=(u-.5)*2*pi
    bottom=3.70-.123*math.exp(-(a/.27)**2)-1.1*min(1,abs(a/2.38)**3)
    z=bottom+v*(Z+.717-bottom)
    p=face(a,z)
    return p+Vector((p.x,p.y+.115,p.z-Z)).normalized()*(.032+.021*math.exp(-(v/.13)**2))
cap=grid("Baş kalkanı",hood,132,32,walnut)
tube("Baş dikişi",[hood(i/150,0) for i in range(151)],[.023]*151,rim,10,0)
for s in (-1,1):
    p=face(s*.9,2.99)
    egg("Gamze",p,(.028,.024,.026),rim,steps=16)
    egg("Göz çukuru",(s*.318,-.55,3.329),(.322,.212,.318),rim,(0,s*.16,0))
    egg("Göz akı",(s*.318,-.597,3.327),(.274,.249,.269),white,steps=52)
    x=s*.301
    egg("İris dışı",(x,-.84,3.324),(.084,.020,.084),umber,steps=32)
    egg("Bal iris",(x,-.848,3.324),(.071,.019,.072),iris,steps=32)
    egg("Göz bebeği",(x,-.863,3.324),(.048,.016,.052),black,steps=32)
    egg("Işık",(x-.023,-.879,3.351),(.015,.008,.015),spark,steps=16)
    egg("İkinci ışık",(x+.026,-.878,3.31),(.006,.004,.006),spark,steps=12)
    cubic("Kaş",[(s*.053,-.69,3.51),(s*.135,-.692,3.69),(s*.52,-.583,3.704),(s*.621,-.515,3.454)],[.015,.057,.053,.009],walnut)
    for k in range(6):
        x0=.185+.066*k
        z0=3.655-1.4*(x0-.308)**2
        tube("Kaş kılı",[(s*x0,-.599,z0),(s*(x0+.043),-.606,z0+.048)],[.008,.0007],hair,6,0)
    for k in range(20):
        u=.5+s*random.uniform(.025,.207)
        p=hood(u,random.uniform(.12,.73))
        v=Vector((s*random.uniform(.01,.025),-.008,.036))
        tube("Kıl",[p-v*.2,p+v],[.0038,.0004],hair,6,0)
    for i in range(40):
        a=s*random.uniform(.07,.85)
        z=random.uniform(3.015,3.125)
        p=face(a,z)
        r=random.uniform(.003,.013)
        egg("Çil",p,(r,r*.6,r*.86),fleck,steps=8)
    for i in range(134):
        a=s*random.uniform(.01,1.58)
        z=random.uniform(2.492,2.724+.118*abs(a))
        p=face(a,z)
        v=Vector((sin(a)*.65,-cos(a)*.72,-.84))
        tube("Sakal",[p-v*.005,p+v*random.uniform(.017,.041)],[.0048,.0007],hair,5,0)
    egg("Anten yuvası",(s*.235,-.075,3.819),(.092,.086,.089),umber)
    cubic("Anten",[(s*.23,-.079,3.796),(s*.331,-.01,4.4),(s*.832,.025,4.99),(s*1.36,-.11,5.015+s*.08)],[.035,.023,.012,.006],umber,count=40)
    egg("Anten ucu",(s*1.36,-.11,5.015+s*.08),(.013,.014,.017),umber,steps=12)

# Six limbs. The front pair has broad palms and opposed thumbs.
for s in (-1,1):
    a=(s*.604,-.13,2.275)
    b=(s*1.023,-.201,1.819+s*.04)
    c=(s*.894,-.655,1.448+s*.045)
    link("Üst kol",a,b,.124,amber)
    link("Ön kol",b,c,.107,walnut)
    egg("Bilek",c,(.107,.097,.091),umber)
    egg("Avuç",(s*.869,-.732,1.34+s*.046),(.166,.13,.195),amber,(-.27,s*.09,0))
    for j in range(3):
        x=.864+.106*(j-1)
        z=1.31+s*.046+.033*abs(j-1)
        tip=(s*(x-.073),-.796,z-.267)
        cubic("Parmak",[(s*x,-.712,z),(s*(x+.025),-.77,z-.121),(s*(x-.009),-.811,z-.206),tip],[.061,.08,.052,.028],amber)
        cubic("Kazıcı uç",[tip,(s*(x-.095),-.789,z-.284),(s*(x-.136),-.786,z-.28),(s*(x-.158),-.783,z-.271)],[.036,.031,.02,.002],nail)
    cubic("Başparmak",[(s*.811,-.765,1.426+s*.05),(s*.70,-.753,1.429+s*.05),(s*.643,-.825,1.304+s*.05),(s*.698,-.86,1.257+s*.05)],[.09,.09,.062,.035],amber)
    # Second pair folds behind the fists and rests against the lower flank.
    a=(s*.685,.14,1.73)
    b=(s*1.27,.195,1.36)
    c=(s*.852,.012,.914)
    link("Orta kol",a,b,.083,walnut)
    link("Orta ön kol",b,c,.072,amber)
    egg("Orta el",c,(.086,.105,.088),walnut)
    for j in (-1,0,1):
        cubic("Orta parmak",[(s*.855,j*.068,.938),(s*.82,j*.075-.016,.868),(s*.745,j*.068-.022,.846),(s*.735,j*.066-.022,.786)],[.036,.033,.018,.003],nail)
    hip=(s*.402,.043,1.01)
    knee=(s*.82,-.295,.643)
    ankle=(s*.64,-.117,.169)
    link("Arka bacak",hip,knee,.153,amber)
    link("Baldır",knee,ankle,.107,walnut)
    egg("Ayak",(s*.648,-.209,.114),(.139,.246,.092),amber,(.072,0,s*.259))
    for j in range(3):
        x=.689+.092*(j-1)
        cubic("Ayak parmağı",[(s*x,-.254,.099),(s*(x+.025),-.451,.104),(s*(x+.047),-.53+.049*abs(j-1),.078),(s*(x+.063),-.59+.052*abs(j-1),.014)],[.065,.067,.043,.007],nail)
    for start,end in ((a,b),(b,c),(knee,ankle)):
        for k in range(3):
            p=Vector(start).lerp(Vector(end),.24+.19*k)
            tube("Diken",[p,p+Vector((s*.126,.007,.064))],[.021,.001],umber,7,0)

# The second view is a collection instance. The two views share the same model.
def view(name,x,yaw):
    o=bpy.data.objects.new(name,None)
    studio.objects.link(o)
    o.instance_type='COLLECTION'
    o.instance_collection=body
    o.location=(x*unit,0,0)
    o.rotation_euler.z=math.radians(yaw)
    return o

scene.collection.children.unlink(body)
view('Ön',-1.63,0)
view('Yan',1.71,-59)
def aim(o,target):
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def at(x,y,z):
    return Vector((x,y,z))*unit
def lamp(name,where,w,color,size,to=(0,0,2.2)):
    data=bpy.data.lights.new(name,'AREA')
    data.energy=w
    data.shape='DISK'
    data.color=color
    data.size=size*unit
    o=bpy.data.objects.new(name,data)
    studio.objects.link(o)
    o.location=at(*where)
    aim(o,at(*to))

lamp("Gün ışığı",(-4.1,-5,7.4),6.3,(1,.85,.69),4.5)
lamp("Dolgu",(4,-4,4.3),2.55,(.65,.84,1),4)
lamp("Kenar",(1.5,2.7,6.25),6.8,(1,.69,.42),3.3)
lamp("Yüz",(-.5,-6,2),.81,(1,.84,.69),3.5)
scene.world=bpy.data.worlds.new("Atölye")
scene.world.use_nodes=True
bg=scene.world.node_tree.nodes.get('Background')
bg.inputs[0].default_value=(.32,.39,.46,1)
bg.inputs[1].default_value=.39
# Seamless backdrop.
backdrop=paint('Fon',(.056,.095,.106),.8)
verts=[]
path=[(-18,0),(1.1,0)]+[(1.1+2.5*sin(i*pi/36),2.5-2.5*cos(i*pi/36)) for i in range(1,19)]+[(3.6,13)]
for y,z in path:
    verts.extend([at(-20,y,z),at(20,y,z)])
me=bpy.data.meshes.new('Sonsuz')
me.from_pydata(verts,[],[(i,i+1,i+3,i+2) for i in range(0,len(verts)-2,2)])
me.materials.append(backdrop)
for p in me.polygons: p.use_smooth=True
studio.objects.link(bpy.data.objects.new("Zemin",me))
cam=bpy.data.objects.new("Ön ve yan",bpy.data.cameras.new('Lens'))
studio.objects.link(cam)
cam.location=at(0,-23,5.17)
cam.data.type='ORTHO'
cam.data.ortho_scale=6.67*unit
cam.data.clip_start=.01
aim(cam,at(0,0,2.51))
scene.camera=cam
scene.render.engine='CYCLES'
scene.cycles.samples=6 if draft else 32
scene.cycles.max_bounces=5
scene.cycles.use_denoising=True
scene.render.resolution_x,scene.render.resolution_y=(880,744) if draft else (1980,1674)
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.exposure=-.53
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.filepath=os.path.join(out,'draft.png' if draft else 'kazici.png')
if not draft:
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                space=a.spaces.active
                space.overlay.show_overlays=False
                space.region_3d.view_perspective='CAMERA'
                space.region_3d.view_camera_zoom=14
                space.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,'kazici.blend'),compress=True)
bpy.ops.render.render(write_still=True)
