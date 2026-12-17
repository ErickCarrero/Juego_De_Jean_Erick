# Importa (o reimporta en su lugar, sin borrar) las animaciones de Filo de Arte/Filo/Anims sobre el esqueleto
# del maniqui. Las que llevan avance en el hueso root (arrancar, frenar, ataque fuerte, esquivar) quedan con
# root motion: en los montajes mueve al personaje y en la maquina de estados la raiz se queda fija.
# UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script="Tools/ImportarAnimsFilo.py [Nombre ...]"
import os
import sys
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = os.path.join(PROYECTO, "Arte", "Filo", "Anims")
DESTINO = "/Game/Personajes/Filo/Anims"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
CON_RAIZ = {"Filo_ArrancarCorrer", "Filo_ArrancarCaminar", "Filo_FrenarCorrer", "Filo_CorteFuerte", "Filo_Esquivar"}
COMPRESION = [
    ("bone_compression_settings", "/Engine/Animation/DefaultAnimBoneCompressionSettings"),
    ("curve_compression_settings", "/Engine/Animation/DefaultAnimCurveCompressionSettings"),
    ("variable_frame_stripping_settings", "/Engine/Animation/DefaultVariableFrameStrippingSettings"),
]

pedidas = [a for a in sys.argv[1:] if not a.startswith("-")]
if '-SoloCortesFilo' in unreal.SystemLibrary.get_command_line().split():
    pedidas = ['Filo_Corte1','Filo_Corte2','Filo_Corte3','Filo_CorteFuerte','Filo_EnArmas','Filo_Vaina']
nombres = pedidas or sorted(f[:-4] for f in os.listdir(CARPETA) if f.startswith("Filo_") and f.endswith(".fbx"))

unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
esqueleto = unreal.load_asset(ESQUELETO)

for nombre in nombres:
    op = unreal.FbxImportUI()
    op.set_editor_property("import_mesh", False)
    op.set_editor_property("import_as_skeletal", True)
    op.set_editor_property("import_animations", True)
    op.set_editor_property("import_materials", False)
    op.set_editor_property("import_textures", False)
    op.set_editor_property("automated_import_should_detect_type", False)
    op.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    op.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    op.set_editor_property("skeleton", esqueleto)
    ad = op.get_editor_property("anim_sequence_import_data")
    ad.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    ad.set_editor_property("remove_redundant_keys", False)
    ad.set_editor_property("import_custom_attribute", False)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(CARPETA, nombre + ".fbx"))
    t.set_editor_property("destination_path", DESTINO)
    t.set_editor_property("destination_name", nombre)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", op)
    herramientas.import_asset_tasks([t])
    seq = unreal.load_asset(f"{DESTINO}/{nombre}")
    if not isinstance(seq, unreal.AnimSequence):
        unreal.log_error(f"FILO_ANIM_ERROR {nombre}")
        continue
    seq.set_editor_property("enable_root_motion", nombre in CON_RAIZ)
    # Fuera de los montajes la raiz se queda en la capsula (el avance lo pone el movimiento del personaje).
    seq.set_editor_property("force_root_lock", nombre in CON_RAIZ)
    for prop, ruta in COMPRESION:
        if seq.get_editor_property(prop) is None:
            seq.set_editor_property(prop, unreal.load_asset(ruta))
    EAL.save_loaded_asset(seq, only_if_is_dirty=False)
    L = seq.get_play_length()
    r0 = unreal.AnimationLibrary.get_bone_pose_for_time(seq, "root", 0.0, False).translation
    r1 = unreal.AnimationLibrary.get_bone_pose_for_time(seq, "root", L, False).translation
    unreal.log(f"FILO_ANIM {nombre} {L:.2f}s raiz={nombre in CON_RAIZ} avance=({r1.x - r0.x:.0f},{r1.y - r0.y:.0f},{r1.z - r0.z:.0f})")
unreal.log("FILO_ANIMS_FIN")
