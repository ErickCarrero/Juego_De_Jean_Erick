"""Nave de reparto, primera versión (oxidada). Espacio de ANaveExterior::Cuerpo: Z=0 es la panza, frente +X.
Pivotes: Casco en el cuerpo, Portón en la bisagra (XCola), Patas en el cuerpo con el suelo en Z=-170."""
COLA, NARIZ = -1050, 880


def ruta_seccion(w, z0, z1, r=60, n=5):
    q = redondo([(-w, z0, 0), (w, z0, 0), (w, z1, 0), (-w, z1, 0)], r, n, True)
    return [(a[0], a[1]) for a in q]


def tramo(p, estaciones, mat):
    """estaciones = [(x, medio ancho, z0, z1, radio)]"""
    p.piel([[(x, a, b) for a, b in ruta_seccion(w, z0, z1, r)] for x, w, z0, z1, r in estaciones], mat)


def casco():
    p = Pieza('SM_L_Reparto')
    # Chasis y caja de carga abierta atrás.
    tramo(p, [(COLA + 6, 330, -4, 74, 26), (NARIZ + 40, 330, -4, 74, 26), (NARIZ + 190, 280, 20, 80, 26)], 'Negro')
    for S in (-1, 1):
        p.barrer([(COLA, S * 338, 62), (NARIZ + 60, S * 338, 62)], [(-9, -16), (9, -16), (9, 16), (-9, 16)], 'Mostaza')
        for k in range(9):
            x = COLA + 110 + k * 212
            p.caja((x, S * 338, 26), (40, 20, 44), 'Metal', bisel=4); p.tornillos((x - 11, S * 349, 26), (x + 11, S * 349, 26), 2, r=3.2, hacia=(0, S, 0))
    # Paredes: chapas acanaladas de colores distintos entre postes, esquinas redondas y techo abombado.
    AN, ALTO, FIN = 392, 566, 300
    for S in (-1, 1):
        p.caja(((COLA + FIN) / 2, S * (AN - 14), 312), (FIN - COLA - 30, 10, 476), 'Crema', bisel=2)
        colores = ['Crema', 'Teal', 'Crema', 'Oxido', 'Crema'] if S > 0 else ['Crema', 'Crema', 'Oxido', 'Crema', 'Mostaza']
        for i in range(5):
            x = COLA + 30 + 262 * (i + .5)
            p.chapa((x, S * (AN - 6), 196), 240, 214, colores[i], rot=(0, 0, 90 if S < 0 else -90), onda=22, hondo=6)
            p.caja((x, S * (AN - 5), 420), (246, 8, 196), 'Crema' if i != 1 else ('Crema' if S < 0 else 'Metal'), bisel=3)
            for z in (330, 512):
                p.tornillos((x - 112, S * AN, z), (x + 112, S * AN, z), 7, r=2.8, hacia=(0, S, 0))
        for i in range(6):
            x = COLA + 30 + 262 * i
            p.caja((x, S * (AN + 2), 312), (20, 22, 484), 'Metal' if i not in (0, 5) else 'Teal', bisel=4)
            for z in (120, 310, 500):
                p.caja((x, S * (AN + 12), z), (28, 8, 30), 'Oxido', bisel=2)
        p.barrer([(COLA + 10, S * AN, 312), (FIN, S * AN, 312)], [(-7, -11), (7, -11), (10, 0), (7, 11), (-7, 11)], 'Rojo')
        p.barrer([(COLA + 10, S * AN, 552), (FIN, S * AN, 552)], [(-10, -14), (10, -14), (12, 0), (4, 16), (-10, 16)], 'Teal')
        # Rótulo de reparto a cada lado.
        with p.en((-390, S * (AN + 3), 424), (0, 0, 90 if S < 0 else -90)):
            p.caja((-2, 0, 0), (8, 640, 128), 'Teal', bisel=3); p.caja((-5, 0, 0), (6, 620, 110), 'TelaClara', bisel=2)
            p.texto('PUERTO DUDOSO', (-11, 0, 16), 52, 'Rojo', grosor=5, fuente=FUENTE, bisel=.6, separa=1.03)
            p.texto('REPARTO ESPACIAL', (-11, 0, -34), 27, 'Teal', grosor=4, fuente=FUENTE, bisel=.4, separa=1.08)
    techo_ = [[(x, AN * cos(a) * 1.0, 556 + 62 * sin(a) ** .8) for a in [pi * i / 20 for i in range(21)]] + [(x, -AN, 540), (x, AN, 540)] for x in (COLA + 12, FIN)]
    p.piel(techo_, 'Metal')
    for i in range(6):
        x = COLA + 40 + i * 258
        p.barrer([(x, AN * cos(a), 557 + 62 * sin(a) ** .8) for a in [pi * k / 14 for k in range(15)]], [(-11, -3), (11, -3), (9, 7), (-9, 7)], 'Oxido' if i in (2, 4) else 'Teal')
    # Interior visible con la rampa abierta: bodega corta con cajas.
    p.caja((COLA + 215, 0, 78), (420, 2 * AN - 40, 10), 'Diamante', bisel=1); p.caja((COLA + 420, 0, 300), (12, 2 * AN - 40, 450), 'Gris', bisel=2)
    p.caja((COLA + 215, 0, 536), (420, 2 * AN - 40, 10), 'Negro', bisel=1)
    for S in (-1, 1):
        p.caja((COLA + 215, S * (AN - 30), 300), (420, 10, 450), 'Gris', bisel=1)
        p.caja((COLA + 200, S * 120, 528), (260, 16, 8), 'LuzCalida', bisel=2)
        for j, (dx, h) in enumerate(((330, 96), (240, 70))):
            p.base((COLA + dx, S * 270, 83), (84, 100, h), 'Madera', bisel=3)
            p.caja((COLA + dx, S * 270, 83 + h / 2), (86, 14, h + 2), 'Mostaza', bisel=.8)
        p.base((COLA + 335, S * 262, 179), (62, 74, 56), 'TelaClara', bisel=2); p.caja((COLA + 335, S * 262, 207), (64, 10, 58), 'Rojo', bisel=.8)
    with p.en((COLA + 412, 0, 0), (0, 0, 0)):
        p.caja((-2, 0, 215), (12, 170, 270), 'Mostaza', bisel=5); p.caja((-9, 0, 212), (8, 142, 250), 'Teal', bisel=5, seg=3)
        p.torno((-14, 0, 262), [(28, 0), (30, 3), (26, 7), (22, 3), (0, 2)], 'Metal', 24, eje='x', rot=(0, 180, 0))
    # Marco de la compuerta con franjas y luces.
    for S in (-1, 1):
        p.caja((COLA + 6, S * 305, 312), (36, 206, 500), 'Teal', bisel=7, seg=3)
        for k in range(9):
            p.caja((COLA - 13, S * 214, 104 + k * 48), (6, 26, 47), 'Mostaza' if k % 2 else 'Negro', bisel=1.4)
        p.caja((COLA - 12, S * 330, 150), (12, 62, 90), 'Negro', bisel=4); p.caja((COLA - 18, S * 330, 172), (8, 48, 34), 'NeonRojo', bisel=3); p.caja((COLA - 18, S * 330, 130), (8, 48, 32), 'LuzCalida', bisel=3)
        p.tubo([(COLA - 8, S * 272, 220), (COLA - 30, S * 272, 220), (COLA - 30, S * 272, 420), (COLA - 8, S * 272, 420)], 5, 'Metal', codo=14)
        p.tubo([(COLA - 4, S * 380, 480), (COLA - 26, S * 380, 480), (COLA - 26, S * 380, 330)], 6, 'Oxido', codo=16)
    p.caja((COLA + 6, 0, 536), (40, 812, 50), 'Teal', bisel=8, seg=3)
    p.texto('REPARTO', (COLA - 17, 0, 538), 34, 'Crema', grosor=5, fuente=FUENTE, bisel=.5, separa=1.1)
    p.caja((COLA - 6, 0, 60), (30, 560, 30), 'Mostaza', bisel=5)
    # Cabina: morro chato de furgón, parabrisas partido y visera.
    tramo(p, [(FIN - 4, 372, 40, 536, 70), (FIN + 40, 372, 36, 534, 80), (NARIZ - 90, 366, 34, 520, 96)], 'Teal')
    tramo(p, [(NARIZ - 92, 366, 34, 300, 90), (NARIZ + 60, 356, 34, 292, 90), (NARIZ + 168, 334, 42, 270, 84), (NARIZ + 232, 296, 60, 236, 70), (NARIZ + 250, 256, 84, 210, 52)], 'Teal')
    tramo(p, [(NARIZ - 96, 352, 290, 512, 84), (NARIZ - 30, 348, 288, 506, 84), (NARIZ + 112, 318, 280, 300, 9)], 'Cristal')
    tramo(p, [(NARIZ - 110, 368, 470, 526, 27), (NARIZ - 20, 362, 484, 526, 20), (NARIZ + 26, 348, 486, 510, 11)], 'Rojo')
    for yy, w in ((0, 9), (-326, 13), (326, 13)):
        k = .93 if yy else 1
        p.barrer([(NARIZ - 34, yy, 498), (NARIZ + 114, yy * k, 290)], [(-w, -7), (w, -7), (w, 9), (-w, 9)], 'Teal')
    for S in (-1, 1):     # limpiaparabrisas
        p.tubo([(NARIZ + 122, S * 40, 296), (NARIZ + 60, S * 190, 384)], 3, 'Negro', lados=6)
        # Ventana lateral, puerta y espejo.
        with p.en((590, S * 370, 0), (0, 0, 90 if S < 0 else -90)):
            p.caja((0, 0, 396), (12, 220, 150), 'Negro', bisel=16, seg=4); p.caja((-5, 0, 396), (8, 196, 128), 'Cristal', bisel=14, seg=4)
            for q in (-1, 1):
                p.caja((-1, q * 124, 270), (5, 5, 420), 'Negro', bisel=1)
            p.caja((-2, 0, 62), (5, 250, 5), 'Negro', bisel=1); p.caja((-8, 80, 280), (12, 40, 9), 'Metal', bisel=3)
            p.caja((-3, 0, 190), (7, 250, 26), 'Mostaza', bisel=2)
        p.tubo([(770, S * 366, 340), (800, S * 440, 350), (800, S * 440, 440)], 5, 'Metal', codo=20); p.caja((806, S * 446, 420), (16, 54, 92), 'Teal', bisel=8, seg=3); p.caja((797, S * 446, 420), (3, 44, 80), 'Metal', bisel=1)
        # Faros redondos con párpado; uno parpadea en el juego.
        p.torno((NARIZ + 206, S * 208, 158), [(60, -34), (62, 0), (57, 14), (50, 16), (46, 6)], 'Metal', 36, eje='x'); p.torno((NARIZ + 204, S * 208, 158), [(48, 6), (40, 18), (20, 28), (0, 31)], 'LuzCalida', 30, eje='x')
        p.torno((NARIZ + 226, S * 304 * .9, 96), [(20, -14), (21, 0), (15, 7), (0, 9)], 'Mostaza', 20, eje='x')
    # Parrilla con sonrisa y parachoques abollado.
    for k in range(5):
        a = [(NARIZ + 252, yy, 142 + k * 13 + 14 * (yy / 130) ** 2) for yy in (-130, -90, -45, 0, 45, 90, 130)]
        p.barrer(a, [(-4, -4), (4, -3), (5, 0), (4, 3), (-4, 4)], 'Metal' if k % 2 else 'Negro')
    p.barrer([(NARIZ + 120, -372, 60), (NARIZ + 236, -322, 58), (NARIZ + 282, -150, 54), (NARIZ + 276, 0, 58), (NARIZ + 286, 160, 50), (NARIZ + 240, 322, 60), (NARIZ + 120, 372, 60)], [(-12, -24), (10, -24), (18, -12), (18, 12), (10, 24), (-12, 24)], 'Metal')
    p.caja((NARIZ + 298, 0, 56), (6, 130, 34), 'TelaClara', bisel=2); p.texto('PD-01', (NARIZ + 303, 0, 56), 25, 'Negro', grosor=3, rot=(0, 0, 180), fuente=FUENTE, bisel=.2)
    # Techo: letrero con campana de reparto, balizas, aire, antena y red con bultos.
    with p.en((-300, 0, 612)):
        for x in (-190, 190):
            for S in (-1, 1):
                p.tubo([(x, S * 90, -10), (x, S * 60, 70)], 8, 'Gris')
        with p.en((0, 0, 126)):
            for S in (-1, 1):
                with p.en((0, S * 26, 0), (0, 0, 90 if S < 0 else -90)):
                    p.caja((0, 0, 0), (40, 520, 124), 'Rojo', bisel=14, seg=4); p.caja((-20, 0, 0), (6, 480, 90), 'Negro', bisel=5)
                    p.texto('A DOMICILIO', (-26, 0, 0), 60, 'NeonRojo', grosor=6, fuente=FUENTE, bisel=.8, separa=1.06)
            p.torno((0, 0, 62), [(150, 0), (154, 6), (146, 12), (142, 40), (118, 76), (76, 102), (28, 114), (0, 116)], 'Metal', 40)
            p.torno((0, 0, 176), [(9, 0), (9, 8), (18, 16), (19, 26), (11, 35), (0, 37)], 'Mostaza', 20)
    for S in (-1, 1):
        p.torno((420, S * 250, 528), [(30, 0), (32, 6), (26, 12), (0, 12)], 'Negro', 24); p.torno((420, S * 250, 540), [(22, 0), (22, 24), (14, 34), (0, 37)], 'LuzCalida', 22)
    p.base((560, 0, 526), (190, 260, 46), 'Gris', bisel=10, seg=3); p.rejilla((464, 0, 552), 200, 30)
    p.tubo([(280, -300, 560), (250, -300, 860)], 4, 'Metal', lados=8); p.torno((249, -300, 856), [(0, 0), (11, 7), (11, 15), (0, 24)], 'NeonRojo', 14)
    for c, t, m in (((-850, -130, 606), (150, 170, 80), 'Madera'), ((-870, 110, 610), (120, 130, 104), 'Teal'), ((-740, 170, 606), (90, 110, 58), 'Mostaza')):
        p.base(c, t, m, bisel=5, seg=3)
    for k in range(4):
        p.cable((-950 + 80 * k, -270, 590), (-950 + 80 * k, 270, 590), -52 - 6 * k, 3, 'Negro', n=14)
    # Soportes de motor y motores remendados.
    for S in (-1, 1):
        for x, z0, z1 in ((-880, 230, 270), (-640, 230, 270), (-560, 360, 300)):
            p.tubo([(x, S * 380, z0), (x, S * 640, z1)], 22, 'Gris', lados=12)
        p.caja((-760, S * 520, 300), (330, 250, 34), 'Oxido', bisel=8, seg=3)
        with p.en((-760, S * 720, 270)):
            p.torno((0, 0, 0), [(0, -282), (100, -282), (118, -330), (138, -318), (150, -250), (158, -120), (160, 60), (156, 180), (146, 262), (128, 296), (112, 300), (104, 262), (0, 250)], 'Teal' if S > 0 else 'Oxido', 40, eje='x')
            for x, r in ((-230, 156), (-60, 164), (150, 162)):
                p.aro((x, 0, 0), r, 9, 'Metal' if x != -60 else 'Mostaza', eje='x', seg=40, lados=8)
            p.torno((0, 0, 0), [(0, -297), (96, -297), (104, -340), (120, -378), (126, -372), (121, -326), (100, -284), (0, -284)], 'Metal', 36, eje='x')
            p.torno((-300, 0, 0), [(0, -14), (92, -14), (96, -4)], 'LuzFria', 32, eje='x')
            p.torno((262, 0, 0), [(26, 0), (24, 26), (10, 46), (0, 50)], 'Mostaza', 20, eje='x')
            for k in range(9):
                with p.en((276, 0, 0), (k * 40, 0, 0)):
                    p.caja((0, 62, 0), (6, 82, 30), 'Metal', bisel=2, rot=(24, 0, 0))
            for k in range(3):
                a = radians(35 + k * 60); p.caja((40 - k * 60, 160 * cos(a), 160 * sin(a)), (130, 60, 6), ['Metal', 'Mostaza', 'Oxido'][k], bisel=1.6, rot=(-math_deg(a) + 90 if False else 90 - math_deg(a), 0, 0))
            p.tubo([(120, -S * 130, 90), (160, -S * 230, 120), (160, -S * 330, 60)], 9, 'Mostaza', codo=40)
    # Propulsores de panza.
    for x, yy in ((560, 260), (560, -260), (-560, 330), (-560, -330)):
        p.torno((x, yy, -26), [(66, 0), (74, 4), (78, 26), (60, 44), (0, 46)], 'Gris', 32); p.torno((x, yy, -26), [(0, 6), (62, 2), (64, 0)], 'LuzFria', 28)
    # Remiendos.
    for x, z, w, h, S, m in ((420, 150, 120, 80, 1, 'Oxido'), (760, 230, 90, 110, -1, 'Metal'), (380, 470, 110, 60, -1, 'Oxido')):
        q = p.en((x, S * 372, z), (0, 0, 90 if S < 0 else -90))
        with q:
            p.caja((-2, 0, 0), (6, w, h), m, bisel=1.4, rot=(4, 0, 0))
            for T in (-1, 1):
                p.tornillos((-5, -w / 2 + 8, T * (h / 2 - 8)), (-5, w / 2 - 8, T * (h / 2 - 8)), 4, r=2.6)
    return p


def porton():
    """Rampa (la bisagra está en el origen y se extiende hacia -X)."""
    p = Pieza('SM_L_RepartoPorton')
    p.caja((-250, 0, -10), (500, 384, 18), 'Teal', bisel=4)
    for i in range(3):
        p.caja((-88 - i * 160, 0, 1), (152, 330, 5), 'Diamante', bisel=1.4)
    for S in (-1, 1):
        p.barrer([(-6, S * 180, 6), (-490, S * 180, 6)], [(-9, -12), (9, -12), (9, 12), (5, 17), (-5, 17), (-9, 12)], 'Mostaza')
        for k in range(5):
            p.caja((-60 - k * 95, S * 180, 24), (26, 7, 3), 'LuzCalida', bisel=1)
        p.cil((0, S * 172, -4), 15, 40, 'Metal', eje='y')
    for i in range(6):
        p.caja((-50 - i * 80, 0, 5), (9, 316, 5), 'Metal', bisel=1.6)
    for k in range(7):
        p.caja((-492, -156 + k * 52, -2), (18, 48, 10), 'Mostaza' if k % 2 else 'Negro', bisel=2)
    # Cara exterior (se ve con la rampa cerrada): costillas y el cuenco de la casa.
    for yy in (-120, 0, 120):
        p.caja((-250, yy, -24), (440, 18, 14), 'Oxido' if yy else 'Metal', bisel=3)
    for x in (-90, -410):
        p.caja((x, 0, -26), (18, 340, 14), 'Metal', bisel=3)
    return p


def patas():
    p = Pieza('SM_L_RepartoPatas')
    for x, yy in ((700, 380), (700, -380), (-650, 420), (-650, -420)):
        S = 1 if yy > 0 else -1; q = yy - S * 80
        p.torno((x, q, -170), [(74, 0), (78, 5), (70, 16), (34, 26), (26, 40), (0, 40)], 'Metal', 30); p.aro((x, q, -160), 70, 6, 'Mostaza', seg=30, lados=8)
        p.cil((x, q, -92), 17, 110, 'Metal', seg=20); p.cil((x, q, -34), 30, 90, 'Oxido', seg=20)
        p.aro((x, q, -78), 30, 5, 'Negro', seg=20, lados=8)
        p.tubo([(x - 90, q - S * 20, 6), (x - 14, q, -110)], 9, 'Gris'); p.tubo([(x + 90, q - S * 20, 6), (x + 14, q, -110)], 9, 'Gris')
        p.cable((x + 24, q, -20), (x + 20, q, -140), 0, 4, 'Negro', n=3)
    return p
