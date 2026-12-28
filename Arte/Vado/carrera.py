"""Vado_Carrera: su carrera rapida. Erguido y pesado, con el Aro en la espalda sin tumbarse y los dos brazos bombeando.

    python Arte/Vado/carrera.py        (necesita Vado.blend; o blender -b -P)

Las piernas parten de Filo_Correr; el torso, la cabeza y los brazos son propios. Ciclo de 30 cuadros a 60 fps, para 800 cm/s.
"""
import math, sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI))
sys.dont_write_bytecode = True
import postura as P
R = P.R
CUADROS, ANCHO = 30, 2.5
ARO = Matrix(((1, 0, 0, 0), (0, 0, -1, 40), (0, 1, 0, 117), (0, 0, 0, 1)))      # el enganche de la espalda, como en VistaVadoJE.h
RADIO = 53.6


def perfil(t):
    """t = 0 en Filo_Correr: pie derecho apoyado y rodilla izquierda adelantandose."""
    a = R.TAU * t
    paso = math.cos(2 * a)
    return dict(mueve=(1.6 * math.sin(a + .5), 0, -2.2 - 1.2 * paso), cadera=(2.2 * math.sin(a + .5), -6 * math.cos(a - 2.2), 3),
                columna=(-3 * math.sin(a + .5), 13 * math.cos(a - 2.2), 8 + 1.5 * paso), mira=(-6 * math.cos(a - 2.2), -8 - 1.2 * paso, -1.2 * math.sin(a)), hombros=1.5 * paso)


def lee(A):
    """Filo_Correr remuestreado al largo nuevo, en espacio del esqueleto."""
    antes = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(AQUI.parent / 'Filo/Anims/Filo_Correr.fbx'))
    nuevos = set(bpy.data.objects) - antes
    b = next(o for o in nuevos if o.type == 'ARMATURE')
    x, y = b.animation_data.action.frame_range
    out = []
    for i in range(CUADROS + 1):
        t = x + (y - x) * (i % CUADROS) / CUADROS
        bpy.context.scene.frame_set(int(t), subframe=t % 1)
        m = {p.name: p.matrix.copy() for p in b.pose.bones if p.name in A.data.bones}
        for h in A.data.bones:                                                  # el manto no viene en el clip: cuelga de su padre
            if h.name not in m:
                m[h.name] = m[h.parent.name] @ h.parent.matrix_local.inverted() @ h.matrix_local
        out.append(m)
    for o in nuevos:
        bpy.data.objects.remove(o)
    return out


def brazos(m, padres, reposo, t):
    """Cada mano va al reves que su pierna. El codo queda atras y afuera, y el puno a medio cerrar."""
    T = m['spine_05'] @ reposo['spine_05'].inverted()
    for l, s in (('l', 1), ('r', -1)):
        # Todo el brazo vuelve a su forma de reposo respecto al pecho antes de resolverlo: el clip lo tenia sujetando la katana.
        for b in reposo:
            x = b
            while x and x != 'clavicle_' + l:
                x = padres[x]
            if x:
                m[b] = T @ reposo[b]
        k = -s * math.cos(R.TAU * t - 2.2)                                      # 1 = mano adelante
        meta = T @ V((s * (35 - 5 * max(k, 0)), 1 - 27 * k, 108 + 9 * k + 4 * k * k))
        G = T.to_3x3().normalized()
        P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, meta, G @ V((s * .55, 1, -.35)))
        d = (m['hand_' + l].translation - m['lowerarm_' + l].translation).normalized()
        P.mano(m, padres, l, d, R.orto(G @ V((s, 0, .25)), d), 38)


if __name__ == '__main__':
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Vado.blend'))
    sc = bpy.context.scene
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    padres = {b.name: b.parent.name if b.parent else None for b in A.data.bones}
    R0 = {b.name: b.matrix_local.copy() for b in A.data.bones}
    for l, s in (('l', 1), ('r', -1)):
        local = R0['hand_' + l].to_3x3().inverted() @ V((s, 0, 0))
        P.R0_dorso[l] = lambda k, l=l, v=local: k['hand_' + l].to_3x3() @ v
    base = lee(A)
    N, falta = R.animar(base, padres, True, 0, perfil)
    for i, (m, b) in enumerate(zip(N, base)):
        for l, s in (('l', 1), ('r', -1)):                                      # las botas son mas anchas que los pies de Filo
            pie = m['foot_' + l].copy()
            P.miembro(m, padres, 'thigh_' + l, 'calf_' + l, 'foot_' + l, pie.translation + V((s * ANCHO, 0, 0)), V((s * .12, -1, 0)))
            P.gira(m, padres, 'foot_' + l, pie.to_3x3() @ m['foot_' + l].to_3x3().inverted())
        brazos(m, padres, R0, i / CUADROS)
    cierre = max((N[0][b].translation - N[-1][b].translation).length for b in N[0])
    aire = min(m[b].translation.z - R0[b].translation.z for m in N for b in ('ball_l', 'ball_r'))
    bajo = 999.
    for m in N:                                                                 # el Aro no toca el suelo ni las botas
        G = m['spine_04'] @ R0['spine_04'].inverted() @ ARO
        aro = [G @ V((RADIO * math.cos(q * .1), RADIO * math.sin(q * .1), 0)) for q in range(63)]
        bajo = min(bajo, min((p - m[b].translation).length for p in aro for b in ('foot_l', 'foot_r', 'calf_l', 'calf_r')))
        assert min(p.z for p in aro) > 20
    # velocidad del pie apoyado, con el cuerpo quieto
    v = [(b['ball_' + l].translation.y - a['ball_' + l].translation.y) * 60 for a, b in zip(N, N[1:]) for l in 'lr' if max(a['ball_' + l].translation.z, b['ball_' + l].translation.z) < R0['ball_l'].translation.z + 1]
    print('VADO_CARRERA alcance %.2f cierre %.3f suelo %.2f aro-pierna %.1f apoyo %.0f-%.0f cm/s' % (falta, cierre, aire, bajo, min(v), max(v)))
    assert falta < 1.5 and cierre < .1 and aire > -1 and bajo > 12
    sc.render.fps = 60
    sc.frame_start, sc.frame_end = 0, CUADROS
    R.escribir(A, 'Vado_Carrera', N, R0, padres)
    bpy.ops.object.select_all(action='DESELECT')
    A.select_set(True)
    bpy.context.view_layer.objects.active = A
    bpy.ops.export_scene.fbx(filepath=str(AQUI / 'Vado_Carrera.fbx'), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True,
                             bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)
    print('VADO_CARRERA_OK')
