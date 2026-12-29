"""Importa a Brasa, su puerta, sus efectos y sus animaciones en /Game/Personajes/Brasa, sobre el esqueleto comun SK_Mannequin.

Las medidas propias (cadera a 107 cm) salen de la pose de referencia de la malla; el esqueleto comun no cambia.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -AllowCommandletRendering -dx11 "-script=<ruta completa>/Arte/Brasa/ImportarBrasa.py"
Con -SoloMaterial rehace texturas y materiales y deja lo demas como esta. Con -SoloClips solo trae las animaciones.
"""
import os, sys
import unreal as u
P = u.SystemLibrary.get_project_directory()
AQUI = os.path.join(P, 'Arte', 'Brasa')
sys.path.insert(0, os.path.join(P, 'Tools'))
sys.dont_write_bytecode = True
import MaterialBrasa
lib = u.EditorAssetLibrary
ORDEN = u.SystemLibrary.get_command_line()
MATERIAL, CLIPS = '-SoloClips' not in ORDEN, '-SoloMaterial' not in ORDEN
MALLAS = MATERIAL and CLIPS
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
# Con Interchange cada textura guardaria la ruta completa de esta PC, con el nombre de usuario.
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.PNG False')
DESTINO = MaterialBrasa.CARPETA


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


def opciones(**mas):
    op = u.FbxImportUI()
    for k, v in dict(dict(import_mesh=True, import_materials=False, import_textures=False, import_animations=False), **mas).items():
        op.set_editor_property(k, v)
    return op


def pon(datos, **mas):
    for k, v in mas.items():
        datos.set_editor_property(k, v)


if MATERIAL:
    for k, srgb in (('Color', True), ('Mascara', False), ('Calor', False)):
        t = trae('T_Brasa_' + k + '.png')
        pon(t, compression_settings=u.TextureCompressionSettings.TC_MASKS if k == 'Mascara' else u.TextureCompressionSettings.TC_BC7, srgb=srgb)
        guarda(t)
    for k in ('Punos', 'Escoria', 'Puerta', 'Embestida', 'Plantar', 'Desafio', 'Martillo', 'Calor'):
        t = trae('T_Hab_B_' + k + '.png')
        pon(t, compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON, lod_group=u.TextureGroup.TEXTUREGROUP_UI, never_stream=True, srgb=True)
        guarda(t)
    MATS = MaterialBrasa.crear()

esq = u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
if MALLAS:
    comun = dict(vertex_color_import_option=u.VertexColorImportOption.REPLACE, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH, import_as_skeletal=True, create_physics_asset=False, skeleton=esq)
    pon(op.get_editor_property('skeletal_mesh_import_data'), import_morph_targets=True, update_skeleton_reference_pose=False, use_t0_as_ref_pose=False, **comun)
    for n, ranuras, morphs in (('SKM_Brasa', ['Brasa', 'Fuego', 'Linea'], {'Caida', 'Vuelo', 'Sesgo', 'Onda', 'Apagar', 'Chorro'}), ('SKM_Brasa_Puerta', ['Brasa', 'Linea'], set())):
        m = trae(n + '.fbx', op)
        assert m.get_editor_property('skeleton') == esq
        assert {str(q) for q in m.get_all_morph_target_names()} == morphs, m.get_all_morph_target_names()
        m.modify()
        ls = list(m.get_editor_property('materials'))
        assert sorted(str(l.get_editor_property('material_slot_name')) for l in ls) == ranuras, ls
        for l in ls:
            l.set_editor_property('material_interface', MATS[str(l.get_editor_property('material_slot_name'))])
        m.set_editor_property('materials', ls)
        ed = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
        b = ed.get_lod_build_settings(m, 0)
        b.set_editor_property('use_full_precision_u_vs', True)
        ed.set_lod_build_settings(m, 0, b)
        if n == 'SKM_Brasa':
            m.set_editor_property('physics_asset', u.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin'))
        guarda(m)
        u.log('BRASA_CUERPO %s LIMITES %s' % (n, m.get_bounds().box_extent))
    for n in ('SM_Brasa_Puerta', 'SM_BrasaRoca', 'SM_BrasaAro', 'SM_BrasaLlama', 'SM_BrasaGrietas'):
        op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_as_skeletal=False)
        pon(op.get_editor_property('static_mesh_import_data'), combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, **comun)
        s = trae(n + '.fbx', op)
        for i, l in enumerate(s.get_editor_property('static_materials')):
            s.set_material(i, MATS[str(l.get_editor_property('material_slot_name'))])
        guarda(s)
        u.log('BRASA_PIEZA %s %s' % (n, s.get_bounds().box_extent))

if CLIPS:
    # Los clips llevan las medidas de Brasa. Sin decirlo, Unreal les suma lo que ella se diferencia del maniqui y separa los brazos del pecho.
    cuerpo = u.load_asset(DESTINO + '/SKM_Brasa')
    ver = u.AnimPoseEvaluationOptions()
    pon(ver, optional_skeletal_mesh=cuerpo, should_retarget=True)
    op = opciones(import_mesh=False, import_as_skeletal=True, import_animations=True, skeleton=esq, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION)
    op.get_editor_property('anim_sequence_import_data').set_editor_property('import_bone_tracks', True)
    for clip in ('Reposo', 'Trote', 'Carrera', 'Golpe', 'GolpeIzq', 'Remate', 'Guardia', 'Bloqueo', 'Embestida', 'Escoria', 'Martillo', 'Impacto',
                 'Plantar', 'Desafio', 'Herida', 'SaltoInicio', 'Flotar', 'Caer', 'Aterrizar'):
        a = trae('Anims/Brasa_' + clip + '.fbx', op)
        assert a.get_editor_property('skeleton') == esq
        a.set_editor_property('retarget_source_asset', cuerpo)
        guarda(a)
        p = u.AnimPoseExtensions.get_anim_pose_at_time(a, 0.0, ver)
        for h in ('clavicle_l', 'upperarm_l', 'lowerarm_l', 'hand_l', 'thigh_r', 'calf_r', 'foot_r', 'head'):
            real, debe = (f(p, h, u.AnimPoseSpaces.LOCAL).translation for f in (u.AnimPoseExtensions.get_bone_pose, u.AnimPoseExtensions.get_ref_bone_pose))
            assert (real - debe).length() < 1.0, (clip, h, real, debe)
        u.log('BRASA_CLIP %s %.2f s' % (clip, a.get_play_length()))
u.log('BRASA_IMPORTADO_OK')
