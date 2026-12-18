"""Ejecutar después de Nahra.py con UnrealEditor-Cmd -run=pythonscript."""
import unreal as u
from pathlib import Path
folder=Path(__file__).resolve().parent
target='/Game/Minas'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')

def load(name,options=None):
    task=u.AssetImportTask()
    task.filename=str(folder/name)
    task.destination_path=target
    task.automated=True
    task.replace_existing=True
    task.replace_existing_settings=True
    if options:task.options=options
    tools.import_asset_tasks([task])
    assert task.imported_object_paths,name
    return u.load_asset(task.imported_object_paths[0])

def save(obj):
    assert lib.save_loaded_asset(obj,False),obj

base=load('T_Nahra_Color.png')
mask=load('T_Nahra_RME.png')
base.set_editor_property('srgb',True)
mask.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
mask.set_editor_property('srgb',False)
save(base)
save(mask)
mat=lib.load_asset(target+'/M_Nahra') if lib.does_asset_exist(target+'/M_Nahra') else tools.create_asset('M_Nahra',target,u.Material,u.MaterialFactoryNew())
mat.modify()
mel.delete_all_material_expressions(mat)
def node(kind,x,y):return mel.create_material_expression(mat,kind,x,y)
def link(a,out,b,key):assert mel.connect_material_expressions(a,out,b,key)
def prop(a,out,key):assert mel.connect_material_property(a,out,key)
c=node(u.MaterialExpressionTextureSample,-890,-360)
c.texture=base
m=node(u.MaterialExpressionTextureSample,-890,40)
m.texture=mask
m.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS)
prop(c,'RGB',u.MaterialProperty.MP_BASE_COLOR)
prop(m,'R',u.MaterialProperty.MP_ROUGHNESS)
prop(m,'G',u.MaterialProperty.MP_METALLIC)
spec=node(u.MaterialExpressionConstant,-440,-340)
spec.set_editor_property('r',.115)
prop(spec,'',u.MaterialProperty.MP_SPECULAR)
gain=node(u.MaterialExpressionScalarParameter,-600,370)
gain.set_editor_property('parameter_name','BrilloOjosYVeneno')
gain.set_editor_property('default_value',7.0)
mul=node(u.MaterialExpressionMultiply,-400,160)
link(gain,'',mul,'A')
link(m,'B',mul,'B')
em=node(u.MaterialExpressionMultiply,-200,50)
link(c,'RGB',em,'A')
link(mul,'',em,'B')
prop(em,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
save(mat)
for name in ['SM_M_Nahra','SM_M_NahraPata']:
    op=u.FbxImportUI()
    for key,value in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():
        op.set_editor_property(key,value)
    opt=op.get_editor_property('static_mesh_import_data')
    for key,value in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        opt.set_editor_property(key,value)
    mesh=load(name+'.fbx',op)
    mesh.set_material(0,mat)
    extent=mesh.get_bounds().box_extent
    u.log('NAHRA '+name+' '+str(extent))
    assert 20<extent.x<50 and 20<extent.z<40
    save(mesh)
u.log('NAHRA_IMPORT_OK')
