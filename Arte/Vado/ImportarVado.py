"""Importa a Vado y sus piezas en /Game/Personajes/Vado, sobre el esqueleto comun SK_Mannequin.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -AllowCommandletRendering -dx11 "-script=<ruta completa>/Arte/Vado/ImportarVado.py"
Con -SoloMaterial rehace texturas y materiales y deja las mallas como estan.
"""
import os, sys
import unreal as u
P = u.SystemLibrary.get_project_directory()
AQUI = os.path.join(P, 'Arte', 'Vado')
sys.path.insert(0, os.path.join(P, 'Tools'))
sys.dont_write_bytecode = True
import MaterialVado
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
DESTINO, NOMBRE = MaterialVado.CARPETA, 'SKM_Vado'


def guarda(o):
    assert lib.save_loaded_asset(o, only_if_is_dirty=False), o


def trae(f, op=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=os.path.join(AQUI, f), destination_path=DESTINO, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items():
        t.set_editor_property(k, v)
    if op:
        t.options = op
    tools.import_asset_tasks([t])
    r = list(t.imported_object_paths)
    assert r, f
    return u.load_asset(r[0])


def opciones(tipo, **mas):
    op = u.FbxImportUI()
    for k, v in dict(import_mesh=True, mesh_type_to_import=tipo, import_materials=False, import_textures=False, import_animations=False, **mas).items():
        op.set_editor_property(k, v)
    return op


for k, srgb in (('Color', True), ('Mascara', False), ('Luz', False)):
    t = trae('T_Vado_' + k + '.png')
    t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7 if srgb else u.TextureCompressionSettings.TC_MASKS)
    t.set_editor_property('srgb', srgb)
    guarda(t)
MATS = MaterialVado.crear()

if '-SoloMaterial' not in u.SystemLibrary.get_command_line():
    esq, fis = u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin'), u.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
    NORMALES, COLOR = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, u.VertexColorImportOption.REPLACE
    op = opciones(u.FBXImportType.FBXIT_SKELETAL_MESH, import_as_skeletal=True, create_physics_asset=False, skeleton=esq)
    sk = op.get_editor_property('skeletal_mesh_import_data')
    for k, v in dict(import_morph_targets=True, vertex_color_import_option=COLOR, normal_import_method=NORMALES, update_skeleton_reference_pose=False, use_t0_as_ref_pose=False).items():
        sk.set_editor_property(k, v)
    m = trae(NOMBRE + '.fbx', op)
    assert m.get_editor_property('skeleton') == esq
    assert {str(q) for q in m.get_all_morph_target_names()} == {'Caida', 'Vuelo', 'Sesgo', 'Onda'}
    m.modify()
    ls = list(m.get_editor_property('materials'))
    assert sorted(str(l.get_editor_property('material_slot_name')) for l in ls) == ['Linea', 'Niebla', 'Vado'], ls
    for l in ls:
        l.set_editor_property('material_interface', MATS[str(l.get_editor_property('material_slot_name'))])
    m.set_editor_property('materials', ls)
    ed = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    b = ed.get_lod_build_settings(m, 0)
    b.set_editor_property('use_full_precision_u_vs', True)
    ed.set_lod_build_settings(m, 0, b)
    m.set_editor_property('physics_asset', fis)
    guarda(m)
    u.log('VADO_RANURAS %s LIMITES %s' % ([str(l.get_editor_property('material_slot_name')) + '=' + l.get_editor_property('material_interface').get_name() for l in m.get_editor_property('materials')], m.get_bounds().box_extent))
    for n in ('SM_VadoAro', 'SM_VadoAroMitad', 'SM_VadoAguja', 'SM_VadoPortal'):
        op = opciones(u.FBXImportType.FBXIT_STATIC_MESH, import_as_skeletal=False)
        sm = op.get_editor_property('static_mesh_import_data')
        for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, vertex_color_import_option=COLOR, normal_import_method=NORMALES).items():
            sm.set_editor_property(k, v)
        s = trae(n + '.fbx', op)
        for i, l in enumerate(s.get_editor_property('static_materials')):
            r = str(l.get_editor_property('material_slot_name'))
            s.set_material(i, MATS['Portal' if n == 'SM_VadoPortal' else r])
        guarda(s)
        u.log('VADO_PIEZA %s %s' % (n, s.get_bounds().box_extent))
if '-SoloMaterial' not in u.SystemLibrary.get_command_line():
    op = u.FbxImportUI()
    for k, v in dict(import_mesh=False, import_as_skeletal=True, import_animations=True, import_materials=False, import_textures=False, skeleton=esq, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION).items():
        op.set_editor_property(k, v)
    op.get_editor_property('anim_sequence_import_data').set_editor_property('import_bone_tracks', True)
    for clip in ('Vado_Reposo', 'Vado_Carrera'):
        a = trae(clip + '.fbx', op)
        assert a.get_editor_property('skeleton') == esq
        guarda(a)
        u.log('%s %.2f s' % (clip.upper(), a.get_play_length()))
u.log('VADO_OK')
