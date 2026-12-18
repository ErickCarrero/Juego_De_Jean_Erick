from pathlib import Path
folder=Path(__file__).resolve().parent
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = str(folder)
DESTINO = "/Game/Personajes/Eclipse"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MALLAS = ["SKM_EclipseViento"]
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
material = unreal.load_asset("/Game/Personajes/Eclipse/M_Eclipse")
fisica = unreal.load_asset("/Game/Characters/Mannequins/Rigs/PA_Mannequin")

def opciones():
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("import_animations", False)
    o.set_editor_property("create_physics_asset", False)
    o.set_editor_property("skeleton", unreal.load_asset(ESQUELETO))
    sk = o.get_editor_property("skeletal_mesh_import_data")
    sk.set_editor_property("import_morph_targets", True)
    sk.set_editor_property("update_skeleton_reference_pose", False)
    sk.set_editor_property("use_t0_as_ref_pose", False)
    return o

for nombre in MALLAS:
    fbx = os.path.join(CARPETA, nombre + ".fbx")
    if not os.path.exists(fbx):
        unreal.log_error(f"EQUIPO_ERROR falta {fbx} (corre Arte/Eclipse/Eclipse.py en Blender)")
        continue
    ruta = f"{DESTINO}/{nombre}"

    t = unreal.AssetImportTask()
    t.set_editor_property("filename", fbx)
    t.set_editor_property("destination_path", DESTINO)
    t.set_editor_property("destination_name", nombre)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", opciones())
    herramientas.import_asset_tasks([t])
    malla = unreal.load_asset(ruta)
    if not malla:
        unreal.log_error(f"EQUIPO_ERROR no se importo {nombre}")
        continue
    # Ranuras nuevas con M_Eclipse (cambiar las que devuelve get_editor_property no se guarda; ver ImportarFilo.py).
    malla.modify()
    malla.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=material, material_slot_name=r.get_editor_property("material_slot_name"))
                                            for r in malla.get_editor_property("materials")])
    if nombre == "SKM_EclipseViento" and fisica:
        malla.set_editor_property("physics_asset", fisica)
    EAL.save_loaded_asset(malla, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"EQUIPO_IMPORT {nombre} origen={b.origin} medio={b.box_extent}")
unreal.log("EQUIPO_IMPORT_FIN")


assert malla and len(malla.get_editor_property('materials'))==1
u=unreal
lib=EAL
op=u.FbxImportUI()
for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
op.static_mesh_import_data.set_editor_property('auto_generate_collision',False)
op.static_mesh_import_data.set_editor_property('generate_lightmap_u_vs',False)
files=[folder/'SM_Orla.fbx']+sorted((folder/'Sonidos').glob('Eclipse_*.wav'))
assert len(files)==37
for f in files:
 task=u.AssetImportTask();task.filename=str(f);task.automated=True;task.save=False;task.replace_existing=True
 task.destination_path=DESTINO if f.suffix=='.fbx' else '/Game/Audio/Pulido'
 if f.suffix=='.fbx':task.options=op
 herramientas.import_asset_tasks([task])
 assert task.imported_object_paths,f
 obj=u.load_asset(task.imported_object_paths[0])
 if f.suffix=='.wav':obj.set_editor_property('sound_class_object',u.load_asset('/Game/Audio/Pulido/SC_Efectos'))
 else:obj.set_material(0,u.load_asset('/Game/Personajes/Siro/M_FlechaUmbral'))
 assert lib.save_loaded_asset(obj,False)
tools=u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def root(seq,t):
    return u.AnimationLibrary.get_bone_pose_for_time(seq,'root',t,False).translation
src=folder.parent.parent/'Ritmo'
total=0
for f in sorted(src.glob('*/*.fbx')):
    if '-SoloGestosRitmo' in u.SystemLibrary.get_command_line().split() and f.parent.name!='Gestos':continue
    if '-SoloArcherRitmo' in u.SystemLibrary.get_command_line().split() and f.parent.name!='Archer':continue
    n=f.stem
    if n!='AN_Humo':continue
    if '-KitArcher' in u.SystemLibrary.get_command_line().split() and n not in ('Siro_Tensar','Siro_Soltar','Siro_Cenit','Siro_Repliegue','Siro_Cielo','AN_Humo'):continue
    if '-SoloAgarre' in u.SystemLibrary.get_command_line().split() and n not in ('Filo_Corte1','Filo_Corte2','Filo_Corte3','Filo_CorteFuerte','Filo_CirculoFinal','Filo_Paso'):continue
    if n in ('Filo_BrazoKatana','Filo_Vaina'):continue
    folder={'Filo':'Personajes/Filo/Anims','Archer':'Personajes/Siro','Gestos':'Personajes/Siro','Humo':'Personajes/Humo','Fauna':'Fauna'}[f.parent.name]
    target='/Game/'+folder
    path=target+'/'+n
    old=u.load_asset(path) if lib.does_asset_exist(path) else None
    if not old:assert n in ('Siro_Daga','Siro_Soltar','Siro_Cenit','Siro_Cielo','Siro_Repliegue'),path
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
        if abs(length-L)>.001:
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


assert total==1
u.log("TORMENTA_OK")
