"""Importa a Giro, sus varas, el tambor y sus animaciones en /Game/Personajes/Giro, sobre el esqueleto comun SK_Mannequin.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -AllowCommandletRendering -dx11 "-script=<ruta completa>/Arte/Giro/ImportarGiro.py"
Con -SoloMaterial rehace texturas y materiales y deja lo demas como esta. Con -SoloClips solo trae las animaciones.
"""
import os, sys
import unreal as u
P = u.SystemLibrary.get_project_directory()
AQUI = os.path.join(P, 'Arte', 'Giro')
sys.path.insert(0, os.path.join(P, 'Tools'))
sys.dont_write_bytecode = True
import MaterialGiro
lib = u.EditorAssetLibrary
ORDEN = u.SystemLibrary.get_command_line()
MATERIAL, CLIPS = '-SoloClips' not in ORDEN, '-SoloMaterial' not in ORDEN
MALLAS = MATERIAL and CLIPS
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
# Con Interchange cada textura guardaria la ruta completa de esta PC, con el nombre de usuario.
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.PNG False')
DESTINO = MaterialGiro.CARPETA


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
    for k, srgb in (('Color', True), ('Mascara', False), ('Luz', False)):
        t = trae('T_Giro_' + k + '.png')
        pon(t, compression_settings=u.TextureCompressionSettings.TC_BC7 if srgb else u.TextureCompressionSettings.TC_MASKS, srgb=srgb)
        guarda(t)
    for k in ('Redoble', 'Lanza', 'Imagen', 'Quiebro', 'Fondo', 'Vortice', 'Taladro', 'Rebufo'):
        t = trae('T_Hab_G_' + k + '.png')
        pon(t, compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON, lod_group=u.TextureGroup.TEXTUREGROUP_UI, never_stream=True, srgb=True)
        guarda(t)
    MATS = MaterialGiro.crear()

esq = u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
if MALLAS:
    comun = dict(vertex_color_import_option=u.VertexColorImportOption.REPLACE, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH, import_as_skeletal=True, create_physics_asset=False, skeleton=esq)
    pon(op.get_editor_property('skeletal_mesh_import_data'), import_morph_targets=True, update_skeleton_reference_pose=False, use_t0_as_ref_pose=False, **comun)
    m = trae('SKM_Giro.fbx', op)
    assert m.get_editor_property('skeleton') == esq
    assert {str(q) for q in m.get_all_morph_target_names()} <= {'Caida', 'Vuelo', 'Sesgo', 'Onda'}   # sin telas: vienen vacias
    m.modify()
    ls = list(m.get_editor_property('materials'))
    assert {str(l.get_editor_property('material_slot_name')) for l in ls} - {'Niebla'} == {'Giro', 'Linea', 'Rayo'}, ls   # Unreal conserva vacia la ranura Niebla del modelo anterior
    for l in ls:
        l.set_editor_property('material_interface', MATS[str(l.get_editor_property('material_slot_name'))])
    m.set_editor_property('materials', ls)
    ed = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    b = ed.get_lod_build_settings(m, 0)
    b.set_editor_property('use_full_precision_u_vs', True)
    ed.set_lod_build_settings(m, 0, b)
    m.set_editor_property('physics_asset', u.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin'))
    guarda(m)
    u.log('GIRO_CUERPO LIMITES %s' % m.get_bounds().box_extent)
    for n in ('SM_GiroVara', 'SM_GiroTambor', 'SM_GiroChispa0', 'SM_GiroChispa1', 'SM_GiroChispa2', 'SM_GiroAnillo'):
        op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_as_skeletal=False)
        pon(op.get_editor_property('static_mesh_import_data'), combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, **comun)
        s = trae(n + '.fbx', op)
        for i, l in enumerate(s.get_editor_property('static_materials')):
            s.set_material(i, MATS[str(l.get_editor_property('material_slot_name'))])
        guarda(s)
        u.log('GIRO_PIEZA %s %s' % (n, s.get_bounds().box_extent))

if CLIPS:
    op = opciones(import_mesh=False, import_as_skeletal=True, import_animations=True, skeleton=esq, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION)
    op.get_editor_property('anim_sequence_import_data').set_editor_property('import_bone_tracks', True)
    for clip in ('Giro_Reposo', 'Giro_Trote', 'Giro_Carrera', 'Giro_Fondo', 'Giro_Golpe', 'Giro_GolpeIzq', 'Giro_Redoble', 'Giro_Lanza',
                 'Giro_Quiebro', 'Giro_Taladro', 'Giro_Impacto', 'Giro_Herida', 'Giro_Arranca'):
        a = trae(clip + '.fbx', op)
        assert a.get_editor_property('skeleton') == esq
        guarda(a)
        u.log('GIRO_CLIP %s %.2f s' % (clip, a.get_play_length()))
u.log('GIRO_IMPORTADO_OK')
