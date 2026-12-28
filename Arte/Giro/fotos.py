"""Fotos de Giro dentro de Unreal, sin compilar ni jugar: reposo, espalda, trote, carrera y A fondo en dorado.

UnrealEditor.exe JeanErick.uproject -dx11 -unattended -nosplash "-ExecutePythonScript=<ruta completa>/Arte/Giro/fotos.py"
Usa un nivel vacio que no se guarda. Deja giro_*.png en Saved/Vistas, escribe GIRO_FOTOS_OK y cierra el editor.
"""
import os
import unreal as u
C = '/Game/Personajes/Giro/'
SALIDA = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), 'Vistas')
os.makedirs(SALIDA, exist_ok=True)
V, R = u.Vector, u.Rotator
# Sitio de cada vara sobre la pose de referencia: ejes X, Y, Z y puno. Es VARA de giro.py con la Y cambiada de signo.
VARAS = {'hand_r': ((-.6836, .1360, .7171), (.5907, -.4740, .6530), (.4287, .8700, .2437), (-50.78, 21.03, 95.34)),
         'hand_l': ((.6836, .1360, .7171), (.5907, .4740, -.6530), (-.4287, .8700, .2437), (50.78, 21.03, 95.34))}
# nombre, clip, segundo, giro de la camara, Vuelo, Carga, Dorado
TOMAS = (('reposo', 'Giro_Reposo', .5, 20, 0, 1, 0), ('espalda', 'Giro_Reposo', .5, 200, 0, 3, 0), ('lado', 'Giro_Reposo', .5, 90, 0, 6, 0),
         ('trote', 'Giro_Trote', .13, 60, .55, 3, 0), ('carrera', 'Giro_Carrera', .12, 60, 1, 5, 0), ('fondo', 'Giro_Fondo', .08, 60, 1, 6, 1), ('fondo_lado', 'Giro_Fondo', .08, 90, 1, 6, 1))

u.EditorLevelLibrary.new_level('/Temp/FotosGiro')
pon = u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class
cuerpo, vara = u.load_asset(C + 'SKM_Giro'), u.load_asset(C + 'SM_GiroVara')
sol = pon(u.DirectionalLight, V(0, 0, 500), R(0, -50, 30))
camaras = []


def viva(comp, i, carga, dorado):
    m = comp.create_dynamic_material_instance(i, comp.get_material(i))
    m.set_scalar_parameter_value('Carga', carga)
    m.set_scalar_parameter_value('Dorado', dorado)


for k, (nombre, clip, t, ang, vuelo, carga, dorado) in enumerate(TOMAS):
    o = V(k * 3000, 0, 0)
    for forma, sitio, esc in (('Cube', V(0, 0, -5), V(14, 14, .1)),):
        s = pon(u.StaticMeshActor, o + sitio)
        s.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/' + forma))
        s.set_actor_scale3d(esc)
    a = pon(u.SkeletalMeshActor, o)
    c = a.skeletal_mesh_component
    c.set_skeletal_mesh_asset(cuerpo)
    # Antes de animar: el hueso esta en la pose de referencia.
    for h, (x, y, z, p) in VARAS.items():
        base = c.get_socket_transform(h, u.RelativeTransformSpace.RTS_COMPONENT)
        sitio = u.Matrix(u.Plane(*x, 0), u.Plane(*y, 0), u.Plane(*z, 0), u.Plane(*p, 1)).transform()
        v = pon(u.StaticMeshActor, o)
        v.set_mobility(u.ComponentMobility.MOVABLE)
        v.static_mesh_component.set_static_mesh(vara)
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
    d = u.MathLibrary.rotate_angle_axis(V(0, 520, 60), ang, V(0, 0, 1))
    cam = pon(u.SceneCapture2D, mira + d, u.MathLibrary.find_look_at_rotation(mira + d, mira))
    cc = cam.capture_component2d
    rt = u.RenderingLibrary.create_render_target2d(cam, 1000, 1000, u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    for n, w in dict(texture_target=rt, fov_angle=30., capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR, capture_every_frame=True, always_persist_rendering_state=True).items():
        cc.set_editor_property(n, w)
    camaras.append((nombre, cam, rt))

cuenta = [0]


def paso(dt):
    cuenta[0] += 1
    if cuenta[0] == 200:                                       # sombreadores y texturas ya listos
        for nombre, cam, rt in camaras:
            cam.capture_component2d.capture_scene()
            u.RenderingLibrary.export_render_target(cam, rt, SALIDA, 'giro_%s.png' % nombre)
        u.log('GIRO_FOTOS_OK')
    if cuenta[0] == 210:
        u.unregister_slate_post_tick_callback(asa)
        u.SystemLibrary.quit_editor()


asa = u.register_slate_post_tick_callback(paso)
