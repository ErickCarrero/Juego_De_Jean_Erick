"""Fotos de Giro con las animaciones del juego, sin abrir Unreal.

    python Arte/Giro/revisar.py salida.png [clip.fbx:cuadro ...] [--giro grados]

Sin clips saca frente, lado y espalda en la pose de reposo. Cada clip toma el esqueleto del FBX en ese cuadro (0 a 1).
"""
import math, os, sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI))
sys.dont_write_bytecode = True
args = sys.argv[1:]
giro = 30.
if '--giro' in args:
    i = args.index('--giro')
    giro = float(args[i + 1])
    del args[i:i + 2]
salida, clips = args[0], args[1:]
PX = int(os.environ.get("PX", 960 if len(clips) in (1, 2) else 480))
bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Giro.blend'))
sc = bpy.context.scene
A = bpy.data.objects['Armature']
A.hide_set(False)
propias = [bpy.data.objects[n] for n in ('SKM_Giro', 'SM_GiroVara', 'SM_GiroVara_izq')]


def tambores(a, atras=0., vuelta=.35, radio=78):
    """Los seis flotando, con las mismas cuentas que GiroJE::Flota (en Unreal la Y va al reves). Encendidos: el numero del parche ya manda."""
    for i in range(6):
        g = vuelta + i * math.pi / 3
        x, y = math.cos(g), math.sin(g)
        o = bpy.data.objects['SM_GiroTambor'].copy()
        sc.collection.objects.link(o)
        o.hide_render = False
        o.hide_set(False)
        o.parent = a
        z = V((x, -y, 0))
        lado = V((0, 0, 1)).cross(z)
        o.matrix_local = Matrix.Translation((radio * x, -radio * y + atras, 116 - 26 * y)) @ Matrix((lado, V((0, 0, 1)), z)).transposed().to_4x4()


def copia():
    a = A.copy()
    sc.collection.objects.link(a)
    for o in propias:
        c = o.copy()
        sc.collection.objects.link(c)
        if c.parent:
            c.parent = a
        for m in c.modifiers:
            if m.type == 'ARMATURE':
                m.object = a
        for q in list(c.constraints):
            q.target = a
    return a


def posa(a, f, t):
    antes = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=f)
    nuevos = set(bpy.data.objects) - antes
    b = next(o for o in nuevos if o.type == 'ARMATURE')
    x, y = b.animation_data.action.frame_range
    sc.frame_set(round(x + (y - x) * t))
    bpy.context.view_layer.update()
    mats = {p.name: p.matrix.copy() for p in b.pose.bones}
    for p in a.pose.bones:                                                     # de padre a hijo
        if p.name in mats:
            p.matrix = mats[p.name]
            bpy.context.view_layer.update()
    for o in nuevos:
        bpy.data.objects.remove(o)


vistas = [(None, 0, g) for g in (0, -90, 180)] if not clips else [(c.rsplit(':', 1)[0], float(c.rsplit(':', 1)[1]), giro) for c in clips]
for i, (f, t, g) in enumerate(vistas):
    a = copia()
    if f:
        posa(a, f, t)
    a.location = (i * 185, 0, 0)
    tambores(a, 30 if f and any(k in f for k in ('Correr', 'Sprint', 'Carrera', 'Fondo')) else 0)
    if f and any(k in f for k in ('Correr', 'Sprint', 'Trote', 'Carrera', 'Fondo')):   # en el juego la tela y la nube se van atras con la velocidad
        for o in a.children:
            if o.type == 'MESH' and o.data.shape_keys:
                o.data = o.data.copy()
                o.data.shape_keys.key_blocks['Vuelo'].value = .6 if 'Trote' in f else 1.
    a.rotation_mode = 'XYZ'
    a.rotation_euler = (0, 0, math.radians(g))
for o in [A] + propias:
    o.hide_render = True
n = len(vistas)
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type, cam.data.ortho_scale, cam.data.clip_end = 'ORTHO', max(185 * n, 270), 5000
cam.location = ((n - 1) * 92.5, -900, 145)
cam.rotation_euler = (V(((n - 1) * 92.5, 0, 118)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
sc.world = sc.world or bpy.data.worlds.new('w')
sc.world.use_nodes = True
sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.035, .045, .11, 1)
sc.render.engine = 'CYCLES'
sc.cycles.samples, sc.cycles.use_denoising, sc.cycles.max_bounces, sc.cycles.transparent_max_bounces = 12, True, 1, 64
sc.render.resolution_x, sc.render.resolution_y = PX * n, round(PX * n * 270 / max(185 * n, 270))
sc.render.filepath = str(Path(salida).resolve())
bpy.ops.render.render(write_still=True)
