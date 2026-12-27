"""blender -b --factory-startup --python-exit-code 1 -P Arte/Visitantes/construir_v.py -- [Nombre ...] [--foto=carpeta]
Crea <Nombre>.blend y FBX/SKM_Vis_<Nombre>.fbx. Se puede correr un proceso por nombre."""
import sys, math
from pathlib import Path
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI)); sys.path.insert(0, str(AQUI.parent / 'Clientes'))
import bpy
from mathutils import Vector
import taller as T
from modelos_v import TODOS, PERSONAS

args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
foto = next((a[7:] for a in args if a.startswith('--foto=')), None)


def retrato(o, salida, alto, cerca=False):
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_EEVEE'; sc.render.resolution_x, sc.render.resolution_y = 900, 760; sc.view_settings.view_transform = 'Standard'
    w = sc.world or bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
    b = w.node_tree.nodes.get('Background') or w.node_tree.nodes.new('ShaderNodeBackground'); s = w.node_tree.nodes.get('World Output') or w.node_tree.nodes.new('ShaderNodeOutputWorld'); w.node_tree.links.new(b.outputs[0], s.inputs[0])
    b.inputs[0].default_value = (.25, .30, .38, 1); b.inputs[1].default_value = .9
    for p, e, c in (((-300, -500, 500), 3.0, (1, .92, .8)), ((500, 300, 300), 1.8, (.6, .8, 1))):
        l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'SUN')); l.data.energy = e; l.data.color = c; l.rotation_euler = (-Vector(p)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(l)
    copias = [o]
    a = alto * 1.12
    for i, g in enumerate((0, -40, 180)):
        q = o if i == 0 else o.copy(); q.parent = None; q.modifiers.clear()
        if i: sc.collection.objects.link(q)
        q.location = ((i - 1) * a * .62, 0, 0); q.rotation_euler.z = math.radians(g)
    c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); c.data.type = 'ORTHO'; c.data.ortho_scale = a * 1.9; c.data.clip_end = 5000; c.location = (0, -1500, alto * .5 + alto * .25); c.rotation_euler = (math.radians(90 - 9), 0, 0); c.location.z = alto * .5 + 1500 * math.tan(math.radians(9))
    sc.collection.objects.link(c); sc.camera = c; sc.render.filepath = str(Path(salida).resolve()); bpy.ops.render.render(write_still=True)
    if alto <= 120:
        c.location = (-420, -700, 900); c.rotation_euler = (Vector((0, 0, alto * .4)) - c.location).to_track_quat('-Z', 'Y').to_euler(); c.data.ortho_scale = a * 1.9; sc.render.filepath = str(Path(salida).resolve()).replace('.png', '_c.png'); bpy.ops.render.render(write_still=True)
    if alto > 120:   # la cara de cerca
        c.data.ortho_scale = 92; c.location.z += alto * .5 - 22; sc.render.filepath = str(Path(salida).resolve()).replace('.png', '_c.png'); q.hide_render = True
        for i, x in enumerate([k for k in sc.objects if k.type == 'MESH' and not k.hide_render]): x.location.x = -22 + 44 * i
        bpy.ops.render.render(write_still=True)


for nombre in [a for a in args if not a.startswith('--')] or list(TODOS):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.unit_settings.scale_length = .01
    T.limpiar(); E, alto = TODOS[nombre]()
    a = bpy.data.objects.new('Armature', bpy.data.armatures.new('Rig')); bpy.context.scene.collection.objects.link(a)
    bpy.context.view_layer.objects.active = a; bpy.ops.object.mode_set(mode='EDIT')
    for n, (h, t, p) in E.items():
        b = a.data.edit_bones.new(n); b.head, b.tail = h, t; b.roll = 0
        if (b.tail - b.head).length < .5: b.tail = (h[0], h[1], h[2] + 3)
    for n, (h, t, p) in E.items():
        if p: a.data.edit_bones[n].parent = a.data.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT')
    o = T.objeto('SKM_Vis_' + nombre, [T.material('M_Visita', AQUI, juego='T_Visita')], a, alto, ao=12 if nombre in PERSONAS else 9)
    a.data.display_type = 'STICK'; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); a.select_set(True); bpy.context.view_layer.objects.active = a
    (AQUI / 'FBX').mkdir(exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=str(AQUI / 'FBX' / ('SKM_Vis_%s.fbx' % nombre)), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False, mesh_smooth_type='FACE', use_mesh_modifiers=False, colors_type='LINEAR', prioritize_active_color=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(AQUI / (nombre + '.blend')), compress=True)
    print('VISITA_OK', nombre, len(E), flush=True)
    if foto: retrato(o, Path(foto) / ('v_%s.png' % nombre), alto)
