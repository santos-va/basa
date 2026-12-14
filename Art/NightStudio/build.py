"""Generate a self-contained editable look-development scene. Run with Blender."""
import bpy, math, random, sys
from pathlib import Path
from mathutils import Vector
from math import sin,cos,pi
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
random.seed(17)
def group(name):
    global collection
    collection=bpy.data.collections.new(name);S.collection.children.link(collection)
def move(o,name):
    o.name=name
    for coll in list(o.users_collection):coll.objects.unlink(o)
    collection.objects.link(o)
    return o
def color(h):
    rgb=[int(h[i:i+2],16)/255 for i in (0,2,4)]
    return [v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in rgb]+[1]
def mat(label,h,rough=.5,metal=0,emit=0,grain=False):
    m=bpy.data.materials.new(label);m.diffuse_color=color(h);m.use_nodes=True
    n=m.node_tree.nodes;s=n.get('Principled BSDF');s.inputs['Base Color'].default_value=color(h);s.inputs['Roughness'].default_value=rough;s.inputs['Metallic'].default_value=metal
    if emit:s.inputs['Emission Color'].default_value=color(h);s.inputs['Emission Strength'].default_value=emit
    if grain:
        noise=n.new('ShaderNodeTexNoise');noise.inputs['Scale'].default_value=90
        bump=n.new('ShaderNodeBump');bump.inputs['Strength'].default_value=.18;bump.inputs['Distance'].default_value=.012
        m.node_tree.links.new(noise.outputs['Fac'],bump.inputs['Height']);m.node_tree.links.new(bump.outputs['Normal'],s.inputs['Normal'])
    return m
ink=mat('Ink | deepest violet','161526'); graphite=mat('Graphite enamel','29283d',.29,.35,grain=True);metal=mat('Brushed nickel','9f9ca7',.3,.7);plum=mat('Oxide red painted steel','704456',.45,.3,grain=True)
amber=mat('Bakelite | orange','fd941e',.31,.1);yellow=mat('Mustard trim','f2bd55');teal=mat('Muted turquoise','33949a');black=mat('Smoked CRT glass','102a33',.13,.25);ivory=mat('Warm ABS','e2d4b8',.36,grain=True);eyeGlow=mat('Phosphor | mint','b7fff2',.3,0,2)
purple=mat('Ultraviolet neon','c454ff',.24,0,5);lamp=mat('Sodium light','ffb95d',.2,0,6);blue=mat('Cool fluorescent','92caff',.3,0,4)
floor=mat('Wet indigo terrazzo','4a4358',.2,.22,grain=True);rim=mat('Foundation edge','33354b',.36,.3);wood=mat('Smoked walnut laminate','845c51',.4,grain=True)
skin=mat('Miguel | warm ochre','cc885d',.69);shade=mat('Miguel | warm shadow','a45f46');hair=mat('Miguel | auburn','733b31',.53);hairlight=mat('Copper ribbon','ad6045',.56);jacket=mat('Black plum cotton','302835',.75,grain=True);seam=mat('Collar piping','5c4553');pants=mat('Trousers','333244');white=mat('Eye ivory','f5dec2')
def finish(o,n,m):
    move(o,n);o.data.materials.append(m);return o
def cube(n,p,d,m,b=.035):
    bpy.ops.mesh.primitive_cube_add(size=1,location=p);o=bpy.context.object;o.dimensions=d;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if b:
        mod=o.modifiers.new('Soft manufactured edge','BEVEL');mod.width=b;mod.segments=3
        mod=o.modifiers.new('Weighted normals','WEIGHTED_NORMAL')
    return finish(o,n,m)
def ell(n,p,d,m):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=14,location=p);o=bpy.context.object;o.scale=d
    for f in o.data.polygons:f.use_smooth=True
    return finish(o,n,m)
def rod(n,a,b,r,m):
    v=Vector(b)-Vector(a);bpy.ops.mesh.primitive_cylinder_add(vertices=16,radius=r,depth=v.length,location=(Vector(a)+Vector(b))*.5);o=bpy.context.object;o.rotation_euler=v.to_track_quat('Z','Y').to_euler();return finish(o,n,m)
def poly(n,verts,faces,m):
    mesh=bpy.data.meshes.new(n);mesh.from_pydata(verts,[],faces);mesh.update();return finish(bpy.data.objects.new(n,mesh),n,m)
def patch(n,points,y,m):
    return poly(n,[(x,y,z) for x,z in points],[tuple(range(len(points)))],m)
def wire(n,pts,r,m,loop=False):
    c=bpy.data.curves.new(n,'CURVE');c.dimensions='3D';c.resolution_u=8;c.bevel_depth=r;c.bevel_resolution=2
    sp=c.splines.new('POLY');sp.points.add(len(pts)-1)
    for t,p in zip(sp.points,pts):t.co=(*p,1)
    sp.use_cyclic_u=loop;return finish(bpy.data.objects.new(n,c),n,m)
def loft(n,rings,m):
    v=[(x,y,z) for z,outline in rings for x,y in outline];k=len(rings[0][1]);faces=[tuple(reversed(range(k)))]
    for j in range(len(rings)-1):
        for i in range(k):
            a=j*k+i;b=j*k+(i+1)%k;faces.append((a,b,b+k,a+k))
    faces.append(tuple(range(len(v)-k,len(v))));return poly(n,v,faces,m)
def section(w,dep):
    return [(-w*.74,-dep), (w*.74,-dep),(w,-dep*.52),(w,dep*.45),(w*.63,dep),(-w*.63,dep),(-w,dep*.45),(-w,-dep*.52)]
def shell(n,levels,m):return loft(n,[(z,section(w,d)) for z,w,d in levels],m)
def root(name,start,pos,rotation=0,scale=1):
    o=bpy.data.objects.new(name,None);collection.objects.link(o)
    for child in list(collection.objects):
        if child!=o and child not in start and child.parent is None:child.parent=o
    o.location=pos;o.rotation_euler.z=rotation;o.scale=(scale,)*3;return o
group('01 | Night shift | architecture')
cube('Floating foundation',(0,0,-.19),(8,6.6,.38),rim,.12)
for i in range(8):
 for j in range(6):
    cube('Glazed floor tile',(i-3.5,(j-2.5)*1.09,-.015),(.994,1.083,.095),floor,.013)
# Carpet with a geometric 1970s motif built in relief.
carpet=mat('Woven mulberry carpet','715064',.93,grain=True); motif=mat('Woven apricot yarn','b97766',.91)
cube('Workstation rug',(-1.8,.85,.047),(3.8,3.8,.026),carpet,.015)
for i in range(10):
 for j in range(10):
    x=-3.48+i*.37;y=-.83+j*.37
    wire('Woven lozenge',[(x-.15,y,.063),(x-.075,y-.115,.063),(x+.075,y-.115,.063),(x+.15,y,.063),(x+.075,y+.115,.063),(x-.075,y+.115,.063)],.012,motif,True)
cube('Enamel side panel',(-3.9,1.22,.7),(.16,3.78,1.4),plum)
group('02 | Service bench')
cube('Bench surface',(-1.65,1.82,1.03),(3.7,1.05,.14),wood,.05)
for x in [-3.18,-.16]:
 cube('Desk pedestal',(x,1.84,.53),(.47,.86,.93),graphite)
 for z in [.38,.64,.86]:cube('Handle',(x,1.395,z),(.22,.045,.029),metal,.012)
def screen(x,y,z):
 cube('Computer foot',(x,y,z+.08),(.54,.42,.14),ivory)
 cube('CRT housing',(x,y,z+.47),(.89,.68,.67),ivory,.085)
 cube('CRT bezel',(x,y-.339,z+.49),(.75,.05,.53),graphite,.06)
 cube('Convex phosphor screen',(x,y-.37,z+.5),(.65,.04,.41),black,.06)
 for i in range(5):cube('Terminal trace',(x-.18+i*.016,y-.398,z+.61-i*.058),(.17+.04*(i%3),.007,.012),eyeGlow,.003)
 cube('Keyboard',(x,y-.54,z+.04),(.81,.23,.075),ivory)
 for i in range(12):
  for j in range(3):cube('Keycap',(x-.31+i*.056,y-.61+j*.059,z+.084),(.042,.041,.018),graphite,.003)
screen(-2.2,1.88,1.1)
cube('Bench radio',(-.74,1.78,1.31),(.58,.42,.39),teal,.035)
for x in [-.92,-.80,-.68,-.56]:cube('Speaker vent',(x,1.56,1.32),(.023,.018,.22),ink,.004)
for x in [-3.17,-.28]:
 rod('Task lamp base',(x,1.89,1.1),(x,1.89,1.16),.15,graphite)
 rod('Lamp arm',(x,1.89,1.13),(x,1.91,1.72),.025,metal)
 rod('Lamp elbow',(x,1.91,1.72),(x+.13,1.77,1.88),.026,metal)
 ell('Amber enamel shade',(x+.13,1.77,1.84),(.17,.17,.1),amber)
 ell('Warm bulb',(x+.13,1.77,1.78),(.13,.13,.025),lamp)
# Storage cabinet with individual drawer pulls and painted label clips.
for x in [2.28,3.14]:
 cube('Drawer cabinet',(x,2.48,.76),(.79,.76,1.45),graphite)
 for j in range(6):
    z=.24+j*.213;cube('Drawer face',(x,2.078,z),(.69,.045,.18),plum,.013)
    cube('Drawer label',(x,2.049,z+.036),(.18,.015,.043),ivory,.003);cube('Drawer grip',(x,2.025,z-.042),(.21,.045,.018),metal)
import runpy
runpy.run_path(str(out/'rap_room.py'))['build_room'](globals())
group('03 | Miguel | sculpt and costume')
start=set()
for side in [-1,1]:
 x=side*.18
 cube('Boot',(x,-.055,.15),(.27,.44,.22),graphite,.065)
 rod('Trouser leg',(x,0,.23),(side*.16,0,.99),.155,pants)
shell('Shirt silhouette',[(.88,.35,.175),(1.28,.32,.195),(1.65,.45,.21),(1.76,.29,.16)],jacket)
rod('Neck',(0,0,1.66),(0,0,1.99),.15,skin)
for sign in [-1,1]:
 rod('Cuffed sleeve',(sign*.35,0,1.59),(sign*.46,-.015,1.22),.138,jacket)
 rod('Forearm',(sign*.46,-.015,1.23),(sign*.46,-.095,.99),.096,skin)
 ell('Hand',(sign*.46,-.09,.98),(.102,.102,.133),skin)
 patch('Open collar',[(sign*.19,1.79),(sign*.31,1.67),(sign*.23,1.48),(sign*.07,1.64)],-.218,seam)
patch('Open shirt neckline',[(-.15,1.76),(.15,1.76),(0,1.51)],-.22,skin)
for z in [1.39,1.25,1.11]:ell('Button',(.01,-.21,z),(.023,.01,.023),metal)
shell('Angular head',[(1.84,.11,.21),(1.94,.235,.29),(2.18,.365,.325),(2.5,.38,.32),(2.67,.31,.26)],skin)
for s in [-1,1]:
 ell('Ear',(s*.365,.008,2.24),(.08,.069,.118),skin)
 for n,coords,y,m in [('Ink eye',[ (.042,2.361),(.299,2.395),(.252,2.253),(.12,2.253)],-.343,ink),('Eye white',[(.064,2.344),(.274,2.37),(.237,2.269),(.126,2.271)],-.348,white),('Angled brow',[(.04,2.375),(.29,2.462),(.31,2.42),(.05,2.34)],-.365,ink)]:
    patch(n,[(s*x,z) for x,z in coords],y,m)
 ell('Iris',(s*.168,-.352,2.318),(.047,.012,.057),hair);ell('Pupil',(s*.168,-.362,2.319),(.025,.01,.044),ink)
 ell('Catchlight',(s*.168-.01,-.374,2.334),(.009,.005,.012),white)
poly('Planar nose',[(-.049,-.33,2.32),(.042,-.33,2.32),(.061,-.336,2.14),(.006,-.438,2.141),(-.057,-.34,2.14)],[(0,1,3),(1,2,3),(0,3,4),(2,4,3)],skin)
wire('Mouth ink',[(-.118,-.306,2.057),(-.015,-.33,2.069),(.104,-.309,2.065)],.011,ink)
ell('Hair back',(0,.07,2.48),(.409,.337,.329),hair)
# Swept, layered locks with tapered ends and ridged copper planes.
def lock(path,width):
    verts=[]
    for j,(x,y,z) in enumerate(path):
        w=width*[.42,1,.85,.46,.014][j]
        verts.extend([(x-w,y,z),(x,y-.07,z+.036),(x+w,y,z),(x,y+.065,z-.03)])
    faces=[]
    for j in range(4):
        for k in range(4):faces.append((4*j+k,4*j+(k+1)%4,4*j+4+(k+1)%4,4*j+4+k))
    o=poly('Sculpted swept lock',verts,faces,hair);o.data.materials.append(hairlight)
    for f in o.data.polygons:
        if f.index%4==0:f.material_index=1
for path,w in [
 ([(-.29,.09,2.52),(-.24,-.05,2.72),(-.04,-.16,2.8),(.10,-.27,2.82),(.18,-.3,2.91)],.17),
 ([(.02,.04,2.74),(.20,-.08,2.8),(.25,-.2,2.72),(.13,-.32,2.57),(.14,-.38,2.44)],.155),
 ([(.06,.08,2.76),(-.07,-.12,2.73),(-.18,-.23,2.6),(-.29,-.29,2.52),(-.41,-.29,2.52)],.134),
 ([(-.02,.14,2.76),(-.21,.02,2.75),(-.34,-.09,2.63),(-.4,-.14,2.6),(-.52,-.13,2.66)],.13),
 ([(.16,.13,2.65),(.30,.02,2.67),(.35,-.10,2.55),(.32,-.17,2.43),(.36,-.18,2.32)],.11),
 ([(-.24,.05,2.58),(-.33,-.01,2.52),(-.34,-.08,2.39),(-.32,-.13,2.29),(-.30,-.15,2.21)],.09)]:lock(path,w)
# A continuous ink silhouette ties the floating copper planes into swept bangs.
patch('Hairline | silhouette',[(-.37,2.38),(-.39,2.63),(-.28,2.76),(-.08,2.81),(.17,2.85),(.33,2.74),(.35,2.55),(.30,2.47),(.265,2.63),(.18,2.67),(.105,2.58),(.12,2.47),(.042,2.55),(.055,2.67),(-.08,2.59),(-.20,2.53),(-.29,2.50)],-.339,hair)
for path in [
 [(-.30,-.345,2.55),(-.21,-.35,2.58),(-.11,-.35,2.65),(.003,-.35,2.71),(.09,-.346,2.72)],
 [(-.31,-.34,2.63),(-.21,-.35,2.67),(-.10,-.35,2.73),(.04,-.35,2.77),(.13,-.345,2.78)]]:
    wire('Copper wave',path,.012,hairlight)
for ob in collection.objects:
    if ob.name.startswith('Sculpted swept lock'):
        mod=ob.modifiers.new('Flowing contour','SUBSURF');mod.levels=2
        for f in ob.data.polygons:f.use_smooth=True
wire('Chest pocket',[(-.275,-.208,1.43),(-.265,-.213,1.30),(-.19,-.216,1.27),(-.126,-.215,1.30),(-.12,-.213,1.43)],.009,seam)
sys.path.insert(0,str(out))
import character_details
from types import SimpleNamespace
character_details.detail_migill(SimpleNamespace(**globals()))
mig=root('Miguel | transform',start,(-.88,-.75,.06),.46,1.1)
group('04 | Sprut | shell and wardrobe')
canvas=mat('Sprut | deep petrol twill','22545b',.72,grain=True)
denim=mat('Sprut | midnight denim','34455b',.83,grain=True)
leather=mat('Sprut | amber glove leather','d98643',.49,grain=True)
knit=mat('Sprut | dark rib knit','24333e',.86,grain=True)
rubber=mat('Sprut | chalk rubber','e7d5b3',.69,grain=True)

def tapered(name,a,b,profile,material):
    """Sweep elliptical sections along a bone or garment axis in local space."""
    axis=Vector(b)-Vector(a)
    direction=axis.normalized()
    lateral=direction.cross(Vector((0,1,0))).normalized()
    depth=direction.cross(lateral)
    vertices=[]
    for t,width,thickness in profile:
        center=Vector(a)+axis*t
        vertices.extend([center+lateral*(width*cos(k*pi/8))+depth*(thickness*sin(k*pi/8)) for k in range(16)])
    end=len(vertices)-16
    faces=[tuple(reversed(range(16))),tuple(range(end,end+16))]
    for ring in range(len(profile)-1):
        for k in range(16):
            i=16*ring+k;j=16*ring+(k+1)%16
            faces.append((i,j,j+16,i+16))
    obj=poly(name,vertices,faces,material)
    for face in list(obj.data.polygons)[2:]:face.use_smooth=True
    return obj

def sneaker(label,x,y):
    base=(x,y-.065,.094)
    cube(label+' | outsole',(x,y-.065,.057),(.268,.443,.074),knit,.034)
    cube(label+' | midsole',base,(.278,.456,.082),rubber,.037)
    ell(label+' | upper',(x,y-.043,.166),(.132,.206,.098),canvas)
    ell(label+' | toe cap',(x,y-.168,.147),(.126,.106,.066),rubber)
    cube(label+' | tongue',(x,y-.071,.233),(.135,.137,.04),amber,.019)
    for k in range(3):
        v=y-.137+k*.039
        wire(label+' | lace',[(x-.068,v,.218+k*.008),(x,v+.015,.24+k*.007),(x+.068,v+.023,.219+k*.008)],.009,ivory)
    cube(label+' | heel tab',(x,y+.125,.226),(.075,.035,.092),amber,.013)

def glove(label,wrist,tip,sign):
    axis=(Vector(tip)-Vector(wrist)).normalized()
    cross=Vector((axis.z,0,-axis.x)).normalized()
    w=Vector(wrist)
    tapered(label+' | elastic cuff',w-axis*.055,w+axis*.085,[(0,.079,.077),(.15,.093,.088),(.9,.093,.088),(1,.084,.08)],knit)
    palm=w+axis*.163
    hand=ell(label+' | gloved palm',palm,(.111,.079,.144),leather)
    hand.rotation_euler=axis.to_track_quat('Z','Y').to_euler()
    for i,offset in enumerate([-.073,-.025,.025,.073]):
        base=palm+axis*.076+cross*offset
        joint=base+axis*(.095-.015*abs(i-1.5))
        end=joint+axis*.032+Vector((0,-.035,0))
        tapered(label+' | finger',base,joint,[(0,.030,.037),(1,.032,.033)],leather)
        ell(label+' | fingertip',end,(.032,.043,.039),leather)
        rod(label+' | folded finger',joint,end,.030,leather)
    thumb=palm+cross*.078*sign
    ell(label+' | thumb',thumb+cross*.037*sign+Vector((0,-.046,0)),(.057,.066,.071),leather)
    wire(label+' | glove seam',[palm+cross*.062+Vector((0,-.074,0)),palm+axis*.024+Vector((0,-.079,0)),palm-cross*.062+Vector((0,-.074,0))],.006,yellow)

shell('Sprut | bomber',[(1.18,.27,.189),(1.28,.335,.23),(1.54,.373,.241),(1.75,.416,.218),(1.83,.285,.178)],canvas)
shell('Sprut | ribbed hem',[(1.16,.286,.20),(1.24,.311,.221)],knit)
shell('Sprut | collar',[(1.78,.23,.17),(1.88,.18,.153)],knit)
wire('Sprut | center zipper',[(0,-.207,1.19),(0,-.249,1.5),(0,-.225,1.72),(0,-.17,1.84)],.011,metal)
cube('Sprut | zipper pull',(.016,-.242,1.70),(.033,.017,.089),amber,.009)
for side in [-1,1]:
    wire('Sprut | pocket welt',[(side*.126,-.239,1.30),(side*.24,-.24,1.425)],.017,knit)
cube('Sprut | woven insignia',(.21,-.239,1.63),(.149,.025,.09),amber,.012)
for x in [.17,.198,.226,.254]:cube('Sprut | insignia stitches',(x,-.256,1.63),(.012,.009,.042),ivory,.003)
shell('Sprut | trouser waist',[(1.04,.277,.17),(1.21,.29,.184)],denim)
for s in [-1,1]:
    side='L' if s<0 else 'R'
    # Two distinct shins occupy opposite sides of the same generous hem.
    hip=(s*.151,.012,1.15);hem=(s*.305,0,.678)
    tapered(side+' | shared trouser leg',hip,hem,[(0,.153,.177),(.24,.182,.199),(.70,.206,.194),(.94,.219,.189),(1,.218,.187)],denim)
    tapered(side+' | hem turn-up',Vector(hem)+Vector((0,0,.045)),hem,[(0,.220,.19),(1,.222,.193)],canvas)
    for outer in [False,True]:
        label=side+(' outer' if outer else ' inner')
        knee=(s*(.409 if outer else .211),.068 if outer else -.069,.705)
        x=s*(.65 if outer else .205);y=.14 if outer else -.27
        ankle=(x,y,.218)
        tapered(label+' | leg',knee,ankle,[(0,.089,.092),(.34,.096,.096),(.78,.069,.073),(1,.066,.066)],knit)
        for t in [.66,.77]:
            a=Vector(knee).lerp(Vector(ankle),t);b=Vector(knee).lerp(Vector(ankle),t+.035)
            rod(label+' | sock stripe',a,b,.077,teal)
        sneaker(label,x,y)
    # A single cuff is wide vertically and in depth. The forearms fan out from its opening.
    shoulder=(s*.32,.015,1.697);mouth=(s*.65,-.005,1.56)
    tapered(side+' | shared sleeve',shoulder,mouth,[(0,.137,.155),(.18,.179,.172),(.70,.199,.17),(1,.207,.173)],canvas)
    cuffstart=Vector(shoulder).lerp(Vector(mouth),.84)
    tapered(side+' | sleeve binding',cuffstart,mouth,[(0,.203,.174),(1,.211,.176)],amber)
    for upper in [False,True]:
        label=side+(' raised' if upper else ' lowered')
        origin=(s*.643,-.015 if upper else -.04,1.665 if upper else 1.468)
        elbow=(s*(.848 if upper else .716),.0 if upper else -.088,1.735 if upper else 1.245)
        wrist=(s*(.975 if upper else .715),-.06 if upper else -.176,1.89 if upper else 1.084)
        tapered(label+' | forearm upper',origin,elbow,[(0,.086,.084),(.65,.086,.081),(1,.076,.073)],teal)
        ell(label+' | elbow',elbow,(.08,.079,.08),teal)
        tapered(label+' | forearm lower',elbow,wrist,[(0,.078,.073),(.3,.086,.085),(1,.065,.063)],teal)
        direction=Vector(wrist)-Vector(elbow)
        glove(label,wrist,Vector(wrist)+direction,s if upper else -s)
head_start=set(collection.objects)
cube('Orange enclosure',(0,0,1.24),(1,.67,.91),amber,.085)
cube('Face gasket',(0,-.34,1.23),(.846,.065,.746),ink,.046)
cube('Gloss display',(0,-.38,1.23),(.761,.044,.66),black,.04)
for s in [-1,1]:
 cube('Vertical eye',(s*.153,-.411,1.22),(.077,.023,.228),eyeGlow,.014)
 cube('Ear hinge',(s*.502,.035,1.25),(.117,.44,.53),graphite,.034)
 cube('Ivory earcup',(s*.555,.04,1.25),(.082,.34,.39),ivory,.025)
 cube('Headband upright',(s*.526,.09,1.49),(.07,.18,.55),ivory,.022)
cube('Ivory headband',(0,.09,1.77),(1.1,.18,.09),ivory,.026)
strands=character_details.detail_sproot(SimpleNamespace(**globals()))
head=root('Sprut | helmet',head_start,(0,0,1.12),0,.88)
spr=root('Sprut | transform',set(),(1.05,-.91,.06),.43)
character_details.bake_cables(head,strands)
runpy.run_path(str(out/'street_kit.py'))['build_street'](globals())
group('05 | Lights and cameras')
def aim(o,t):o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
def light(n,pos,target,energy,col,size):
 d=bpy.data.lights.new(n,'AREA');d.energy=energy;d.color=color(col)[:3];d.shape='DISK';d.size=size
 o=bpy.data.objects.new(n,d);collection.objects.link(o);o.location=pos;aim(o,target)
light('Warm street lamp',(-3,-4,6),(0,0,1),700,'ffd39e',3.3)
light('Violet edge light',(1,2.7,4.7),(0,-.6,1),830,'bb65ff',3)
light('Cool fill',(5,-3,4),(0,0,1),550,'9bcaff',4)
light('Bench lamp',(-2,1.65,2.85),(-2,1,0),75,'ffb56a',1)
def camera(n,pos,target,ortho):
 d=bpy.data.cameras.new(n);d.type='ORTHO';d.ortho_scale=ortho;o=bpy.data.objects.new(n,d);collection.objects.link(o);o.location=pos;aim(o,target);return o
wide=camera('Game camera | elevated orthographic',(8,-12,11),(0,.2,1.39),11.7)
close=camera('Character detail',(3,-9,3.6),(.27,-.73,1.54),5.05)
sprut_cam=camera('Sprut | wardrobe detail',(3.4,-9,3.55),(1.05,-.96,1.42),3.84)
S.world=bpy.data.worlds.new('Night ambient');S.world.use_nodes=True;S.world.node_tree.nodes['Background'].inputs[0].default_value=color('49405b');S.world.node_tree.nodes['Background'].inputs[1].default_value=.4
S.render.engine='CYCLES';S.cycles.samples=20;S.cycles.use_denoising=True
S.render.resolution_x=1152;S.render.resolution_y=896;S.render.resolution_percentage=100
S.camera=wide;S.render.film_transparent=False
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'NightStudio.blend'))
if '--assets-only' not in sys.argv:
    for cam,name in [(wide,'Studio'),(close,'Characters'),(sprut_cam,'Sprut')]:
        S.camera=cam;S.render.filepath=str(out/(name+'.png'));bpy.ops.render.render(write_still=True)
