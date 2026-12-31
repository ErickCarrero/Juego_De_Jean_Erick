"""Importa a Giro, sus varas, el tambor y sus animaciones en /Game/Personajes/Giro, sobre el esqueleto comun SK_Mannequin.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -AllowCommandletRendering -dx11 "-script=<ruta completa>/Arte/Giro/ImportarGiro.py"
Con -SoloMaterial rehace texturas y materiales y deja lo demas como esta. Con -SoloClips solo trae las animaciones; con -SoloDaga, la daga.
"""
import os, sys
import unreal as u
P = u.SystemLibrary.get_project_directory()
AQUI = os.path.join(P, 'Arte', 'Giro')
sys.path.insert(0, os.path.join(P, 'Tools'))
sys.dont_write_bytecode = True
import MaterialGiro, MaterialDaga
lib = u.EditorAssetLibrary
ORDEN = u.SystemLibrary.get_command_line()
SOLO_DAGA = '-SoloDaga' in ORDEN
MATERIAL, CLIPS = '-SoloClips' not in ORDEN and not SOLO_DAGA, '-SoloMaterial' not in ORDEN and not SOLO_DAGA
MALLAS = MATERIAL and CLIPS
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
# Con Interchange cada textura guardaria la ruta completa de esta PC, con el nombre de usuario.
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.PNG False')
DESTINO = MaterialGiro.CARPETA


def guarda(o):
    assert lib.save_loaded_asset(o, only_if_is_dirty=False), o


def trae(f, op=None, destino=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=os.path.join(AQUI, f), destination_path=destino or DESTINO, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items():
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
comun = dict(vertex_color_import_option=u.VertexColorImportOption.REPLACE, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
if MALLAS:
    op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH, import_as_skeletal=True, create_physics_asset=False, skeleton=esq)
    pon(op.get_editor_property('skeletal_mesh_import_data'), import_morph_targets=True, update_skeleton_reference_pose=False, use_t0_as_ref_pose=False, **comun)
    m = trae('SKM_Giro.fbx', op)
    assert m.get_editor_property('skeleton') == esq
    assert {str(q) for q in m.get_all_morph_target_names()} >= {'HombroAlto_l', 'HombroAlto_r', 'HombroAtras_l', 'HombroAtras_r', 'CuernoAtras', 'CuernoLado'}   # inercia de las placas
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
    for n in ('SM_GiroTambor', 'SM_GiroChispa0', 'SM_GiroChispa1', 'SM_GiroChispa2', 'SM_GiroAnillo'):
        op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_as_skeletal=False)
        pon(op.get_editor_property('static_mesh_import_data'), combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, **comun)
        s = trae(n + '.fbx', op)
        for i, l in enumerate(s.get_editor_property('static_materials')):
            s.set_material(i, MATS[str(l.get_editor_property('material_slot_name'))])
        guarda(s)
        u.log('GIRO_PIEZA %s %s' % (n, s.get_bounds().box_extent))

if MALLAS or SOLO_DAGA:
    # La daga: tres mallas con el mismo origen. Los dos Empty del FBX pasan a sockets de la hoja.
    if SOLO_DAGA:
        MATS = {k: u.load_asset(DESTINO + '/' + n) for k, n in (('Giro', 'MI_GiroAnime'), ('Linea', 'M_GiroLinea'))}
    MATS.update(MaterialDaga.crear())
    op = opciones(mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_as_skeletal=False)
    pon(op.get_editor_property('static_mesh_import_data'), combine_meshes=False, transform_vertex_to_absolute=True, auto_generate_collision=False, generate_lightmap_u_vs=False, **comun)
    for n in ('SM_Dagger_Hilt', 'SM_Dagger_Energy', 'SM_Dagger_Aura'):
        if lib.does_asset_exist(MaterialDaga.CARPETA + '/' + n):
            assert lib.delete_asset(MaterialDaga.CARPETA + '/' + n)
    trae('Daga/SM_Dagger.fbx', op, MaterialDaga.CARPETA)
    # El importador antepone el nombre del archivo al de cada malla.
    for r in lib.list_assets(MaterialDaga.CARPETA):
        r = r.split('.')[0]
        n = r.rsplit('/', 1)[1]
        u.log('GIRO_DAGA_TRAE ' + n)
        if n.count('SM_Dagger') > 1:
            assert lib.rename_asset(r, MaterialDaga.CARPETA + '/' + n[n.rindex('SM_Dagger'):])
    RANURA = {'Dagger_Hilt': 'Giro', 'Dagger_Outline': 'Linea', 'Dagger_Energy': 'Energia', 'Dagger_Aura': 'Aura'}
    for n in ('SM_Dagger_Hilt', 'SM_Dagger_Energy', 'SM_Dagger_Aura'):
        s = u.load_asset(MaterialDaga.CARPETA + '/' + n)
        assert s, n
        for i, l in enumerate(s.get_editor_property('static_materials')):
            s.set_material(i, MATS[RANURA[str(l.get_editor_property('material_slot_name'))]])
        if n == 'SM_Dagger_Energy':
            for socket, x, z in (('Socket_TrailBase', 0.0, 8.6), ('Socket_TrailTip', 0.4, 42.5)):
                k = s.find_socket(socket)
                if not k:
                    k = u.new_object(u.StaticMeshSocket, s)
                    k.set_editor_property('socket_name', socket)
                    s.add_socket(k)
                k.set_editor_property('relative_location', u.Vector(x, 0, z))
        # La hoja ondula: sin este margen desapareceria al borde de la pantalla.
        if n != 'SM_Dagger_Hilt':
            pon(s, positive_bounds_extension=u.Vector(5, 5, 5), negative_bounds_extension=u.Vector(5, 5, 5))
        guarda(s)
        b = s.get_bounding_box()
        u.log('GIRO_DAGA %s %s %s' % (n, b.min, b.max))

if CLIPS:
    op = opciones(import_mesh=False, import_as_skeletal=True, import_animations=True, skeleton=esq, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION)
    op.get_editor_property('anim_sequence_import_data').set_editor_property('import_bone_tracks', True)
    for clip in ('Giro_Reposo', 'Giro_Trote', 'Giro_Carrera', 'Giro_Fondo', 'Giro_Golpe', 'Giro_GolpeIzq', 'Giro_Redoble', 'Giro_Combo1', 'Giro_Combo2', 'Giro_Combo3', 'Giro_Combo4', 'Giro_Lanza',
                 'Giro_Quiebro', 'Giro_Taladro', 'Giro_Impacto', 'Giro_Herida', 'Giro_Arranca'):
        a = trae(clip + '.fbx', op)
        assert a.get_editor_property('skeleton') == esq
        guarda(a)
        u.log('GIRO_CLIP %s %.2f s' % (clip, a.get_play_length()))
u.log('GIRO_IMPORTADO_OK')
