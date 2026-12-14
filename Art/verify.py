from pathlib import Path
import bpy,json,sys
from mathutils import Vector
folder=Path(__file__).resolve().parent/'Generated'
meta=json.loads((folder/'manifest.json').read_text())
assert len(meta)==6
for name,item in meta.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(folder/('SM_'+name+'.fbx')))
    ob,=bpy.context.scene.objects
    ob.data.calc_loop_triangles()
    assert len(ob.data.loop_triangles)==item['triangles'] and ob.data.color_attributes
    assert all(abs(a-b)<.002 for a,b in zip(ob.dimensions,item['metres']))
    print('PASS',name,len(ob.data.loop_triangles))
bpy.ops.wm.open_mainfile(filepath=str(folder/'BasaKit.blend'))
assert len(bpy.context.scene.objects)==6
for name in ['Deck','Steel','Sand']:
    assert tuple(bpy.data.images['T_'+name].size)==(512,512)
if '--preview' in sys.argv:
    sc=bpy.context.scene
    sc.render.engine='CYCLES';sc.cycles.samples=20;sc.cycles.use_denoising=False
    sc.render.resolution_x=1024;sc.render.resolution_y=576;sc.render.resolution_percentage=100
    sc.world=bpy.data.worlds.new('Dusk');sc.world.color=(.075,.12,.17)
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.005))
    floor=bpy.data.materials.new('Stage');floor.diffuse_color=(.038,.052,.076,1)
    bpy.context.object.data.materials.append(floor)
    def aim(obj,at):
        obj.rotation_euler=(Vector(at)-obj.location).to_track_quat('-Z','Y').to_euler()
    for pos,power,tint in [((-3,-4,6),950,(.82,.94,1)),((4,1,5),1100,(1,.46,.25)),((-1,4,4),1200,(.34,.66,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        l=bpy.context.object;l.data.energy=power;l.data.size=4;l.data.color=tint;aim(l,(0,0,1))
    bpy.ops.object.camera_add(location=(3.1,-13,4.42))
    sc.camera=bpy.context.object;sc.camera.data.lens=60;aim(sc.camera,(-.17,-.28,1.04))
    sc.render.filepath=str(folder.parent/'BasaKit.png')
    bpy.ops.render.render(write_still=True)
