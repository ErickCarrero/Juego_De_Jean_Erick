"""Muebles, letreros, botín y piezas móviles de Saldo Final. Frente a +X, apoyados en z = 0."""
from base import *
from criaturas import carro, bolsa, registradora, mano
RT = V((1, 0, 0))


def patas(p, w, d, h, mat='Metal', r=1.6):
    for a in (-1, 1):
        for b in (-1, 1): p.cil((a * w / 2, b * d / 2, h / 2), r, h, mat, bisel=.3, seg=8)


def percha_ropa(p, c, mat, k=0, yaw=0):
    with p.en(c, (0, 0, yaw)):
        p.tubo([(0, 0, 5), (0, 0, 1), (0, -9, -4)], .35, 'Metal', 5, tapas=False); p.tubo([(0, 0, 1), (0, 9, -4)], .35, 'Metal', 5, tapas=False); L_ = (52, 72, 44)[k]
        loft(p, [(-L_, 0, 3.4, 15), (-L_ * .5, .5, 3, 13.4), (-14, 0, 3, 15), (-4, 0, 2, 12), (-1, 0, 1, 4)], mat, 14, 3, 1.4, 2.4)
        if k != 1: [loft(p, [(-38, 0, 2, 2.8, s * 17), (-18, 0, 2.4, 3.2, s * 16), (-5, 0, 2, 3, s * 12)], mat, 8, 2, .8) for s in (-1, 1)]


TELAS = ('Tela', 'TelaAzul', 'TelaMostaza', 'TelaClara', 'TelaVerde', 'Oscuro', 'Lila')


def mercancia(p, x, w, z, ancho, hondo, alto, q, dens=.72, frente=1):
    """Fila de productos sobre una repisa, a lo largo de Y."""
    a = -ancho / 2
    while a < ancho / 2 - 9:
        i = q.randrange(16); t = q.random(); n = q.randrange(1, 4); u = q.uniform(10, 17)
        for _ in range(n):
            if a + u > ancho / 2: break
            if q.random() < dens:
                if t < .35: lata(p, (x + q.uniform(-3, 3), w + a + u / 2, z), min(6.4, u * .4), min(alto, 15), i, (0, 0, frente * 90 - 90) if q.random() < .92 else (0, 90, q.uniform(0, 90)))
                else: h = min(alto, 13 + i % 5 * 4); celda(p, (x + q.uniform(-2, 3) * frente, w + a + u / 2, z + h / 2), (min(hondo, 12), u * .92, h), i, rot=(0, 0, q.uniform(-6, 6)))
            a += u
        a += q.uniform(0, 9)


def hongos(p, pts, q, mat='Sombrero'):
    for x, w, z, h, r in pts: seta(p, (x, w, z), h, r, mat, (q.uniform(-14, 14), q.uniform(-14, 14)), q.randrange(99), 5, n=16)


def todo():
    M = {}
    def N(n): M[n] = Pieza('SM_S_' + n); return M[n]
    q = random.Random(17)
    # --- tiendas de ropa
    p = N('Perchero')
    for s in (-1, 1): p.tubo([(0, s * 78, 6), (0, s * 78, 146)], 2, 'Metal', 10); p.caja((0, s * 78, 9), (54, 5, 5), 'Metal', 1); [p.cil((a * 25, s * 78, 3.4), 3.4, 3, 'Goma', 'y', .5, 10) for a in (-1, 1)]
    p.tubo([(0, -80, 146), (0, 80, 146)], 1.8, 'Metal', 10)
    for i in range(15):
        if i not in (4, 5, 11): percha_ropa(p, (0, -68 + i * 9.8, 142), TELAS[q.randrange(7)], q.randrange(3), 90 + q.uniform(-12, 12))
    p.piel([[(10 + 24 * cos(a) * r, -40 + 30 * sin(a) * r, 1 + h + 2 * sin(a * 3)) for a in [tau * i / 14 for i in range(14)]] for r, h in ((1, 0), (.8, 5), (.4, 7), (.02, 6))], 'Tela', tapas=False)
    p = N('Tarima'); p.caja((0, 0, 11), (200, 200, 22), 'Oscuro', 1); p.caja((0, 0, 25), (196, 196, 6), 'Madera', 1.4)
    p = N('Probador'); p.caja((-55, 0, 120), (8, 130, 240), 'Madera', 1); [p.caja((0, s * 65, 120), (118, 6, 240), 'Madera', 1) for s in (-1, 1)]; p.tubo([(56, -64, 222), (56, 64, 222)], 1.8, 'Metal', 8); p.caja((-50.4, 0, 112), (1, 60, 150), 'Cristal', .2); p.caja((-51, 0, 112), (1.4, 68, 158), 'Oro', .4)
    F = [[(56 + 5 * sin(a * 2.2), 60 - a * 2.05 - z * .02, 216 - z * 2.05) for a in range(0, 34)] for z in range(0, 98, 12)]; b_ = [[(x - .8, w, z) for x, w, z in f] for f in F]
    p.piel(F, 'Tela', cerrado=False); p.piel(b_[::-1], 'Tela', cerrado=False); p.caja((-30, 0, 44), (34, 120, 6), 'Madera', 1)
    p = N('Zapatos'); p.caja((-22, 0, 80), (5, 180, 160), 'Madera', .8); [p.caja((0, s * 88, 80), (46, 4, 160), 'Madera', .8) for s in (-1, 1)]
    for z in (14, 50, 86, 122): p.caja((0, 0, z), (46, 174, 3), 'Madera', .6, rot=(0, 0, 0)); [zapato(p, (2, -76 + i * 21.6, z + 1.6), TELAS[(i * 3 + z) % 7] if i % 3 else 'Rojo', q.uniform(-14, 14) + (0 if q.random() < .8 else 160)) for i in range(8) if q.random() < .7]
    p.caja((0, 0, 158), (48, 182, 4), 'Madera', .8)
    p = N('Banqueta'); patas(p, 38, 112, 34); p.caja((0, 0, 40), (50, 130, 15), 'Rojo', 5, 3)
    p = N('Perfumes'); p.cil((0, 0, 8), 45, 16, 'Oscuro', bisel=1.5, seg=32)
    for z, r in ((52, 40), (86, 28), (118, 15)): p.cil((0, 0, z), r, 2, 'Cristal', bisel=.4, seg=28); p.aro((0, 0, z), r, 1, 'Oro', seg=28, lados=6); [frasco(p, (cos(a) * (r - 8), sin(a) * (r - 8), z + 1), k, degrees(a)) for k, a in enumerate([tau * i / max(3, int(r / 4.4)) for i in range(max(3, int(r / 4.4)))]) if q.random() < .78]
    p.cil((0, 0, 66), 3, 104, 'Oro', bisel=.4, seg=12)
    # --- repisas
    for nom, W_, H_, caras in (('Gondola', 300, 190, (1, -1)), ('Estante', 200, 220, (1,))):
        p = N(nom); hondo = 42 if len(caras) == 2 else 46; p.caja((0 if len(caras) == 2 else -22, 0, H_ / 2), (4, W_ - 2, H_), 'Crema', .5); p.caja((0, 0, 8), (hondo * len(caras) if len(caras) == 2 else 48, W_, 16), 'Oscuro', .8)
        for s in (-1, 1): p.caja((0, s * (W_ / 2 - 2), H_ / 2), (12 if len(caras) == 2 else 48, 4, H_), 'Metal', .6)
        for f in caras:
            for k in range(4):
                z, inc = 18 + k * (H_ - 24) / 4, 7 if (k == 2 and f == 1 and len(caras) == 2) else 0; x = f * (hondo / 2 + 1) if len(caras) == 2 else 2
                p.caja((x, 0, z), (hondo - 2, W_ - 6, 2.4), 'Metal', .4, rot=(inc * .4, 0, 0)); p.caja((x + f * (hondo / 2 - 1), 0, z), (1.4, W_ - 6, 5), ('Rojo', 'Mostaza')[k % 2], .3, rot=(inc * .4, 0, 0))
                [p.caja((x + f * (hondo / 2), q.uniform(-W_ / 2 + 20, W_ / 2 - 20), z), (.8, 9, 4.6), 'Papel', .1) for _ in range(3)]; inc or mercancia(p, x + f * 4, 0, z + 1.4, W_ - 14, hondo * .4, (H_ - 24) / 4 - 7, q, .7, f)
        hongos(p, ((14, W_ * .36, 17, 22, 15), (20, W_ * .28, 17, 13, 9), (0, -W_ * .3, H_ - 4, 14, 12)), q)
    p = N('Botiquin'); p.caja((-20, 0, 105), (4, 200, 210), 'Blanco', .6); [p.caja((0, s * 98, 105), (44, 4, 210), 'Blanco', .6) for s in (-1, 1)]; p.caja((0, 0, 30), (44, 194, 60), 'Blanco', 1); [p.caja((22.4, -73 + i * 48.6, 30), (1.4, 46, 54), 'Teal', .5) for i in range(4)]; [p.caja((24, -73 + i * 48.6, 50), (2, 12, 1.6), 'Metal', .3) for i in range(4)]
    for z in (64, 100, 136, 172): p.caja((0, 0, z), (42, 192, 2), 'Blanco', .3); [frasco(p, (q.uniform(-4, 12), w, z + 1), 9 + int(w) % 3, q.uniform(-20, 20)) if q.random() < .35 else celda(p, (4, w, z + 7), (10, 9, 12), q.randrange(16)) for w in range(-86, 88, 12) if q.random() < .62]
    p.caja((0, 0, 208), (46, 200, 4), 'Blanco', .6); p.caja((22, 0, 196), (3, 34, 11), 'Verde', .5); p.caja((22, 0, 196), (3, 11, 30), 'Verde', .5)
    p = N('Lentes'); p.caja((0, 0, 8), (58, 200, 16), 'Oscuro', 1); p.caja((0, 0, 88), (6, 190, 144), 'Blanco', 1)
    for f in (1, -1):
        for k in range(5):
            for i in range(8):
                if q.random() < .74: lentes(p, (f * 5, -80 + i * 23, 40 + k * 24), (0, 0, 0 if f > 0 else 180), q.choice(('Oscuro', 'Rojo', 'Oro', 'Teal')))
    # --- mostradores
    p = N('Mostrador'); p.caja((-4, 0, 48), (66, 236, 96), 'Madera', 1.6); p.caja((0, 0, 100), (80, 240, 8), 'Oscuro', 1.6); [p.caja((30, -96 + i * 64, 50), (3, 54, 74), 'Teal', 1.2) for i in range(4)]; p.caja((29, 0, 8), (6, 236, 10), 'Metal', .8); p.caja((12, 70, 106), (22, 28, 5), 'Papel', .6); hongos(p, ((34, -108, 0, 18, 12), (38, -96, 0, 11, 7)), q)
    p = N('Registradora'); registradora(p, (0, 0, 0), 0, 1, 14)
    p = N('Caja'); p.caja((0, 0, 42), (62, 226, 84), 'Teal', 2); p.caja((0, 0, 92), (70, 230, 12), 'Metal', 1.4); p.caja((4, 40, 99), (44, 138, 3), 'Cinta', .4); p.caja((-26, -76, 112), (12, 40, 30), 'Oscuro', 1); p.tubo([(-26, -106, 90), (-26, -106, 206)], 2, 'Metal', 8); p.caja((-26, -106, 216), (30, 30, 24), 'Crema', 2); celda(p, (4, 80, 107), (15, 12, 14), 3, rot=(0, 0, 30)); lata(p, (0, 50, 100.4), 6, 15, 9)
    p = N('Info'); p.torno((0, 0, 0), [(96, 0), (104, 3), (104, 94), (96, 98)], 'Teal', 40); p.torno((0, 0, 98), [(72, 0), (108, 0), (108, 7), (72, 7)], 'Crema', 40); p.torno((0, 0, 0), [(74, 98), (74, 0)], 'Madera', 40); p.torno((0, 0, 30), [(104.4, -4), (105.6, -4), (105.6, 4), (104.4, 4)], 'Mostaza', 40); p.cil((0, 0, 150), 7, 300, 'Metal', bisel=.5); p.cil((0, 0, 320), 62, 46, 'Teal', bisel=3, seg=36); p.torno((0, 0, 320), [(62.6, -16), (63.2, -16), (63.2, 16), (62.6, 16)], 'Neon', 36); p.tubo([(88, 20, 104), (84, 24, 118), (78, 26, 130)], 1, 'Metal', 8); p.torno((78, 26, 131), [(1.6, -4), (3, -2), (3.2, 4), (.1, 5)], 'Oscuro', 12); p.caja((86, -24, 107), (20, 30, 4), 'Papel', .6)
    p = N('Puesto'); p.caja((0, 0, 50), (84, 516, 100), 'Rojo', 2); p.caja((4, 0, 104), (90, 520, 9), 'Metal', 1.4); [p.caja((43, -224 + i * 64, 48), (3, 56, 78), 'Crema', 1) for i in range(8)]
    for s in (-1, 1): p.caja((-30, s * 248, 175), (8, 8, 140), 'Metal', 1)
    p.caja((6, 0, 252), (110, 520, 12), 'Crema', 2); p.caja((60, 0, 272), (8, 516, 44), 'Rojo', 2); [celda(p, (65, -200 + i * 100, 272), (1, 40, 36), (i * 5 + 1) % 16, plano=True) for i in range(5)]
    p.caja((26, 120, 124), (34, 130, 32), 'Cristal', 1); [bola(p, (26, 80 + i * 20, 114), 8, ('Mostaza', 'Rosa', 'Hoja', 'Rojo')[i % 4], (1, 1, .7), 8) for i in range(5)]; hongos(p, ((36, -240, 0, 26, 17), (44, -222, 0, 14, 9), (10, -130, 108, 14, 10)), q)
    p = N('Cocina'); p.caja((0, 0, 45), (86, 316, 90), 'Metal', 2); p.caja((0, 0, 94), (90, 320, 8), 'Metal', 1.4); [p.cil((8, -110 + i * 62, 99), 20, 3, 'Oscuro', bisel=.6) for i in range(3)]; [p.cil((44, -130 + i * 34, 80), 4, 4, 'Rojo', 'x', .8, 12) for i in range(6)]
    p.torno((8, -48, 101), [(24, 0), (27, 4), (27, 34), (28.6, 36), (26, 37), (25, 34), (25, 6), (.1, 5)], 'Oxido', 28); p.cil((8, -48, 130), 25, 1, 'Espora', bisel=.2, seg=24); [bola(p, (8 + 14 * cos(a), -48 + 14 * sin(a), 131), 4, 'Espora', (1, 1, .6), 7) for a in (0, 1.7, 3, 4.6)]; p.tubo([(10, -40, 128), (22, -28, 172)], 1.2, 'Madera', 6)
    p.caja((26, 100, 96), (54, 76, 14), 'Metal', 1); p.caja((44, 100, 50), (4, 80, 56), 'Oscuro', 1); p.piel([[(-40, -158, 250), (40, -158, 220), (40, 158, 220), (-40, 158, 250)], [(-40, -70, 320), (0, -70, 320), (0, 70, 320), (-40, 70, 320)]], 'Metal'); p.caja((-20, 0, 370), (38, 130, 110), 'Metal', 1)
    p = N('Boveda'); p.caja((-10, 0, 120), (40, 240, 240), 'Hormigon', 3); p.cil((14, 0, 120), 92, 22, 'Metal', 'x', 3, 48); p.cil((26, 0, 120), 78, 6, 'Oscuro', 'x', 1.6, 48); [p.cil((30, 60 * cos(a), 120 + 60 * sin(a)), 5, 8, 'Metal', 'x', 1, 12) for a in [tau * i / 10 for i in range(10)]]; p.aro((40, 0, 120), 26, 2.6, 'Oro', 'x', 30, 8); [p.tubo([(40, -26 * cos(a), 120 - 26 * sin(a)), (40, 26 * cos(a), 120 + 26 * sin(a))], 1.8, 'Oro', 8) for a in (0, pi / 3, 2 * pi / 3)]; p.cil((34, 0, 120), 8, 16, 'Oro', 'x', 1.4)
    # --- hogar
    p = N('Sofa'); p.caja((4, 0, 26), (84, 200, 26), 'TelaVerde', 6, 3); p.caja((-32, 0, 58), (28, 206, 60), 'TelaVerde', 9, 3); [p.caja((4, s * 96, 40), (90, 24, 44), 'TelaVerde', 8, 3) for s in (-1, 1)]; [p.caja((10, s * 42, 44), (66, 80, 16), 'TelaVerde', 6, 3) for s in (-1, 1)]; [p.cil((a * 32, b * 92, 6), 3, 12, 'Madera', seg=10) for a in (-1, 1) for b in (-1, 1)]; p.caja((-6, -60, 66), (16, 40, 38), 'TelaMostaza', 6, 3, rot=(0, -18, 10)); hongos(p, ((12, 30, 50, 15, 12), (24, 40, 50, 10, 8), (2, 44, 50, 8, 6)), q)
    p = N('Cama'); p.caja((0, 0, 16), (206, 156, 20), 'Madera', 2); [p.cil((a * 94, b * 68, 4), 4, 8, 'Madera', seg=8) for a in (-1, 1) for b in (-1, 1)]; p.caja((0, 0, 38), (204, 154, 24), 'TelaClara', 7, 3); p.caja((-102, 0, 56), (8, 160, 96), 'Madera', 3); [p.caja((-74, s * 38, 56), (42, 62, 14), 'TelaClara', 6, 3, rot=(0, -8, s * 5)) for s in (-1, 1)]
    F = [[(-34 + i * 12 + 3 * noise.noise(V((i, k * .4, 1))), -80 + k * 16, (52 if 0 < k < 10 else 22) + 2.6 * noise.noise(V((i * .5, k * .7, 0)))) for i in range(12)] for k in range(11)]; p.piel(F, 'TelaAzul', cerrado=False); p.piel([[(x, w, z - .6) for x, w, z in f] for f in F[::-1]], 'TelaAzul', cerrado=False)
    p = N('Mesa'); p.caja((0, 0, 73), (90, 90, 5), 'Crema', 1.4); p.cil((0, 0, 36), 5, 70, 'Metal', seg=14); p.torno((0, 0, 0), [(30, 0), (30, 2), (8, 6), (5, 9)], 'Metal', 24)
    p = N('Silla'); p.caja((2, 0, 44), (42, 42, 5), 'Rojo', 2); p.caja((-19, 0, 72), (4, 40, 30), 'Rojo', 2, rot=(0, -8, 0)); [p.tubo([(a * 17, b * 17, 43), (a * 20, b * 20, 0)], 1.3, 'Metal', 7) for a in (-1, 1) for b in (-1, 1)]; [p.tubo([(-17, b * 15, 44), (-20, b * 15, 80)], 1.3, 'Metal', 7) for b in (-1, 1)]
    p = N('Lampara'); p.torno((0, 0, 0), [(17, 0), (17, 2), (3, 4), (1.4, 8), (1.4, 126)], 'Oro', 20); p.torno((0, 0, 122), [(23, 0), (14, 34)], 'TelaClara', 24); p.torno((0, 0, 122), [(13.6, 34), (22.6, 0)], 'TelaClara', 24)
    # --- electro y súper
    p = N('Televisores'); p.caja((-24, 0, 110), (8, 258, 220), 'Oscuro', 1); [p.caja((0, 0, z), (58, 258, 4), 'Metal', .6) for z in (12, 82, 152)]
    for k, z in enumerate((14, 84, 154)):
        for i in range(3): w = -84 + i * 84 + (3 if k == 1 else 0); viejo = (i + k) % 3 == 0; tele(p, (0, w, z), 72 if not viejo else 58, viejo, (i * 2 + k) % 4 == 0)
    p = N('Neveras'); p.caja((-8, 0, 110), (74, 250, 220), 'Blanco', 2); p.caja((6, 0, 112), (70, 236, 168), 'Oscuro', .5); p.caja((0, 0, 206), (90, 250, 26), 'Teal', 2); p.caja((0, 0, 12), (90, 250, 24), 'Oscuro', 1)
    for z in (30, 70, 110, 150): p.caja((38, 0, z), (10, 234, 2), 'Metal', .3); mercancia(p, 43, 0, z + 1, 230, 8, 24, q, .5)
    for i in range(3): p.caja((49, -81 + i * 81, 108), (1.4, 74, 160), 'Cristal', .3); [p.caja((50, -81 + i * 81 + s * 38, 108), (3, 4, 164), 'Metal', .6) for s in (-1, 1)]; p.caja((53, -81 + i * 81 + 30, 108), (3, 2.6, 44), 'Metal', .8)
    hongos(p, ((44, -110, 24, 18, 13), (46, 100, 219, 13, 11)), q)
    p = N('Juguetes'); p.caja((-26, 0, 95), (5, 200, 190), 'Rosa', 1); [p.caja((0, s * 98, 95), (58, 5, 190), 'Rosa', 1) for s in (-1, 1)]
    for k, z in enumerate((10, 56, 102, 148)):
        p.caja((0, 0, z), (56, 194, 4), 'Lila', .8)
        for i in range(6):
            w = -80 + i * 32; t = q.randrange(5)
            if q.random() < .2: continue
            if t == 0: peluche(p, (0, w, z + 2), .3, q.choice(('TelaMostaza', 'Rosa', 'TelaClara')), q.uniform(-30, 30))
            elif t == 1: bola(p, (4, w, z + 13), 11, q.choice(('Rojo', 'Teal', 'Mostaza')), n=12); p.aro((4, w, z + 13), 11.1, 1, 'Blanco', seg=20, lados=5, rot=(30, 0, 0))
            elif t == 2: [p.caja((4 + q.uniform(-2, 2), w + q.uniform(-3, 3), z + 7 + j * 9), (9, 9, 9), ('Rojo', 'Teal', 'Mostaza')[j], .8, rot=(0, 0, q.uniform(0, 60))) for j in range(3)]
            elif t == 3: celda(p, (2, w, z + 15), (14, 24, 26), q.randrange(16), rot=(0, 0, q.uniform(-10, 10)))
            else: p.caja((4, w, z + 8), (22, 12, 8), 'Teal', 2); p.caja((2, w, z + 14), (11, 10, 6), 'Blanco', 2); [p.cil((4 + a * 7, w + b * 6.4, z + 5), 3, 2, 'Goma', 'y', .4, 10) for a in (-1, 1) for b in (-1, 1)]
    p = N('Peluche'); peluche(p, (0, 0, 0), 1.0, 'TelaMostaza', 0, True)
    # --- pasillos
    p = N('Banca'); [p.caja((-18 + i * 12, 0, 45), (9.6, 178, 4), 'Madera', 1) for i in range(4)]; [p.tubo([(-20, s * 66, 43), (-22, s * 66, 3), (22, s * 66, 3), (20, s * 66, 43)], 2.2, 'Oscuro', 8, codo=6) for s in (-1, 1)]
    p = N('Maceta'); p.torno((0, 0, 0), [(36, 0), (40, 3), (48, 70), (50, 74), (50, 80), (44, 80), (43, 72), (.1, 70)], 'Hormigon', 32)
    for i in range(16): a = i * 2.4; l = q.uniform(50, 105); f = q.uniform(.5, 1); pts = [(cos(a) * l * f * t * t + 4 * cos(a), sin(a) * l * f * t * t + 4 * sin(a), 72 + l * (1.25 * t - .75 * t * t * f)) for t in (0, .3, .6, .85, 1)]; p.barrer(pts, [(-7, 0), (0, 1.6), (7, 0), (0, -.6)], 'Hoja' if i % 4 else 'Oxido', tapas=True)
    hongos(p, ((26, 12, 70, 26, 17), (20, -20, 70, 16, 11), (-24, 10, 70, 13, 9)), q)
    p = N('Basurero'); p.torno((0, 0, 0), [(21, 0), (24, 2), (24, 78), (25, 80), (22, 92), (12, 98), (.1, 99)], 'Teal', 28); p.caja((21, 0, 85), (10, 26, 10), 'Boca', 1, rot=(0, -24, 0)); p.torno((0, 0, 24), [(24.2, -3), (25, -3), (25, 3), (24.2, 3)], 'Mostaza', 28); bolsa(p, (32, 14, 40), 'Papel', 3, .8, 40)
    p = N('Expendedora'); p.caja((0, 0, 100), (84, 98, 200), 'Rojo', 4); p.caja((42, -12, 118), (3, 64, 130), 'LuzCalida', .5); [(p.caja((41, -12, 62 + k * 26), (8, 62, 1.6), 'Metal', .3), mercancia(p, 40, -12, 63 + k * 26, 62, 4, 16, q, .6)) for k in range(5)]; p.caja((46, -12, 118), (1.4, 66, 132), 'Cristal', .3); p.caja((42, 34, 118), (5, 20, 50), 'Oscuro', 1); [p.caja((45, 29 + i % 3 * 5, 130 - i // 3 * 6), (1.6, 3.6, 4), 'Blanco', .5, 1) for i in range(9)]; p.caja((42, -12, 32), (4, 60, 22), 'Boca', 1); celda(p, (42.6, 0, 190), (1, 40, 15), 4, plano=True)
    p = N('Escombro')
    for i in range(16): a = q.uniform(0, tau); r = q.uniform(0, 56); s = q.uniform(12, 34); p.caja((r * cos(a), r * sin(a), s * .3 + (30 - r * .5 if r < 40 else 0) * .6), (s, s * q.uniform(.6, 1.2), s * q.uniform(.3, .7)), q.choice(('Hormigon', 'Techo', 'Techo', 'Pared')), 1.4, 1, rot=(q.uniform(-40, 40), q.uniform(-40, 40), q.uniform(0, 180)))
    p.tubo([(-60, -20, 6), (0, 10, 40), (66, 34, 20)], 1.6, 'Metal', 6)
    p = N('Papeles'); [celda(p, (q.gauss(0, 60), q.gauss(0, 60), .8 + i * .06), (.3, 21, 29), i % 16, 'Producto' if i % 3 == 0 else 'Papel', rot=(0, -90 + q.uniform(-3, 3), q.uniform(0, 360))) for i in range(22)]; bolsa(p, (20, -40, 40), 'Papel', 5, .9, 60)
    p = N('Tubo'); p.caja((0, 0, 5), (24, 150, 8), 'Blanco', 1); [p.cil((s * 6, 0, -.6), 1.9, 140, 'Tubo', 'y', .3, 10) for s in (-1, 1)]; [p.caja((0, s * 72, 0), (20, 5, 6), 'Blanco', .8) for s in (-1, 1)]
    p = N('Foco'); p.torno((0, 0, 0), [(26, -26), (27, -26), (12, 6), (7, 12), (.1, 12)], 'Oscuro', 24); p.torno((0, 0, 0), [(6, 8), (11, 4), (25.6, -25.6)], 'Crema', 24); p.cil((0, 0, -20), 9, 10, 'Tubo', bisel=2, seg=14); p.cil((0, 0, 14), 1, 8, 'Metal', seg=6)
    p = N('Altavoz'); p.torno((0, 0, 0), [(16, 0), (16, -4), (13, -4.6), (.1, -3)], 'Blanco', 24); [p.aro((0, 0, -4.4), r, .6, 'Oscuro', seg=20, lados=5) for r in (4, 8, 11)]
    p = N('Columna'); p.caja((0, 0, 235), (74, 74, 470), 'Pared', 3); p.caja((0, 0, 14), (82, 82, 28), 'Zocalo', 2); p.caja((0, 0, 462), (84, 84, 16), 'Crema', 2); [celda(p, (37.6 * cos(a), 37.6 * sin(a), 180), (1, 56, 112), i, 'Afiches', 4, 2, (0, 0, degrees(a)), True) for i, a in ((0, 0), (3, pi / 2), (5, pi), (6, -pi / 2))]
    p = N('Radio'); p.caja((0, 0, 1), (1, 1, 1), 'Metal', .1)
    p = N('Valla'); [p.tubo([(s * 14, w, 0), (0, w, 112)], 2, 'Metal', 8) for s in (-1, 1) for w in (-106, 106)]; p.caja((2, 0, 92), (4, 238, 24), 'Mostaza', 1); [p.caja((4.4, -100 + i * 40, 92), (1, 16, 24), 'Oscuro', .2, 1, rot=(-30, 0, 0)) for i in range(6)]; p.caja((2, 0, 44), (3, 236, 10), 'Mostaza', 1)
    p = N('Cono'); p.caja((0, 0, 1.6), (36, 36, 3.2), 'Rojo', 1); p.torno((0, 0, 3), [(13, 0), (3, 58), (2, 59), (.1, 59)], 'Rojo', 18); p.torno((0, 0, 3), [(10.2, 18), (7.8, 32)], 'Blanco', 18)
    # --- estacionamiento
    p = N('Auto'); auto(p, q)
    p = N('Farola'); p.torno((0, 0, 0), [(20, 0), (20, 30), (11, 36), (9, 60), (6.4, 590)], 'Oscuro', 16); p.tubo([(0, 0, 588), (30, 0, 624), (150, 0, 630)], 5, 'Oscuro', 8, codo=30); p.caja((166, 0, 628), (76, 28, 12), 'Oscuro', 4); p.caja((168, 0, 621), (60, 20, 2), 'Tubo', .4); p.caja((8, 0, 300), (2, 40, 60), 'Rojo', .8)
    p = N('Carros')
    for i in range(6):
        with p.en((-62 + i * 25, 0, 0)): carro(p, False, i == 5)
    p.tubo([(-116, -38, 0), (-116, -38, 74), (120, -38, 74), (120, -38, 0)], 2.4, 'Mostaza', 8, codo=10); p.tubo([(-116, 38, 0), (-116, 38, 74), (120, 38, 74), (120, 38, 0)], 2.4, 'Mostaza', 8, codo=10)
    p = N('CarroSuelto'); carro(p, False)
    p = N('Montacargas'); p.caja((0, 0, 180), (30, 420, 360), 'Oscuro', 3); p.caja((14, 0, 160), (8, 300, 300), 'Chapa', 1); [p.caja((20, s * 160, 165), (12, 14, 320), 'Mostaza', 1.4) for s in (-1, 1)]; p.caja((20, 0, 330), (14, 340, 20), 'Mostaza', 1.4); p.caja((19, 0, 160), (3, 3, 296), 'Oscuro', .2); p.cil((26, 0, 352), 9, 12, 'Rojo', bisel=3)
    # --- almacén
    p = N('Cajas'); [p.caja((x, w, z + t / 2), (t, t * 1.1, t * .92), 'Carton', 1, rot=(0, 0, g)) for x, w, z, t, g in ((-16, -26, 0, 54, 8), (20, 34, 0, 50, -14), (-6, 0, 50, 48, 24), (30, -40, 0, 34, 40), (-24, 40, 46, 30, -30))]; [p.caja((x, w, z), (56, 6, .6), 'Papel', .1, rot=(0, 0, g)) for x, w, z, g in ((-16, -26, 52, 8), (20, 34, 48.4, -14), (-6, 0, 97, 24))]; hongos(p, ((40, 0, 0, 20, 14), (-10, 4, 95, 16, 13)), q)
    p = N('Racks'); [p.caja((a * 54, b * 205, 240), (8, 8, 480), 'Teal', 1) for a in (-1, 1) for b in (-1, 0, 1)]
    for z in (12, 164, 316): p.caja((-54, 0, z), (6, 414, 12), 'Mostaza', 1); p.caja((54, 0, z), (6, 414, 12), 'Mostaza', 1); p.caja((0, 0, z + 7), (112, 410, 3), 'Metal', .5); [p.caja((q.uniform(-10, 10), w, z + 9 + h / 2), (q.uniform(60, 88), q.uniform(54, 80), h), q.choice(('Carton', 'Carton', 'Carton', 'Azul')), 1.4, rot=(0, 0, q.uniform(-9, 9))) for w in (-160, -75, 40, 145) for h in (q.uniform(46, 110),) if q.random() < .8]
    hongos(p, ((40, -60, 173, 26, 20), (30, -84, 173, 17, 12), (44, 90, 21, 20, 15)), q)
    p = N('Armario'); p.caja((0, 0, 130), (70, 220, 260), 'Madera', 2); [p.caja((36, s * 54, 132), (4, 104, 240), 'Madera', 1.6) for s in (-1, 1)]; [p.caja((38.6, s * 54, z), (2, 78, 96), 'ParedVino', 2.4) for s in (-1, 1) for z in (76, 190)]; [bola(p, (41, s * 8, 130), 3, 'Oro', n=8) for s in (-1, 1)]; p.caja((2, 0, 262), (78, 228, 8), 'Madera', 2)
    # --- vida
    p = N('HongoG'); hongos(p, ((0, 0, 0, 105, 52), (38, 26, 0, 58, 30), (-34, 30, 0, 44, 24), (10, -44, 0, 36, 21), (46, -18, 0, 22, 13), (-40, -24, 0, 26, 16)), q)
    p = N('HongoM'); hongos(p, ((0, 0, 0, 30, 19), (20, 12, 0, 18, 12), (-16, 14, 0, 14, 9), (6, -22, 0, 11, 8), (24, -12, 0, 8, 5)), q)
    p = N('HongoPared'); [p.en((0, w, z), (0, 0, 0)).__enter__() or (sombrero(p, r, r * .4, 'Sombrero', z=0, semilla=i, pecas=4, n=20, lam=True), p.pila.pop()) for i, (w, z, r) in enumerate(((0, 0, 34), (26, 34, 24), (-24, 44, 27), (8, 76, 18), (-30, -30, 18)))]
    p = N('Fuente'); p.torno((0, 0, 0), [(380, 0), (384, 8), (384, 50), (392, 56), (392, 62), (346, 62), (346, 54), (340, 14), (100, 12)], 'Terrazo', 64); p.cil((0, 0, 36), 342, 1, 'Baranda', bisel=.2, seg=48); p.torno((0, 0, 12), [(100, 0), (84, 30), (60, 60), (52, 110), (46, 200), (44, 330), (54, 420), (60, 470)], 'Tallo', 28); p.torno((0, 0, 150), [(48, -6), (150, 10), (170, 34), (164, 36), (140, 18), (46, 12)], 'Hormigon', 40)
    with p.en((0, 0, 440), (3, -4, 0)): sombrero(p, 270, 150, z=0, semilla=41, pecas=34, n=64, ondas=.05)
    for i in range(12): a = i * 2.4; r = q.uniform(130, 300); seta(p, (r * cos(a), r * sin(a), 20), q.uniform(40, 120), q.uniform(20, 48), incl=(q.uniform(-9, 9), q.uniform(-9, 9)), semilla=i, pecas=6, n=22)
    for i in range(9): a = i * .7; p.tubo([(200 * cos(a), 200 * sin(a), 380 - 0), (206 * cos(a), 206 * sin(a), 300 - i % 3 * 40)], 1.4, 'Laminas', 5); bola(p, (206 * cos(a), 206 * sin(a), 296 - i % 3 * 40), 7, 'Laminas', n=8)
    # --- botín: centro cerca de z = 0 base
    p = N('Espora'); p.torno((0, 0, 0), [(12, 0), (13.4, 1), (13.4, 26), (10.6, 31), (10.6, 33)], 'Cristal', 24); p.torno((0, 0, 31), [(11.4, 0), (11.8, .6), (11.8, 5), (10.8, 6), (.1, 6)], 'Rojo', 24); p.torno((0, 0, 0), [(13.6, .4), (14, 1), (14, 3), (13.6, 3.4)], 'Teal', 24)
    for i in range(34): a = i * 2.4; r = 8.4 * sqrt((i * 7 % 10) / 10); bola(p, (r * cos(a), r * sin(a), 4 + i * .68), 3.4, 'Espora' if i % 3 else 'Rosa', n=7)
    p = N('Lata'); p.torno((0, 0, 0), [(12.4, 0), (13, .8), (12.4, 1.8), (12.4, 28), (13, 29), (12.2, 29.8), (11.4, 28.6), (.1, 28.4)], 'Oro', 28); p.torno((0, 0, 0), [(12.6, 4), (12.7, 4.4), (12.7, 25), (12.6, 25.4)], 'Rojo', 28); [p.caja((12.9 * cos(a), 12.9 * sin(a), 15), (.6, 8, 8), 'Oro', .2, rot=(45, 0, degrees(a))) for a in (0, pi)]; p.aro((4, 0, 29.6), 3.4, .6, 'Metal', seg=14, lados=6, rot=(0, -20, 0))
    p = N('Perfume'); p.caja((0, 0, 11), (11, 20, 21), 'Rosa', 4, 3); p.caja((5.8, 0, 10), (.5, 12, 9), 'Papel', .2); p.caja((0, 0, 23.4), (6, 6, 5), 'Oro', 1); bola(p, (0, 0, 31), 5.8, 'Lila', n=14); p.tubo([(0, 3, 24), (0, 9, 25), (0, 12, 22)], .7, 'Oro', 6); bola(p, (0, 13, 20), 2.6, 'Tela', n=8)
    p = N('Tostadora'); tostadora(p)
    p = N('Queso'); queso(p)
    p = N('PataQueso'); p.tubo([(0, 0, 1), (.6, 0, -6), (0, 0, -11)], 1.3, 'Piel', 8); bola(p, (1.6, 0, -12), 2.6, 'Piel', (1.5, 1, .6), 8)
    p = N('Televisor'); p.caja((0, 0, 34), (10, 88, 54), 'Oscuro', 2.4); p.caja((5.2, 0, 35), (.8, 80, 45), 'Pantalla', .3); p.caja((0, 0, 4), (22, 36, 3), 'Oscuro', 1); p.caja((0, 0, 7), (5, 10, 8), 'Oscuro', 1); seta(p, (0, 30, 60), 14, 10, semilla=4, n=18); seta(p, (1, 20, 60), 8, 6, semilla=5, n=14)
    p = N('Etiqueta'); p.caja((8, -36, 60), (1.2, 22, 14), 'Rojo', .8, rot=(0, 0, 12)); p.caja((9, -36, 60), (.6, 13, 2.4), 'Papel', .2, rot=(35, 0, 12)); p.tubo([(6, -30, 66), (4, -26, 60)], .5, 'Papel', 5); bola(p, (9, -44, 64), 1.4, 'Neon', n=6)
    # --- platos hechos en el patio de comidas
    p = N('Sopa'); p.torno((0, 0, 0), [(8, 0), (9, 1), (17, 12), (18, 13), (16.4, 13), (8, 3), (.1, 2.6)], 'Teal', 28); p.cil((0, 0, 10.6), 15, .8, 'Espora', bisel=.1, seg=24); [seta(p, (7 * cos(a), 7 * sin(a), 9), 6, 4.4, incl=(q.uniform(-20, 20), q.uniform(-20, 20)), semilla=int(a * 5), n=14, pecas=3) for a in (.4, 2.5, 4.4)]; p.tubo([(4, -6, 11), (12, -18, 22)], .8, 'Metal', 6)
    p = N('Fondue'); p.torno((0, 0, 0), [(13, 0), (13, 1.4), (4, 3), (4, 8), (11, 11), (15, 18), (15.8, 24), (14, 24), (13, 18), (.1, 16)], 'Rojo', 28); p.cil((0, 0, 21.6), 13.6, 1, 'Mostaza', bisel=.2, seg=24); p.piel([[(14.6 * cos(a) * k, 14.6 * sin(a) * k, z + (3 * sin(a * 5) if j else 0)) for a in [tau * i / 30 for i in range(30)]] for j, (k, z) in enumerate(((1.02, 24.4), (1.12, 23), (1.06, 14)))], 'Mostaza', tapas=False)
    for a in (.5, 2, 4): p.tubo([(6 * cos(a), 6 * sin(a), 21), (20 * cos(a), 20 * sin(a), 40)], .6, 'Metal', 6); bola(p, (20 * cos(a), 20 * sin(a), 40), 1.6, 'Madera', n=6)
    [bola(p, (14.6, s * 4.6, 19), 2.6, 'Blanco', (.6, 1, 1), 8) or bola(p, (16, s * 4.4, 18.8), 1.2, 'Boca', n=6) for s in (-1, 1)]
    p = N('Combo'); p.caja((0, 0, 1), (32, 46, 2), 'Rojo', .8); lata(p, (-6, 13, 2), 6, 16, 6); p.torno((4, -10, 2), [(10, 0), (11, 3), (11, 4), (9.6, 4.4)], 'TelaMostaza', 22); p.torno((4, -10, 6), [(11.6, 0), (12, 1.4), (11, 2.6)], 'Hoja', 22); p.torno((4, -10, 8.4), [(10.6, 0), (11, 1.6), (10.4, 2.8)], 'Oxido', 22)
    with p.en((4, -10, 12)): sombrero(p, 12.4, 8, z=0, pecas=8, semilla=9, n=24, lam=False, ondas=.02)
    p.piel([[(4 + 4, 10, 2), (4 + 4, 20, 2), (4 - 0, 20, 2), (4 - 0, 10, 2)], [(12, 8.6, 12), (12, 21.4, 12), (3, 21.4, 12), (3, 8.6, 12)]], 'Rojo'); [p.caja((7 + q.uniform(-3, 3), 11 + i * 1.3, 14 + q.uniform(-1, 3)), (1.3, 1.3, 9), 'Mostaza', .2, 1, rot=(q.uniform(-14, 14), q.uniform(-14, 14), 0)) for i in range(7)]
    # --- objetos de misión y piezas móviles
    p = N('Linterna'); p.cil((0, 0, 4.4), 3.6, 24, 'Mostaza', 'x', .9, 18); p.torno((14, 0, 4.4), [(3.6, -4), (6, 2), (6.2, 6), (5.2, 6), (.1, 4)], 'Oscuro', 20, 'x'); p.cil((18.6, 0, 4.4), 5.2, .8, 'Haz', 'x', .1, 18); p.caja((0, 0, 8.4), (5, 2.6, 1.4), 'Rojo', .5); p.aro((-13, 0, 4.4), 2.4, .5, 'Metal', 'y', 12, 5); [p.aro((-6 + i * 3, 0, 4.4), 3.7, .35, 'Oscuro', 'x', 18, 5) for i in range(4)]
    for k in (0, 1):
        p = N('Tarjeta%d' % k); s = -1 if k else 1; z = [(0, 13), (2.4, 8), (-1.6, 3), (2, -3), (-1.4, -8), (.6, -13)]; pts = [(a, 0 + b) for b, a in z] + [(-13 + 0, s * 24), (13, s * 24)] if False else None
        cont = [(a, b) for b, a in z] + [(-13, s * 22), (13, s * 22)]; p.losa(cont, 0, 1.2, 'Teal', 0); p.losa([(a * .5 + 3, b * .4 + s * 12) for a, b in ((-9, -12), (9, -12), (9, 12), (-9, 12))], 1.2, 1.5, 'Oro'); p.losa([(-9, s * 4), (-6, s * 4), (-6, s * 20), (-9, s * 20)], 1.2, 1.5, 'Papel')
    p = N('Cortina'); [p.caja((0, 0, 9 + i * 18), (4, 100, 17), 'Metal', 2, rot=(0, 9, 0)) for i in range(20)]; p.caja((0, 0, 3), (7, 100, 6), 'Mostaza', 1)      # 100 x 360, se estira
    p = N('PuertaPersonal'); [p.caja((0, s * 71, 178), (10, 139, 354), 'Teal', 2) for s in (-1, 1)]; [p.caja((-6, s * 71, 110), (2, 120, 60), 'Metal', .8) for s in (-1, 1)]; [p.caja((-6, s * 71, 230), (3, 40, 50), 'Cristal', .6) for s in (-1, 1)]; p.caja((-8, 0, 130), (6, 22, 34), 'Oscuro', 1.4); p.caja((-11.4, 0, 138), (1, 12, 6), 'NeonCian', .3); [p.caja((-7, s * 71, 24), (2, 136, 40), 'Mostaza', .8) for s in (-1, 1)]
    p = N('Moneda'); p.torno((0, 0, 0), [(9, -1.4), (10, -1), (10, 1), (9, 1.4), (8, .8), (.1, .8)], 'Oro', 22, 'x'); p.torno((0, 0, 0), [(.1, -.8), (8, -.8), (9, -1.4)], 'Oro', 22, 'x'); [p.caja((x, 0, 0), (.6, 2, 9), 'Oro', .2) for x in (1, -1)]
    p = N('Recibo'); F = [[(x * 5, -7 + 14 * k, 2.4 * sin(x * .7) + .0) for x in range(21)] for k in (0, 1)]; p.piel(F, 'Papel', cerrado=False); p.piel([[(a, b, c - .3) for a, b, c in f] for f in F[::-1]], 'Papel', cerrado=False)
    p = N('Etiquetadora'); p.caja((0, 0, 4), (30, 30, 8), 'Oscuro', 2); p.cil((0, 0, 8.6), 9, 1.4, 'Neon', bisel=.3)
    p = N('CarroExpedicion'); carro_exp(p)
    p = N('Colgante'); p.caja((0, 0, 0), (2, 200, 66), 'Rojo', .6); [p.tubo([(0, s * 80, 33), (0, s * 80, 102)], .6, 'Metal', 5) for s in (-1, 1)]; [p.caja((k * 1.2, 0, s * 29), (.5, 194, 3), 'Mostaza', .1) for s in (-1, 1) for k in (-1, 1)]
    for i in range(8): p = N('Afiche%d' % i); celda(p, (0, 0, 0), (1, 100, 200), i, 'Afiches', 4, 2, plano=True); p.caja((-.4, 0, 0), (.8, 104, 204), 'Oscuro', .2)
    p = N('Luna'); bola(p, (0, 0, 0), 100, 'Papel', n=40)
    return M


def rotulos(M):
    """Letreros con letras aparte por idioma (se exportan con LETRAS = ES / EN)."""
    import plano
    def N(n): M[n] = Pieza('SM_S_' + n); return M[n]
    for i, l in enumerate(plano.LOCALES):
        p = N('Rotulo%d' % i); letras(p, l['es'], l['en'], (0, 0, 0), 58 if len(l['es']) < 14 else 50, ('Rotulo', 'NeonCian', 'Neon')[i % 3], 7, bisel=1.4)
    p = N('RotuloFachada'); letras(p, 'SALDO', 'FINAL', (0, 0, 130), 300, 'Neon', 26, bisel=5); letras(p, 'FINAL ', 'SALE', (0, 0, -130), 300, 'Neon', 26, bisel=5)
    p = N('RotuloPersonal'); letras(p, 'SOLO EMPLEADOS', 'STAFF ONLY', (0, 0, 0), 46, 'NeonCian', 6, bisel=1.2)
    p = N('RotuloInfo'); letras(p, 'INFORMACIÓN', 'INFORMATION', (0, 0, 0), 24, 'Rotulo', 3, bisel=.6)
    p = N('RotuloColgante'); letras(p, 'TODO SE VA', 'ALL MUST GO', (1.4, 0, 0), 27, 'Papel', 1.4, bisel=.2); letras(p, 'TODO SE VA', 'ALL MUST GO', (-1.4, 0, 0), 27, 'Papel', 1.4, (0, 0, 180), bisel=.2)
    p = N('RotuloMontacargas'); letras(p, 'SALIDA DE CARGA', 'FREIGHT EXIT', (0, 0, 0), 26, 'Rotulo', 3, bisel=.6)
    p = N('RotuloCocina'); letras(p, 'COCINA ABIERTA', 'KITCHEN OPEN', (0, 0, 0), 34, 'Rotulo', 4, bisel=.8)


def zapato(p, c, mat, yaw=0):
    with p.en(c, (0, 0, yaw)): p.piel([[(x, w * cos(a), max(0, h * (.42 + .62 * sin(a)))) for a in [tau * i / 10 for i in range(10)]] for x, w, h in ((-10, 2.6, 5), (-8, 3.8, 10), (-3, 4, 10), (3, 4.2, 6.6), (9, 4.4, 5), (13, 2.6, 3))], mat); p.caja((1, 0, .4), (24, 8, .9), 'Blanco', .3)
def frasco(p, c, k, yaw=0):
    m = ('Rosa', 'Lila', 'Teal', 'Mostaza', 'Rojo', 'Azul')[k % 6]
    with p.en(c, (0, 0, yaw)):
        if k % 3 == 0: p.caja((0, 0, 5), (5, 8, 10), m, 1.6); p.caja((0, 0, 11.6), (3, 3, 3), 'Oro', .5)
        elif k % 3 == 1: p.torno((0, 0, 0), [(3, 0), (4.6, 4), (3, 8), (1.4, 10), (1.4, 12)], m, 12); bola(p, (0, 0, 13), 2, 'Oro', n=7)
        else: p.cil((0, 0, 6), 3.2, 12, m, bisel=.8, seg=12); p.cil((0, 0, 13.4), 1.8, 3, 'Oro', bisel=.4, seg=10)
def lentes(p, c, rot, mat):
    with p.en(c, rot): [p.aro((0, s * 3.6, 0), 3, .5, mat, 'x', 9, 3) for s in (-1, 1)]; [p.caja((0, s * 3.6, 0), (.4, 4.6, 4.6), 'Oscuro', 0) for s in (-1, 1)]; p.tubo([(0, -1, .6), (0, 1, .6)], .4, mat, 5)
def tele(p, c, w, viejo, viva):
    with p.en(c):
        if viejo: p.caja((-4, 0, 26), (40, w, 50), 'Madera', 3); p.caja((17, -5, 27), (3, w - 18, 38), 'Oscuro', 3); bola(p, (17.6, -5, 27), 1, 'Pantalla' if viva else 'Oscuro', (2.4, (w - 24) / 2, 16), 12); [p.cil((17, w / 2 - 7, 36 - i * 9), 2.4, 3, 'Metal', 'x', .5, 10) for i in range(2)]; [p.tubo([(-6, 0, 50), (-10, s * 18, 74 if s > 0 else 66)], .6, 'Metal', 5) for s in (-1, 1)]
        else: p.caja((4, 0, 28), (8, w, 44), 'Oscuro', 1.6); p.caja((8.4, 0, 29), (.8, w - 6, 37), 'Pantalla' if viva else 'Boca', .2); p.caja((4, 0, 3), (18, 28, 3), 'Oscuro', .8); p.caja((4, 0, 6), (4, 8, 6), 'Oscuro', .6)
def peluche(p, c, e, mat, yaw=0, roto=False):
    """Oso con sombrero de seta."""
    with p.en(c, (0, 0, yaw), e):
        loft(p, [(4, 0, 26, 30), (16, 0, 38, 42), (44, 0, 40, 42), (68, 0, 28, 30), (80, 2, 16, 18)], mat, 20, 4, 1.6, 2, f=.05); bola(p, (6, 0, 102), 32, mat, (1, 1.08, .94), 14); bola(p, (32, 0, 95), 13, 'TelaClara', (.9, 1.1, .8), 10); bola(p, (43, 0, 100), 4.4, 'Boca', (.8, 1.2, .9), 8); bola(p, (36, 0, 44), 24, 'TelaClara', (.35, 1, 1.1), 10)
        for s in (-1, 1):
            bola(p, (33, s * 12, 110), 4.6, 'Boca', n=8); org(p, {'a': ((8, s * 30, 66), 12), 'b': ((24, s * 50, 44), 12), 'c': ((34, s * 54, 26), 13)}, [('a', 'b'), ('b', 'c')], mat, 1); org(p, {'a': ((12, s * 24, 14), 16), 'b': ((44, s * 34, 14), 15), 'c': ((60, s * 36, 18), 17)}, [('a', 'b'), ('b', 'c')], mat, 1); bola(p, (0, s * 30, 126), 11, mat, (.6, 1, 1), 8)
        if roto: p.tubo([(37, 9, 113), (39, 15, 106)], .8, 'Rojo', 5); p.tubo([(37, 15, 113), (39, 9, 106)], .8, 'Rojo', 5); seta(p, (-6, 8, 128), 18, 14, semilla=8, n=18); seta(p, (4, -10, 130), 10, 8, semilla=9, n=14); p.torno((2, 0, 80), [(17, -3), (21, -2), (21, 2), (17, 3)], 'Tela', 18)
def tostadora(p):
    p.caja((0, 0, 14), (18, 34, 23), 'Teal', 5, 3); p.caja((0, 0, 2.6), (19, 35, 3), 'Oscuro', 1); [p.caja((0, s * 7.4, 27), (11, 9, 13), 'Oxido', 2.4, rot=(s * 4, 0, 0)) for s in (-1, 1)]; [p.caja((0, s * 7.4, 25.6), (13, 10.6, 1), 'Oscuro', .3) for s in (-1, 1)]
    for s in (-1, 1): bola(p, (8.6, s * 7, 17.6), 3.8, 'Blanco', (.5, 1, 1), 10); bola(p, (10.2, s * 6, 17), 1.7, 'Boca', (.6, 1, 1), 8); p.caja((10.4, s * 7, 22), (1.2, 8, 1.6), 'Oscuro', .5, rot=(s * -20, 0, 0))
    p.tubo([(9.4, -6, 8.4), (9.8, -2.4, 10.4), (9.8, 2.4, 10.4), (9.4, 6, 8.4)], .8, 'Oscuro', 6); p.caja((0, 18, 16), (4, 4, 2.4), 'Oscuro', .8); p.tubo([(-9, 0, 5), (-16, 3, 1), (-24, -4, .8), (-30, 2, .8)], .7, 'Goma', 6)
def queso(p):
    b = [(-10, -20), (10, -20), (10, 18), (-10, 18)]; p.piel([[(x, w, 14) for x, w in b], [(x, w, 14 + (22 if w < 0 else 15)) for x, w in b]], 'Mostaza')
    for x, w, z, r in ((10, -13, 19, 2.8), (10, 9, 25, 3.4), (10, 13, 18, 2.2), (10, -3, 17, 2), (2, -8, 34.4, 3.4), (-4, 6, 31.8, 2.8)): bola(p, (x, w, z), r, 'Oxido', (.3, 1, 1) if x > 9 else (1, 1, .3), 8)
    for w in (-7, 4): bola(p, (10.4, w, 27), 3, 'Blanco', (.6, 1, 1), 10); bola(p, (12, w + .5, 27), 1.3, 'Boca', n=7)
def auto(p, q):
    """Auto abandonado, original: compacto cuadrado de los noventa."""
    pr = [(-206, 30, 60), (-204, 62, 78), (-190, 84, 84), (-120, 92, 88), (90, 90, 88), (188, 76, 84), (206, 56, 78), (208, 32, 62)]; F = [[(x, w, z) for w, z in ((-a, 26), (-a - 2, 40), (-a - 1, h * .75), (-a + 8, h), (a - 8, h), (a + 1, h * .75), (a + 2, 40), (a, 26))] for x, h, a in pr]; p.piel(F, 'Teal')
    p.piel([[(-150, -74, 90), (-150, 74, 90), (74, 74, 90), (74, -74, 90)], [(-118, -62, 136), (-118, 62, 136), (18, 62, 136), (18, -62, 136)]], 'Oscuro'); p.caja((-50, 0, 138), (140, 126, 5), 'Teal', 2.4); [p.tubo([(x0, s * 74, 90), (x1, s * 63, 137)], 3, 'Teal', 6) for s in (-1, 1) for x0, x1 in ((-150, -119), (74, 19), (-52, -52))]
    for s in (-1, 1):
        for x in (-128, 126):
            p.torno((x, s * 78, 31), [(30, -10), (31, -8), (31, 8), (30, 10)], 'Goma', 24, 'y'); p.cil((x, s * 78, 31 if x < 0 else 30), 19, 22, 'Oxido', 'y', 1, 16)
        p.caja((206, s * 56, 56), (6, 26, 14), 'Papel', 2); p.caja((-206, s * 60, 58), (5, 22, 16), 'Rojo', 2); p.caja((0, s * 89.6, 58), (260, 2, 3), 'Metal', .6)
    p.caja((210, 0, 36), (12, 156, 14), 'Oscuro', 4); p.caja((-210, 0, 36), (12, 156, 14), 'Oscuro', 4); p.caja((208, 0, 57), (3, 76, 12), 'Oscuro', 1); hongos(p, ((130, 30, 84, 26, 20), (150, 14, 80, 16, 12), (118, 50, 86, 14, 10), (-60, -20, 139, 20, 17)), q)
def carro_exp(p):
    """Carretilla de expedición de Ganga: cesta de carrito ancha. La caja de choque es 76 x 59 x 33 desde el suelo."""
    p.caja((0, 0, 19), (92, 66, 4), 'Metal', 1)
    for s in (-1, 1):
        for x in (-34, 34): p.cil((x, s * 30, 8), 8, 4, 'Goma', 'y', .8, 18); p.cil((x, s * 30, 8), 3.4, 5, 'Metal', 'y', .4, 10); p.caja((x, s * 30, 15), (5, 7, 6), 'Metal', .8)
    a, b, z0, z1 = (46, 33), (54, 38), 21, 54; A = [(s * a[0], t * a[1], z0) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; B = [(s * b[0], t * b[1], z1) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; Q = lambda u, v, t: tuple(u[i] + (v[i] - u[i]) * t for i in range(3)); p.tubo(B + [B[0]], 2, 'Rojo', 8); p.tubo(A + [A[0]], 1.4, 'Metal', 8)
    for i in range(4): n = 14 if i % 2 == 0 else 9; [p.tubo([Q(A[i], A[(i + 1) % 4], k / n), Q(B[i], B[(i + 1) % 4], k / n)], .6, 'Metal', 5, tapas=False) for k in range(n + 1)]; [p.tubo([Q(A[i], B[i], t), Q(A[(i + 1) % 4], B[(i + 1) % 4], t)], .7, 'Metal', 5, tapas=False) for t in (.35, .68)]
    [p.tubo([(-54, s * 34, 54), (-76, s * 34, 92)], 2, 'Metal', 8) for s in (-1, 1)]; p.tubo([(-76, -37, 92), (-76, 37, 92)], 2.8, 'Rojo', 10); p.caja((55, 0, 42), (2, 40, 16), 'Mostaza', .8, rot=(0, 13, 0)); seta(p, (50, 34, 53), 9, 8, semilla=2, n=16)


def casco(plano):
    """Edificio: las cajas del plano, por zona y celda de 20 m, con zócalo y remate en las paredes."""
    C = {}
    for z, L_ in plano.CASCO.items():
        for c, t, mat, cab in L_:
            k = 'Casco_%s_%d_%d' % (z, floor(c[0] / 2400), floor(c[1] / 2400))
            if k not in C: C[k] = Pieza('SM_S_' + k)
            p = C[k]; p.caja(c, t, mat, .6 if min(t) > 6 else 0, 1, rot=(0, -cab, 0))   # Blender gira al revés que el cabeceo de Unreal: sin el signo la rampa se veía al contrario que su choque
            if mat.startswith('Pared') and min(t[:2]) <= 32 and max(t[:2]) > 60 and t[2] > 90:
                ex = 0 if t[0] < t[1] else 1; g = t[ex] + 5; bajo = c[2] - t[2] / 2
                for zz, h, m2 in ((bajo + 7, 14, 'Zocalo'), (c[2] + t[2] / 2 - 4, 8, 'Crema')) if bajo < 5 else ():
                    p.caja((c[0], c[1], zz), (g, t[1], h) if ex == 0 else (t[0], g, h), m2, .8, 1)
    return C
