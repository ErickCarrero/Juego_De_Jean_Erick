"""Ataques y gestos de Giro. Se corre despues de giro.py. Las posturas se escriben como en Arte/Vado/golpes.py.

    python Arte/Giro/ataques.py [clip ...]        (necesita Giro.blend)

Punto de la mano en centimetros: el frente es -Y y la izquierda del personaje +X. `punta` es hacia donde mira la vara.
"""
import math, sys
from pathlib import Path
from types import SimpleNamespace
import bpy
from mathutils import Matrix, Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI))
sys.dont_write_bytecode = True
import carrera as C
sys.path.insert(0, str(AQUI.parent / 'Vado'))
import golpes as G
P, R = C.P, C.R
G.AQUI = AQUI
LEJOS = [0.]


def miembro(m, padres, a, b, c, meta, codo):
    """Como el de Vado, pero si la pierna no llega el pie se acerca a la cadera."""
    S = m[a].translation
    largo = .995 * ((m[b].translation - S).length + (m[c].translation - m[b].translation).length)
    if (meta - S).length > largo:
        LEJOS[0] = max(LEJOS[0], (meta - S).length - largo)
        meta = S + (meta - S).normalized() * largo
    P.miembro(m, padres, a, b, c, meta, codo)


G.P = SimpleNamespace(gira=P.gira, lleva=P.lleva, miembro=miembro, mano=lambda m, padres, l, d, dorso, cierra: C.empuna(m, padres, l, d, dorso))


def vara(l, punto, codo, punta, dorso):
    p, n = V(punta).normalized(), V(dorso)
    n = (n - p * n.dot(p)).normalized()
    d = n.cross(p) if l == 'l' else p.cross(n)
    return (punto, codo, tuple(d), tuple(n), 60)


def postura(base, **k):
    q = dict(base)
    for l in 'lr':
        if 'mano_' + l in k:
            k['mano_' + l] = vara(l, *k['mano_' + l])
    q.update(k)
    return q


GUARDIA = postura(G.BASE, mueve=(0, -2, -9), giro=-10, torso=(12, -8, 0), mira=(-6, 14, 0), pie_l=(17, -24, 2, 0), pie_r=(-20, 25, -40, 0),
                  mano_l=((34, -36, 118), (.8, .5, -.8), (-.25, -.80, .55), (1, -.1, .2)), mano_r=((-36, -24, 116), (-.8, .6, -.8), (.25, -.80, .55), (-1, -.1, .2)))
# Redoble: baqueta derecha, baqueta izquierda y las dos juntas.
ALZA_R = postura(GUARDIA, giro=-28, torso=(2, -26, 4), mira=(0, 48, 0), mueve=(-1, 4, -7), mano_r=((-38, 4, 172), (-1, .4, -.3), (-.1, .55, .85), (-1, .1, .1)))
PEGA_R = postura(GUARDIA, giro=18, torso=(22, 24, 0), mira=(-10, -36, 0), mueve=(1, -15, -14), pie_r=(-19, 20, -28, 4), mano_r=((-10, -66, 118), (-1, .1, -.4), (.15, -.95, -.25), (-.75, -.1, .6)),
                 mano_l=((38, 6, 126), (.8, 1, -.2), (.1, -.3, .95), (1, .1, .1)))
ALZA_L = postura(GUARDIA, giro=16, torso=(4, 24, -4), mira=(0, -36, 0), mueve=(1, -5, -8), mano_l=((38, 2, 172), (1, .4, -.3), (.1, .55, .85), (1, .1, .1)), mano_r=((-32, -20, 112), (-.8, .8, -.5), (.2, -.8, .5), (-1, 0, .2)))
PEGA_L = postura(GUARDIA, giro=-24, torso=(22, -22, 0), mira=(-10, 40, 0), mueve=(-1, -15, -13), mano_l=((10, -66, 118), (1, .1, -.4), (-.15, -.95, -.25), (.75, -.1, .6)),
                 mano_r=((-38, 8, 126), (-.8, 1, -.2), (-.1, -.3, .95), (-1, .1, .1)))
ALZA_2 = postura(GUARDIA, giro=0, torso=(-14, 0, 0), mira=(4, 0, 0), mueve=(0, 6, -2), pie_l=(17, -18, 4, 6), mano_l=((21, 2, 194), (1, .1, .2), (-.05, .75, .6), (1, .1, 0)), mano_r=((-21, 2, 194), (-1, .1, .2), (.05, .75, .6), (-1, .1, 0)))
PEGA_2 = postura(GUARDIA, giro=0, torso=(38, 0, 0), mira=(-26, 0, 0), mueve=(0, -20, -26), pie_l=(18, -36, 4, 0), pie_r=(-19, 28, -30, 7), mano_l=((14, -70, 82), (1, .3, .1), (-.1, -.90, -.40), (.75, -.1, .6)),
                 mano_r=((-14, -70, 82), (-1, .3, .1), (.1, -.90, -.40), (-.75, -.1, .6)))
# Punta de lanza: las dos varas van en la derecha; la izquierda acompana.
CARGA = postura(GUARDIA, giro=-46, torso=(8, -34, 0), mira=(0, 74, 0), mueve=(-2, 10, -20), pie_l=(16, -34, 0, 0), pie_r=(-22, 32, -62, 0), mano_r=((-30, 34, 126), (-.6, 1, -.2), (.12, -1, .05), (-.7, 0, .7)), mano_l=((14, -52, 128), (1, .2, -.5), (-.4, -.6, .7), (.8, -.6, .1)))
CLAVA = postura(GUARDIA, giro=34, torso=(26, 26, 0), mira=(-20, -54, 0), mueve=(1, -20, -30), pie_l=(16, -46, 2, 0), pie_r=(-18, 46, -34, 14), mano_r=((-6, -78, 122), (-1, 0, -.5), (.02, -1, 0), (-.6, 0, .8)), mano_l=((44, 26, 108), (.7, 1, 0), (.2, .7, -.6), (.9, 0, .4)))
# Quiebro: casi tumbado hacia delante, como un salto de chispa.
QUIEBRA = postura(G.BASE, mueve=(0, -16, -24), torso=(38, 0, 0), mira=(-30, 0, 0), pie_l=(15, -34, 4, 6), pie_r=(-15, 42, -6, 16), mano_l=((44, 22, 100), (.8, .8, 0), (.28, .95, -.12), (.25, 0, 1)), mano_r=((-44, 22, 100), (-.8, .8, 0), (-.28, .95, -.12), (-.25, 0, 1)))
# Taladro: recto, la lanza hacia abajo entre las dos manos. Gira sobre si mismo.
BARRENA = postura(G.BASE, mueve=(0, 0, 10), torso=(10, 0, 0), mira=(24, 0, 0), pie_l=(8, 4, 4, 34), pie_r=(-9, 16, -4, 48), mano_r=((-6, -34, 92), (-1, .2, .1), (.02, -.06, -1), (-.5, -.85, 0)), mano_l=((6, -34, 116), (1, .2, .1), (.02, .06, 1), (.5, -.85, 0)))
PLANTA = postura(GUARDIA, giro=6, torso=(36, 6, 0), mira=(-28, -8, 0), mueve=(0, -6, -46), pie_l=(24, -32, 14, 0), pie_r=(-21, 32, -18, 6), mano_r=((-6, -50, 46), (-1, .3, .2), (.03, -.18, -1), (-.5, -.85, 0)), mano_l=((58, 10, 92), (.6, 1, .3), (.7, .2, .5), (.6, 0, .8)))
HERIDA = postura(GUARDIA, torso=(-12, 14, 6), mira=(8, -16, 8), mueve=(0, 9, -10), mano_l=((52, -14, 124), (.8, 1, -.3), (.5, -.5, .7), (1, 0, .2)), mano_r=((-52, -8, 118), (-.8, 1, -.3), (-.5, -.5, .7), (-1, 0, .2)))
ARRANCA = postura(GUARDIA, giro=0, torso=(30, 0, 0), mira=(-24, 0, 0), mueve=(0, -8, -34), pie_l=(15, -30, 4, 0), pie_r=(-16, 40, -6, 12), mano_l=((46, 8, 84), (.8, .9, 0), (.28, .95, -.12), (.3, 0, 1)), mano_r=((-46, 8, 84), (-.8, .9, 0), (-.28, .95, -.12), (-.3, 0, 1)))

GOLPE = (PEGA_R, PEGA_L, PEGA_2, CLAVA, PLANTA)
CLIPS = {
    'Giro_Golpe': [(0, GUARDIA), (.07, ALZA_R), (.13, PEGA_R), (.21, PEGA_R), (.42, GUARDIA)],
    'Giro_GolpeIzq': [(0, GUARDIA), (.07, ALZA_L), (.13, PEGA_L), (.21, PEGA_L), (.42, GUARDIA)],
    'Giro_Redoble': [(0, GUARDIA), (.12, ALZA_2), (.20, PEGA_2), (.34, PEGA_2), (.62, GUARDIA)],
    'Giro_Lanza': [(0, GUARDIA), (.12, CARGA), (.18, CARGA), (.24, CLAVA), (.46, CLAVA), (.72, GUARDIA)],
    'Giro_Quiebro': [(0, GUARDIA), (.05, QUIEBRA), (.18, QUIEBRA), (.36, GUARDIA)],
    'Giro_Taladro': [(0, GUARDIA), (.10, BARRENA), (1.5, BARRENA)],
    'Giro_Impacto': [(0, BARRENA), (.05, PLANTA), (.26, PLANTA), (.60, GUARDIA)],
    'Giro_Herida': [(0, GUARDIA), (.06, HERIDA), (.14, HERIDA), (.36, GUARDIA)],
    'Giro_Arranca': [(0, GUARDIA), (.14, ARRANCA), (.24, ARRANCA), (.40, GUARDIA)],
}


def en(claves, t):
    for (t0, a), (t1, b) in zip(claves, claves[1:]):
        if t <= t1:
            x = (t - t0) / (t1 - t0)
            return G.lerp(a, b, x ** 1.7 if any(b is g for g in GOLPE) and a is not b else x * x * (3 - 2 * x))
    return claves[-1][1]


if __name__ == '__main__':
    pide = [a for a in sys.argv[1:] if a.startswith('Giro_')]
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Giro.blend'))
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    R0 = {b.name: b.matrix_local.copy() for b in A.data.bones}
    padres = {b.name: b.parent.name if b.parent else None for b in A.data.bones}
    for l, s in (('l', 1), ('r', -1)):
        local = R0['hand_' + l].to_3x3().inverted() @ V((s, 0, 0))
        P.R0_dorso[l] = lambda k, l=l, v=local: k['hand_' + l].to_3x3() @ v
        for g in ('index', 'middle', 'ring', 'pinky'):
            b = '%s_03_%s' % (g, l)
            C.LOCAL[b] = R0[b].to_3x3().inverted() @ (R0[b].translation - R0['%s_02_%s' % (g, l)].translation)
    for nombre, claves in CLIPS.items():
        if pide and nombre not in pide:
            continue
        n = round(claves[-1][0] * 60)
        N, corto, LEJOS[0] = [], 0, 0.
        for i in range(n + 1):
            m, _, f = G.pose(A, en(claves, i / 60))
            if nombre == 'Giro_Taladro':
                gira = Matrix.Rotation(-math.tau * 3.5 * max(0, i / 60 - .04), 4, 'Z')
                P.lleva(m, padres, 'pelvis', gira)
            N.append(m)
            corto = max(corto, f)
        bajo = min(m[b].translation.z - R0[b].translation.z for m in N for b in ('ball_l', 'ball_r'))
        print('GIRO_ATAQUE %s %.2f s, brazo corto %.1f cm, pierna corta %.1f, suelo %.1f' % (nombre, n / 60, corto, LEJOS[0], bajo), flush=True)
        R.escribir(A, nombre, N, R0, padres)
        G.exporta(A, nombre, n)
    print('GIRO_ATAQUES_OK')
