import unreal as u
from pathlib import Path
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
op=u.FbxImportUI()
op.import_mesh=True
op.import_materials=False
op.import_textures=False
op.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
op.static_mesh_import_data.set_editor_property("auto_generate_collision",False)
task=u.AssetImportTask()
task.filename=str(Path(__file__).resolve().parent/'SM_Bruma.fbx')
task.destination_path='/Game/Personajes/Eclipse'
task.automated=True
task.replace_existing=True
task.save=True
task.options=op
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
assert task.imported_object_paths
u.log('BRUMA_OK')
