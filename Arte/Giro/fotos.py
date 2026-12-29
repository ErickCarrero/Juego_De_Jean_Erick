"""Fotos de Giro dentro de Unreal, sin compilar ni jugar: reposo, espalda, trote, carrera y A fondo en dorado.

UnrealEditor.exe JeanErick.uproject -dx11 -unattended -nosplash "-ExecutePythonScript=<ruta completa>/Arte/Giro/fotos.py"
Usa el mapa del juego con su luz, muy por encima del decorado, y no lo guarda. Deja giro_*.png en Saved/Vistas, escribe GIRO_FOTOS_OK y cierra el editor.
"""
import os
import unreal as u
C = '/Game/Personajes/Giro/'
SALIDA = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), 'Vistas')
os.makedirs(SALIDA, exist_ok=True)
V, R = u.Vector, u.Rotator
# Sitio de cada daga sobre la pose de referencia: ejes X, Y, Z y puno. Es VARA de giro.py con la Y cambiada de signo.
VARAS = {'hand_r': ((-.6836, .1360, .7171), (.5907, -.4740, .6530), (.4287, .8700, .2437), (-50.78, 21.03, 119.23)),
         'hand_l': ((.6836, .1360, .7171), (.5907, .4740, -.6530), (-.4287, .8700, .2437), (50.78, 21.03, 119.23))}
# nombre, clip, segundo, giro de la camara, Vuelo, Carga, Dorado
TOMAS = (('reposo', 'Giro_Reposo', .5, 20, 0, 1, 0), ('espalda', 'Giro_Reposo', .5, 200, 0, 3, 0), ('lado', 'Giro_Reposo', .5, 90, 0, 6, 0),
         ('trote', 'Giro_Trote', .13, 60, .55, 3, 0), ('carrera', 'Giro_Carrera', .12, 60, 1, 5, 0), ('fondo', 'Giro_Fondo', .08, 60, 1, 6, 1), ('fondo_lado', 'Giro_Fondo', .08, 90, 1, 6, 1))

pon = u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class
cuerpo = u.load_asset(C + 'SKM_Giro')
DAGA = [u.load_asset(C + 'Daga/SM_Dagger_' + n) for n in ('Hilt', 'Energy', 'Aura')]
ALTURA = 30000
camaras = []


def viva(comp, i, carga, dorado):
    m = comp.create_dynamic_material_instance(i, comp.get_material(i))
    m.set_scalar_parameter_value('Carga', carga)
    m.set_scalar_parameter_value('Dorado', dorado)
    if dorado:                                                 # la hoja y el aura usan color, no Dorado
        m.set_vector_parameter_value('EnergyColor', u.LinearColor(1., .78, 0., 1.))
        m.set_scalar_parameter_value('EmissiveIntensity', 20.)


for k, (nombre, clip, t, ang, vuelo, carga, dorado) in enumerate(TOMAS):
    o = V(k * 6000, 0, ALTURA)
    d = u.MathLibrary.rotate_angle_axis(V(0, 520, 60), ang, V(0, 0, 1))
    # Suelo y fondo azul oscuro, como en la lamina.
    for sitio, esc in ((V(0, 0, -5), V(30, 30, .1)), (V(-d.x * 1.8, -d.y * 1.8, 0), V(40, .1, 40))):
        s = pon(u.StaticMeshActor, o + sitio, R(0, 0, ang))
        s.set_mobility(u.ComponentMobility.MOVABLE)
        s.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
        s.set_actor_scale3d(esc)
        s.static_mesh_component.create_dynamic_material_instance(0, u.load_asset('/Engine/BasicShapes/BasicShapeMaterial')).set_vector_parameter_value('Color', u.LinearColor(.030, .040, .100, 1))
    a = pon(u.SkeletalMeshActor, o)
    c = a.skeletal_mesh_component
    c.set_skeletal_mesh_asset(cuerpo)
    # Antes de animar: el hueso esta en la pose de referencia.
    for h, (x, y, z, p) in VARAS.items():
        base = c.get_socket_transform(h, u.RelativeTransformSpace.RTS_COMPONENT)
        sitio = u.Matrix(u.Plane(*x, 0), u.Plane(*y, 0), u.Plane(*z, 0), u.Plane(*p, 1)).transform()
        for pieza in DAGA:
            v = pon(u.StaticMeshActor, o)
            v.set_mobility(u.ComponentMobility.MOVABLE)
            v.static_mesh_component.set_static_mesh(pieza)
            v.attach_to_component(c, h, u.AttachmentRule.SNAP_TO_TARGET, u.AttachmentRule.SNAP_TO_TARGET, u.AttachmentRule.SNAP_TO_TARGET, False)
            v.set_actor_relative_transform(sitio.make_relative(base), False, False)
            for i in range(v.static_mesh_component.get_num_materials()):
                viva(v.static_mesh_component, i, carga, dorado)
    for i in range(c.get_num_materials()):
        viva(c, i, carga, dorado)
    c.set_update_animation_in_editor(True)
    c.override_animation_data(u.load_asset(C + clip), False, False, t, 0.)
    c.set_morph_target('Vuelo', vuelo)
    # El modelo mira a +Y.
    mira = o + V(0, 0, 108)
    cam = pon(u.CameraActor, mira + d, u.MathLibrary.find_look_at_rotation(mira + d, mira))
    cam.camera_component.set_editor_property('field_of_view', 30.)
    cam.camera_component.set_editor_property('constrain_aspect_ratio', False)
    camaras.append((nombre, cam))

cuenta, ESPERA = [0], 150


def paso(dt):
    # La vista del editor da la misma exposicion que el juego; SceneCapture2D aclara los materiales de los personajes.
    n, f = divmod(cuenta[0], ESPERA)
    cuenta[0] += 1
    if n == len(camaras):
        if f == 30:
            u.log('GIRO_FOTOS_OK')
            u.unregister_slate_post_tick_callback(asa)
            u.SystemLibrary.quit_editor()
        return
    nombre, cam = camaras[n]
    if f == 0:
        u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation())
    if f == ESPERA - 30:                                       # exposicion y texturas ya asentadas
        u.AutomationLibrary.take_high_res_screenshot(1000, 1000, os.path.join(SALIDA, 'giro_%s.png' % nombre), cam)


for orden in ('r.Streaming.FullyLoadUsedTextures 1', 'r.EyeAdaptation.EditorOnly 0', 'ShowFlag.Grid 0'):
    u.SystemLibrary.execute_console_command(None, orden)
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_set_game_view(True)
# Sin esto el editor se cierra al terminar el script, antes de las fotos.
u.EditorPythonScripting.set_keep_python_script_alive(True)
asa = u.register_slate_post_tick_callback(paso)
