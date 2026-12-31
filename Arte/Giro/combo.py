"""Redoble de Giro (clic izquierdo): cuatro golpes de cuerpo entero que se encadenan sin volver a la guardia.

    python Arte/Giro/combo.py [Giro_Combo1 ...]        (necesita Giro.blend)

Es UNA toma continua (TOMA) cortada en cuatro clips. Cada clip empieza en la postura exacta donde el juego corta el anterior (CORTES, los mismos
segundos que GiroJE::CorteCombo en Giro.h) y, si no se pulsa otra vez, sigue hasta la guardia. Coreografia propia: estocada baja, giro a ras de
suelo, tirabuzon en el aire y voltereta con las dos dagas.

El frente es -Y y la izquierda del personaje +X. `alto` lo despega del suelo; yaw, pitch y roll giran el cuerpo entero por la cadera y se acumulan (360 es una vuelta).
Los brazos van por angulos desde el hombro y en el marco del torso, asi la mano dibuja arcos: (az, el, estira, az de la hoja, el de la hoja);
az 0 es delante, 90 hacia su lado y negativo cruza el cuerpo.
"""
import math, sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector as V
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.dont_write_bytecode = True
import ataques as T
G, C, P, R = T.G, T.C, T.P, T.R

GUARDIA = dict(cadera=(0, -2, -9), giro=-10, torso=(12, -8, 0), mira=(-6, 0, 0), alto=0, yaw=0, pitch=0, roll=0, pie_l=(17, -24, 2, 0), pie_r=(-20, 25, -40, 0),
               mano_l=(24, -29, .78, -14, 34), mano_r=(37, -38, .72, -14, 34))


def claves(desde, *pasos):
    """Cada paso hereda lo que no cambia del anterior."""
    s, q = [], dict(desde)
    for t, k in pasos:
        q = dict(q, **k)
        s.append((t, q))
    return s


CORTES = (.24, .52, .88, 1.38)
TOMA = claves(GUARDIA,
    (0, {}),
    # 1. Estocada baja: se enrosca y corta de derecha a izquierda con todo el cuerpo.
    (.05, dict(giro=-42, torso=(16, -34, -8), cadera=(-2, 5, -24), mano_r=(124, 24, .95, 150, 44), mano_l=(-10, -14, .66, -64, 14), pie_l=(18, -34, 2, 8))),
    (.11, dict(giro=10, torso=(42, 12, 12), cadera=(0, -24, -40), mano_r=(40, -6, 1, 12, 0), mano_l=(96, 18, .95, 114, 30), pie_l=(21, -58, 6, 0), pie_r=(-20, 46, -36, 12))),
    (.17, dict(giro=36, torso=(44, 38, 10), cadera=(3, -30, -44), mano_r=(-46, -20, .88, -84, -10), mano_l=(130, 42, .97, 152, 50), pie_r=(-22, 46, -32, 16))),
    (.24, dict(yaw=62, giro=20, torso=(40, 18, 4), cadera=(1, -20, -46), mano_r=(24, -12, .95, 6, -6), mano_l=(112, 20, 1, 124, 22), pie_l=(12, -24, 4, 0), pie_r=(-50, 20, -52, 9))),
    # 2. Giro completo a ras de suelo, con la pierna barriendo y las dos hojas abiertas.
    (.30, dict(yaw=158, giro=0, torso=(32, 4, -8), cadera=(4, -8, -51), mano_r=(88, -4, 1, 72, -2), mano_l=(98, 6, 1, 106, 8), pie_l=(9, -6, 4, 0), pie_r=(-68, -8, -74, 7))),
    (.37, dict(yaw=272, torso=(32, 14, -8), mano_l=(84, 2, 1, 96, 2))),
    (.45, dict(yaw=348, giro=-6, torso=(38, -6, 0), cadera=(0, -8, -46), mano_r=(112, -8, .95, 128, 2), mano_l=(100, -10, .95, 118, 0), pie_l=(16, -24, 4, 0), pie_r=(-34, 26, -44, 3))),
    (.52, dict(alto=5, yaw=360, pitch=10, roll=14, giro=0, torso=(48, 0, 0), cadera=(0, -14, -46), mano_r=(140, -22, .97, 156, -10), mano_l=(140, -22, .97, 156, -10), pie_l=(17, -32, 4, 0), pie_r=(-19, 30, -26, 10))),
    # 3. Tirabuzon: sale tumbado hacia delante y da una vuelta sobre si mismo con los brazos en cruz.
    (.60, dict(alto=12, pitch=52, roll=60, torso=(6, 0, 0), cadera=(0, -6, 0), mano_r=(96, 10, 1, 84, 10), mano_l=(96, 10, 1, 110, 10), pie_l=(10, -4, 2, 14), pie_r=(-12, 40, -4, 22))),
    (.68, dict(alto=26, pitch=82, roll=190, torso=(-14, 0, 0), cadera=(0, 0, 0), mano_r=(90, 6, 1, 76, 6), mano_l=(90, 6, 1, 104, 6), pie_l=(11, -14, 0, 34), pie_r=(-10, 44, 0, 20), mira=(-26, 0, 0))),
    (.79, dict(alto=34, pitch=92, roll=330, torso=(-6, 0, 0), pie_l=(11, 30, 0, 26), pie_r=(-10, 0, 0, 30))),
    (.88, dict(alto=36, pitch=136, roll=360, torso=(34, 0, 0), cadera=(0, 0, -8), mano_r=(70, 40, .85, 60, 70), mano_l=(70, 40, .85, 60, 70), pie_l=(13, -16, 0, 44), pie_r=(-13, -6, 0, 38), mira=(14, 0, 0))),
    # 4. Voltereta recogida y las dos dagas al suelo.
    (.98, dict(alto=40, pitch=250, torso=(58, 0, 0), cadera=(0, 4, -14), mano_r=(34, 74, .75, 60, 96), mano_l=(34, 74, .75, 60, 96), pie_l=(14, -28, 0, 54), pie_r=(-14, -20, 0, 48))),
    (1.09, dict(alto=22, pitch=344, torso=(-10, 0, 0), cadera=(0, -4, -6), mano_r=(20, 92, .95, 24, 128), mano_l=(20, 92, .95, 24, 128), pie_l=(24, -38, 8, 18), pie_r=(-22, 26, -14, 24), mira=(-12, 0, 0))),
    (1.18, dict(alto=0, pitch=360, torso=(56, 0, 0), cadera=(0, -18, -50), mano_r=(10, -10, 1, 4, -26), mano_l=(10, -10, 1, 4, -26), pie_l=(32, -46, 18, 0), pie_r=(-34, 38, -46, 8), mira=(-44, 0, 0))),
    (1.25, dict(torso=(60, 6, 0), cadera=(0, -16, -55), mano_r=(48, -24, .98, 60, -10), mano_l=(40, -24, .98, 50, -14))),
    (1.38, dict(torso=(52, 10, 0), cadera=(0, -13, -51), mano_r=(92, -8, .97, 104, 12), mano_l=(66, -26, .95, 74, -6))),
)
GIRADA = dict(GUARDIA, yaw=360)
# Lo que hace cada golpe si no viene otro detras: (segundos tras el corte, postura).
SALIDA = (
    [(.10, dict(TOMA[4][1], yaw=16, giro=10, cadera=(0, -14, -34), pie_l=(17, -36, 2, 0), pie_r=(-22, 32, -40, 3))), (.34, GUARDIA)],
    [(.10, dict(TOMA[8][1], alto=0, pitch=0, roll=0, torso=(34, 0, 0), cadera=(0, -8, -36), mano_r=(90, -30, .85, 70, 0), mano_l=(80, -28, .85, 50, 4))), (.34, GIRADA)],
    [(.09, dict(TOMA[12][1], pitch=262)), (.18, dict(TOMA[14][1], alto=12, pitch=348, mano_r=(80, 20, .9, 70, 30), mano_l=(80, 20, .9, 70, 30))),
     (.26, dict(TOMA[16][1], cadera=(0, -8, -42), torso=(42, 0, 0), mano_r=(80, -24, .9, 60, 0), mano_l=(80, -24, .9, 60, 0))), (.52, dict(GUARDIA, yaw=360, pitch=360, roll=360))],
    [(.36, dict(GUARDIA, yaw=360, pitch=360, roll=360))],
)
# Lo que llega tarde cada parte, en segundos: manda la cadera y las hojas cierran el gesto.
TARDE = dict(torso=.010, mira=.0, mano_l=.022, mano_r=.022)


def curva(ts, ys, t):
    """Hermite que no se pasa de las claves y que no frena en las intermedias."""
    if t <= ts[0]:
        return ys[0]
    if t >= ts[-1]:
        return ys[-1]
    d = [(b - a) / (v - u) for u, v, a, b in zip(ts, ts[1:], ys, ys[1:])]
    i = next(k for k in range(len(d)) if t <= ts[k + 1])

    def m(k):
        if k in (0, len(d)) or d[k - 1] * d[k] <= 0:
            return 0.
        h0, h1 = ts[k] - ts[k - 1], ts[k + 1] - ts[k]
        return 3 * (h0 + h1) / ((2 * h1 + h0) / d[k - 1] + (h1 + 2 * h0) / d[k])
    h = ts[i + 1] - ts[i]
    x = (t - ts[i]) / h
    return ((2 * x - 3) * x * x + 1) * ys[i] + (3 - 2 * x) * x * x * ys[i + 1] + h * x * ((x - 1) ** 2 * m(i) + x * (x - 1) * m(i + 1))


def en(fin, salida, t):
    """Hasta el corte manda la toma entera. Despues, la salida arranca con la velocidad que traia y la suelta en INERCIA segundos:
    si el juego encadena un cuadro tarde, el cuerpo sigue girando hacia el mismo lado."""
    a = valor(TOMA, t)
    if t <= fin:
        return a
    b, x = valor(salida, t), min(1, (t - fin) / INERCIA)
    w = 1 - x * x * (3 - 2 * x)
    return {k: tuple(v * w + u * (1 - w) for v, u in zip(a[k], b[k])) if isinstance(a[k], tuple) else a[k] * w + b[k] * (1 - w) for k in a}


INERCIA = .06


def valor(ks, t):
    q, ts = {}, [k[0] for k in ks]
    for c, v in ks[0][1].items():
        u = t - TARDE.get(c, 0)
        q[c] = tuple(curva(ts, [k[1][c][j] for k in ks], u) for j in range(len(v))) if isinstance(v, tuple) else curva(ts, [k[1][c] for k in ks], u)
    return q


def rumbo(s, az, el):
    a, e = math.radians(az), math.radians(el)
    return V((s * math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))


def pose(A, k, R0, padres):
    q = dict(G.BASE, mueve=k['cadera'], giro=k['giro'], torso=k['torso'], pie_l=k['pie_l'], pie_r=k['pie_r'])
    f, g, l = k['mira']
    q['mira'] = (f, g - .7 * max(-70, min(70, k['giro'] + k['torso'][1])), l)
    m, _, _ = G.pose(A, q)
    marco = m['spine_04'].to_3x3() @ R0['spine_04'].to_3x3().inverted()
    for l, s in (('l', 1), ('r', -1)):
        az, el, estira, baz, bel = k['mano_' + l]
        # La clavicula acompana al brazo alto.
        sube = max(0, min(1, (el - 10) / 70)) * 22
        P.gira(m, padres, 'clavicle_' + l, marco @ Matrix.Rotation(math.radians(-s * sube), 3, 'Y') @ marco.inverted())
        S = m['upperarm_' + l].translation
        largo = sum((R0[a + l].translation - R0[b + l].translation).length for a, b in (('lowerarm_', 'upperarm_'), ('hand_', 'lowerarm_')))
        P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, S + marco @ rumbo(s, az, el) * largo * min(estira, .985), marco @ V((s * .7, .7, -.6)))
        punta = (marco @ rumbo(s, baz, bel)).normalized()
        n = marco @ V((s * .8, .1, .55))
        n = (n - punta * n.dot(punta)).normalized()
        C.empuna(m, padres, l, n.cross(punta) if l == 'l' else punta.cross(n), n)
    c = m['pelvis'].translation.copy()
    gira = Matrix.Rotation(math.radians(k['yaw']), 4, 'Z') @ Matrix.Rotation(math.radians(k['pitch']), 4, 'X') @ Matrix.Rotation(math.radians(k['roll']), 4, 'Z')
    P.lleva(m, padres, 'pelvis', Matrix.Translation(c + V((0, 0, k['alto']))) @ gira @ Matrix.Translation(-c))
    return m


def tramos():
    """(nombre, claves con el reloj a cero, segundos) de cada clip."""
    ini = 0
    for i, fin in enumerate(CORTES):
        ks = [k for k in TOMA if k[0] <= fin + 1e-6][-2:] + [(fin + t, p) for t, p in SALIDA[i]]
        yield 'Giro_Combo%d' % (i + 1), (fin, ks), ini, ks[-1][0] + .03 - ini
        ini = fin


def prepara():
    bpy.ops.wm.open_mainfile(filepath=str(T.AQUI / 'Giro.blend'))
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    C.encoge(A)
    R0 = {b.name: b.matrix_local.copy() for b in A.data.bones}
    padres = {b.name: b.parent.name if b.parent else None for b in A.data.bones}
    for l, s in (('l', 1), ('r', -1)):
        local = R0['hand_' + l].to_3x3().inverted() @ V((s, 0, 0))
        P.R0_dorso[l] = lambda k, l=l, v=local: k['hand_' + l].to_3x3() @ v
        for g in ('index', 'middle', 'ring', 'pinky'):
            b = '%s_03_%s' % (g, l)
            C.LOCAL[b] = R0[b].to_3x3().inverted() @ (R0[b].translation - R0['%s_02_%s' % (g, l)].translation)
    return A, R0, padres


if __name__ == '__main__':
    pide = [a for a in sys.argv[1:] if a.startswith('Giro_')]
    A, R0, padres = prepara()
    for nombre, ks, ini, dura in tramos():
        if pide and nombre not in pide:
            continue
        n = round(dura * 60)
        T.LEJOS[0] = 0.
        N = [pose(A, en(*ks, ini + i / 60), R0, padres) for i in range(n + 1)]
        bajo = min((m[b].translation.z - R0[b].translation.z, i) for i, m in enumerate(N) for b in ('ball_l', 'ball_r', 'foot_l', 'foot_r'))
        print('GIRO_COMBO %s %.2f s, pierna corta %.1f, suelo %.1f en %d, mano mas baja %.0f' % (nombre, n / 60, T.LEJOS[0], *bajo, min(m['hand_' + l].translation.z for m in N for l in 'lr')), flush=True)
        R.escribir(A, nombre, N, R0, padres)
        G.exporta(A, nombre, n)
    print('GIRO_COMBO_OK')
