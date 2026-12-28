"""Animaciones propias de Giro: Giro_Trote (600 cm/s), Giro_Carrera (800), Giro_Fondo (1350, la C) y Giro_Reposo.

    python Arte/Giro/carrera.py        (necesita Giro.blend; o blender -b -P)

Nada sale de los clips de Filo: el pie apoyado retrocede a la velocidad exacta del suelo y el resto del paso se dibuja con claves.
Las manos cierran los dedos sobre las varas. 60 fps.
"""
import math, random, sys
from pathlib import Path
import bpy
import numpy as np
from mathutils import Matrix, Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent / 'Vado'))
sys.dont_write_bytecode = True
import postura as P
R = P.R
sin, cos, TAU = math.sin, math.cos, math.tau

# cuadros del ciclo, velocidad, parte del ciclo apoyado, donde pisa (cm delante de la cadera), cuanto baja la cadera, inclinacion de cadera y columna,
# claves del vuelo: (fase del vuelo, adelante, alto del tobillo, punta hacia abajo en grados), empuje final del talon
PASOS = {
    'Giro_Trote': dict(n=30, vel=600, apoyo=.25, pisa=25, baja=7.5, bote=2.2, cadera=8, columna=8, talon=46,
                       vuelo=((.16, -52, 33, 66), (.38, -28, 47, 72), (.60, 14, 42, 30), (.80, 41, 26, -4), (.93, 39, 14, -7))),
    'Giro_Carrera': dict(n=26, vel=800, apoyo=.21, pisa=24, baja=9.5, bote=3.2, cadera=20, columna=18, talon=52,
                         vuelo=((.14, -60, 38, 82), (.35, -36, 61, 98), (.57, 14, 58, 48), (.78, 47, 37, 2), (.92, 43, 17, -8))),
    'Giro_Fondo': dict(n=18, vel=1350, apoyo=.17, pisa=20, baja=13, bote=2.6, cadera=34, columna=26, talon=58,
                       vuelo=((.13, -62, 40, 96), (.34, -40, 62, 112), (.56, 14, 59, 56), (.78, 49, 38, 6), (.92, 42, 17, -6))),
}


def periodica(x, y):
    """Curva cubica de Hermite que se repite cada 1; x creciente en [0, 1)."""
    x, y = np.array(x, float), np.array(y, float)
    X, Y = np.r_[x[-1] - 1, x, x[0] + 1, x[1] + 1], np.r_[y[-1], y, y[0], y[1]]
    m = np.r_[0, [((Y[i + 1] - Y[i]) / (X[i + 1] - X[i]) * (X[i] - X[i - 1]) + (Y[i] - Y[i - 1]) / (X[i] - X[i - 1]) * (X[i + 1] - X[i])) / (X[i + 1] - X[i - 1]) for i in range(1, len(X) - 1)], 0]
    m[0], m[-1] = m[len(x)], m[2]

    def f(t):
        t %= 1
        if t < X[1]:
            t += 1
        i = min(int(np.searchsorted(X, t, 'right')) - 1, len(X) - 2)
        h = X[i + 1] - X[i]
        u = (t - X[i]) / h
        return float((2 * u ** 3 - 3 * u * u + 1) * Y[i] + (u ** 3 - 2 * u * u + u) * h * m[i] + (3 * u * u - 2 * u ** 3) * Y[i + 1] + (u ** 3 - u * u) * h * m[i + 1])
    return f


def pie(c, R0):
    """Tobillo (adelante, alto) y punta hacia abajo segun la fase; 0 = la planta toca el suelo."""
    planta = R0['foot_l'].translation - R0['ball_l'].translation
    a, h = planta.y, planta.z                                                   # tobillo detras y encima de la punta
    suelo = R0['ball_l'].translation.z
    st, largo = c['apoyo'], c['vel'] * c['n'] / 60 * c['apoyo']

    def apoyado(t):
        u = t / st
        g = 4 - 4 * R.s01(u / .3) + c['talon'] * R.s01((u - .45) / .55) ** 1.3
        r = math.radians(g)
        f = c['pisa'] + a - largo * u                                           # la punta va recta hacia atras
        return f - a * cos(r) + h * sin(r), suelo + h * cos(r) + a * sin(r), g
    ts = [st * i / 6 for i in range(7)]
    k = [(t,) + apoyado(t) for t in ts] + [(st + (1 - st) * q,) + tuple(z) for q, *z in c['vuelo']]
    fs = [periodica([q[0] for q in k], [q[i] for q in k]) for i in (1, 2, 3)]
    return lambda t: apoyado(t % 1) if t % 1 <= st else tuple(f(t) for f in fs)


def empuna(m, padres, l, d, dorso, cierra=(58, 70, 48)):
    """Orienta la mano y cierra el puno sobre la vara, pulgar incluido."""
    P.mano(m, padres, l, d, dorso, 0)
    p = lambda b: m[b + '_' + l].translation
    eje, baja, d = (p('index_01') - p('pinky_01')).normalized(), -V(dorso).normalized(), V(d).normalized()
    sg = 1 if (Matrix.Rotation(.1, 3, eje) @ d).dot(baja) > 0 else -1
    for g in ('index', 'middle', 'ring', 'pinky'):
        # el clip de reposo trae los dedos medio doblados: se enderezan antes de cerrar
        for i, q in enumerate(cierra):
            b = '%s_0%d_%s' % (g, i + 1, l)
            h = '%s_0%d_%s' % (g, i + 2, l)
            v = (m[h].translation - m[b].translation) if h in m else (m[b].to_3x3() @ LOCAL[b])
            v = V(v) - eje * V(v).dot(eje)
            tiene = math.atan2(v.dot(baja), v.dot(d))
            quiere = math.radians(sum(cierra[:i + 1]))
            P.gira(m, padres, b, Matrix.Rotation(sg * (quiere - tiene), 3, eje))
    for i, (b, q) in enumerate((('thumb_01', 14), ('thumb_02', 26), ('thumb_03', 34))):
        P.gira(m, padres, b + '_' + l, Matrix.Rotation(math.radians(sg * q), 3, eje))


LOCAL = {}


def suelta_brazo(m, padres, R0, l):
    T = m['spine_05'] @ R0['spine_05'].inverted()
    for b in R0:
        x = b
        while x and x != 'clavicle_' + l:
            x = padres[x]
        if x:
            m[b] = T @ R0[b]
    return T


def corre(nombre, c, R0, padres):
    n, fondo = c['n'], nombre == 'Giro_Fondo'
    zancada = pie(c, R0)
    vuela = c['apoyo'] + (.5 - c['apoyo']) / 2                                   # centro del vuelo: el punto mas alto

    def perfil(t):
        """El pie izquierdo pisa en t = 0 y el derecho en 0.5."""
        a = TAU * (t - .10)
        b = cos(2 * TAU * (t - vuela))
        return dict(mueve=(-1.5 * cos(TAU * (t - c['apoyo'] / 2)), 0, -c['baja'] + c['bote'] * b), cadera=(2.6 * cos(TAU * (t - c['apoyo'] / 2)), 9 * cos(a), c['cadera'] - 1.2 * b),
                    columna=(-3 * cos(TAU * (t - c['apoyo'] / 2)), (-7 if fondo else -19) * cos(a), c['columna'] + 1.5 * b), mira=((-2 if fondo else 6) * cos(a), -(c['cadera'] + c['columna']) * .72 - b, 0), hombros=1.5 * b + (3 if fondo else 0))
    N, _ = R.animar([{b: q.copy() for b, q in R0.items()} for _ in range(n + 1)], padres, True, 0, perfil)
    falta = 0.
    for i, m in enumerate(N):
        t = (i % n) / n
        for l, s, fase in (('l', 1, 0), ('r', -1, .5)):
            f, z, g = zancada(t + fase)
            ap = (t + fase) % 1 <= c['apoyo']
            meta = V((s * (11.5 if not fondo else 10.5), -f, z))
            cad = m['thigh_' + l].translation
            L = sum((R0[a + l].translation - R0[b + l].translation).length for a, b in (('thigh_', 'calf_'), ('calf_', 'foot_')))
            if (meta - cad).length > L * .995:
                q = cad + (meta - cad).normalized() * L * .995
                if ap:
                    falta = max(falta, (q - meta).length)
                meta = q
            P.miembro(m, padres, 'thigh_' + l, 'calf_' + l, 'foot_' + l, meta, V((s * .10, -1, .25)))
            r = Matrix.Rotation(math.radians(-g), 3, 'X').inverted()              # punta hacia abajo
            P.gira(m, padres, 'foot_' + l, r @ R0['foot_' + l].to_3x3() @ m['foot_' + l].to_3x3().inverted())
            dobla = g if ap else max(0, g) * max(0, 1 - ((t + fase) % 1 - c['apoyo']) / .10)
            P.gira(m, padres, 'ball_' + l, Matrix.Rotation(math.radians(-max(0, dobla)), 3, 'X'))
            T = suelta_brazo(m, padres, R0, l)
            G = T.to_3x3().normalized()
            k = -cos(TAU * (t + fase - .10))                                      # 1 = mano adelante, al reves que su pierna
            if fondo:                                                            # brazos atras y abiertos: las varas salen como alas
                tiembla = 1.2 * sin(TAU * 2 * t + s)
                meta = T @ V((s * (50 + tiembla), 18 + 2.5 * k, 107 + 1.5 * tiembla))
                P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, meta, G @ V((s * 1, .2, -.35)))
                d = (G @ V((s * .28, .95, -.12))).normalized()
                empuna(m, padres, l, d, R.orto(G @ V((s * .25, -.05, 1)), d))
            else:
                e = max(k, 0)
                meta = T @ V((s * (33 - 13 * e), -4 - (31 if k > 0 else 22) * k, 112 + 20 * e * e + 5 * k))
                P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, meta, G @ V((s * .55, 1, -.55)))
                d = (m['hand_' + l].translation - m['lowerarm_' + l].translation).normalized()
                empuna(m, padres, l, d, R.orto(G @ V((s, -.15, -.32)), d))
    # el pie apoyado va a la velocidad del suelo y nada lo atraviesa
    v = []
    for i in range(n):
        for l, fase in (('l', 0), ('r', .5)):
            q = (i / n + fase) % 1
            if .02 < q and q + 1 / n < c['apoyo']:
                v.append((N[i + 1]['ball_' + l].translation.y - N[i]['ball_' + l].translation.y) * 60)
    bajo = min(m[b].translation.z - R0[b].translation.z for m in N for b in ('ball_l', 'ball_r'))
    print('GIRO_ANIM', nombre, 'alcance %.2f suelo %.2f apoyo %.0f a %.0f cm/s' % (falta, bajo, min(v), max(v)), flush=True)
    assert falta < 1. and bajo > -.6 and max(abs(q - c['vel']) for q in v) < c['vel'] * .06, nombre
    return N


def reposo(R0, padres, n=240):
    """Inquieto: rebota en las puntas, reparte el peso y los tambores le dan un tiron de vez en cuando."""
    def perfil(t):
        a = TAU * t
        r = .5 - .5 * cos(4 * a)                                                 # cuatro rebotes cortos
        tic = R.pulso(t, .46, .54, .03)
        return dict(mueve=(2.4 * sin(a), 1.2, -1.8 - 1.3 * r), cadera=(-2 * sin(a), 7 + 2 * sin(a), 5), columna=(3 * sin(a) + 2 * tic, -9 - 3 * sin(a), 4 + 1.2 * r - 4 * tic),
                    mira=(5 + 13 * R.pulso(t, .10, .38, .05) - 15 * R.pulso(t, .56, .90, .05), -4 - 5 * tic, 2 * sin(a) + 5 * tic), hombros=1.8 * r + 4 * tic)
    base = {b: q.copy() for b, q in R0.items()}
    P.lleva(base, padres, 'pelvis', Matrix.Translation((0, 0, -3)))
    for l, s, x, y, yaw in (('l', 1, 19, -13, 14), ('r', -1, -20, 11, -26)):
        P.miembro(base, padres, 'thigh_' + l, 'calf_' + l, 'foot_' + l, V((x, y, R0['foot_' + l].translation.z)), V((s * .25, -1, 0)))
        P.gira(base, padres, 'foot_' + l, Matrix.Rotation(math.radians(yaw), 3, 'Z') @ R0['foot_' + l].to_3x3() @ base['foot_' + l].to_3x3().inverted())
    N, falta = R.animar([base] * (n + 1), padres, True, 0, perfil)
    for i, m in enumerate(N):
        t = (i % n) / n
        for l, s in (('l', 1), ('r', -1)):
            T = suelta_brazo(m, padres, R0, l)
            G = T.to_3x3().normalized()
            r = .5 - .5 * cos(4 * TAU * t - .7)
            meta = T @ V((s * (45 + .8 * r), -15 - (4 if s < 0 else 0), 103 + 1.2 * r))
            P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, meta, G @ V((s * .8, 1, -.2)))
            d = (G @ V((-s * .05, -.52, -.85))).normalized()
            empuna(m, padres, l, d, R.orto(G @ V((s, -.32, .10)), d))
    pies = max((m['foot_' + l].translation - base['foot_' + l].translation).length for m in N for l in 'lr')
    print('GIRO_ANIM Giro_Reposo alcance %.2f pies %.2f' % (falta, pies), flush=True)
    assert falta < .5 and pies < .3
    return N


if __name__ == '__main__':
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Giro.blend'))
    sc = bpy.context.scene
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    padres = {b.name: b.parent.name if b.parent else None for b in A.data.bones}
    R0 = {b.name: b.matrix_local.copy() for b in A.data.bones}
    for l, s in (('l', 1), ('r', -1)):
        local = R0['hand_' + l].to_3x3().inverted() @ V((s, 0, 0))
        P.R0_dorso[l] = lambda k, l=l, v=local: k['hand_' + l].to_3x3() @ v
        for g in ('index', 'middle', 'ring', 'pinky'):
            b = '%s_03_%s' % (g, l)
            LOCAL[b] = R0[b].to_3x3().inverted() @ (R0[b].translation - R0['%s_02_%s' % (g, l)].translation)
    sc.render.fps = 60
    hechos = {k: corre(k, c, R0, padres) for k, c in PASOS.items()}
    hechos['Giro_Reposo'] = reposo(R0, padres)
    for nombre, N in hechos.items():
        cierre = max((N[0][b].translation - N[-1][b].translation).length for b in N[0])
        assert cierre < .1, (nombre, cierre)
        sc.frame_start, sc.frame_end = 0, len(N) - 1
        R.escribir(A, nombre, N, R0, padres)
        bpy.ops.object.select_all(action='DESELECT')
        A.select_set(True)
        bpy.context.view_layer.objects.active = A
        bpy.ops.export_scene.fbx(filepath=str(AQUI / (nombre + '.fbx')), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True,
                                 bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)
    print('GIRO_ANIM_OK')
