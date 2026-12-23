"""blender -b --python-exit-code 1 -P Arte/Clientes/construir.py [-- Nombre ...]
Crea <Nombre>.blend y SKM_Cli_<Nombre>.fbx en esta carpeta."""
import sys
from pathlib import Path
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D))
import bpy
import taller as T
from modelos import TODOS

pedidos = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else list(TODOS)
for nombre in pedidos:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.scale_length = .01
    T.limpiar()
    E, alto = TODOS[nombre]()
    a = bpy.data.objects.new('Armature', bpy.data.armatures.new('Rig')); bpy.context.scene.collection.objects.link(a)
    bpy.context.view_layer.objects.active = a; bpy.ops.object.mode_set(mode='EDIT')
    for n, (h, t, p) in E.items():
        b = a.data.edit_bones.new(n); b.head, b.tail = h, t; b.roll = 0
        if (b.tail - b.head).length < .5: b.tail = (h[0], h[1], h[2] + 3)
    for n, (h, t, p) in E.items():
        if p: a.data.edit_bones[n].parent = a.data.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT')
    r = [T.material('M_Puerto', D)] + ([] if not any(T.SUPER) else [T.material('M_Velo', D)] if nombre == 'Lumbrea' else [T.cristal('M_Pecera')])
    o = T.objeto('SKM_Cli_' + nombre, r, a, alto)
    a.data.display_type = 'STICK'
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); a.select_set(True); bpy.context.view_layer.objects.active = a
    bpy.ops.export_scene.fbx(filepath=str(D / ('SKM_Cli_%s.fbx' % nombre)), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False,
                             use_armature_deform_only=False, mesh_smooth_type='FACE', use_mesh_modifiers=False, colors_type='LINEAR', prioritize_active_color=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(D / (nombre + '.blend')), compress=True)
    print('CLIENTE_OK', nombre, len(E), flush=True)
