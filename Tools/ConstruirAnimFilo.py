# Rehace el sistema de animacion de Filo: crea, o rehace encima si ya existen, el Animation Blueprint (ABP_Filo), los Blend
# Spaces, los montajes de combate y los controles (IA_Filo_* e IMC_Filo), y guarda todo. El trabajo lo hace
# UConstructorAnimFilo (Source/JeanErickHerramientas), que arma los grafos en C++.
# Antes pone las marcas de pisada (L y R, como las del maniqui) en las animaciones de Filo que se mezclan con el trote,
# para que las piernas vayan al mismo paso al pasar de una a otra.
# Con el editor cerrado:
#   UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script="<ruta>/Tools/ConstruirAnimFilo.py"
import unreal

EAL = unreal.EditorAssetLibrary
AL = unreal.AnimationLibrary
APE = unreal.AnimPoseExtensions
PISTA = "Pasos"
# animacion: si es un ciclo (se repite)
CON_MARCAS = {"Filo_Correr": True, "Filo_SprintNinja": True, "Filo_ArrancarCorrer": False, "Filo_ArrancarCaminar": False}


def pisadas(anim, malla, bucle):
    """Momentos en que la bola de cada pie llega al piso (baja de 3 cm sobre el piso despues de haber subido de 8)."""
    largo = anim.get_play_length()
    n = max(24, int(largo * 120))
    op = unreal.AnimPoseEvaluationOptions()
    op.set_editor_property("optional_skeletal_mesh", malla)
    alturas = {"L": [], "R": []}
    for i in range(n):
        pose = APE.get_anim_pose_at_time(anim, largo * i / n, op)
        for lado, hueso in (("L", "ball_l"), ("R", "ball_r")):
            alturas[lado].append(APE.get_bone_pose(pose, hueso, unreal.AnimPoseSpaces.WORLD).translation.z)
    toques = []
    for lado, z in alturas.items():
        piso = sorted(z)[len(z) // 5]  # el piso es donde el pie pasa mas tiempo abajo (no el punto mas bajo)
        arriba = bucle and z[-1] > piso + 8
        for i, v in enumerate(z):
            if v > piso + 8:
                arriba = True
            elif v < piso + 3 and arriba:
                arriba = False
                toques.append((largo * i / n, lado))
    return sorted(toques)


malla = unreal.load_asset("/Game/Personajes/Filo/SKM_Filo")
for nombre, bucle in CON_MARCAS.items():
    anim = unreal.load_asset(f"/Game/Personajes/Filo/Anims/{nombre}")
    if not isinstance(anim, unreal.AnimSequence):
        unreal.log_error(f"ANIMFILO ERROR falta {nombre} para las marcas de pisada")
        continue
    if not AL.is_valid_anim_notify_track_name(anim, PISTA):
        AL.add_animation_notify_track(anim, PISTA, unreal.LinearColor(0.3, 0.8, 1.0, 1.0))
    AL.remove_animation_sync_markers_by_track(anim, PISTA)
    toques = pisadas(anim, malla, bucle)
    for t, lado in toques:
        AL.add_animation_sync_marker(anim, lado, t, PISTA)
    unreal.log("ANIMFILO marcas de pisada " + nombre + ": " + ", ".join(f"{lado} {t:.2f}s" for t, lado in toques))

informe = unreal.ConstructorAnimFilo.construir_animacion_filo()

EAL.save_directory("/Game/Personajes/Filo/Anims", only_if_is_dirty=True, recursive=True)
for carpeta in ["/Game/Personajes/Filo/Animacion", "/Game/Personajes/Filo/Montajes", "/Game/Input/Filo"]:
    EAL.save_directory(carpeta, only_if_is_dirty=False, recursive=True)
EAL.save_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin", only_if_is_dirty=True)
unreal.log("ANIMFILO_FIN")
