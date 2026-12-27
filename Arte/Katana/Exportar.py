"""Escribe en un .blend los brazos resueltos (procesa.py) y exporta sus clips a 60 fps.
blender -b --python-exit-code 1 -P Exportar.py -- origen.blend carpeta_json carpeta_salida nombre.blend clip:inicio:fin ...
"""
import bpy, sys, json
from pathlib import Path
a = sys.argv[sys.argv.index('--') + 1:]; origen, js, sal, blend = a[:4]; sal = Path(sal).resolve()
bpy.ops.wm.open_mainfile(filepath=origen); s = bpy.context.scene; A = bpy.data.objects['Armature']; PB = A.pose.bones
for l in 'rl':
    for c in PB['hand_' + l].constraints: c.mute = True
clips = [(c.split(':')[0], int(c.split(':')[1]), int(c.split(':')[2])) for c in a[4:]]
def accion(n):
    if n in bpy.data.actions: A.animation_data.action = bpy.data.actions[n]
for n, i, f in clips:
    accion(n); D = json.load(open(js + '/' + n + '.json')); assert len(D) == f - i + 1, (n, len(D))
    for k, d in enumerate(D):
        for b, q in d.items():
            p = PB[b]; p.rotation_mode = 'QUATERNION'; p.rotation_quaternion = q; p.keyframe_insert('rotation_quaternion', frame=i + k)
            if b.startswith(('upperarm', 'lowerarm', 'hand')): p.location = (0, 0, 0); p.keyframe_insert('location', frame=i + k)
for o in s.objects:
    if o.type == 'MESH':
        for m in o.modifiers: m.show_viewport = False
if bpy.context.mode != 'OBJECT': bpy.ops.object.mode_set(mode='OBJECT')
for o in bpy.context.view_layer.objects: o.select_set(o == A)
bpy.context.view_layer.objects.active = A
for n, i, f in clips:
    accion(n); s.frame_start, s.frame_end = i, f; s.frame_set(i)
    bpy.ops.export_scene.fbx(filepath=str(sal / (n + '.fbx')), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True,
                             bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)
for o in s.objects:
    if o.type == 'MESH':
        for m in o.modifiers: m.show_viewport = True
bpy.ops.wm.save_as_mainfile(filepath=str(sal / blend), compress=True); print('EXPORTAR_OK', blend, len(clips))
