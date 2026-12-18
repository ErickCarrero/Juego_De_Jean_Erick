"""Ejecutar tras Exportar.py con UnrealEditor-Cmd -run=pythonscript."""
from pathlib import Path
import runpy
import unreal as u
folder = Path(__file__).resolve().parent
eclipse = folder.parent / 'Eclipse' / 'ImportarEclipse.py'
api = runpy.run_path(str(eclipse), init_globals={'directorio_fuente': str(folder)})
mesh = api['malla']
assert mesh and 86 < mesh.get_bounds().box_extent.z < 110
slots = mesh.get_editor_property('materials')
assert slots and all(slot.get_editor_property('material_interface') == api['mat'] for slot in slots)
op = u.FbxImportUI()
op.set_editor_property('import_mesh', True)
op.set_editor_property('import_as_skeletal', False)
op.set_editor_property('mesh_type_to_import', u.FBXImportType.FBXIT_STATIC_MESH)
for prop in ('import_materials', 'import_textures', 'import_animations'):
    op.set_editor_property(prop, False)
opt = op.get_editor_property('static_mesh_import_data')
opt.set_editor_property('combine_meshes', True)
opt.set_editor_property('auto_generate_collision', False)
opt.set_editor_property('generate_lightmap_u_vs', False)
opt.set_editor_property('normal_import_method', u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
task = u.AssetImportTask()
task.filename = str(folder / 'SM_D_F9UmbralArco.fbx')
task.destination_path = '/Game/Distrito/Forja'
task.automated = task.replace_existing = task.replace_existing_settings = True
task.options = op
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
assert task.imported_object_paths
bow = u.load_asset(task.imported_object_paths[0])
assert 77 < bow.get_bounds().box_extent.z < 80
bow.set_material(0, api['mat'])
api['save'](bow)
u.log('ARCHER_OK ' + str(bow.get_bounds().box_extent))
