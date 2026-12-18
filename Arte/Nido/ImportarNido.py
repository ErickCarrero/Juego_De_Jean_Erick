import unreal as u
from pathlib import Path
folder=Path(__file__).resolve().parent
target='/Game/Minas/Botin'
lib=u.EditorAssetLibrary
for f in sorted(folder.glob('SM_Bio_*.fbx')):
 t=u.AssetImportTask()
 t.filename=str(f);t.destination_path=target;t.destination_name=f.stem
 t.automated=True;t.replace_existing=True;t.save=False
 o=u.FbxImportUI();o.automated_import_should_detect_type=False
 o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
 o.import_mesh=True;o.import_as_skeletal=False;o.import_materials=False;o.import_textures=False
 sm=o.static_mesh_import_data;sm.combine_meshes=True;sm.auto_generate_collision=False
 t.options=o;t.factory=u.FbxFactory()
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
 a=lib.load_asset(target+'/'+f.stem)
 assert a,f
 for i,slot in enumerate(a.static_materials):
  k=str(slot.material_slot_name).split('.')[0]
  u.log('BOTIN_SLOT '+str(i)+' '+k)
  mat=lib.load_asset('/Game/Nave/Materiales/MI_Nave_'+('FrascoMorado' if k=='Banda' else k))
  assert mat,k
  a.set_material(i,mat)
 lib.save_loaded_asset(a,False)
 u.log('BOTIN_OK '+f.stem+' '+str(a.get_bounding_box()))
