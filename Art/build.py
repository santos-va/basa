"""Run from the repo with blender -b --factory-startup --python-exit-code 1 -P Art/build.py"""
import bpy
import math
import json
import random
from mathutils import Vector
from pathlib import Path
from mathutils.noise import noise_vector

folder=Path(__file__).resolve().parent
output=folder/'Generated'
output.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
palette={'night':(.026,.036,.066),'graphite':(.092,.135,.18),'metal':(.32,.43,.53),'white':(.82,.93,.95),
         'ice':(.03,.94,1),'ember':(1,.21,.062),'lime':(.62,1,.046),'gold':(.99,.52,.06)}
mat=bpy.data.materials.new('Basa_Vertex')
mat.use_nodes=True
shader=mat.node_tree.nodes.get('Principled BSDF')
color=mat.node_tree.nodes.new('ShaderNodeVertexColor')
color.layer_name='Tint'
mat.node_tree.links.new(color.outputs['Color'],shader.inputs['Base Color'])
shader.inputs['Metallic'].default_value=.48
shader.inputs['Roughness'].default_value=.34
parts=[]
gallery={}
manifest={}
def finish(c,bev=0):
    obj=bpy.context.object
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bev:
        mod=obj.modifiers.new('Rim','BEVEL')
        mod.width=bev
        mod.segments=2
        bpy.ops.object.modifier_apply(modifier=mod.name)
    obj.data.materials.append(mat)
    layer=obj.data.color_attributes.new(name='Tint',type='BYTE_COLOR',domain='CORNER')
    for v in layer.data:
        v.color=(*palette[c],1)
    parts.append(obj)
    return obj

def b(x,y,z,w,d,h,c='night',bev=.018):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
    bpy.context.object.scale=(w,d,h)
    return finish(c,min(bev,min(w,d,h)*.22))
def oval(x,y,z,w,d,h,c):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=.5,location=(x,y,z))
    bpy.context.object.scale=(w,d,h)
    return finish(c)
def publish(name,x,y):
    bpy.ops.object.select_all(action='DESELECT')
    for ob in parts:ob.select_set(True)
    bpy.context.view_layer.objects.active=parts[0]
    bpy.ops.object.join()
    ob=bpy.context.object
    bpy.ops.object.origin_set(type='ORIGIN_GEOMETRY',center='BOUNDS')
    ob.name='SM_'+name
    ob.data.name=ob.name
    ob.location=(0,0,0)
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    bpy.context.view_layer.update()
    ob.data.calc_loop_triangles()
    assert ob.data.color_attributes.get('Tint') and min(ob.dimensions)>0
    manifest[name]=dict(metres=list(ob.dimensions),triangles=len(ob.data.loop_triangles))
    bpy.ops.export_scene.fbx(filepath=str(output/(ob.name+'.fbx')),use_selection=True,
        object_types={'MESH'},bake_anim=False,apply_unit_scale=True,axis_forward='-Y',axis_up='Z',
        use_mesh_modifiers=True,mesh_smooth_type='FACE',colors_type='SRGB',use_triangles=True)
    ob.location=(x,y,ob.dimensions.z/2)
    gallery[name]=ob
    parts.clear()

# Black technical outerwear and an inset visor. Static stand-ins only.
for cube in [False,True]:
    accent='ember' if cube else 'ice'
    for s in (-1,1):
        b(.149*s,0,.34,.215,.29,.55,'night',.04)
        b(.149*s,-.056,.097,.241,.414,.153,'graphite',.05)
        b(.149*s,-.056,.048,.253,.428,.071,'white')
        b(.149*s,-.218,.145,.2,.069,.036,accent)
        b(.365*s,0,.956,.169,.316,.535,'graphite',.053)
        b(.365*s,0,.696,.175,.273,.13,'night',.035)
        b(.365*s,0,1.027,.179,.324,.044,accent)
    b(0,0,.879,.56,.395,.677,'night',.073)
    b(0,.204,.975,.35,.14,.399,'graphite',.05)
    for k in range(3):b(.061*k-.061,.28,1.04,.031,.011,.158-.038*k,accent)
    if cube:
        b(0,0,1.341,.71,.64,.71,'graphite',.035)
        b(0,-.309,1.34,.641,.046,.53,'night')
        for s in [-1,1]:
            b(s*.143,-.338,1.404,.072,.036,.122,accent)
            b(s*.181,-.338,1.458,.065,.037,.036,accent)
            b(s*.117,-.339,1.242,.058,.031,.052,accent)
        b(0,-.339,1.198,.185,.029,.048,accent)
        for i in range(6):
            for j in range(5):
                if (i*3+j*5)%7<3:b((i-2.5)*.108,.324,1.13+j*.11,.101,.024,.1,'metal')
    else:
        oval(0,0,1.495,.63,.617,.672,'night')
        b(0,-.266,1.548,.443,.099,.156,'graphite',.04)
        b(0,-.321,1.551,.385,.021,.047,accent)
        b(0,0,1.246,.638,.493,.148,'graphite',.043)
        for s in (-1,1):b(.075*s,-.215,1.117,.012,.02,.205,'white')
    publish('Sproot' if cube else 'Migill',.53 if cube else -.53,-1.45)

for locker in (False,True):
    h=2.4 if locker else 2.1
    w=2 if locker else 4
    accent='ice' if locker else 'gold'
    b(0,0,h*.5,w-.1,1.9,h-.08,'graphite',.085)
    for s in [-1,1]:
        b(0,s*.967,h*.51,w-.4,.075,h-.47,'night',.038)
        for k in [-1,1]:
            b(k*(w/2-.117),s*.894,h/2,.235,.218,h,'metal',.052)
            b(k*(w/2-.25),s*1.012,h*.54,.054,.03,h*.6,accent)
        for k in range(4):
            b(0,s*1.01,h*.37+k*.189,w-.93,.046,.097,'metal' if k else accent)
        b(0,s*1.018,h-.32,.42,.058,.135,accent)
        for j in range(4):b(-.156+.1*j,s*1.061,h-.32,.046,.04,.109,'night').rotation_euler.y=.31
        b(0,0,h/2+s*(h/2-.09),w,2,.128,'metal',.04)
    publish('Locker' if locker else 'Cargo',2.45 if locker else -2.35,1.35)
oval(0,0,.32,1,.68,.52,'metal')
b(0,-.28,.32,.6,.11,.21,'night')
b(0,-.344,.32,.39,.029,.058,'ember')
for s in (-1,1):
    b(s*.584,.01,.34,.36,.53,.18,'graphite',.047)
    b(s*.63,-.261,.34,.167,.04,.08,'ember')
    b(s*.58,.017,.427,.25,.35,.038,'gold')
publish('Drone',1.72,-.99)
for k in range(4):
    b(0,0,.5,.56,.56,.137,'graphite',.05).rotation_euler.z=k*.3927
oval(0,0,.5,.51,.51,1.05,'lime')
publish('Core',-1.6,-1.28)
gallery['Drone'].location.z+=1.14
gallery['Core'].location.z+=.52
(output/'manifest.json').write_text(json.dumps(manifest,indent=2))
# Tileable packed surface channel library. R = value, G = roughness, B = metalness.
import numpy as np
rng=np.random.default_rng(42)
n=512
y,x=np.meshgrid(np.arange(n),np.arange(n),indexing='ij')
for name in ['Deck','Sand','Steel']:
    field=np.zeros((n,n))
    for k in (4,8,16,32,64,128):
        r=rng.random((k,k))
        ix=(x*k//n)%k;iy=(y*k//n)%k
        u=x*k/n-ix;v=y*k/n-iy
        field+=((1-v)*((1-u)*r[iy,ix]+u*r[iy,(ix+1)%k])+v*((1-u)*r[(iy+1)%k,ix]+u*r[(iy+1)%k,(ix+1)%k]))/math.sqrt(k)
    grains=rng.random((n,n))*.14
    if name=='Deck':
        seam=(x%128<4)|(y%128<4)
        wet=np.clip((field-.67)*6,0,1)
        rgb=(.33+field*.43+grains-.31*seam,.8-.6*wet,.29+grains)
    elif name=='Sand':
        seam=(y%64<4)|((x+(y//64%2)*64)%128<4)
        rgb=(.43+field*.39+grains-.4*seam,.69+grains,grains*.1)
    else:
        scratches=rng.random((n,1))*.13
        rgb=(.53+field*.27+scratches,.19+grains+scratches,.75+grains)
    img=bpy.data.images.new('T_'+name,width=n,height=n,alpha=False)
    img.colorspace_settings.name='Non-Color'
    img.pixels.foreach_set(np.clip(np.stack([*rgb,np.ones((n,n))],axis=2),0,1).astype('f').ravel())
    img.filepath_raw=str(output/('T_'+name+'.png'));img.file_format='PNG';img.save()
    img.use_fake_user=True
    img.pack()
    img.filepath='//T_'+name+'.png'
bpy.ops.wm.save_as_mainfile(filepath=str(output/'BasaKit.blend'),relative_remap=False)
print('BASA KIT',manifest)
