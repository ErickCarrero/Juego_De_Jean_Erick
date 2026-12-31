"""Criaturas de Saldo Final por piezas rígidas. Cada pieza nace en su articulación; ClienteSaldo.cpp las mueve.
Medidas del humanoide (cm): cadera 84, hombro (±22, 50 sobre la cadera), cuello 60, brazo 28, muslo (±11, -6) 34, espinilla 38."""
from base import *


def mano(p, x=0, z=-29, e=1.0, mat='Piel'):
    n = {'m': ((x, 0, z + 8), 3.1 * e), 'a': ((x + 1, 0, z), (3.4 * e, 4.6 * e)), 'b': ((x + 2, 0, z - 5 * e), (2.6 * e, 4.8 * e))}; ar = [('m', 'a'), ('a', 'b')]
    for i in range(4):
        q = (i - 1.5) * 2.5 * e; n['f%d' % i] = ((x + 3.6 * e, q, z - 11 * e + abs(i - 1.5)), 1.35 * e); n['g%d' % i] = ((x + 7.4 * e, q * 1.12, z - 15.5 * e + abs(i - 1.5)), 1.1 * e); n['h%d' % i] = ((x + 8.6 * e, q * 1.15, z - 20 * e), .75 * e); ar += [('b', 'f%d' % i), ('f%d' % i, 'g%d' % i), ('g%d' % i, 'h%d' % i)]
    n['u'] = ((x + 5 * e, -5.4 * e, z - 3 * e), 1.5 * e); n['v'] = ((x + 8 * e, -6 * e, z - 8 * e), 1.0 * e); ar += [('a', 'u'), ('u', 'v')]
    org(p, n, ar, mat, 1, .2)


def torso(nombre, tipo, gordo=1.0, ropa='Ropa', ropab='RopaB'):
    p = Pieza(nombre); g = gordo
    loft(p, [(-13, 0, 14 * g, 17 * g), (-6, 0, 15.5 * g, 18.5 * g), (4, .5, 15 * g, 18 * g), (18, 1.5, 14.5 * g, 18.5 * g), (34, 1, 14.5 * (1 + g) / 2, 20.5), (46, -1, 12.5, 20), (53, -1.5, 9.5, 14.5), (58, -.5, 7, 7.6)], ropa, 28, 5, 1.3)
    loft(p, [(-20, 0, 13 * g, 16 * g), (-12, 0, 14.5 * g, 17.6 * g), (-6, 0, 13 * g, 16 * g)], 'Pantalon', 24, 3, .6)
    for s in (-1, 1): bola(p, (-1, s * 19, 47.5), 8.6, ropa, (.95, 1, 1.02), 12)
    p.torno((0, 0, -11), [(14.3 * g, -2), (15.6 * g, -2.6), (16.2 * g, 0), (15.6 * g, 3), (14.4 * g, 3.4)], ropab, 28) if tipo != 'traje' else None
    if tipo == 'sudadera':
        with p.en((-3, 0, 55), (0, -24, 0)): p.torno((0, 0, 0), [(8.5, -4), (13, -6), (16, -2), (14.5, 4), (10, 7), (8, 4)], ropa, 24)
        loft(p, [(2, 12.5 * g, 4.5, 11.5), (8, 13.6 * g, 4.6, 11), (15, 13.4 * g, 4, 8)], ropa, 16, 3, .5, 3)
        for s in (-1, 1): p.tubo([(10.5, s * 4, 53), (14.5, s * 4.6, 44), (15.6, s * 4.8, 33)], .55, 'Papel', 6); bola(p, (15.7, s * 4.8, 32.4), .95, 'Metal', n=6)
        celda(p, (15.3, 0, 27), (1.2, 15, 12), 0, rot=(0, 4, 0), plano=True)
    elif tipo == 'rayas':
        for z, cx, rx, ry in ((2, .4, 15.1, 18), (12, 1.1, 14.6, 18.3), (22, 1.4, 14.5, 18.9), (32, 1.1, 14.5, 20.3)):
            k = g if z < 30 else (1 + g) / 2; loft(p, [(z - 3, cx, rx * k - .5, ry * k - .5), (z - 2.2, cx, rx * k + 1.5, ry * k + 1.5), (z + 2.2, cx, rx * k + 1.5, ry * k + 1.5), (z + 3, cx, rx * k - .5, ry * k - .5)], ropab, 28, 2, 1.3)
        p.torno((0, 0, 55), [(8, -3), (10.6, -3), (11.2, 1), (9.4, 5), (7.8, 4)], ropab, 20)
    elif tipo == 'chaleco':
        for s in (-1, 1):
            loft(p, [(-4, 9 * g, 7.8 * g, 7.4 * g, s * 9.4 * g), (16, 9.6 * g, 7.6 * g, 7.6 * g, s * 9.6 * g), (34, 8.4, 7.4, 7.8, s * 9.8), (48, 4.4, 7, 5.4, s * 9.6)], ropab, 16, 3, .5, 3.4)
            for z in (4, 26): p.caja((16.4 * g if z < 9 else 16, s * 10 * g, z), (3.6, 8.6, 8.4), ropab, 1.2, rot=(0, 3, 0)); p.caja((18 * g if z < 9 else 17.6, s * 10 * g, z + 3.4), (1, 8.9, 2.6), ropab, .4)
        p.caja((16.6, -9.8, 39), (1, 8, 4.4), 'Papel', .3, rot=(0, 10, 0))
        p.torno((0, 0, 55), [(7.6, -3), (9.6, -2.6), (9.8, 2), (8, 3)], ropa, 20)
    elif tipo == 'delantal':
        loft(p, [(-14, 14.2, 2.4, 13), (6, 15.2, 2.2, 12.6), (26, 14.6, 2.1, 9.6), (42, 11.6, 2, 7.2)], ropab, 18, 4, .4, 3.6); p.caja((17.4, 0, 6), (2, 15, 9), ropab, .9)
        for s in (-1, 1): p.tubo([(11.6, s * 6.6, 41), (6, s * 9, 53), (-4, s * 7, 55)], 1, ropab, 8)
        F = [[((r + (1.7 if i % 2 else -1.3) * k) * cos(tau * i / 36), (r + (1.7 if i % 2 else -1.3) * k) * 1.12 * sin(tau * i / 36), z) for i in range(36)] for r, z, k in ((15, -8, 0), (18, -18, .8), (22, -30, 1.4), (24.5, -40, 1.9))]; p.piel(F, 'RopaB', tapas=False); p.piel([[(x * .97, w * .97, z) for x, w, z in f] for f in F[::-1]], 'RopaB', tapas=False)
        bola(p, (13.6, 5.2, 36), 2.6, 'Rojo', (.4, 1, 1), 8)
    elif tipo == 'traje':
        for s in (-1, 1):
            loft(p, [(-16, 4 * g, 12.6 * g, 9.6 * g, s * 9 * g), (4, 5, 11.4 * g, 9.2 * g, s * 9.6 * g), (26, 5, 10.6, 9.4, s * 10), (46, 2, 9.4, 7, s * 10)], ropab, 18, 3, .4, 3); p.losa([(12.6, s * 1.2), (14.2, s * 7), (13.6, s * 7.4), (12, s * 1.6)], 28, 52, ropab)
        p.caja((14.4, 0, 30), (1.4, 5, 30), 'Rojo', .5, rot=(0, 4, 0)); p.caja((14.2, 0, 47), (2.6, 4.4, 4), 'Rojo', .9); bola(p, (15.8, 0, 6), 1, 'Oro', n=6)
    # hongos que rompen la tela
    q = random.Random(len(nombre) * 7)
    for k in range(4): a = 2.2 + k * .55; seta(p, (-13.6 * g * abs(cos(a)) - 1, 17 * sin(a), 26 + k * 6), 5, q.uniform(3, 5.4), incl=(-50 * sin(a), -55), semilla=k, pecas=0, n=12)
    return p


def brazo(nombre, ropa='Ropa', g=1.0):
    p = Pieza(nombre); loft(p, [(3, 0, 6.2 * g, 6.6 * g), (-2, 0, 7.4 * g, 7.4 * g), (-12, 0, 6.6 * g, 6.6 * g), (-22, 0, 5.8 * g, 5.8 * g), (-30, .5, 5.6 * g, 5.6 * g), (-33, .5, 3.4 * g, 3.4 * g)], ropa, 18, 4, 1.1); return p


def ante(nombre, ropa='Ropa', puno='RopaB', g=1.0, roto=True):
    p = Pieza(nombre); loft(p, [(4, 0, 3.6 * g, 3.6 * g), (0, 0, 5.7 * g, 5.7 * g), (-9, 0, 5.3 * g, 5.3 * g), (-17, 0, 5.4 * g, 5.4 * g)], ropa, 18, 4, .9, tapas=True)
    p.torno((0, 0, -18), [(4.4 * g, 2), (5.8 * g, 2), (5.9 * g, -1.4), (4 * g, -2)], puno, 18); mano(p, 0, -28 - 1 * g, g)
    if roto: seta(p, (-4.6 * g, 0, -6), 3, 3.6, incl=(0, -80), semilla=3, pecas=0, n=12); seta(p, (-3.6 * g, 3, -11), 2.4, 2.4, incl=(-40, -80), semilla=5, pecas=0, n=12)
    return p


def pierna(p, g, mat): loft(p, [(4, 0, 6 * g, 6 * g), (-1, 0, 9.4 * g, 9.4 * g), (-14, .6, 8.6 * g, 8.8 * g), (-28, .8, 7.2 * g, 7.4 * g), (-36, .6, 6.4 * g, 6.6 * g), (-39, .4, 4 * g, 4 * g)], mat, 20, 4, 1.1)


def espinilla(p, g, mat, zapato='Zapato', mat_z=None):
    loft(p, [(4, .4, 4 * g, 4 * g), (0, .6, 6.7 * g, 6.9 * g), (-12, -.6, 6.6 * g, 6.8 * g), (-26, -.4, 6.4 * g, 6.6 * g), (-33, 0, 7.2 * g, 7.2 * g), (-34.5, 0, 6.6 * g, 6.6 * g)], mat, 20, 4, 1.2)
    F = []
    for x, w, h in ((-7.5, 3.5, 5), (-6, 5, 8.5), (-1, 5.4, 9.6), (5, 5.6, 8.2), (11, 6, 6.6), (16, 5.6, 5.4), (19, 3.6, 3.6)): F.append([(x * g, w * g * copysign(abs(cos(a)) ** .8, cos(a)), -43 + max(0, h * g * sin(a) * .62 + h * g * .42)) for a in [tau * i / 16 for i in range(16)]])
    p.piel(F, zapato); p.losa([(x * g, s * w * g) for s, k in ((1, 1), (-1, -1)) for x, w in ((-8, 4.4), (-4, 5.9), (4, 6), (11, 6.5), (17, 5.8), (20, 3.4))[::k]], -44, -42, 'Goma')


def cabeza(nombre, ojos='Ojo', boca=0, mujer=False, n=1):
    """origen en el cuello; ojos hacia +X."""
    p = Pieza(nombre); q = random.Random(n)
    loft(p, [(-5, 0, 5.6, 6), (2, .4, 5.4, 5.8), (7, 2, 8, 8), (12, 2.6, 11, 10.6), (19, 2, 12.6, 12.6), (27, .6, 12.8, 13), (33, 0, 11.6, 12)], 'Piel', 26, 5, 1.1, 2.1)
    for s in (-1, 1):
        ex, ey, ez = 12.2, s * 5.3, 21.5 + s * .5
        bola(p, (ex - .6, ey, ez), 4.3, 'Boca', (.6, 1, 1.12), 10); p.aro((ex - .1, ey, ez), 4.2, .9, 'Piel', 'x', 16, 6, (0, 0, s * 14)); bola(p, (ex + 1.2, ey * .98, ez - .2), 1.9, ojos, (.7, 1, 1), 8)
        bola(p, (ex - .8, ey * 1.02, ez + 4.6), 4.2, 'Piel', (.7, 1.2, .5), 8, (s * -14, 0, 0)); bola(p, (9.4, s * 8, 14), 3.4, 'Piel', (.8, .8, .9), 8)
    bola(p, (14.4, 0, 17), 1.7, 'Piel', (.8, 1, 1.4), 8)
    bw, bh = ((5.4, 2.6), (4.2, 5.2), (6.8, 3.2))[boca]; bola(p, (11.8, 0, 11.2 - boca % 2), 1, 'Boca', (2.6, bw, bh), 10)
    for i in range(5):
        a = (i - 2) / 2.5; h = q.uniform(1.4, 2.6)
        for up in (1, -1):
            if q.random() < .8: p.caja((14.0 - abs(a) * 1.4, a * bw * .8, 11.2 - boca % 2 + up * (bh * .78 - h * .3) * sqrt(max(.1, 1 - a * a * .7))), (1.2, 1.7, h), 'Diente', .35, 1, rot=(0, 0, a * 24))
    for k in range(3): a = 1.3 + k * .9; seta(p, (9.8 * cos(a), 11.6 * sin(a), 12 + 4 * k), 3, 2.6 + k * .4, incl=(-60 * sin(a), -60 * -cos(a)), semilla=n + k, pecas=0, n=12)
    return p


def gorros():
    r = []
    for i, (rr, h, ca, pe, pu, on) in enumerate(((27, 22, .16, 12, 0, .035), (34, 12, .2, 14, -.12, .06), (21, 32, .1, 9, .3, .05), (29, 19, .34, 11, .05, .09))):
        p = Pieza('SM_S_Gorro%d' % i); sombrero(p, rr, h, z=0, caida=ca, pecas=pe, punta=pu, semilla=i + 3, ondas=on)
        for k in range(3): a = 1 + k * 2 + i; seta(p, (rr * .5 * cos(a), rr * .5 * sin(a), h * .66), 5, 4 + k, incl=(-20 * sin(a), 20 * cos(a)), semilla=k + i, pecas=3, n=14)
        r.append(p)
    return r


def carro(p, lleno=True, viejo=True, asa='Rojo'):
    """Carrito de súper: frente +X, 95 x 58 x 100, ruedas en z = 0."""
    a, b, x0, x1, zt, zb = 28, 23, -42, 50, 100, 55; A = [(x0, -a, zt + 4), (x0, a, zt + 4), (x1, b, zt - 8), (x1, -b, zt - 8)]; B = [(x0 + 5, -a * .85, zb), (x0 + 5, a * .85, zb), (x1 - 12, b * .8, zb), (x1 - 12, -b * .8, zb)]; Q = lambda u, v, t: tuple(u[i] + (v[i] - u[i]) * t for i in range(3)); j = {0: (0, 1), 1: (1, 2), 2: (2, 3), 3: (3, 0)}
    for K, r in ((A, 1.7), (B, 1.3)): p.tubo(K + [K[0]], r, 'Metal', 8)
    for i in range(4):
        n = 9 if i % 2 else 6
        for k in range(n + 1): p.tubo([Q(A[i], A[(i + 1) % 4], k / n), Q(B[i], B[(i + 1) % 4], k / n)], .55, 'Metal', 5, tapas=False)
        for t in (.3, .62): p.tubo([Q(A[i], B[i], t), Q(A[(i + 1) % 4], B[(i + 1) % 4], t)], .6, 'Metal', 5, tapas=False)
    for k in range(7): w = -20 + k * 6.6; p.tubo([(x0 + 5, w, zb), (x1 - 12, w * .94, zb)], .5, 'Metal', 5, tapas=False)
    for s in (-1, 1):
        p.tubo([(x0, s * a, zt + 4), (x0 - 13, s * a, zt + 12)], 1.5, 'Metal', 8); p.tubo([(x0 + 5, s * a * .85, zb), (x0 + 2, s * 25, 20), (x1 - 8, s * 21, 17)], 1.6, 'Metal', 8, codo=6)
        for x in (x0 + 2, x1 - 10): p.cil((x, s * 23.5, 7), 7, 3.6, 'Goma', 'y', .8, 16); p.cil((x, s * 23.5, 7), 3, 4.4, 'Metal', 'y', .4, 10); p.caja((x, s * 23.5, 14), (5, 6.5, 5), 'Metal', .8)
    p.tubo([(x0 - 13, -a - 2, zt + 12), (x0 - 13, a + 2, zt + 12)], 2.5, asa, 10); p.tubo([(x0 + 5, -20, 21), (x0 + 5, 20, 21)], 1.2, 'Metal', 6); celda(p, (x0 - 1.4, 0, zt - 6), (1, 26, 13), 5, rot=(0, 0, 180), plano=True)
    if lleno:
        q = random.Random(8)
        for i in range(15):
            x, w, z = -28 + i * 5 % 58, (i * 7 % 5 - 2) * 8, zb + 12 + 11 * (i // 5)
            if i % 3 == 0: lata(p, (x, w, z - 8), 6, 17, i, (q.uniform(-40, 40), q.uniform(-40, 40), 0))
            else: celda(p, (x, w, z), (13, 16, 22), i, rot=(q.uniform(-35, 35), q.uniform(-35, 35), i * 50))
    if viejo: seta(p, (30, 18, 92), 8, 7, semilla=4, n=16, pecas=4); seta(p, (24, 21, 90), 6, 4.6, semilla=6, n=12, pecas=2)


def bolsa(p, c, mat, i, e=1, yaw=0):
    with p.en(c, (0, 0, yaw), e):
        p.caja((0, 0, -36), (15, 32, 40), mat, 1, afina=(1.05, 1.02)); p.caja((0, 0, -15.6), (13.5, 30.5, .8), 'Boca', .1); celda(p, (7.9, 0, -37), (.8, 22, 22), i, plano=True)
        for s in (-1, 1): p.tubo([(s * 6, -8, -17), (s * 4, -7, -4), (0, 0, 1), (s * 4, 7, -4), (s * 6, 8, -17)], .7, 'Papel', 6, codo=5)


def cuerpos():
    r = [torso('SM_S_Torso0', 'sudadera'), torso('SM_S_Torso1', 'rayas'), torso('SM_S_Torso2', 'chaleco'), torso('SM_S_Torso3', 'delantal'), torso('SM_S_Torso4', 'rayas', 1.5)]
    r += [brazo('SM_S_Brazo'), ante('SM_S_Ante'), brazo('SM_S_BrazoG', g=1.35), ante('SM_S_AnteG', g=1.3)]
    for n, g in (('', 1), ('G', 1.3)):
        p = Pieza('SM_S_Muslo' + n); pierna(p, g, 'Pantalon'); r.append(p); p = Pieza('SM_S_Pierna' + n); espinilla(p, g, 'Pantalon'); r.append(p)
    return r + [cabeza('SM_S_Cabeza0', boca=0, n=1), cabeza('SM_S_Cabeza1', boca=1, n=2), cabeza('SM_S_Cabeza2', boca=2, n=5), cabeza('SM_S_CabezaR', 'OjoRojo', 2, n=9)]


# ---- maniquíes: las mismas piezas sirven para el decorado (pose fija) y para el que se mueve
def m_torso(p, k):
    loft(p, [(-16, 0, 11, 15.5), (-6, 0, 11.6, 16.4), (8, .6, 9.4, 12.6), (20, 1, 10.4, 14), (34, 1.6, 11.6, 17.4), (46, 0, 9.6, 17.6), (53, -.6, 6.4, 9), (60, 0, 4.8, 5)], 'Maniqui', 26, 5, 0, 2.2)
    for s in (-1, 1): bola(p, (0, s * 18.4, 48), 6.6, 'Maniqui', n=12)
    p.torno((0, 0, 60), [(4.9, -.6), (5.6, -.4), (5.6, .6), (4.9, .8)], 'Metal', 18)
    T_ = ('Tela', 'TelaAzul', 'TelaMostaza', 'TelaVerde')[k]
    loft(p, [(-19, 0, 14, 18.6), (-8, 0, 13.4, 18), (8, .8, 11, 14.6), (20, 1.2, 12, 16), (34, 1.8, 13.2, 19), (46, 0, 11, 19), (53, -.6, 7.8, 11.6)], T_, 28, 5, .9, 2.3)
    for s in (-1, 1): bola(p, (0, s * 18.6, 47.6), 8.2, T_, n=12)
    if k == 0:
        for s in (-1, 1): p.piel([[(12.4, s * .6, 20), (13.4, s * 7, 34), (9.6, s * 8.4, 52), (8.6, s * 4, 53)], [(13.6, s * .6, 19.5), (15.2, s * 7.6, 34), (11, s * 9.2, 53.4), (9.6, s * 4, 54)]], 'Oscuro')
        p.caja((14.4, -8.6, 37), (1, 6, 1.6), 'Papel', .3)
    elif k == 1: p.torno((0, 0, 53), [(7, -4), (12, -5), (13, -1), (9, 4), (6.4, 3)], 'TelaClara', 22); p.tubo([(11, 4, 50), (14.8, 5, 36), (14, 5.4, 18)], 3, 'TelaClara', 10)
    elif k == 2: p.torno((0, 0, -8), [(13.6, -2.4), (14.6, -2), (14.6, 2), (13.6, 2.4)], 'Oscuro', 26); bola(p, (14.4, 0, -8), 2.6, 'Oro', (.5, 1, 1), 8)
    else:
        F = [[((r_ + (1.6 if i % 2 else -1.2) * q) * cos(tau * i / 36), (r_ + (1.6 if i % 2 else -1.2) * q) * 1.18 * sin(tau * i / 36), z) for i in range(36)] for r_, z, q in ((12.4, -2, 0), (15, -18, .8), (19, -36, 1.4), (22, -52, 2))]; p.piel(F, T_, tapas=False); p.piel([[(x * .96, w * .96, z) for x, w, z in f] for f in F[::-1]], T_, tapas=False)


def m_cabeza(p, viva=False):
    loft(p, [(-3, 0, 4.7, 4.9), (4, .4, 4.6, 4.8), (8, 2, 7, 6.6), (13, 2.6, 9.6, 8.4), (20, 2, 11.4, 9.8), (28, 0, 11.2, 10), (34, -.8, 7.6, 7), (36.4, -.8, 2, 2)], 'Maniqui', 26, 6, 0, 2.05)
    p.piel([[(12.0, -.5, 24), (12.9, 0, 24), (12, .5, 24)], [(12.8, -1, 18.6), (15, 0, 17.6), (12.8, 1, 18.6)], [(12, -1, 16.6), (12.6, 0, 16.2), (12, 1, 16.6)]], 'Maniqui')
    for s in (-1, 1): bola(p, (11.7, s * 4.2, 22.4), 2.3, 'Maniqui', (.5, 1.1, .5), 8)
    bola(p, (11.8, 0, 12.8), 1.9, 'Maniqui', (.7, 1.3, .5), 8)
    if viva:                                   # la cáscara se abre y asoma el hongo
        bola(p, (9.8, 0, 12), 3, 'Boca', (1.1, 1.2, 1.5), 10); [bola(p, (11.5, s * 4.2, 22.2), 2.5, 'Boca', (.6, 1, .8), 8) for s in (-1, 1)]; [bola(p, (12.8, s * 4.2, 22.2), .9, 'OjoRojo', n=6) for s in (-1, 1)]
        for i in range(5): p.caja((12.6, (i - 2) * 1.2, 14.6 - abs(i - 2) * .3), (.8, .8, 1.6), 'Diente', .2, 1)
        sombrero(p, 15, 11, 'Pecas', z=33, pecas=6, semilla=12, ondas=.12); seta(p, (-7, 7, 28), 6, 6, 'Pecas', (-50, -30), 3, n=14); seta(p, (-6, -8, 24), 6, 4.6, 'Pecas', (55, -30), 4, n=12)
        p.tubo([(11.8, 1, 26), (11.6, 2.4, 29), (10, 1.4, 32)], .35, 'Boca', 5); p.tubo([(11, -5, 25), (10.4, -7, 28), (8.4, -6.4, 31)], .3, 'Boca', 5)


def m_brazo(p, k): loft(p, [(4, 0, 4, 4), (0, 0, 5.2, 5.2), (-14, 0, 4.4, 4.4), (-27, 0, 3.8, 3.8), (-30, 0, 2.6, 2.6)], 'Maniqui', 16, 4, 0, 2); k in (0, 1, 2) and loft(p, [(4, 0, 5, 5), (0, 0, 6.8, 6.8), (-14, 0, 6, 6), (-28, 0, 5.4, 5.4), (-30, 0, 4.4, 4.4)], ('Tela', 'TelaAzul', 'TelaMostaza')[k], 18, 4, .8)
def m_ante(p, k):
    loft(p, [(3, 0, 2.6, 2.6), (0, 0, 3.9, 3.9), (-12, 0, 3.4, 3.4), (-22, 0, 2.6, 2.8), (-25, .4, 2.6, 3)], 'Maniqui', 16, 4, 0, 2); p.torno((0, 0, -21), [(2.8, -.5), (3.4, -.4), (3.4, .4), (2.8, .5)], 'Metal', 14)
    n = {'a': ((.4, 0, -24), (2.2, 3)), 'b': ((1, 0, -30), (2, 3.6))}; ar = [('a', 'b')]
    for i in range(4): q = (i - 1.5) * 1.9; n['f%d' % i] = ((1.8, q, -36), 1); n['g%d' % i] = ((3.4, q, -42 + abs(i - 1.5)), .7); ar += [('b', 'f%d' % i), ('f%d' % i, 'g%d' % i)]
    n['u'] = ((2.4, -4.2, -30), 1.1); n['v'] = ((3.6, -4.8, -35), .8); ar += [('a', 'u'), ('u', 'v')]; org(p, n, ar, 'Maniqui', 1)
    if k in (0, 1): loft(p, [(4, 0, 4.4, 4.4), (0, 0, 5.4, 5.4), (-10, 0, 5, 5), (-18, 0, 5, 5)], ('Tela', 'TelaAzul')[k], 18, 4, .7)
def m_muslo(p, k): loft(p, [(4, 0, 5, 5), (0, 0, 7.6, 7.6), (-16, .4, 6.6, 6.6), (-34, .6, 4.8, 4.8), (-37, .6, 3.4, 3.4)], 'Maniqui', 18, 4, 0, 2); k != 3 and loft(p, [(4, 0, 6, 6), (0, 0, 9, 9), (-16, .4, 8, 8.2), (-34, .6, 6.8, 6.8), (-37, .6, 5, 5)], ('Oscuro', 'TelaClara', 'TelaAzul')[k], 20, 4, .8)
def m_pierna(p, k):
    loft(p, [(3, .4, 3.4, 3.4), (0, .6, 4.9, 4.9), (-12, -1, 5, 4.8), (-30, 0, 3.1, 3.1), (-36, .4, 3.2, 3.2)], 'Maniqui', 18, 4, 0, 2)
    k != 3 and loft(p, [(3, .4, 4.8, 4.8), (0, .6, 6.6, 6.6), (-16, 0, 6.4, 6.4), (-32, .2, 6.8, 6.8), (-34, .2, 6, 6)], ('Oscuro', 'TelaClara', 'TelaAzul')[k], 20, 4, .8)
    p.piel([[(x, w * cos(a), -43.6 + max(0, h * (.42 + .62 * sin(a)))) for a in [tau * i / 14 for i in range(14)]] for x, w, h in ((-5, 2.6, 4), (-3.6, 3.8, 8), (0, 4.2, 9), (6, 4.6, 6.2), (12, 4.6, 4.4), (16, 2.8, 2.8))], 'Zapato' if k != 3 else 'Rojo')


POSES = {   # hombro izq, codo izq, hombro der, codo der (cabeceo, alabeo), cabeza (cabeceo, guiñada), cadera
    0: ((8, 14), 20, (-10, -46), 95, (0, 18)), 1: ((-28, 12), 70, (6, -10), 12, (6, -24)), 2: ((4, 60), 100, (4, -60), 100, (-4, 0)), 3: ((-70, 6), 34, (18, -12), 26, (4, 34))}


def maniqui(nombre, k):
    p = Pieza(nombre); hi, ci, hd, cd, ca = POSES[k]
    p.torno((0, 0, 0), [(24, 0), (24, 1.4), (22, 2.2), (.1, 2.4)], 'Metal', 28); p.cil((-9, 4, 22), 1, 42, 'Metal', bisel=.2, seg=8)
    with p.en((0, 0, 85), (0, 0, 0)):
        m_torso(p, k)
        with p.en((0, 0, 60), (0, ca[0], ca[1])): m_cabeza(p)
        for s, (h, c) in ((-1, (hi, ci)), (1, (hd, cd))):
            with p.en((0, s * 20, 48), (-abs(h[1]) * -s if False else s * -abs(h[1]) * -1 * -1, h[0] * 1, 0)):
                m_brazo(p, k)
                with p.en((0, 0, -28), (0, c, 0)): m_ante(p, k)
            with p.en((0, s * 9, -6), (s * -2, 4 * s, 0)):
                m_muslo(p, k)
                with p.en((0, 0, -34), (0, -4 * max(0, s) - 1, 0)): m_pierna(p, k)
    return p


def maniquies():
    r = [maniqui('SM_S_Maniqui%d' % k, k) for k in range(4)]
    for k in range(4):
        for n, f in (('Torso', m_torso), ('Brazo', m_brazo), ('Ante', m_ante), ('Muslo', m_muslo), ('Pierna', m_pierna)): p = Pieza('SM_S_Mq%s%d' % (n, k)); f(p, k); r.append(p)
    p = Pieza('SM_S_MqCabeza'); m_cabeza(p, True); return r + [p]


def utiles():
    r = []
    p = Pieza('SM_S_CarroVivo'); carro(p); r.append(p)
    p = Pieza('SM_S_Bolsa0'); bolsa(p, (0, 0, 0), 'Rojo', 0); r.append(p)
    p = Pieza('SM_S_Bolsas'); [bolsa(p, (4 * (i % 2), s * (4 + 3 * i), -2 * i), m, i * 3 + (s > 0), 1.15, s * (10 + 20 * i)) for i, (s, m) in enumerate(((-1, 'Azul'), (1, 'Mostaza'), (-1, 'Rosa')))]; r.append(p)
    p = Pieza('SM_S_Megafono'); p.torno((10, 0, 0), [(3, -14), (3.4, -12), (3.6, 4), (6, 14), (12, 24), (17, 30), (18, 30.6), (17, 29), (11, 22), (4, 8), (.1, 8)], 'Blanco', 26, 'x'); p.torno((10, 0, 0), [(16.8, 29.4), (18.6, 30), (18.4, 31.6), (16.6, 31)], 'Rojo', 26, 'x'); p.caja((4, 0, -7), (4, 3, 12), 'Oscuro', 1); r.append(p)
    p = Pieza('SM_S_Escudo')                        # cortina metálica arrancada
    for i in range(9): p.caja((0, 0, -56 + i * 14), (3.2, 92, 13), 'Metal', 1.6, rot=(0, 8, 0))
    for s in (-1, 1): p.caja((0, s * 48, 0), (7, 7, 136), 'Mostaza', 1.4)
    p.caja((-6, 0, 6), (3, 34, 5), 'Oscuro', 1); p.caja((3.4, 0, -6), (1.4, 52, 20), 'Rojo', .5); [p.caja((4.4, 0, -6), (1, 40, 4), 'Papel', .3, rot=(k, 0, 0)) for k in (35, -35)]; r.append(p)
    p = Pieza('SM_S_LinternaGuardia'); p.cil((8, 0, 0), 3.6, 26, 'Oscuro', 'x', .8, 16); p.torno((24, 0, 0), [(3.6, -6), (6.4, 0), (6.6, 4), (5.6, 4), (.1, 2)], 'Oscuro', 18, 'x'); p.cil((27.4, 0, 0), 5.4, .8, 'Haz', 'x', .1, 18); r.append(p)
    p = Pieza('SM_S_GorraGuardia'); p.torno((0, 0, 0), [(14, 0), (14.6, 1), (15, 6), (18, 10), (17.4, 13), (10, 15), (.1, 15.4)], 'RopaB', 28); p.losa([(13 + 9 * cos(a), 14 * sin(a)) for a in [-pi / 2 + pi * i / 12 for i in range(13)]] + [(12, 13), (13.6, 6), (14, 0), (13.6, -6), (12, -13)], 0, 1.6, 'Oscuro', .4); bola(p, (15.6, 0, 7), 3, 'Oro', (.4, 1, 1.1), 8); r.append(p)
    return r


def registradora(p, c=(0, 0, 0), yaw=0, e=1.0, cajon=0, viva=True):
    with p.en(c, (0, 0, yaw), e):
        p.caja((0, 0, 9), (44, 46, 18), 'Crema', 2.4); p.caja((3 + cajon / 2, 0, 7), (42 + cajon, 40, 10), 'Rojo' if viva else 'Metal', 1); p.caja((24.6 + cajon, 0, 7), (1.4, 14, 3), 'Metal', .5)
        p.caja((-3, 0, 26), (34, 42, 18), 'Crema', 2.4, rot=(0, 0, 0), afina=(.62, .96)); p.caja((-13, 0, 44), (9, 34, 19), 'Oscuro', 1.6, rot=(0, -10, 0)); p.caja((-8.2, 0, 44.6), (1, 29, 14), 'Verde' if viva else 'Oscuro', .2, rot=(0, -10, 0))
        for a in range(4):
            for b in range(3): p.caja((11.4 - b * 3.4, -13.5 + a * 9, 25.6 + b * 3.7), (3, 7, 2.6), ('Rojo', 'Blanco', 'Mostaza', 'Teal')[(a + b) % 4], .7, 1, rot=(0, 42, 0))
        if cajon:
            for a in range(9): p.torno((22 + cajon * .55 + a % 3 * 4, -14 + a * 3.4, 12.6), [(2.8, 0), (2.8, .8), (.1, .8)], 'Oro', 10, rot=(a * 30, 14, 0))


def gerente():
    r = []; p = Pieza('SM_S_JefeCuerpo')
    loft(p, [(0, 0, 52, 62), (36, 0, 60, 74), (90, 2, 62, 78), (140, 0, 54, 78), (176, -4, 42, 66), (196, -4, 26, 34), (206, -2, 20, 22)], 'Ropa', 40, 7, 4.5, 2.4, f=.03)
    for s in (-1, 1): bola(p, (-2, s * 68, 168), 34, 'Ropa', (1, 1, .95), 16); loft(p, [(84, 46, 16, 14, s * 24), (120, 47, 14, 17, s * 24), (160, 38, 12, 17, s * 24), (188, 20, 10, 10, s * 20)], 'RopaB', 16, 4, .8, 3)
    loft(p, [(66, 52, 14, 24), (110, 53, 12, 26), (160, 41, 12, 24), (190, 20, 10, 16)], 'Papel', 18, 4, .6, 3); loft(p, [(80, 65, 2.6, 6), (92, 66, 2.6, 9), (150, 56, 2.6, 6.4), (178, 38, 2.6, 5)], 'Rojo', 12, 4, .2, 3); p.caja((38, 0, 182), (8, 13, 11), 'Rojo', 3)
    registradora(p, (6, -58, 194), -34, 1.05, 12); registradora(p, (4, 60, 196), 30, 1.05, 0)
    q = random.Random(3)
    for k in range(9): a = 1.9 + k * .32; seta(p, (-52 * abs(cos(a)) - 4, 66 * sin(a), 70 + k * 13), 14, q.uniform(9, 17), incl=(-50 * sin(a), -50), semilla=k, pecas=5, n=18)
    r.append(p)
    p = Pieza('SM_S_JefeBase')                      # montón de cajas fundidas por el micelio
    loft(p, [(0, -4, 86, 104), (18, -4, 78, 94), (42, -4, 62, 74), (62, 0, 50, 58)], 'Tallo', 40, 5, 9, 2.2, f=.03)
    for x, w, z, g, e, c in ((58, -58, 6, -26, 1.5, 24), (62, 50, 4, 24, 1.5, 16), (66, -4, 26, 0, 1.55, 26), (4, -84, 6, -88, 1.35, 10), (0, 84, 6, 92, 1.35, 0), (-58, -40, 4, 214, 1.4, 14), (-56, 44, 6, 150, 1.4, 8)): registradora(p, (x, w, z), g, e, c)
    for k in range(14): a = k * 2.4; seta(p, (92 * cos(a), 108 * sin(a), 2), q.uniform(12, 26), q.uniform(8, 17), semilla=k, pecas=4, n=18)
    r.append(p)
    p = Pieza('SM_S_JefeCabeza')
    loft(p, [(-14, 0, 17, 18), (4, 1, 18, 19), (18, 7, 25, 25), (36, 8, 34, 33), (62, 4, 37, 38), (88, 0, 36, 38), (102, 0, 30, 32)], 'Piel', 36, 7, 3.2, 2.1, f=.05)
    for s in (-1, 1): bola(p, (36, s * 16, 66), 12.4, 'Boca', (.6, 1, 1.1), 14); p.aro((38, s * 16, 66), 12, 2.6, 'Piel', 'x', 22, 8, (0, 0, s * 14)); bola(p, (42, s * 15.6, 65), 5, 'OjoRojo', (.6, 1, 1), 10); bola(p, (38, s * 17, 82), 12, 'Piel', (.7, 1.3, .5), 10, (s * 22, 0, 0)); bola(p, (30, s * 24, 42), 11, 'Piel', n=10)
    bola(p, (43, 0, 53), 5.4, 'Piel', (.8, 1, 1.4), 10); bola(p, (32, 0, 31), 1, 'Boca', (12, 22, 11), 14)
    for i in range(8):
        a = (i - 3.5) / 3.6
        for up in (1, -1): p.caja((43 - 9 * a * a, a * 18, 31 + up * 7.4 * sqrt(max(.12, 1 - a * a))), (3, 4.4, 7), 'Oro' if (i + up) % 4 == 0 else 'Diente', 1, rot=(0, 0, a * 34))
    with p.en((0, 0, 98), (3, -4, 0)): sombrero(p, 92, 62, pecas=26, semilla=21, n=48, ondas=.05); [seta(p, (50 * cos(a), 50 * sin(a), 44), 16, 13, incl=(-24 * sin(a), 24 * cos(a)), semilla=int(a * 9), n=18) for a in (.6, 2, 3.3, 5)]
    r.append(p)
    p = Pieza('SM_S_JefeBrazo'); loft(p, [(10, 0, 22, 22), (-6, 0, 27, 27), (-40, 0, 23, 23), (-74, 0, 19, 19), (-88, 1, 18, 18), (-94, 1, 10, 10)], 'Ropa', 26, 5, 3, f=.05); r.append(p)
    p = Pieza('SM_S_JefeAnte'); loft(p, [(12, 0, 11, 11), (0, 0, 18.6, 18.6), (-30, 0, 17, 17), (-54, 0, 17.6, 17.6)], 'Ropa', 24, 5, 2.4, f=.05); p.torno((0, 0, -56), [(13, 4), (18.6, 4), (19, -4), (12, -5)], 'Papel', 24); loft(p, [(-52, 0, 12, 12), (-70, 0, 11, 12), (-84, 1, 11, 13)], 'Piel', 20, 4, 1); mano(p, 2, -92, 3.1); r.append(p)
    return r


def ensayo(tipo, x, yy_):
    """Postura de revisión."""
    out = []
    return out


if __name__ == '__main__':
    import os
    T.iniciar(); T.bpy.context.scene.render.threads_mode = 'AUTO'; os.makedirs('/tmp/rev', exist_ok=True)
    O = {}
    def guarda(ps):
        for p in ps: o = p.cerrar(ao=False); o.hide_render = True; O[o.name[5:]] = o; print(o.name, sum(len(f.vertices) - 2 for f in o.data.polygons), flush=True)
    guarda(cuerpos() + gorros() + maniquies() + utiles() + gerente())
    from mathutils import Matrix as MX
    def pon(n, m, tinte=None):
        o = bpy.data.objects.new('x', O[n].data); o.matrix_world = m; bpy.context.scene.collection.objects.link(o)
        for i, sl in enumerate(o.material_slots):
            if tinte and sl.material.name in tinte:
                nm = sl.material.name + str(tinte[sl.material.name]); mm = bpy.data.materials.get(nm)
                if not mm:
                    mm = sl.material.copy(); mm.name = nm
                    for q in mm.node_tree.nodes:
                        if q.type == 'MIX': q.inputs[7].default_value = (*tinte[sl.material.name], 1)
                sl.link = 'OBJECT'; sl.material = mm
        return o
    TR = lambda p, r=(0, 0, 0), e=(1, 1, 1): MX.Translation(y(p)) @ T.giro(r) @ MX.Diagonal((*e, 1))
    def huma(x, w, torso_, cab, gorro, yaw=0, e=1, tinte=None, br=(-60, -25), co=(35, 60), g='', mq=None, paso=18, prop=None):
        B = TR((x, w, 84 * e), (0, 0, yaw), (e, e, e)); N = (lambda n: 'Mq%s%d' % (n, mq)) if mq is not None else (lambda n: n + g)
        tz = B @ TR((0, 0, 0), (0, -8, 0)); pon(N('Torso') if mq is not None else 'Torso%d' % torso_, tz, tinte); h = tz @ TR((0, 0, 60), (0, 6, 6)); pon('MqCabeza' if mq is not None else cab, h, tinte)
        if gorro is not None: pon('Gorro%d' % gorro, h @ TR((0, 0, 30), (4, -4, 0)), tinte)
        for s, a, c in ((-1, br[0], co[0]), (1, br[1], co[1])):
            H = tz @ TR((0, s * 22 * (1.25 if g else 1), 48), (s * -8, -a, 0), (1, s, 1)); pon(N('Brazo'), H, tinte); A = H @ TR((0, 0, -28), (0, c, 0)); pon(N('Ante'), A, tinte)
            if prop and prop.get(s): pon(prop[s][0], A @ TR(*prop[s][1]), tinte)
            M_ = B @ TR((0, s * 11, -6), (0, s * paso, 0)); pon(N('Muslo'), M_, tinte); pon(N('Pierna'), M_ @ TR((0, 0, -34), (0, -10 - paso * .6, 0)), tinte)
    huma(0, -480, 0, 'Cabeza0', 0, 10, prop={1: ('Bolsa0', ((2, 0, -40), (0, 0, 0)))}); huma(0, -360, 1, 'Cabeza1', 1, 0, tinte={'Ropa': (.45, .2, .04), 'Sombrero': (.6, .26, .06)}, br=(-50, -50), co=(40, 40)); pon('CarroVivo', TR((75, -360, 0)))
    for k in range(4): pon('Maniqui%d' % k, TR((-160, -480 + k * 105, 0), (0, 0, 0)))
    huma(0, -190, 0, '', None, 0, mq=0, br=(-95, -110), co=(20, 40)); huma(0, -80, 3, 'Cabeza2', 0, 0, tinte={'Ropa': (.5, .14, .18), 'RopaB': (.45, .04, .05)}, br=(20, -80), co=(20, 70), prop={1: ('Megafono', ((0, 0, -36), (0, 90, 0)))})
    huma(0, 60, 4, 'Cabeza0', 1, 0, 1.18, tinte={'Ropa': (.1, .4, .12), 'RopaB': (.6, .52, .36), 'Pantalon': (.1, .05, .03)}, g='G', br=(-8, -8), co=(10, 10), prop={-1: ('Bolsas', ((0, 0, -40), (0, 0, 0))), 1: ('Bolsas', ((0, 0, -40), (0, 0, 0)))})
    huma(0, 230, 2, 'CabezaR', 3, 0, 1.15, tinte={'Ropa': (.03, .05, .1), 'RopaB': (.015, .017, .025), 'Sombrero': (.02, .2, .2), 'Pantalon': (.02, .025, .04)}, br=(-60, -70), co=(60, 20), prop={-1: ('Escudo', ((10, 0, -30), (0, -90, 0))), 1: ('LinternaGuardia', ((0, 0, -36), (0, 90, 0)))})
    J = TR((-40, 470, 0)); pon('JefeBase', J); C = J @ TR((0, 0, 44)); pon('JefeCuerpo', C, {'Ropa': (.05, .08, .15)}); pon('JefeCabeza', C @ TR((6, 0, 204), (0, -6, 0)))
    for s, a, c in ((-1, -20, 40), (1, -130, 60)):
        H = C @ TR((0, s * 78, 166), (s * -20, -a, 0), (1, s, 1)); pon('JefeBrazo', H, {'Ropa': (.05, .08, .15)}); pon('JefeAnte', H @ TR((0, 0, -86), (0, c, 0)), {'Ropa': (.05, .08, .15)})
    bpy.ops.mesh.primitive_plane_add(size=6000)
    kw = dict(muestras=24, sol=3, fondo=(.05, .055, .07))
    estudio('/tmp/rev/criaturas.png', (900, 0, 260), (0, 20, 120), 26, (1900, 820), **kw); estudio('/tmp/rev/cerca.png', (330, -300, 190), (0, -330, 120), 28, (1500, 900), **kw)
