"""Reimportación de ciclos de Veta-9. No tocar las poses estáticas ni los montajes."""
import unreal as u
from pathlib import Path
src=Path(__file__).resolve().parent
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def root(seq,t):
    return u.AnimationLibrary.get_bone_pose_for_time(seq,'root',t,False).translation
total=0
for f in sorted(src.glob('*/*.fbx')):
    if f.parent.name=='Aura':continue  # Malla estática con importador propio
    if '-SoloGestosRitmo' in u.SystemLibrary.get_command_line().split() and f.parent.name!='Gestos':continue
    if '-SoloFiloRitmo' in u.SystemLibrary.get_command_line().split() and f.parent.name!='Filo':continue
    if '-SoloArcherRitmo' in u.SystemLibrary.get_command_line().split() and f.parent.name!='Archer':continue
    n=f.stem
    if '-SoloReposos' in u.SystemLibrary.get_command_line().split() and n not in ('Filo_Idle','Siro_Reposo','Gesto_Saludo'):continue
    if '-SoloCarreraKatana' in u.SystemLibrary.get_command_line().split() and n!='Filo_CarreraKatana':continue
    if '-KitArcher' in u.SystemLibrary.get_command_line().split() and n not in ('Siro_Tensar','Siro_Soltar','Siro_Cenit','Siro_Repliegue','Siro_Cielo','AN_Humo'):continue
    if '-SoloAgarre' in u.SystemLibrary.get_command_line().split() and n not in ('Filo_Corte1','Filo_Corte2','Filo_Corte3','Filo_CorteFuerte','Filo_CirculoFinal','Filo_Paso'):continue
    if n in ('Filo_BrazoKatana','Filo_Vaina'):continue
    folder={'Filo':'Personajes/Filo/Anims','Archer':'Personajes/Siro','Gestos':'Personajes/Siro','Humo':'Personajes/Humo','Fauna':'Fauna'}[f.parent.name]
    target='/Game/'+folder
    path=target+'/'+n
    old=u.load_asset(path) if lib.does_asset_exist(path) else None
    if not old:assert n in ('Filo_CarreraKatana','Siro_Daga','Siro_Soltar','Siro_Cenit','Siro_Cielo','Siro_Repliegue','Siro_Reposo'),path
    sk=old.get_editor_property('skeleton') if old else u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
    props={}
    if old:
        L=old.get_play_length()
        if folder!='Fauna':
            delta=root(old,L)-root(old,0.)
        props={k:old.get_editor_property(k) for k in ('enable_root_motion','force_root_lock','root_motion_root_lock','rate_scale')}
    op=u.FbxImportUI()
    for k,v in dict(import_mesh=False,import_as_skeletal=True,import_animations=True,import_materials=False,import_textures=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH,skeleton=sk).items():op.set_editor_property(k,v)
    ad=op.get_editor_property('anim_sequence_import_data')
    ad.set_editor_property('animation_length',u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    for k,v in dict(remove_redundant_keys=False,import_custom_attribute=False,use_default_sample_rate=False,custom_sample_rate=60).items():ad.set_editor_property(k,v)
    task=u.AssetImportTask()
    task.filename=str(f);task.destination_path=target;task.destination_name=n
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False;task.options=op
    tools.import_asset_tasks([task])
    assert task.imported_object_paths,n
    seq=u.load_asset(path)
    assert isinstance(seq,u.AnimSequence) and seq.get_editor_property('skeleton')==sk,n
    for k,v in props.items():seq.set_editor_property(k,v)
    length=seq.get_play_length()
    if old:
        if abs(length-L)>.001 and n!='Filo_Idle':  # El reposo pasa de 2 a 6 s
            u.log_warning(f'RITMO_OMITIR {n} tiempo {L} {length}')
            continue
        if folder!='Fauna':
            diff=root(seq,length)-root(seq,0.)-delta
            if max(abs(diff.x),abs(diff.y),abs(diff.z))>.5:
                u.log_warning(f'RITMO_OMITIR {n} raiz {diff}')
                continue
    assert lib.save_loaded_asset(seq,only_if_is_dirty=False),n
    total+=1
    u.log(f'RITMO_CLIP {n} {length:.4f}')
u.log(f'RITMO_IMPORT_OK {total}')
