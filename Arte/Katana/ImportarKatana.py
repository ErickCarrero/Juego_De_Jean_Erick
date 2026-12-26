"""Importa los clips de Arte/Katana y arma montajes, mezclas y grafo de Filo.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script="<ruta completa>/Arte/Katana/ImportarKatana.py" -SoloBusquedaFilo
Con -SoloClipsKatana solo se reimportan las animaciones.
"""
import unreal as u
from pathlib import Path

src = Path(__file__).resolve().parent
orden = u.SystemLibrary.get_command_line().split()
lib = u.EditorAssetLibrary
al = u.AnimationLibrary
destino = '/Game/Personajes/Filo/Anims'
esqueleto = u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
# Avance total esperado en cm, segun las tablas.
AVANCE = dict(Ataque1=75, Ataque2=95, Ataque3=145, DashFrente=250, DashAtras=250, DashIzq=250, DashDer=250,
              HeridaFrente=40, HeridaAtras=40, HeridaIzq=40, HeridaDer=40)
total = 0
for f in sorted(src.glob('Filo_*.fbx')):
    n = f.stem
    op = u.FbxImportUI()
    for k, v in dict(import_mesh=False, import_as_skeletal=True, import_animations=True, import_materials=False, import_textures=False,
                     automated_import_should_detect_type=False, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,
                     original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH, skeleton=esqueleto).items():
        op.set_editor_property(k, v)
    ad = op.get_editor_property('anim_sequence_import_data')
    ad.set_editor_property('animation_length', u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    for k, v in dict(remove_redundant_keys=False, import_custom_attribute=False, use_default_sample_rate=False, custom_sample_rate=60).items():
        ad.set_editor_property(k, v)
    t = u.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=destino, destination_name=n, automated=True, replace_existing=True, save=False, options=op).items():
        t.set_editor_property(k, v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    seq = u.load_asset(f'{destino}/{n}')
    assert isinstance(seq, u.AnimSequence), n
    clave = n.split('_')[1]
    raiz = clave in AVANCE
    seq.set_editor_property('enable_root_motion', raiz)
    seq.set_editor_property('force_root_lock', raiz)
    seq.set_editor_property('root_motion_root_lock', u.RootMotionRootLock.ANIM_FIRST_FRAME)
    L = seq.get_play_length()
    a, b = (al.get_bone_pose_for_time(seq, 'root', x, False).translation for x in (0., L))
    d = ((a.x - b.x) ** 2 + (a.y - b.y) ** 2) ** .5
    assert abs(d - AVANCE.get(clave, 0)) < .6, (n, d)
    if clave == 'SprintKatana':
        # Contacto derecho en el cuadro 1 e izquierdo en el 8, como el resto de las zancadas.
        if not al.is_valid_anim_notify_track_name(seq, 'Pasos'):
            al.add_animation_notify_track(seq, 'Pasos', u.LinearColor(.3, .8, 1, 1))
        al.remove_animation_sync_markers_by_track(seq, 'Pasos')
        for lado, cuadro in (('R', 0), ('L', 7)):
            al.add_animation_sync_marker(seq, lado, cuadro / 30, 'Pasos')
    assert lib.save_loaded_asset(seq, only_if_is_dirty=False), n
    total += 1
    u.log(f'KATANA_CLIP {n} cuadros={L * 30 + 1:.1f} avance={d:.1f}')
if '-SoloClipsKatana' not in orden:
    assert '-SoloBusquedaFilo' in orden, 'falta -SoloBusquedaFilo'
    informe = u.ConstructorAnimFilo.construir_animacion_filo()
    for l in informe.splitlines():
        if any(k in l for k in ('ERROR', 'FIN', 'AM_Katana', 'AM_Filo', 'BS_Filo', 'compil')): u.log('KATANA_INFORME ' + l)
    assert 'FIN errores=0' in informe, informe
    for ruta in ('Montajes/AM_Katana_Combo', 'Montajes/AM_Filo_Dash', 'Montajes/AM_Filo_Herida', 'Animacion/BS_Filo_SprintKatana', 'Animacion/ABP_Filo'):
        assert lib.save_asset('/Game/Personajes/Filo/' + ruta, only_if_is_dirty=False), ruta
    # La katana en uso sale del Data Asset.
    arma = lib.load_asset('/Game/Datos/Armas/DA_Katana_Filo')
    u.KitFilo.llenar_katana(arma)
    assert lib.save_loaded_asset(arma, False)
    u.log('KATANA_ARMA ' + ' '.join('%s dur=%.3f raiz=%s' % (p.get_editor_property('seccion'), p.get_editor_property('duracion'), p.get_editor_property('avance_raiz')) for p in arma.get_editor_property('combo_ligero')))
u.log(f'KATANA_IMPORT_OK {total}')
