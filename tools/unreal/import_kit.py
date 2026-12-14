"""Unreal Python commandlet. Create missing assets only under /Game/Basa."""
from pathlib import Path
import unreal as u

src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Art/Generated'
dest='/Game/Basa'
lib=u.EditorAssetLibrary
ops=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib.make_directory(dest)

def imported(filename):
    path=dest+'/'+filename.stem
    if lib.does_asset_exist(path):
        return lib.load_asset(path)
    if not filename.is_file():
        raise FileNotFoundError(filename)
    t=u.AssetImportTask()
    for k,v in dict(filename=str(filename),destination_path=dest,automated=True,save=True,replace_existing=False).items():
        t.set_editor_property(k,v)
    if filename.suffix=='.fbx':
        ui=u.FbxImportUI()
        for k,v in dict(automated_import_should_detect_type=False,import_mesh=True,import_as_skeletal=False,
                        import_materials=False,import_textures=False,import_animations=False,
                        mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
            ui.set_editor_property(k,v)
        static=ui.get_editor_property('static_mesh_import_data')
        static.set_editor_property('combine_meshes',True)
        static.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
        static.set_editor_property('force_front_x_axis',True)
        t.set_editor_property('options',ui)
        t.set_editor_property('factory',u.FbxFactory())
    tools.import_asset_tasks([t])
    obj=lib.load_asset(path)
    if not obj:
        raise RuntimeError('Missing imported asset '+path)
    return obj

for mesh in ['Cargo','Locker','Drone','Migill','Sproot','Core']:
    imported(src/('SM_'+mesh+'.fbx'))

def surface(key,rgb,glow=0,packed=False):
    name='M_'+key
    if lib.does_asset_exist(dest+'/'+name):
        return
    tex=None
    if packed:
        tex=imported(src/('T_'+key+'.png'))
        tex.set_editor_property('srgb',False)
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
        lib.save_loaded_asset(tex)
    material=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    if not material:
        raise RuntimeError(name)
    def node(cls,x,y,**attrs):
        obj=ops.create_material_expression(material,cls,x,y)
        for k,v in attrs.items():
            obj.set_editor_property(k,v)
        return obj
    def connect(a,s,b,t):
        if not ops.connect_material_expressions(a,s,b,t):
            raise RuntimeError(f'{name} connection {s} -> {t}')
    def out(a,s,prop):
        if not ops.connect_material_property(a,s,prop):
            raise RuntimeError(f'{name} property {prop}')
    prop=u.MaterialProperty
    if key=='Kit':
        color=node(u.MaterialExpressionVertexColor,-530,0)
    else:
        color=node(u.MaterialExpressionConstant3Vector,-530,0,constant=u.LinearColor(*rgb,1))
    if tex:
        tiling={'Deck':8.,'Sand':3.,'Steel':2.}[key]
        uv=node(u.MaterialExpressionTextureCoordinate,-1000,220,u_tiling=tiling,v_tiling=tiling)
        sample=node(u.MaterialExpressionTextureSample,-720,220,texture=tex,
                    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        connect(uv,'',sample,'UVs')
        scale=node(u.MaterialExpressionMultiply,-260,0)
        connect(color,'',scale,'A')
        connect(sample,'R',scale,'B')
        color=scale
        out(sample,'G',prop.MP_ROUGHNESS)
        out(sample,'B',prop.MP_METALLIC)
    else:
        out(node(u.MaterialExpressionConstant,-320,390,r=.38),'',prop.MP_ROUGHNESS)
        out(node(u.MaterialExpressionConstant,-320,470,r=.42 if key=='Kit' else .08),'',prop.MP_METALLIC)
    out(color,'',prop.MP_BASE_COLOR)
    if glow:
        emit=node(u.MaterialExpressionMultiply,-240,180,const_b=glow)
        connect(color,'',emit,'A')
        out(emit,'',prop.MP_EMISSIVE_COLOR)
    ops.recompile_material(material)
    if not lib.save_loaded_asset(material,False):
        raise RuntimeError('Cannot save '+name)

surface('Kit',None,.12)
surface('Deck',(.09,.13,.22),packed=True)
surface('Sand',(.44,.24,.13),packed=True)
surface('Steel',(.21,.32,.49),packed=True)
surface('Amber',(1,.24,.06),2.5)
surface('Ice',(.02,.72,1),2.3)
surface('Lime',(.52,1,.04),2.8)
surface('Red',(1,.04,.018),1.6)
surface('Fog',(.24,.28,.34))

# The gate, lane markings and lights share instanced meshes at runtime. Save the
# usage flag before cooking, including on materials created by earlier imports.
for key in ('Amber', 'Ice', 'Lime', 'Red', 'Steel', 'Sand'):
    material = lib.load_asset(f'{dest}/M_{key}')
    if not material.get_editor_property('used_with_instanced_static_meshes'):
        material.set_editor_property('used_with_instanced_static_meshes', True)
        ops.recompile_material(material)
        if not lib.save_loaded_asset(material, False):
            raise RuntimeError(f'Cannot save instanced mesh usage for M_{key}')
u.log('BASA_KIT_READY')
