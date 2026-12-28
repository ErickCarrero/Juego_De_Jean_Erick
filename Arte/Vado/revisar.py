"""Fotos de Vado con las animaciones del juego, sin abrir Unreal.

    python Arte/Vado/revisar.py salida.png [clip.fbx:cuadro ...] [--giro grados]

Sin clips saca frente, lado y espalda en la pose de reposo. Cada clip toma el esqueleto del FBX en ese cuadro (0 a 1).
"""
import math, os, sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI))
sys.dont_write_bytecode = True
import postura
args = sys.argv[1:]
giro = 30.
if '--giro' in args:
    i = args.index('--giro')
    giro = float(args[i + 1])
    del args[i:i + 2]
salida, clips = args[0], args[1:]
PX = int(os.environ.get("PX", 960 if len(clips) in (1, 2) else 480))
bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Vado.blend'))
sc = bpy.context.scene
A = bpy.data.objects['Armature']
A.hide_set(False)
propias = [bpy.data.objects[n] for n in ('SKM_Vado', 'SM_VadoAro', 'SM_VadoAguja')]


def copia(suelto=False):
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
        if suelto and o.name == 'SM_VadoAro':                                  # en su reposo el Aro se apoya en el suelo
            c.constraints.clear()
            c.parent, c.matrix_parent_inverse = a, Matrix.Identity(4)
            c.matrix_basis = postura.ARO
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
    a = copia(bool(f) and 'Vado_Reposo' in f)
    if f:
        posa(a, f, t)
    a.location = (i * 185, 0, 0)
    a.rotation_mode = 'XYZ'
    a.rotation_euler = (0, 0, math.radians(g))
for o in [A] + propias:
    o.hide_render = True
n = len(vistas)
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type, cam.data.ortho_scale, cam.data.clip_end = 'ORTHO', max(185 * n, 260), 5000
cam.location = ((n - 1) * 92.5, -900, 135)
cam.rotation_euler = (V(((n - 1) * 92.5, 0, 112)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
sc.world = sc.world or bpy.data.worlds.new('w')
sc.world.use_nodes = True
sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.03, .07, .10, 1)
sc.render.engine = 'CYCLES'
sc.cycles.samples, sc.cycles.use_denoising, sc.cycles.max_bounces, sc.cycles.transparent_max_bounces = 12, True, 1, 64
sc.render.resolution_x, sc.render.resolution_y = PX * n, round(PX * n * 255 / max(185 * n, 260))
sc.render.filepath = str(Path(salida).resolve())
bpy.ops.render.render(write_still=True)
