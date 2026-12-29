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

# n: cuadros del ciclo; vel: velocidad; apoyo: parte del ciclo apoyado; pisa: donde pisa (cm delante de la cadera); baja y bote: altura media de la
# cadera y su subida y bajada; giro y ladeo: vaiven de la cadera en grados; hombro: vaiven de los hombros, al contrario que la cadera;
# cadera y columna: inclinacion al frente; brazo: (centro, vaiven) del brazo y codo: angulo interior;
# vuelo: (fase del vuelo, adelante, alto del tobillo, punta hacia abajo en grados); talon: empuje final
PASOS = {
    'Giro_Trote': dict(n=30, vel=600, apoyo=.26, pisa=24, baja=6, bote=3.4, giro=15, ladeo=7, hombro=25, cadera=13, columna=13, talon=56, brazo=(-6, 46), codo=92,
                       vuelo=((.14, -57, 34, 72), (.36, -34, 52, 82), (.58, 14, 52, 38), (.78, 44, 37, 0), (.93, 40, 16, -8))),
    'Giro_Carrera': dict(n=26, vel=800, apoyo=.23, pisa=24, baja=7, bote=4.6, giro=17, ladeo=8, hombro=29, cadera=17, columna=15, talon=60, brazo=(5, 56), codo=87,
                         vuelo=((.13, -65, 38, 86), (.34, -42, 52, 98), (.56, 14, 49, 52), (.77, 50, 49, 6), (.92, 45, 21, -9))),
    'Giro_Fondo': dict(n=18, vel=1350, apoyo=.18, pisa=20, baja=9, bote=4.2, giro=18, ladeo=7.5, hombro=30, cadera=25, columna=18, talon=64, brazo=(12, 55), codo=84,
                       vuelo=((.12, -68, 40, 98), (.33, -46, 48, 110), (.55, 14, 45, 58), (.77, 53, 50, 8), (.92, 45, 20, -7))),
}
# lo que cada parte llega tarde respecto a la de arriba, en cuadros
TARDE = dict(columna=.35, hombro=.9, antebrazo=3.4, mano=6.2, cuello=1.5)
ABRE = 14
REPARTO = {'spine_01': .22, 'spine_02': .26, 'spine_03': .24, 'spine_04': .16, 'spine_05': .12}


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


def tronco(c, R0, padres, t):
    """Cadera, columna, cuello y cabeza. El pie izquierdo pisa en t = 0 y el derecho en 0.5; los grados positivos en Z llevan el lado izquierdo atras."""
    n = c['n']
    medio = c['apoyo'] / 2                                                       # el cuerpo cae sobre la pierna izquierda
    atras = c['apoyo'] + .05                                                     # la pierna izquierda llega a lo mas atras
    gira = lambda q: cos(TAU * (q - atras))
    peso = lambda q: cos(TAU * (q - medio - .02))
    bote = lambda q: -cos(2 * TAU * (q - medio - .015)) + .16 * cos(4 * TAU * (q - medio - .015))      # cae rapido, flota arriba
    F, Z = V((0, -1, 0)), 'Z'
    rot = lambda e, g: Matrix.Rotation(math.radians(g), 3, e)
    m = {b: q.copy() for b, q in R0.items()}
    P.lleva(m, padres, 'pelvis', Matrix.Translation((1.9 * peso(t), 1.2 * sin(2 * TAU * (t - medio)), -c['baja'] + c['bote'] * bote(t))))
    P.gira(m, padres, 'pelvis', rot(Z, c['giro'] * gira(t)) @ rot(F, c['ladeo'] * peso(t)) @ rot('X', c['cadera'] - 2.2 * bote(t - .04)))
    for i, (b, k) in enumerate(REPARTO.items()):
        q = t - i * TARDE['columna'] / n
        P.gira(m, padres, b, rot(Z, -(c['giro'] + c['hombro']) * k * gira(q)) @ rot(F, -1.9 * c['ladeo'] * k * peso(q)) @ rot('X', k * (c['columna'] + 4.5 * bote(q - .10))))
    # la cabeza mira al frente: deshace casi todo y cabecea un poco en contra del bote
    q = t - TARDE['cuello'] / n
    quiere = (rot(Z, -1.5 * gira(q)) @ rot(F, -1.2 * peso(q)) @ rot('X', .22 * (c['cadera'] + c['columna']) - 2.4 * bote(q))).to_quaternion()
    for b, k in (('neck_01', .42), ('neck_02', .55), ('head', 1.)):
        tiene = (m[b].to_3x3() @ R0[b].to_3x3().inverted()).to_quaternion()
        P.gira(m, padres, b, (tiene.slerp(quiere, k) @ tiene.inverted()).to_matrix())
    return m


def brazo(c, m, padres, R0, l, s, t):
    """Pendulo en cascada: el hombro manda, el antebrazo llega tarde y la mano mas. t = 0 cuando pisa la pierna de este lado."""
    n, (centro, vaiven) = c['n'], c['brazo']
    k = lambda tarde: cos(TAU * (t - tarde / n - c['apoyo'] - .06))              # 1 = brazo adelante, con su pierna atras
    T = suelta_brazo(m, padres, R0, l)
    G = T.to_3x3().normalized()
    # la clavicula empuja el hombro y las placas acompanan
    P.gira(m, padres, 'clavicle_' + l, G @ (Matrix.Rotation(math.radians(-s * 9 * k(-1)), 3, 'Z') @ Matrix.Rotation(math.radians(-s * (3 + 4 * k(TARDE['hombro'] + 2))), 3, 'Y')) @ G.inverted())
    a = centro + vaiven * k(TARDE['hombro'])
    ade = R.s01((k(TARDE['hombro']) + .5) / 1.5)
    # brazo: cuelga, se balancea y al ir atras se abre
    abre = math.radians(34 - 18 * ade)
    r = math.radians(a)
    u = V((s * sin(abre), -sin(r) * cos(abre), -cos(r) * cos(abre))).normalized()
    f = V((0, -cos(r), sin(r)))                                                  # hacia donde dobla el codo
    # retraso completo seria 2 sin(fase / 2) veces el vaiven; se recorta para que el codo no se abra ni se cierre mas de ABRE grados
    todo = vaiven * 2 * sin(math.pi * (TARDE['antebrazo'] - TARDE['hombro']) / n)
    tira = vaiven * (k(TARDE['antebrazo']) - k(TARDE['hombro'])) * min(1, ABRE / todo)
    dentro = math.radians(4 + 20 * R.s01((k(TARDE['antebrazo']) + .4) / 1.4))    # sube cruzando hacia el pecho
    f = (R.orto(f, u) * cos(dentro) + R.orto(V((-s, 0, 0)), u) * sin(dentro)).normalized()
    dobla = math.radians(180 - c['codo'] + tira + 6 * k(TARDE['antebrazo']))              # delante sube la mano y libra el muslo contrario
    g = (u * cos(dobla) + f * sin(dobla)).normalized()
    S, E, H = (R0[b + l].translation for b in ('upperarm_', 'lowerarm_', 'hand_'))
    p = m['upperarm_' + l].translation
    codo = p + (G @ u) * (E - S).length
    P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, codo + (G @ g) * (H - E).length, G @ (u - g))
    # la muneca se queda atras: se quiebra al cambiar de sentido
    quiebra = math.radians(vaiven * (k(TARDE['mano']) - k(TARDE['antebrazo'])) * .42)
    lado = u.cross(g).normalized()
    d = (Matrix.Rotation(quiebra, 3, lado) @ g).normalized()
    empuna(m, padres, l, G @ d, R.orto(G @ V((s, -.15, -.25)), (G @ d).normalized()))
    return math.degrees(math.pi - (m['lowerarm_' + l].translation - p).angle(m['hand_' + l].translation - m['lowerarm_' + l].translation))


def corre(nombre, c, R0, padres):
    n = c['n']
    zancada = pie(c, R0)
    N, codos, falta = [], [], 0.
    for i in range(n + 1):
        t = (i % n) / n
        m = tronco(c, R0, padres, t)
        for l, s, fase in (('l', 1, 0), ('r', -1, .5)):
            f, z, g = zancada(t + fase)
            ap = (t + fase) % 1 <= c['apoyo']
            meta = V((s * 10.5, -f, z))
            cad = m['thigh_' + l].translation
            L = sum((R0[a + l].translation - R0[b + l].translation).length for a, b in (('thigh_', 'calf_'), ('calf_', 'foot_')))
            if (meta - cad).length > L * .995:
                q = cad + (meta - cad).normalized() * L * .995
                if ap:
                    falta = max(falta, (q - meta).length)
                meta = q
            P.miembro(m, padres, 'thigh_' + l, 'calf_' + l, 'foot_' + l, meta, V((s * .04, -1, -.5)))
            r = Matrix.Rotation(math.radians(-g), 3, 'X').inverted()              # punta hacia abajo
            P.gira(m, padres, 'foot_' + l, r @ R0['foot_' + l].to_3x3() @ m['foot_' + l].to_3x3().inverted())
            dobla = g if ap else max(0, g) * max(0, 1 - ((t + fase) % 1 - c['apoyo']) / .10)
            P.gira(m, padres, 'ball_' + l, Matrix.Rotation(math.radians(-max(0, dobla)), 3, 'X'))
            codos.append(brazo(c, m, padres, R0, l, s, t + fase))
        N.append(m)
    z = [m['pelvis'].translation.z for m in N]
    print('GIRO_ANIM', nombre, 'codo %.0f a %.0f grados, cadera sube y baja %.1f cm' % (min(codos), max(codos), max(z) - min(z)), flush=True)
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


def encoge(A, largo=1.28):
    """Deshace las piernas largas de giro.py (LARGO): los clips van sobre el esqueleto comun y Unreal los lleva a la malla."""
    z0, z1 = A.data.bones['foot_l'].matrix_local.translation.z, A.data.bones['thigh_l'].matrix_local.translation.z
    if z1 < 90:
        return
    sube = (z1 - z0) * (1 - 1 / largo)
    ARRIBA = ('upperarm', 'lowerarm', 'hand', 'index', 'middle', 'ring', 'pinky', 'thumb', 'clavicle')
    bpy.context.view_layer.objects.active = A
    bpy.ops.object.mode_set(mode='EDIT')
    nuevas = {}
    for b in A.data.edit_bones:
        q = b.matrix.copy()
        z = q.translation.z
        q.translation.z = z - sube if b.name.startswith(ARRIBA) or z > z1 else z if z < z0 else z0 + (z - z0) / largo
        nuevas[b.name] = q
        b.use_connect = False
    for b in A.data.edit_bones:
        k = b.length
        b.matrix = nuevas[b.name]
        b.length = k
    bpy.ops.object.mode_set(mode='OBJECT')


if __name__ == '__main__':
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Giro.blend'))
    sc = bpy.context.scene
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    encoge(A)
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
