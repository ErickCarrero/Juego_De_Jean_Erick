from pathlib import Path
import unreal as u
folder=Path(__file__).resolve().parent
lib=u.EditorAssetLibrary
herramientas=u.AssetToolsHelpers.get_asset_tools()
DESTINO='/Game/Personajes/Eclipse'
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def material(base,nombre):
 path=DESTINO+'/'+nombre
 m=lib.load_asset(path) if lib.does_asset_exist(path) else lib.duplicate_asset(base,path)
 assert m
 m.set_editor_property('used_with_morph_targets',True)
 u.MaterialEditingLibrary.recompile_material(m)
 lib.save_loaded_asset(m,False)
 return m
material('/Game/Personajes/Humo/M_Velo','M_VeloViento')
capa=material(DESTINO+'/M_Eclipse','M_MantoViento')
mesh=u.load_asset(DESTINO+'/SKM_EclipseViento')
mesh.set_editor_property('materials',[u.SkeletalMaterial(material_interface=capa,material_slot_name=r.get_editor_property('material_slot_name')) for r in mesh.get_editor_property('materials')])
lib.save_loaded_asset(mesh,False)
op=u.FbxImportUI()
for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
op.static_mesh_import_data.set_editor_property("combine_meshes", True)
op.static_mesh_import_data.set_editor_property('auto_generate_collision',False)
op.static_mesh_import_data.set_editor_property('generate_lightmap_u_vs',False)
files=[folder/'SM_Aguja.fbx']+sorted((folder/'Sonidos').glob('Eclipse_*.wav'))
assert len(files)==37
for f in files:
 task=u.AssetImportTask();task.filename=str(f);task.automated=True;task.save=False;task.replace_existing=True
 task.destination_path=DESTINO if f.suffix=='.fbx' else '/Game/Audio/Pulido'
 if f.suffix=='.fbx':task.options=op
 herramientas.import_asset_tasks([task])
 assert task.imported_object_paths,f
 obj=u.load_asset(task.imported_object_paths[0])
 if f.suffix=='.wav':obj.set_editor_property('sound_class_object',u.load_asset('/Game/Audio/Pulido/SC_Efectos'))
 else:obj.set_material(0,u.load_asset('/Game/Personajes/Siro/M_FlechaUmbral'))
 assert lib.save_loaded_asset(obj,False)

m=u.load_asset(DESTINO+'/SM_Aguja')
u.log('AGUJA_BOUNDS '+str(m.get_bounds())+' '+str([str(k.material_slot_name) for k in m.get_editor_property('static_materials')]))
u.log('TORMENTA_ACABADO_OK')
