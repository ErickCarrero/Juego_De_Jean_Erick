"""Importa el arco de esta carpeta sobre /Game/Distrito/Forja/SM_D_F9UmbralArco, con los materiales dibujados de Archer.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -AllowCommandletRendering -dx11 -script=<ruta completa>
"""
import os
import unreal as u
AQUI = os.path.join(u.SystemLibrary.get_project_directory(), 'Arte', 'Archer', 'Arco')
NOMBRE, DESTINO = 'SM_D_F9UmbralArco', '/Game/Distrito/Forja'
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
mats = {'Amatista': u.load_asset('/Game/Personajes/Eclipse/Trazo/MI_ArcherAnime'), 'Linea': u.load_asset('/Game/Personajes/Eclipse/Trazo/M_ArcherLinea')}
assert all(mats.values())
op = u.FbxImportUI()
for k, v in dict(import_mesh=True, import_as_skeletal=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False).items():
    op.set_editor_property(k, v)
AJ = dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, vertex_color_import_option=u.VertexColorImportOption.REPLACE)
for k, v in AJ.items():
    op.get_editor_property('static_mesh_import_data').set_editor_property(k, v)
viejo = u.load_asset(DESTINO + '/' + NOMBRE)
for k, v in AJ.items():                      # al reimportar mandan los ajustes guardados en el asset
    try:
        viejo.get_editor_property('asset_import_data').set_editor_property(k, v)
    except Exception as e:
        u.log_warning('ARCO_AJUSTE %s %s' % (k, e))
t = u.AssetImportTask()
for k, v in dict(filename=os.path.join(AQUI, NOMBRE + '.fbx'), destination_path=DESTINO, automated=True, replace_existing=True, replace_existing_settings=True, save=False, options=op).items():
    t.set_editor_property(k, v)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
m = u.load_asset(t.imported_object_paths[0])
b = m.get_bounds().box_extent
assert 85 < b.z < 95 and b.x < 25 and b.y < 6, b
# El asset ya traia una ranura M_Forja sin uso; se deja con el mismo dibujo.
nombres = [str(q.material_slot_name) for q in m.get_editor_property('static_materials')]
assert nombres == ['M_Forja', 'Amatista', 'Linea'] and m.get_num_sections(0) == 2, nombres
for i, n in enumerate(nombres):
    m.set_material(i, mats.get(n, mats['Amatista']))
# Los colores de vertice (oclusion y tinta) no se pueden consultar desde el commandlet: si faltan, el arco sale oscuro y morado.
assert u.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False)
u.log('ARCO_OK %s %s' % (b, nombres))
