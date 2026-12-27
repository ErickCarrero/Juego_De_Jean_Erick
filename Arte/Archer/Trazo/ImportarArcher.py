"""Importa el Archer de esta carpeta sobre /Game/Personajes/Eclipse/SKM_EclipseViento (mismo nombre: el codigo no cambia).

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa>. Despues corre Tools/ConstruirAnimFilo.py si cambian los huesos.
"""
import os, sys
import unreal as u
P = u.SystemLibrary.get_project_directory()
AQUI = os.path.join(P, 'Arte', 'Archer', 'Trazo')
sys.path.insert(0, os.path.join(P, 'Tools'))
sys.dont_write_bytecode = True
import MaterialArcher
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
CUERPO, NOMBRE = '/Game/Personajes/Eclipse', 'SKM_EclipseViento'


def guarda(o):
    assert lib.save_loaded_asset(o, only_if_is_dirty=False), o


def trae(f, d, op=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=os.path.join(AQUI, f), destination_path=d, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items():
        t.set_editor_property(k, v)
    if op:
        t.options = op
    tools.import_asset_tasks([t])
    r = list(t.imported_object_paths)
    assert r, f
    return u.load_asset(r[0])


for k, srgb in (('Color', True), ('Mascara', False), ('Luz', False)):
    t = trae('T_Archer_' + k + '.png', MaterialArcher.CARPETA)
    t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7 if srgb else u.TextureCompressionSettings.TC_MASKS)
    t.set_editor_property('srgb', srgb)
    guarda(t)
mat, linea = MaterialArcher.crear()
if '-SoloMaterial' not in u.SystemLibrary.get_command_line():
    esq, fis = u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin'), u.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
    op = u.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=True, mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH, import_materials=False, import_textures=False, import_animations=False, create_physics_asset=False, skeleton=esq).items():
        op.set_editor_property(k, v)
    sk = op.get_editor_property('skeletal_mesh_import_data')
    AJ = dict(import_morph_targets=True, vertex_color_import_option=u.VertexColorImportOption.REPLACE, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    for k, v in dict(AJ, update_skeleton_reference_pose=False, use_t0_as_ref_pose=False).items():
        sk.set_editor_property(k, v)
    # al reimportar mandan los ajustes guardados en el asset
    g = u.load_asset(CUERPO + '/' + NOMBRE).get_editor_property('asset_import_data')
    for k, v in AJ.items():
        g.set_editor_property(k, v)
    m = trae(NOMBRE + '.fbx', CUERPO, op)
    assert m.get_path_name() == CUERPO + '/' + NOMBRE + '.' + NOMBRE and m.get_editor_property('skeleton') == esq
    assert {str(q) for q in m.get_all_morph_target_names()} == {'Caida', 'Vuelo', 'Sesgo', 'Onda'}
    m.modify()
    # La ranura del dibujo conserva el nombre de siempre (Amatista): asi al reimportar no quedan ranuras de sobra.
    ls = list(m.get_editor_property('materials'))
    assert sorted(str(l.get_editor_property('material_slot_name')) for l in ls) == ['Amatista', 'Linea'], ls
    for l in ls:
        l.set_editor_property('material_interface', linea if str(l.get_editor_property('material_slot_name')) == 'Linea' else mat)
    m.set_editor_property('materials', ls)
    ed = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    b = ed.get_lod_build_settings(m, 0)
    if not b.get_editor_property('use_full_precision_u_vs'):
        b.set_editor_property('use_full_precision_u_vs', True)
        ed.set_lod_build_settings(m, 0, b)
    m.set_editor_property('physics_asset', fis)
    guarda(m)
    u.log('ARCHER_RANURAS %s LOD %s LIMITES %s' % ([str(l.get_editor_property('material_slot_name')) + '=' + l.get_editor_property('material_interface').get_name() for l in m.get_editor_property('materials')], ed.get_lod_count(m), m.get_bounds().box_extent))
u.log('ARCHER_OK')
