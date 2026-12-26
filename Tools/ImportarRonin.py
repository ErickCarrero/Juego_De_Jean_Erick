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
for key,srgb in (('Color',True),('Mascara',False),('Luz',False)):
    tx=load_file('T_Ronin_'+key+'.png',target)
    tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7 if srgb else u.TextureCompressionSettings.TC_MASKS)
    tx.set_editor_property('srgb',srgb)
    save(tx)
import sys
sys.path.insert(0,os.path.join(u.SystemLibrary.get_project_directory(),'Tools'))
sys.dont_write_bytecode=True
import MaterialFilo
mat,linea=MaterialFilo.crear()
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
# Las normales vienen de Blender: mezclan la malla con el volumen del cuerpo para que la sombra sea limpia.
sk.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
def materiales(m):
    """Filo dibuja y Linea entinta. Las ranuras se reconocen por nombre."""
    ls=list(m.get_editor_property('materials'))
    for l in ls:
        l.set_editor_property('material_interface',linea if 'Linea' in str(l.get_editor_property('material_slot_name')) else mat)
    m.set_editor_property('materials',ls)
    u.log('RONIN_RANURAS '+str([str(l.get_editor_property('material_slot_name')) for l in ls]))
    ed=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    b=ed.get_lod_build_settings(m,0)
    if not b.get_editor_property('use_full_precision_u_vs'):
        b.set_editor_property('use_full_precision_u_vs',True);ed.set_lod_build_settings(m,0,b)
def guardado(ruta,morphs):
    if not lib.does_asset_exist(ruta):return
    g=u.load_asset(ruta).get_editor_property('asset_import_data')
    g.set_editor_property('import_morph_targets',morphs)
    g.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
    g.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
# Al reimportar mandan los ajustes guardados en el asset, no los de la tarea.
guardado(body+'/'+name,True)
mesh=load_file(name+'.fbx',body,op)
assert mesh.get_path_name()==body+'/'+name+'.'+name
assert mesh.get_editor_property('skeleton')==skeleton
morphs=sorted(str(m) for m in mesh.get_all_morph_target_names())
u.log('RONIN_MORPHS '+str(morphs))
assert set(morphs)=={'Caida','Vuelo','Sesgo','Onda'}
mesh.modify()
materiales(mesh)
mesh.set_editor_property('physics_asset',physics)
b=mesh.get_bounds()
u.log('RONIN_BOUNDS '+str(b.box_extent))
assert 90<b.box_extent.z<100 and 50<b.box_extent.x<60
save(mesh)
# Katana nueva con el mismo atlas. Conserva largo y punta: el juego mide el corte desde esta malla.
arma='SKM_Arma_Katana'
sk.set_editor_property('import_morph_targets',False)
guardado(body+'/'+arma,False)
hoja=load_file(arma+'.fbx',body,op)
assert hoja.get_path_name()==body+'/'+arma+'.'+arma and hoja.get_editor_property('skeleton')==skeleton
materiales(hoja)
hoja.set_editor_property('physics_asset',physics)
save(hoja)
u.log('KATANA_BOUNDS '+str(hoja.get_bounds().box_extent))
u.log('RONIN_OK')
