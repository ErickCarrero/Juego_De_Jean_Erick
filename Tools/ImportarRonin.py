import os
import unreal as u
folder=os.path.join(u.SystemLibrary.get_project_directory(),'Arte','Ronin')
target='/Game/Personajes/Filo/Ronin'
body='/Game/Personajes/Filo/Equipo'
name='SKM_Filo_Cuerpo'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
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
for i,(key,kind) in enumerate([('Color','COLOR'),('ORM','MASKS'),('Normal','NORMAL'),('Luz','COLOR')]):
    tx=load_file('T_Ronin_'+key+'.png',target)
    if i in (1,2):
        tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if i==1 else u.TextureCompressionSettings.TC_NORMALMAP)
        tx.set_editor_property('srgb',False)
    if i==2:tx.set_editor_property('flip_green_channel',True)
    save(tx)
import sys
sys.path.insert(0,os.path.join(u.SystemLibrary.get_project_directory(),'Tools'))
import MaterialPersonaje
mat=MaterialPersonaje.ronin()
skeleton=u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
physics=u.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
assert skeleton and physics
op=u.FbxImportUI()
for k,v in dict(import_mesh=True,import_as_skeletal=True,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,skeleton=skeleton).items():op.set_editor_property(k,v)
sk=op.get_editor_property('skeletal_mesh_import_data')
sk.set_editor_property('import_morph_targets',True)
sk.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
sk.set_editor_property('update_skeleton_reference_pose',False)
sk.set_editor_property('use_t0_as_ref_pose',False)
# Al reimportar mandan los ajustes guardados en el asset, no los de la tarea.
if lib.does_asset_exist(body+'/'+name):
    guardado=u.load_asset(body+'/'+name).get_editor_property('asset_import_data')
    guardado.set_editor_property('import_morph_targets',True)
    guardado.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
mesh=load_file(name+'.fbx',body,op)
assert mesh.get_path_name()==body+'/'+name+'.'+name
assert mesh.get_editor_property('skeleton')==skeleton
morphs=sorted(str(m) for m in mesh.get_all_morph_target_names())
u.log('RONIN_MORPHS '+str(morphs))
assert set(morphs)=={'Caida','Vuelo','Sesgo','Onda'}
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
# Katana nueva con el mismo atlas. Conserva largo y punta: el juego mide el corte desde esta malla.
arma='SKM_Arma_Katana'
sk.set_editor_property('import_morph_targets',False)
if lib.does_asset_exist(body+'/'+arma):
    u.load_asset(body+'/'+arma).get_editor_property('asset_import_data').set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
hoja=load_file(arma+'.fbx',body,op)
assert hoja.get_path_name()==body+'/'+arma+'.'+arma and hoja.get_editor_property('skeleton')==skeleton
slots=list(hoja.get_editor_property('materials'))
for slot in slots:slot.set_editor_property('material_interface',mat)
hoja.set_editor_property('materials',slots)
hoja.set_editor_property('physics_asset',physics)
save(hoja)
u.log('KATANA_BOUNDS '+str(hoja.get_bounds().box_extent)+' ranuras '+str(len(slots)))
u.log('RONIN_OK')
