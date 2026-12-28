"""Vado_Reposo: piernas abiertas, la mano derecha sobre el Aro apoyado en el suelo y respiracion lenta. Ciclo de 4 s a 60 fps.

    python Arte/Vado/postura.py        (necesita Vado.blend; o blender -b -P)

El cuerpo se mueve con Arte/Reposos/Reposos.py. El Aro se queda quieto: en el juego va unido a la malla con la transformacion ARO.
"""
import math, sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent / 'Reposos'))
sys.dont_write_bytecode = True
import Reposos as R
# centro del Aro en el suelo y hacia donde mira, en centimetros y ejes de Blender
ARO = Matrix.Translation((-70, -12, 53.6)) @ Matrix.Rotation(math.radians(6), 4, 'Z') @ Matrix.Rotation(math.radians(91.5), 4, 'X')
CUADROS = 240


def perfil(t):
    a = R.TAU * t
    return dict(mueve=(.5 * math.sin(a), 0, -.35 + .35 * math.cos(a)), cadera=(.5 * math.sin(a), .4 * math.sin(a), 0),
                columna=(-.6 * math.sin(a), 0, .9 * math.sin(a - .5)), mira=(3.5 * math.sin(a), 1.2 * math.sin(a + 1), 2.2 * math.sin(a + .6)), hombros=1.1 * math.sin(a - .7))


def lleva(m, padres, raiz, G):
    """Aplica G (en espacio del cuerpo) a un hueso y a todo lo que cuelga de el."""
    for b in m:
        x = b
        while x and x != raiz:
            x = padres[x]
        if x == raiz:
            m[b] = G @ m[b]


def gira(m, padres, b, M):
    p = m[b].translation.copy()
    lleva(m, padres, b, Matrix.Translation(p) @ M.to_4x4() @ Matrix.Translation(-p))


def base_(u, b):
    u = u.normalized()
    return R.base(u, R.orto(b, u))


def miembro(m, padres, a, b, c, meta, codo):
    """Lleva c hasta meta doblando a-b-c hacia `codo`."""
    viejo = {k: v.copy() for k, v in m.items()}
    S = m[a].translation.copy()
    L1, L2 = (viejo[b].translation - S).length, (viejo[c].translation - viejo[b].translation).length
    v = meta - S
    d = min(v.length, (L1 + L2) * .998)
    eje = v.normalized()
    k = (L1 * L1 - L2 * L2 + d * d) / (2 * d)
    E = S + eje * k + R.orto(codo, eje) * math.sqrt(max(L1 * L1 - k * k, 0))
    H = S + eje * d
    lado = lambda x, y, z: (y - x).cross(z - y)
    n0, n1 = lado(S, viejo[b].translation, viejo[c].translation), lado(S, E, H)
    for h, x, y in ((a, S, E), (b, E, H)):
        o = viejo[{a: b, b: c}[h]].translation - viejo[h].translation
        gira_ = base_(y - x, n1) @ base_(o, n0).transposed()
        dif = gira_ @ (m[h].to_3x3() @ viejo[h].to_3x3().inverted()).inverted()
        gira(m, padres, h, dif)
    assert (meta - H).length < .5, (c, (meta - H).length)


def mano(m, padres, lado, d, dorso, cierra):
    """Orienta la mano: d hacia los nudillos, dorso hacia fuera; cierra los dedos en grados por falange."""
    p = lambda b: m[b + '_' + lado].translation
    c = p('hand')
    nud = sum((p(g + '_01') for g in ('index', 'middle', 'ring', 'pinky')), V()) / 4
    s = 1 if lado == 'l' else -1
    ancho = p('index_01') - p('pinky_01')
    n0 = (nud - c).cross(ancho)
    if n0.dot(R0_dorso[lado](m)) < 0:
        n0 = -n0
    gira(m, padres, 'hand_' + lado, base_(V(d), V(dorso)) @ base_(nud - c, n0).transposed())
    eje = (p('index_01') - p('pinky_01')).normalized()
    baja = -V(dorso)
    for g in ('index', 'middle', 'ring', 'pinky'):
        for i in (1, 2, 3):
            b = '%s_0%d_%s' % (g, i, lado)
            prueba = Matrix.Rotation(math.radians(5), 3, eje) @ V(d)
            sg = 1 if prueba.dot(baja) > V(d).dot(baja) else -1
            gira(m, padres, b, Matrix.Rotation(math.radians(sg * cierra), 3, eje))


# en la pose de reposo el dorso mira hacia fuera; se sigue con el propio hueso de la mano
R0_dorso = {}


def pose(A):
    padres = {b.name: b.parent.name if b.parent else None for b in A.data.bones}
    m = {b.name: b.matrix_local.copy() for b in A.data.bones}
    for lado, s in (('l', 1), ('r', -1)):
        local = m['hand_' + lado].to_3x3().inverted() @ V((s, 0, 0))
        R0_dorso[lado] = lambda k, l=lado, v=local: k['hand_' + l].to_3x3() @ v
    pies = {l: m['foot_' + l].copy() for l in 'lr'}
    lleva(m, padres, 'pelvis', Matrix.Translation((1.5, 0, -3.2)))
    gira(m, padres, 'pelvis', Matrix.Rotation(math.radians(3), 3, 'Z'))
    for l, s, x, y, yaw in (('l', 1, 21.5, -2.5, 22), ('r', -1, -20.5, 2.5, -20)):
        miembro(m, padres, 'thigh_' + l, 'calf_' + l, 'foot_' + l, V((x, y + 1, 8.2)), V((s * .25, -1, 0)))
        quiere = Matrix.Rotation(math.radians(yaw - s * 6.5), 3, 'Z') @ pies[l].to_3x3()
        gira(m, padres, 'foot_' + l, quiere @ m['foot_' + l].to_3x3().inverted())
    gira(m, padres, 'spine_02', Matrix.Rotation(math.radians(-3), 3, 'Z'))
    gira(m, padres, 'neck_01', Matrix.Rotation(math.radians(4), 3, 'Y'))
    gira(m, padres, 'clavicle_r', Matrix.Rotation(math.radians(-5), 3, 'Y'))
    miembro(m, padres, 'upperarm_r', 'lowerarm_r', 'hand_r', MANO, V((-.5, 1, -.1)))
    mano(m, padres, 'r', (-.10, -.90, -.42), (-.05, -.40, .91), 27)
    miembro(m, padres, 'upperarm_l', 'lowerarm_l', 'hand_l', V((41.5, -8, 93.5)), V((.4, 1, 0)))
    mano(m, padres, 'l', (-.05, -.30, -.95), (.97, -.15, 0), 9)
    return m, padres


MANO = V((-63.5, -6.5, 116.2))

if __name__ == '__main__':
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Vado.blend'))
    sc = bpy.context.scene
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    base, padres = pose(A)
    N, falta = R.animar([base] * (CUADROS + 1), padres, True, 6, perfil)
    for m in N:                                                                 # la mano no se despega del Aro
        fija = base['hand_r']
        miembro(m, padres, 'upperarm_r', 'lowerarm_r', 'hand_r', fija.translation, V((-.5, 1, -.1)))
        gira(m, padres, 'hand_r', fija.to_3x3() @ m['hand_r'].to_3x3().inverted())
    resbala = max((m[b].translation - base[b].translation).length for m in N for b in ('hand_r', 'foot_l', 'foot_r'))
    cierre = max((N[0][b].translation - N[-1][b].translation).length for b in N[0])
    assert falta < .5 and resbala < .5 and cierre < .1, (falta, resbala, cierre)
    sc.render.fps = 60
    sc.frame_start, sc.frame_end = 0, CUADROS
    R0 = {b.name: b.matrix_local.copy() for b in A.data.bones}
    R.escribir(A, 'Vado_Reposo', N, R0, padres)
    bpy.ops.object.select_all(action='DESELECT')
    A.select_set(True)
    bpy.context.view_layer.objects.active = A
    bpy.ops.export_scene.fbx(filepath=str(AQUI / 'Vado_Reposo.fbx'), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True,
                             bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)
    print('VADO_REPOSO_OK alcance %.2f resbala %.2f cierre %.3f' % (falta, resbala, cierre))
