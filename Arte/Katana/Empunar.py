"""Lleva un arma ligada a hand_r desde el agarre antiguo (a lo largo de los dedos) al de Manos.py (cruzando la palma).

blender -b --python-exit-code 1 -P Arte/Katana/Empunar.py -- entrada.fbx salida.fbx
Se ejecuta despues de regenerar SKM_Arma_Katana, SKM_Arma_Nodachi, SKM_Veta_Aguijon o SKM_Veta_Colmillo. No repite el cambio si ya esta hecho.
"""
import bpy, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent)); sys.dont_write_bytecode = True
import Manos
from mathutils import Vector as V
ent, sal = sys.argv[sys.argv.index('--') + 1:]
def abre(f):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f, use_anim=False)
    A = next(o for o in bpy.data.objects if o.type == 'ARMATURE'); return A, [o for o in bpy.data.objects if o.type == 'MESH']
def punta(A, ms):
    r = (A.matrix_world @ Manos.rest(A, 'hand_r')).inverted();
    return max((r @ (o.matrix_world @ v.co) for o in ms for v in o.data.vertices), key=lambda p: p.length)
A, ms = abre(ent); huesos = {b.name: b.matrix_local.copy() for b in A.data.bones}; p0 = punta(A, ms)
assert abs(p0.normalized().x) > .95, ('ya tiene el agarre nuevo', tuple(p0))
C = Manos.cambio(A)
for o in ms:
    B = A.matrix_world.inverted() @ o.matrix_world; M = B.inverted() @ C @ B
    o.data.transform(M)
p1 = punta(A, ms)
bpy.ops.object.select_all(action='DESELECT')
for o in [A] + ms: o.select_set(True)
bpy.context.view_layer.objects.active = A
bpy.ops.export_scene.fbx(filepath=sal, use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False,
                         mesh_smooth_type='FACE', use_mesh_modifiers=False, use_tspace=False, colors_type='LINEAR', prioritize_active_color=True)
nv, nm = sum(len(o.data.vertices) for o in ms), [m.name for o in ms for m in o.data.materials]; W = A.matrix_world.copy()
A, ms = abre(sal)
err = max(abs(a - b) for n, m in huesos.items() for x, y in zip(m, A.data.bones[n].matrix_local) for a, b in zip(x, y))
assert err < .01 and len(huesos) == len(A.data.bones) and nv == sum(len(o.data.vertices) for o in ms), (err, nv)
assert (punta(A, ms) - p1).length < .05
print('EMPUNAR_OK', Path(ent).stem, 'punta', [round(x, 1) for x in p0], '->', [round(x, 1) for x in p1], 'esc', [round(x, 3) for x in W.to_scale()], nm)
