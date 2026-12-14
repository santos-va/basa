"""Export evaluated NightStudio geometry, vertex palette, finish slots and local pivots to FBX."""
import json
import sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector

out = Path(sys.argv[sys.argv.index('--') + 1])
out.mkdir(parents=True, exist_ok=True)
graph = bpy.context.evaluated_depsgraph_get()
manifest = {}
kinds = ('Paint', 'Cloth', 'Metal', 'Light')
slots = [bpy.data.materials.new('Studio' + k) for k in kinds]

def finish(material):
    if not material or not material.use_nodes:
        return 0
    shader = next((n for n in material.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None)
    if not shader:
        return 0
    if shader.inputs['Emission Strength'].default_value >= 1:
        return 3
    if shader.inputs['Metallic'].default_value > .25:
        return 2
    if shader.inputs['Roughness'].default_value > .6:
        return 1
    return 0

def export(name, objects, local):
    verts, faces, colors, finishes, normals, uv = [], [], [], [], [], []
    for obj in objects:
        if obj.type not in {'MESH', 'CURVE','FONT'} or obj.hide_render or obj.name.startswith(('Live cable', 'Live face')):
            continue
        ev = obj.evaluated_get(graph)
        mesh = ev.to_mesh()
        if not mesh: continue
        transform = local @ ev.matrix_world
        normal_matrix = transform.to_3x3().inverted_safe().transposed()
        base = len(verts)
        verts.extend(transform @ v.co for v in mesh.vertices)
        mesh.calc_loop_triangles()
        materials = [(m.diffuse_color[:] if m else (.6,.6,.6,1),finish(m)) for m in mesh.materials] or [((.6,.6,.6,1),0)]
        for t in mesh.loop_triangles:
            indices=tuple(base+v for v in t.vertices)
            a,b,c=(verts[i] for i in indices)
            normal=(b-a).cross(c-a)
            if normal.length_squared < 1e-20: continue
            # Pick the projection with the largest signed area to avoid tangent collapse.
            axis=max(range(3),key=lambda j: abs(normal[j]))
            u,v=(axis+1)%3,(axis+2)%3
            uv.extend(component for point in (a,b,c) for component in (point[u],point[v]))
            faces.append(indices)
            color, kind = materials[t.material_index]
            colors.extend([color]*3)
            finishes.append(kind)
            normals.extend([(normal_matrix @ mesh.corner_normals[i].vector).normalized() for i in t.loops])
        ev.to_mesh_clear()
    assert faces, name
    low = Vector(tuple(min(v[i] for v in verts) for i in range(3)))
    high = Vector(tuple(max(v[i] for v in verts) for i in range(3)))
    middle = Vector((0,-.13,1.3686)) if name=="SM_LookSproot" else (high+low)*.5
    manifest[name] = dict(center=list(middle), size=list(high-low), triangles=len(faces))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([v-middle for v in verts], [], faces)
    mesh.update()
    mesh.uv_layers.new(name="StudioUV").uv.foreach_set("vector", uv)
    mesh.normals_split_custom_set(normals)
    attr=mesh.color_attributes.new(name='Tint',type='BYTE_COLOR',domain='CORNER')
    attr.data.foreach_set('color', [c for rgba in colors for c in rgba])
    for m in slots: mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',finishes)
    ob=bpy.data.objects.new(name,mesh)
    bpy.context.scene.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True);bpy.context.view_layer.objects.active=ob
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,
        object_types={'MESH'},bake_anim=False,apply_unit_scale=True,axis_forward='-Y',axis_up='Z',
        use_mesh_modifiers=False,mesh_smooth_type='FACE',colors_type='LINEAR',use_triangles=True)
    bpy.data.objects.remove(ob,do_unlink=True)
    bpy.data.meshes.remove(mesh)

for key, root_name in [('SM_LookMigill','Miguel | transform'),('SM_LookSproot','Sprut | transform')]:
    root=bpy.data.objects[root_name]
    export(key,root.children_recursive,root.matrix_world.inverted())
room=[o for c in bpy.data.collections if c.name[:4] in ('01 |','02 |','06 |') for o in c.objects]
export('SM_StudioRoom',room,Matrix.Identity(4))
for name in ['StreetFacade','StreetGuestA','StreetGuestB','StreetGuestC']:
    root=bpy.data.objects.get(name)
    if root: export('SM_'+name,root.children_recursive,root.matrix_world.inverted())
(out/'studio_manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
