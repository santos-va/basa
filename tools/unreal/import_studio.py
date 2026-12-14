"""Refresh the optional Blender studio kit from FBX files in Art/Generated."""
import hashlib
import json
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src=project/'Art/Generated'
dest='/Game/Basa/Studio'
stamp=project/'Saved/StudioImport.json'
previous=json.loads(stamp.read_text()) if stamp.is_file() else {}
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
ops=u.MaterialEditingLibrary
lib.make_directory(dest)

def make_finish(key, roughness, metallic, emission, albedo_gain=1., fixed_color=None):
    name='M_Studio'+key
    existing=lib.load_asset(dest+'/'+name) if lib.does_asset_exist(dest+'/'+name) else None
    if existing: return existing
    m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    m.set_editor_property('two_sided',True)
    if fixed_color:
        m.set_editor_property('used_with_instanced_static_meshes',True)
        vc=ops.create_material_expression(m,u.MaterialExpressionConstant3Vector,-280,0)
        vc.set_editor_property('constant',u.LinearColor(*fixed_color,1.))
    else:
        vc=ops.create_material_expression(m,u.MaterialExpressionVertexColor,-280,0)
    prop=u.MaterialProperty
    diffuse=vc
    if albedo_gain!=1.:
        diffuse=ops.create_material_expression(m,u.MaterialExpressionMultiply,-140,60)
        diffuse.set_editor_property('const_b',albedo_gain)
        assert ops.connect_material_expressions(vc,'',diffuse,'A')
    assert ops.connect_material_property(diffuse,'',prop.MP_BASE_COLOR)
    for y,amount,output in [(200,roughness,prop.MP_ROUGHNESS),(300,metallic,prop.MP_METALLIC)]:
        n=ops.create_material_expression(m,u.MaterialExpressionConstant,-280,y)
        n.set_editor_property('r',amount)
        assert ops.connect_material_property(n,'',output)
    e=ops.create_material_expression(m,u.MaterialExpressionMultiply,-140,-100)
    e.set_editor_property('const_b',emission)
    assert ops.connect_material_expressions(vc,'',e,'A') and ops.connect_material_property(e,'',prop.MP_EMISSIVE_COLOR)
    ops.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    return m

materials={k:make_finish(k,r,m,e) for k,r,m,e in [('Paint',.37,.1,.18),('Cloth',.76,0,.17),('Metal',.28,.6,.16),('Light',.30,.12,3.)]}
make_finish('Fixture',.6,.33,.045,.36)
make_finish('SilverLead',.32,.56,.11,fixed_color=(.54,.63,.74))
checks={}
for name in json.loads((src/'studio_manifest.json').read_text()):
    f=src/(name+'.fbx')
    sha=hashlib.sha256(f.read_bytes()).hexdigest()
    path=dest+'/'+name
    if previous.get(name)!=sha or not lib.does_asset_exist(path):
        t=u.AssetImportTask()
        for k,v in dict(filename=str(f),destination_path=dest,automated=True,save=False,replace_existing=True,replace_existing_settings=True).items():t.set_editor_property(k,v)
        ui=u.FbxImportUI()
        for k,v in dict(automated_import_should_detect_type=False,import_mesh=True,import_as_skeletal=False,import_materials=False,import_textures=False,import_animations=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():ui.set_editor_property(k,v)
        data=ui.get_editor_property('static_mesh_import_data')
        data.set_editor_property('combine_meshes',True)
        data.set_editor_property('auto_generate_collision',False)
        data.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
        data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        data.set_editor_property('force_front_x_axis',True)
        t.set_editor_property('options',ui);t.set_editor_property('factory',u.FbxFactory())
        tools.import_asset_tasks([t])
    mesh=lib.load_asset(path)
    if not mesh: raise RuntimeError(path)
    found=[]
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        key=str(slot.get_editor_property('imported_material_slot_name')).replace('Studio','')
        if key not in materials: raise ValueError(f'{path} unexpected material slot {key}')
        mesh.set_material(i,materials[key]);found.append(key)
    assert found, (name,found)
    assert lib.save_loaded_asset(mesh,False)
    u.log(f'STUDIO_MESH {name} {mesh.get_bounding_box()} {found}')
    checks[name]=sha
stamp.write_text(json.dumps(checks))
u.log('STUDIO_KIT_READY')
