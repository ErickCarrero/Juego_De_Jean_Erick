"""Mobiliario de la terraza y el comedor, trastos y vehículos de los clientes."""


def seccion(x, w, z0, z1, e=3.4, n=28):
    c, h = (z0 + z1) / 2, (z1 - z0) / 2
    f = lambda v: (abs(v) ** (2 / e)) * (1 if v >= 0 else -1)
    return [(x, w * f(cos(tau * i / n)), c + h * f(sin(tau * i / n))) for i in range(n)]


def taburete(p, c, mat='Vinilo', h=48):
    with p.en(c):
        p.torno((0, 0, 0), [(20, -2), (21, 1), (16, 5), (6, 9), (4.5, 14), (4.5, h - 10), (10, h - 5), (0, h - 5)], 'Metal', 22)
        p.aro((0, 0, 18), 14, 1.6, 'Metal', seg=22, lados=8)
        for k in range(3):
            p.tubo([(0, 0, 18), (14 * cos(tau * k / 3), 14 * sin(tau * k / 3), 18)], 1.3, 'Metal', lados=6)
        p.torno((0, 0, h - 6), [(18, 0), (21, 1.5), (21, 4), (18.5, 5.5)], 'Metal', 26)
        p.torno((0, 0, h - 1), [(18, 0), (21.5, 3), (21, 7.5), (16, 10.5), (7, 11.5), (0, 10.5)], mat, 26)


def cubierto(p, z, lado=1):
    """Servilletero, botes de salsa y un vaso."""
    p.caja((0, 0, z + 9), (11, 9, 18), 'Metal', bisel=2.5); p.caja((0, 0, z + 10), (12, 5, 14), 'TelaClara', bisel=1)
    for k, m in ((-1, 'Rojo'), (1, 'Mostaza')):
        p.torno((lado * 4 * k, 13, z), [(3.6, 0), (4, 1.5), (4, 12), (3, 14), (1.2, 17), (.5, 22), (0, 22)], m, 14)


def patio():
    p = Pieza('SM_L_MesaPatio')
    # Mesa redonda con sombrilla a rayas y cuatro asientos.
    p.torno((0, 0, 0), [(34, -2), (35, 2), (28, 7), (8, 12), (6.5, 20), (6.5, 66), (16, 71), (0, 71)], 'Metal', 28)
    p.torno((0, 0, 70), [(56, 0), (61, 2), (62, 5), (60, 7.5), (0, 8)], 'Crema', 40); p.aro((0, 0, 74), 61, 2.6, 'Metal', seg=40, lados=8)
    p.tubo([(0, 0, 76), (0, 0, 262)], 3, 'Metal', lados=12)
    n = 12
    for i in range(n):
        filas = []
        for k in range(7):
            t = k / 6; r = 132 * t; z = 262 - 58 * t ** 1.55
            filas.append([(r * cos(tau * (i + j / 4) / n), r * sin(tau * (i + j / 4) / n), z - 5 * t * sin(pi * j / 4)) for j in range(5)])
        filas.append([(133 * cos(tau * (i + j / 4) / n), 133 * sin(tau * (i + j / 4) / n), 190 - 7 * sin(pi * j / 4)) for j in range(5)])
        m = 'Tela' if i % 2 else 'TelaClara'
        p.piel(filas, m, cerrado=False)
        p.piel([[(a * .995, b * .995, c - 1.4) for a, b, c in f][::-1] for f in filas], m, cerrado=False)
        p.tubo([(0, 0, 222), (92 * cos(tau * i / n), 92 * sin(tau * i / n), 226)], 1, 'Metal', lados=5)
    p.torno((0, 0, 260), [(7, 0), (8, 3), (4, 8), (5, 12), (3, 17), (0, 18)], 'Rojo', 16)
    p.torno((0, 0, 218), [(7, 0), (8, 3), (8, 7), (0, 10)], 'Metal', 16)
    for k in range(4):
        a = tau * k / 4 + pi / 4
        taburete(p, (96 * cos(a), 96 * sin(a), 0), 'Vinilo' if k % 2 else 'Tela')
    with p.en((22, 16, 0), (0, 0, 40)):
        cubierto(p, 78)
    p.torno((-26, -18, 78), [(9, 0), (18, 3), (19, 4), (0, 4.6)], 'TelaClara', 24); p.torno((-26, -18, 81), [(12, 0), (12.5, 3), (9, 7.5), (0, 9)], 'Mostaza', 18)
    p.torno((-8, 34, 78), [(3.6, 0), (4.6, 12), (4.8, 12.5), (0, 13)], 'Teal', 14)
    return p


def guirnalda():
    """Cuatro postes y luces cruzadas sobre la terraza (origen: centro de la terraza)."""
    p = Pieza('SM_L_Guirnalda')
    P = [(-520, -520), (520, -520), (520, 520), (-520, 520)]
    for x, yy in P:
        p.torno((x, yy, 0), [(44, -2), (45, 26), (38, 32), (0, 32)], 'Oxido', 26); p.aro((x, yy, 24), 45, 2.5, 'Metal', seg=26, lados=6)
        p.tubo([(x, yy, 26), (x, yy, 372)], 5, 'Metal', lados=12); p.torno((x, yy, 370), [(7, 0), (7, 5), (0, 9)], 'Mostaza', 14)
        for k in range(7):     # planta de otro planeta en cada bidón
            a, h, r = AZAR.uniform(0, tau), AZAR.uniform(28, 62), AZAR.uniform(16, 34)
            c = [(x + 9 * cos(a), yy + 9 * sin(a), 30), (x + (9 + r * .4) * cos(a), yy + (9 + r * .4) * sin(a), 30 + h * .8), (x + (9 + r) * cos(a), yy + (9 + r) * sin(a), 30 + h)]
            p.barrer(c, [(-6, 0), (0, -1.6), (6, 0), (0, 1.6)], 'Teal')
    for i, j in ((0, 1), (1, 2), (2, 3), (3, 0), (0, 2), (1, 3)):
        a, b = V((*P[i], 366)), V((*P[j], 366)); n = 9 if j - i == 1 or i == 3 else 13; ca = 42
        p.cable(a, b, ca, 1.4, 'Negro', n=18)
        for k in range(1, n):
            t = k / n; q = a.lerp(b, t) - V((0, 0, ca * 4 * t * (1 - t)))
            p.cil((q.x, q.y, q.z - 4), 2.3, 7, 'Negro', seg=8, bisel=.4)
            p.torno((q.x, q.y, q.z - 17), [(0, 0), (4, 1.5), (5.4, 5), (4, 9), (2.2, 11)], 'LuzCalida', 10)
    return p


def reservado():
    """Dos bancos y mesa para el comedor. Largo en Y."""
    p = Pieza('SM_L_Reservado')
    for S in (-1, 1):
        with p.en((0, S * 88, 0), (0, 0, 0 if S < 0 else 180)):
            p.base((0, 6, 0), (138, 52, 14), 'Negro', bisel=2)
            p.base((0, 4, 12), (146, 60, 20), 'Teal', bisel=5, seg=3)
            p.caja((0, 10, 42), (146, 60, 22), 'Vinilo', bisel=9, seg=4)
            p.caja((0, -24, 78), (146, 17, 96), 'Vinilo', bisel=7, seg=4, rot=(6, 0, 0))
            for k in range(6):
                p.caja((-60 + k * 24, -13.5, 80), (19, 8, 72), 'Vinilo', bisel=3.8, seg=3, rot=(6, 0, 0))
            p.caja((0, -31, 78), (150, 6, 92), 'Teal', bisel=2.4, rot=(6, 0, 0)); p.tubo([(-73, -32, 126), (73, -32, 126)], 3.6, 'Metal')
            for q in (-1, 1):
                p.caja((q * 74, 2, 28), (3, 56, 6), 'Metal', bisel=1)
            if S > 0:       # parche de cinta en el respaldo
                p.caja((38, -9, 88), (34, 1.4, 8), 'TelaClara', bisel=.4, rot=(6, 22, 0)); p.caja((38, -8.8, 88), (32, 1.4, 8), 'TelaClara', bisel=.4, rot=(6, -26, 0))
    p.torno((0, 0, 0), [(24, 0), (25, 3), (16, 7), (6, 10), (5, 16), (5, 66), (18, 70), (0, 70)], 'Metal', 24)
    p.caja((0, 0, 74), (136, 74, 7), 'Crema', bisel=3, seg=3)
    c = redondo([(-68, -37, 74), (68, -37, 74), (68, 37, 74), (-68, 37, 74)], 7, 4, True)
    p.barrer(c, [(-1, -3.4), (1.6, -2.2), (1.6, 2.2), (-1, 3.4)], 'Metal', cerrado=True)
    with p.en((52, 0, 0), (0, 0, 90)):
        cubierto(p, 77.5)
    p.caja((-52, 0, 88), (2, 22, 26), 'Rojo', bisel=.6, rot=(0, 14, 0)); p.caja((-46, 0, 88), (2, 22, 26), 'TelaClara', bisel=.6, rot=(0, -14, 0))
    return p


def barra():
    p = Pieza('SM_L_Taburete')
    taburete(p, (0, 0, 0), h=74)
    return p


def trastos():
    """Contenedor, bidones y cajas junto a la cocina."""
    p = Pieza('SM_L_Trastos')
    with p.en((0, 0, 0)):
        p.caja((0, 0, 66), (120, 220, 104), 'Teal', bisel=6, seg=3)
        for k in range(7):
            p.caja((-62, -90 + k * 30, 64), (8, 9, 90), 'Teal', bisel=2)
        for S in (-1, 1):
            p.caja((-2, S * 55, 124), (126, 106, 7), 'Negro', bisel=3, rot=(0, 9 if S < 0 else 22, 0)); p.cil((-40, S * 88, 9), 10, 10, 'Goma', eje='y'); p.cil((40, S * 88, 9), 10, 10, 'Goma', eje='y')
        p.tubo([(-64, -50, 92), (-74, -50, 92), (-74, 50, 92), (-64, 50, 92)], 2.4, 'Metal', codo=6)
        for k in range(4):     # bolsas
            p.torno((-14 + 9 * k, -70 + k * 38, 112), [(4, 0), (24, 6), (27, 18), (16, 32), (4, 38), (6, 44), (0, 45)], 'Goma', 14)
    for x, yy, m in ((-30, 170, 'Oxido'), (34, 184, 'Mostaza'), (-6, 232, 'Oxido')):
        p.torno((x, yy, 0), [(28, 0), (29, 2), (28, 4), (28, 28), (30, 30), (28, 32), (28, 56), (30, 58), (28, 60), (28, 84), (29, 86), (26, 87), (0, 84)], m, 26)
    def cajon(c, t, yaw):
        with p.en(c, (0, 0, yaw)):
            p.base((0, 0, 0), (t[0] - 5, t[1] - 5, t[2]), 'Madera', bisel=.8)
            for k in range(3):
                for S in (-1, 1):
                    p.caja((S * t[0] / 2, 0, t[2] * (k + .5) / 3), (3, t[1], t[2] / 3 - 4), 'Madera', bisel=.7); p.caja((0, S * t[1] / 2, t[2] * (k + .5) / 3), (t[0], 3, t[2] / 3 - 4), 'Madera', bisel=.7)
            for a in (-1, 1):
                for b in (-1, 1):
                    p.caja((a * (t[0] / 2 + 1), b * (t[1] / 2 + 1), t[2] / 2), (6, 6, t[2] + 2), 'Metal', bisel=1.2)
    cajon((10, -170, 0), (74, 74, 62), 8); cajon((6, -172, 63), (56, 56, 46), -17); cajon((-6, -256, 0), (66, 66, 52), 24)
    return p


def rotor(p, c, r=34):
    with p.en(c):
        p.torno((0, 0, 0), [(r * .72, -13), (r * .95, -9), (r, 0), (r * .96, 9), (r * .7, 14), (0, 14)], 'Negro', 28)
        p.torno((0, 0, 0), [(0, -10), (r * .66, -10), (r * .7, -12), (0, -12.5)], 'LuzFria', 24)
        p.aro((0, 0, 0), r, 2.4, 'Metal', seg=28, lados=8)


def auto():
    """Utilitario flotante, frente hacia +X. La ranura Carroceria se tiñe por cliente."""
    p = Pieza('SM_L_Auto')
    S0 = [(-212, 58, 44, 84), (-206, 76, 36, 96), (-180, 86, 30, 104), (-110, 91, 27, 106), (0, 92, 26, 104), (90, 91, 26, 102), (160, 87, 29, 96), (200, 77, 35, 86), (215, 56, 43, 76)]
    p.piel([seccion(x, w, a, b, 4.2) for x, w, a, b in S0], 'Carroceria')
    p.piel([seccion(x, w, a, b, 4.5) for x, w, a, b in ((-196, 80, 22, 46), (-100, 94, 18, 46), (110, 94, 18, 46), (196, 78, 22, 46))], 'Negro')
    # Cabina: vidrio y techo con pilares.
    p.piel([seccion(x, w, 92, b, 3.6) for x, w, b in ((-150, 70, 100), (-118, 73, 146), (-60, 74, 160), (10, 74, 161), (52, 72, 150), (104, 68, 100))], 'Cristal')
    p.piel([seccion(x, w, a, b, 3.2) for x, w, a, b in ((-128, 60, 146, 152), (-112, 72, 150, 165), (-50, 77, 154, 172), (14, 77, 154, 172), (48, 68, 150, 161))], 'Carroceria')
    for s in (-1, 1):
        for a, b in (((-124, 72, 100), (-104, 70, 156)), ((-20, 76, 100), (-20, 74, 160)), ((98, 68, 98), (46, 70, 156))):
            p.tubo([(a[0], s * a[1], a[2]), (b[0], s * b[1], b[2])], 4.2, 'Carroceria', lados=8)
        p.barrer([(x, s * w, 66) for x, w in ((-196, 81), (-110, 92.5), (90, 92.5), (186, 81))], [(-1.6, -4), (1.6, -3), (1.6, 3), (-1.6, 4)], 'Metal')
        p.caja((-44, s * 93, 84), (18, 4, 4), 'Metal', bisel=1.4); p.caja((48, s * 93, 84), (18, 4, 4), 'Metal', bisel=1.4)
        p.tubo([(84, s * 72, 104), (84, s * 92, 112)], 2, 'Metal', lados=6); p.torno((82, s * 97, 114), [(9, 0), (10, 3), (6, 9), (0, 11)], 'Carroceria', 16, eje='x', rot=(0, 0, 0))
        # Aletas traseras, faros y pilotos.
        p.piel([[(-120, s * 80, 100), (-120, s * 86, 100), (-120, s * 83, 105)], [(-190, s * 78, 98), (-190, s * 87, 98), (-196, s * 84, 128)], [(-222, s * 78, 92), (-222, s * 85, 92), (-232, s * 83, 136)]], 'Carroceria')
        p.torno((206, s * 56, 66), [(16, -8), (17, 0), (15, 4), (13, 4)], 'Metal', 22, eje='x'); p.torno((207, s * 56, 66), [(13, 0), (11, 4), (0, 7)], 'LuzCalida', 20, eje='x')
        p.torno((-208, s * 62, 78), [(10, 4), (11, 0), (8, -5), (0, -7)], 'NeonRojo', 18, eje='x')
        for x in (-132, 132):
            rotor(p, (x, s * 78, 20)); p.tubo([(x, s * 40, 30), (x, s * 78, 30)], 7, 'Negro')
    p.barrer([(x, yy, 46) for x, yy in ((178, -86), (214, -66), (223, 0), (214, 66), (178, 86))], [(-4, -7), (4, -5), (6, 0), (4, 5), (-4, 7)], 'Metal')
    p.barrer([(x, yy, 50) for x, yy in ((-180, 86), (-212, 66), (-220, 0), (-212, -66), (-180, -86))], [(-4, -7), (4, -5), (6, 0), (4, 5), (-4, 7)], 'Metal')
    for k in range(5):
        p.caja((216, 0, 58 + k * 5), (6, 66, 2.4), 'Negro' if k % 2 else 'Metal', bisel=.7)
    p.caja((-218, 0, 74), (4, 44, 16), 'TelaClara', bisel=1)
    p.tubo([(-150, -60, 100), (-168, -60, 190)], 1, 'Metal', lados=5); p.torno((-168.5, -60, 188), [(0, 0), (5, 4), (5, 8), (0, 12)], 'Rojo', 10)
    return p


def furgon():
    """Camioneta de carga de otro cliente, más alta y cuadrada."""
    p = Pieza('SM_L_Furgon')
    p.piel([seccion(x, w, a, b, 6) for x, w, a, b in ((-250, 92, 34, 66), (-244, 100, 28, 72), (70, 102, 26, 74), (190, 98, 28, 92), (238, 88, 34, 88), (246, 74, 42, 80))], 'Carroceria')
    p.piel([seccion(x, w, a, b, 6) for x, w, a, b in ((-236, 90, 18, 42), (228, 88, 18, 42))], 'Negro')
    p.piel([seccion(x, w, 80, b, 5) for x, w, b in ((52, 90, 170), (60, 92, 176), (130, 90, 176), (196, 86, 96))], 'Cristal')
    p.piel([seccion(x, w, a, b, 5) for x, w, a, b in ((44, 92, 60, 180), (62, 95, 60, 184), (68, 95, 60, 184))], 'Carroceria')
    p.piel([seccion(x, w, a, b, 4) for x, w, a, b in ((62, 92, 170, 184), (130, 90, 172, 186), (142, 84, 172, 179))], 'Carroceria')
    # Caja con lona y carga.
    for s in (-1, 1):
        p.caja((-104, s * 96, 98), (286, 9, 58), 'Carroceria', bisel=3)
        for k in range(5):
            p.caja((-226 + k * 61, s * 102, 98), (9, 6, 56), 'Metal', bisel=1.5)
        p.tubo([(196, s * 86, 92), (132, s * 88, 176)], 4.6, 'Carroceria', lados=8)
        p.torno((240, s * 64, 66), [(15, -8), (16, 0), (13, 4)], 'Metal', 20, eje='x'); p.torno((241, s * 64, 66), [(12.5, 0), (0, 6)], 'LuzCalida', 20, eje='x')
        p.caja((-250, s * 80, 62), (6, 20, 12), 'NeonRojo', bisel=2)
        for x in (-160, 160):
            rotor(p, (x, s * 84, 20), 38)
    p.caja((-248, 0, 98), (9, 190, 58), 'Carroceria', bisel=3)
    for k in range(4):
        x = -225 + k * 78
        p.tubo([(x, -94, 124), (x, -94, 176), (x, 0, 206), (x, 94, 176), (x, 94, 124)], 3, 'Metal', codo=40, lados=8)
    lona = []
    for i in range(13):
        x = -232 + i * 21
        hund = 4 * abs(sin(pi * (x + 225) / 78))
        lona.append([(x, 98 * cos(a) * (1 if abs(cos(a)) > .3 else 1), 128 + (82 - hund) * sin(a) ** .8) for a in [pi * j / 14 for j in range(15)]])
    p.piel(lona, 'TelaClara', cerrado=False); p.piel([[(a, b * .985, c - 1.5) for a, b, c in f][::-1] for f in lona], 'TelaClara', cerrado=False)
    p.caja((250, 0, 44), (12, 176, 14), 'Metal', bisel=4); p.caja((-256, 0, 40), (12, 180, 12), 'Metal', bisel=4)
    for k in range(4):
        p.caja((246, 0, 60 + k * 7), (5, 90, 3), 'Negro', bisel=.8)
    p.tubo([(74, 84, 180), (74, 100, 236)], 4, 'Oxido')
    return p
