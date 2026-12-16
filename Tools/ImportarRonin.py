import os
import unreal as u
folder=os.path.join(u.SystemLibrary.get_project_directory(),'Arte','Ronin')
target='/Game/Personajes/Filo/Ronin'
body='/Game/Personajes/Filo/Equipo'
name='SKM_Filo_Cuerpo'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def save(o):
    if not lib.save_loaded_asset(o,only_if_is_dirty=False): raise RuntimeError(str(o))
def load_file(f,d,op=None):
    task=u.AssetImportTask()
    task.filename=os.path.join(folder,f)
    task.destination_path=d
    task.automated=True
    task.replace_existing=True
    task.replace_existing_settings=True
    task.save=False
    if op: task.options=op
    tools.import_asset_tasks([task])
    paths=list(task.imported_object_paths)
    u.log('RONIN_IMPORT '+str(paths))
    if not paths: raise RuntimeError(f)
    return u.load_asset(paths[0])
mat=lib.load_asset(target+'/M_Ronin') if lib.does_asset_exist(target+'/M_Ronin') else tools.create_asset('M_Ronin',target,u.Material,u.MaterialFactoryNew())
mat.modify()
mel.delete_all_material_expressions(mat)
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('two_sided',True)
for i,(key,kind) in enumerate([('Color','COLOR'),('ORM','MASKS'),('Normal','NORMAL')]):
    tx=load_file('T_Ronin_'+key+'.png',target)
    if i:
        tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if i==1 else u.TextureCompressionSettings.TC_NORMALMAP)
        tx.set_editor_property('srgb',False)
    if i==2:tx.set_editor_property('flip_green_channel',True)
    save(tx)
    node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-440,i*310-300)
    node.set_editor_property('texture',tx)
    node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
    for channel,prop in [[('RGB','BASE_COLOR')],[('G','ROUGHNESS'),('B','METALLIC')],[('RGB','NORMAL')]][i]:
        assert mel.connect_material_property(node,channel,getattr(u.MaterialProperty,'MP_'+prop))
mel.recompile_material(mat)
save(mat)
skeleton=u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
physics=u.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
assert skeleton and physics
op=u.FbxImportUI()
for k,v in dict(import_mesh=True,import_as_skeletal=True,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,skeleton=skeleton).items():op.set_editor_property(k,v)
sk=op.get_editor_property('skeletal_mesh_import_data')
sk.set_editor_property('update_skeleton_reference_pose',False)
sk.set_editor_property('use_t0_as_ref_pose',False)
mesh=load_file(name+'.fbx',body,op)
assert mesh.get_path_name()==body+'/'+name+'.'+name
assert mesh.get_editor_property('skeleton')==skeleton
mesh.modify()
# El reimportador de UE puede conservar el primer índice del cuerpo anterior.
slots=list(mesh.get_editor_property('materials'))
for slot in slots:
    slot.set_editor_property('material_interface',mat)
if len(slots)==1:
    slots.append(u.SkeletalMaterial(material_interface=mat,material_slot_name='Ronin_Compat'))
mesh.set_editor_property('materials',slots)
mesh.set_editor_property('physics_asset',physics)
b=mesh.get_bounds()
u.log('RONIN_BOUNDS '+str(b.box_extent))
assert 90<b.box_extent.z<100 and 50<b.box_extent.x<60
save(mesh)
u.log('RONIN_OK')
