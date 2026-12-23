"""blender -b -P foto.py -- salida.png [clip cuadro] : los cuatro de frente y en tres cuartos."""
import bpy, sys, math
from pathlib import Path
from mathutils import Vector
D = Path(__file__).resolve().parent
arg = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene; sc.unit_settings.scale_length = .01
for f, yaw in ((0, 0), (1, -38 if len(arg) < 4 else float(arg[3]))):
    for i, n in enumerate(['Lumbrea', 'Bruk', 'Vexi', 'Glorp']):
        if not (D / (n + '.blend')).exists(): continue
        with bpy.data.libraries.load(str(D / (n + '.blend'))) as (s, d): d.objects = list(s.objects); d.actions = list(s.actions)
        g = bpy.data.objects.new('g', None); sc.collection.objects.link(g); g.location = (-245 + i * 165, 0, -235 * f); g.rotation_euler.z = math.radians(yaw)
        for o in d.objects:
            sc.collection.objects.link(o)
            if o.type == 'ARMATURE':
                o.parent = g; o.hide_render = True
                if len(arg) > 2:
                    ac = next((x for x in d.actions if x and x.name.startswith('AN_Cli_%s_%s' % (n, arg[1]))), None)
                    o.animation_data_create(); o.animation_data.action = ac
                    if ac and ac.slots: o.animation_data.action_slot = ac.slots[0]
if len(arg) > 2: sc.frame_set(1 + int(float(arg[2])))
sc.render.engine = 'BLENDER_EEVEE'; sc.render.resolution_x, sc.render.resolution_y = 1500, 1040; sc.eevee.taa_render_samples = 24
sc.view_settings.view_transform = 'Standard'
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (.25, .30, .38, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .9
for p, e, c in (((-300, -500, 500), 3.2, (1, .92, .8)), ((500, 300, 300), 2.0, (.6, .8, 1))):
    l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'SUN')); l.data.energy = e; l.data.color = c; l.location = p
    l.rotation_euler = (-Vector(p)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(l)
c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); c.data.type = 'ORTHO'; c.data.ortho_scale = 690; c.data.clip_end = 5000
c.location = (0, -1200, -14); c.rotation_euler.x = math.pi / 2
sc.collection.objects.link(c); sc.camera = c
sc.render.filepath = arg[0]; bpy.ops.render.render(write_still=True)
