"""Edificio del restaurante: muros, techo, letrero y autoservicio. Medidas en el espacio de NaveTiendaBlockout."""
MURO = [(-2500, 235), (-2500, 1450), (2500, 1450), (2500, -1450), (1430, -1450), (1430, -2800), (-260, -2800), (-260, -1450), (-2500, -1450), (-2500, -235)]
CONTORNO = [(-2500, 1450), (2500, 1450), (2500, -1450), (1430, -1450), (1430, -2800), (-260, -2800), (-260, -1450), (-2500, -1450)]
FUENTE = str(Path(bpy.utils.resource_path('LOCAL')) / 'datafiles' / 'fonts' / 'Inter.woff2')
FUENTE = FUENTE if Path(FUENTE).exists() else None


def z3(P, z):
    return [(p[0], p[1], z) for p in P]


def camino(pts, z, r=130, n=6):
    return redondo(z3(pts, z), r, n)


def franja(p, pts, z0, z1, fuera, mat, dentro=-12, cerrado=False, r=130, bisel=2):
    """Banda horizontal del muro con canto redondeado."""
    b = min(bisel, (z1 - z0) * .3)
    perfil = [(dentro, z0), (fuera - b, z0), (fuera, z0 + b), (fuera, z1 - b), (fuera - b, z1), (dentro, z1)]
    p.barrer(redondo(z3(pts, 0), r, 6, cerrado), perfil, mat, cerrado=cerrado)


def muros():
    p = Pieza('SM_L_Edificio')
    # Zócalo y panel bajo: todo el perímetro menos la puerta.
    franja(p, MURO, -4, 38, 13, 'Negro')
    franja(p, MURO, 38, 96, 3, 'Teal')
    # Autoservicio y ventanales: tramos de muro entre los huecos.
    tramos = [[(-2500, 235), (-2500, 395)],
              [(-2500, 1205), (-2500, 1450), (2500, 1450), (2500, 1000)],
              [(2500, 235), (2500, -235)],
              [(2500, -1000), (2500, -1450), (1430, -1450), (1430, -2800), (725, -2800)],
              [(445, -2800), (-260, -2800), (-260, -1450), (-2500, -1450), (-2500, -1205)],
              [(-2500, -395), (-2500, -235)]]
    for t in tramos:
        franja(p, t, 96, 340, 0, 'Crema')
    # Molduras metálicas (bandas de cafetería vieja) y cornisa.
    for a, b, f, m in ((92, 101, 8, 'Metal'), (106, 110, 5, 'Metal')):
        franja(p, MURO[:2] + MURO[2:], a, b, f, m, bisel=3)
    for a, b, f, m in ((336, 348, 9, 'Metal'), (430, 442, 12, 'Metal'), (442, 470, 26, 'Rojo'), (470, 476, 30, 'Metal'), (476, 676, 4, 'Teal'), (676, 694, 16, 'Metal')):
        franja(p, CONTORNO, a, b, f, m, cerrado=True, bisel=4)
    franja(p, CONTORNO, 348, 430, 0, 'Rojo', cerrado=True)
    # Tubo de neón bajo la cornisa.
    p.barrer(redondo(z3(CONTORNO, 455), 130, 6, True), [(30 + 3.2 * cos(tau * i / 8), 3.2 * sin(tau * i / 8)) for i in range(8)], 'NeonRojo', cerrado=True)

    # Frente y costados con ritmo: listones, chapas acanaladas y parches remachados.
    def lado(a, b, mira, alto0=112, alto1=334, paso=150, chapas=()):
        a, b = V((*a, 0)), V((*b, 0))
        n = max(1, round((b - a).length / paso)); d = (b - a).normalized()
        yaw = {(-1, 0): 0, (1, 0): 180, (0, 1): -90, (0, -1): 90}[mira]
        h = V((*mira, 0))
        for i in range(n + 1):
            q = a.lerp(b, i / n)
            p.caja(q + h * 2 + V((0, 0, (alto0 + alto1) / 2)), (6, 9, alto1 - alto0), 'Crema', bisel=1.5, rot=(0, 0, yaw))
            if i < n and i in chapas:
                q = a.lerp(b, (i + .5) / n)
                w = (b - a).length / n - 14
                p.chapa(q + h * 1.5 + V((0, 0, (alto0 + alto1) / 2)), w, alto1 - alto0 - 10, AZAR.choice(['Gris', 'Metal', 'Oxido']), rot=(0, 0, yaw))
        for i in range(max(1, n // 3)):
            q = a.lerp(b, AZAR.uniform(.08, .92)); z = AZAR.uniform(140, 300); w, k = AZAR.uniform(50, 110), AZAR.uniform(40, 80)
            with p.en(q + h * 3 + V((0, 0, z)), (AZAR.uniform(-4, 4), 0, yaw)):
                p.caja((-1, 0, 0), (3, w, k), AZAR.choice(['Metal', 'Oxido', 'Teal', 'Mostaza']), bisel=.8)
                for S in (-1, 1):
                    p.tornillos((-2.5, S * (w / 2 - 5), -k / 2 + 5), (-2.5, S * (w / 2 - 5), k / 2 - 5), 3, r=1.8)
    lado((-2370, 1450), (2370, 1450), (0, 1), chapas=(1, 2, 7, 11, 12, 19, 25))
    lado((2370, -1450), (1560, -1450), (0, -1), chapas=(1, 3))
    lado((1430, -1580), (1430, -2670), (1, 0), chapas=(1, 2, 5))
    lado((1300, -2800), (740, -2800), (0, -1), chapas=(1,))
    lado((430, -2800), (-130, -2800), (0, -1), chapas=(2,))
    lado((-260, -2670), (-260, -1580), (-1, 0), chapas=(0, 3, 4))
    lado((-390, -1450), (-2370, -1450), (0, -1), chapas=(2, 3, 8, 12))
    # Banda roja: paneles y parapeto con costillas.
    for S in (-1, 1):
        for i in range(17):
            x = -2300 + i * 287
            if S < 0 and -330 < x < 1500:
                continue
            p.caja((x, S * 1453, 389), (5, 8, 80), 'Metal', bisel=1.5)
            p.caja((x, S * 1456, 576), (16, 10, 196), 'Teal', bisel=3)
    for i in range(9):
        yy = -1240 + i * 310
        p.caja((-2506, yy, 576), (10, 16, 196), 'Teal', bisel=3)
        p.caja((2506, yy, 576), (10, 16, 196), 'Teal', bisel=3)

    # Portal de la puerta: túnel, marco grueso y marquesina con focos.
    for S in (-1, 1):
        p.caja((-2440, S * 226, 200), (190, 26, 400), 'Gris', bisel=4)
        p.caja((-2536, S * 236, 205), (44, 44, 410), 'Mostaza', bisel=7, seg=3)
        for z in (30, 205, 380):
            p.caja((-2536, S * 236, z), (52, 52, 16), 'Negro', bisel=3)
        p.caja((-2560, S * 236, 205), (6, 9, 300), 'NeonCian', bisel=2.5)
    p.caja((-2440, 0, 412), (190, 480, 24), 'Gris', bisel=4)
    p.caja((-2585, 0, 428), (190, 640, 26), 'Negro', bisel=8, seg=3)
    p.caja((-2585, 0, 443), (206, 660, 9), 'Metal', bisel=3)
    for i in range(5):
        p.cil((-2590, -240 + i * 120, 413), 17, 5, 'LuzCalida', bisel=1)
        p.aro((-2590, -240 + i * 120, 414), 19, 3, 'Metal', seg=20, lados=6)
    p.caja((-2600, 0, -.5), (240, 420, 4), 'Diamante', bisel=1.5)

    # Ventanales del frente: vitrina con fondo cálido, lámparas y siluetas del comedor.
    for S in (-1, 1):
        c, w = S * 800, 810
        p.caja((-2424, c, 218), (6, w, 236), 'Interior', bisel=0.1)
        for q in (-1, 1):
            p.caja((-2462, c + q * (w / 2 - 2), 218), (78, 6, 240), 'Negro', bisel=.5)
        p.caja((-2462, c, 100), (78, w, 8), 'Madera', bisel=1); p.caja((-2462, c, 336), (78, w, 8), 'Negro', bisel=1)
        for i in range(4):
            yy = c - w / 2 + w * (i + .5) / 4
            p.cil((-2455, yy, 318), 1.2, 36, 'Negro', bisel=.2, seg=8)
            p.torno((-2455, yy, 274), [(20, 0), (21, 3), (13, 18), (5, 27), (0, 28)], 'Rojo', 18)
            p.cil((-2455, yy, 273), 14, 5, 'LuzCalida', seg=14)
            # Respaldo de un reservado con botellas y vasos encima del alféizar.
            p.caja((-2440, yy, 130), (22, w / 4 - 34, 62), 'Vinilo', bisel=9, seg=3)
            for k in range(3):
                h = AZAR.uniform(15, 30)
                p.torno((-2478, yy + (k - 1) * AZAR.uniform(16, 27), 104), [(5, 0), (5.5, 2), (5.5, h * .55), (2.2, h * .75), (2.2, h), (0, h)], AZAR.choice(['Teal', 'Mostaza', 'Rojo', 'Cristal']), 12)
        for i in range(5):
            yy = c - w / 2 + w * i / 4
            p.caja((-2502, yy, 218), (16, 11, 238), 'Metal', bisel=2.5)
        p.caja((-2502, c, 268), (12, w, 7), 'Metal', bisel=2)
        p.caja((-2506, c, 101), (34, w + 26, 10), 'Metal', bisel=3)
        # Persiana medio caída en un paño: el sitio todavía está descuidado.
        for i in range(7):
            p.caja((-2488, c + S * w * .125, 330 - i * 8.5), (3, w / 4 - 16, 7), 'TelaClara', bisel=.6, seg=1, rot=(1.8 * (i > 3), 24, 0))
        toldo(p, (-2512, c, 352), w + 50, 175, 66, 0)

    # Ventanas de atrás: marco exterior, el vidrio ya lo pone el interior.
    for S in (-1, 1):
        for a, b in ((96, 108), (404, 430)):
            p.caja((2494, S * 617, (a + b) / 2), (24, 780, b - a), 'Metal', bisel=3)

    # Costado del estacionamiento: tuberías, medidores, aires acondicionados y puerta de servicio.
    p.tubo([(-1500, 1476, -5), (-1500, 1476, 250), (-820, 1476, 250), (-820, 1476, 520)], 7, 'Oxido', codo=26)
    p.tubo([(-1470, 1474, -5), (-1470, 1474, 222), (-300, 1474, 222), (-300, 1474, 700)], 5, 'Metal', codo=20)
    p.tubo([(400, 1480, -5), (400, 1480, 300), (1650, 1480, 300), (1650, 1480, 640)], 10, 'Mostaza', codo=36, lados=14)
    for x in (560, 900, 1240, 1560):
        p.aro((x, 1480, 300), 11, 3, 'Negro', eje='x', seg=14, lados=6); p.caja((x, 1462, 300), (10, 26, 8), 'Negro', bisel=1)
    for x, z in ((-620, 210), (-60, 236)):
        aire(p, (x, 1492, z), -90)
    with p.en((900, 1452, 0), (0, 0, -90)):
        puerta_servicio(p)
    p.rejilla((1950, 1455, 220), 150, 90, rot=(0, 0, -90)); p.rejilla((-1150, 1455, 175), 90, 60, rot=(0, 0, -90))
    with p.en((-1960, 1454, 215), (0, 0, -90)):   # cuadro eléctrico
        p.caja((-10, 0, 0), (24, 90, 120), 'Gris', bisel=4); p.caja((-23, 0, 0), (4, 80, 110), 'Mostaza', bisel=1.5)
        p.caja((-26, 28, 0), (6, 6, 22), 'Negro'); p.cil((-24, -20, 32), 9, 5, 'Cristal', eje='x', seg=18)
        p.tubo([(-10, -30, 60), (-10, -30, 210)], 3, 'Negro'); p.tubo([(-10, 10, 60), (-10, 10, 210)], 3, 'Negro')

    techo(p)
    return p


def toldo(p, c, ancho, sale, cae, yaw, n=None):
    """Toldo a rayas con caída curva y faldón ondulado."""
    n = n or round(ancho / 46)
    with p.en(c, (0, 0, yaw)):
        for i in range(n):
            a, b = -ancho / 2 + ancho * i / n, -ancho / 2 + ancho * (i + 1) / n
            m = 'Tela' if i % 2 else 'TelaClara'
            filas = []
            for k in range(6):
                t = k / 5
                x, z = -sale * t, -cae * (t ** 1.45)
                filas.append([(x, a + (b - a) * j / 4, z + 3.4 * sin(pi * j / 4)) for j in range(5)])
            faldon = [(-sale - 2, a + (b - a) * j / 4, -cae - 20 - 9 * sin(pi * j / 4)) for j in range(5)]
            p.piel(filas + [faldon], m, cerrado=False)
            p.piel([[(q[0] + 1.6, q[1], q[2] - 1.6) for q in f][::-1] for f in filas + [faldon]], m, cerrado=False)
        for S in (-1, 1):
            p.tubo([(0, S * (ancho / 2 - 4), -cae - 26), (-sale + 4, S * (ancho / 2 - 4), -cae - 3)], 2.2, 'Metal', lados=8)
        p.tubo([(-sale, -ancho / 2, -cae), (-sale, ancho / 2, -cae)], 2.6, 'Metal', lados=8)


def aire(p, c, yaw):
    with p.en(c, (0, 0, yaw)):
        p.caja((-22, 0, 0), (66, 118, 86), 'TelaClara', bisel=6, seg=3)
        p.aro((-56, -14, 0), 33, 3.5, 'Negro', eje='x', seg=28, lados=8)
        p.cil((-52, -14, 0), 32, 6, 'Negro', eje='x', seg=28)
        for k in range(5):
            p.caja((-57, -14, 0), (3, 62, 11), 'Gris', bisel=1, rot=(k * 36, 24, 0))
        p.cil((-60, -14, 0), 7, 8, 'Metal', eje='x', seg=14)
        for k in range(6):
            p.caja((-56, 42, -28 + k * 11), (5, 22, 5), 'Gris', bisel=1)
        for S in (-1, 1):
            p.tubo([(10, S * 46, -50), (-46, S * 46, -50)], 3.5, 'Oxido', lados=8); p.tubo([(10, S * 46, -92), (-42, S * 46, -52)], 3, 'Oxido', lados=8)


def puerta_servicio(p):
    p.caja((-6, 0, 118), (20, 150, 246), 'Negro', bisel=4)
    p.caja((-15, 0, 114), (8, 126, 226), 'Gris', bisel=4, seg=3)
    for z in (58, 160):
        p.caja((-20, 0, z), (4, 96, 74), 'Gris', bisel=2.5)
    p.tubo([(-20, 44, 100), (-29, 44, 100), (-29, 44, 134), (-20, 44, 134)], 2.4, 'Metal', codo=6)
    p.caja((-24, 0, 262), (54, 170, 8), 'Mostaza', bisel=2, rot=(0, -10, 0)); p.cil((-20, 0, 252), 9, 10, 'LuzCalida', seg=16)
    p.base((-60, 0, -2), (100, 170, 14), 'Diamante', bisel=2)


def techo(p):
    planta = redondo(z3([(-2490, 1440), (2490, 1440), (2490, -1440), (1420, -1440), (1420, -2790), (-250, -2790), (-250, -1440), (-2490, -1440)], 0), 125, 6, True)
    p.losa([q[:2] for q in planta], 622, 642, 'Cubierta')
    # Equipos: sobre todo cerca del borde, que es lo que se ve desde la plaza.
    def equipo(c, t, yaw=0):
        with p.en(c, (0, 0, yaw)):
            p.base((0, 0, 0), (t[0] + 20, t[1] + 20, 14), 'Negro', bisel=3)
            p.base((0, 0, 14), t, 'Gris', bisel=9, seg=3)
            p.rejilla((-t[0] / 2 - 1, 0, 14 + t[2] * .52), t[1] * .72, t[2] * .58)
            p.cil((0, 0, 20 + t[2]), min(t[:2]) * .36, 16, 'Metal', seg=26)
            p.cil((0, 0, 29 + t[2]), min(t[:2]) * .32, 4, 'Negro', seg=26)
            p.tornillos((-t[0] / 2, -t[1] / 2 + 12, t[2]), (-t[0] / 2, t[1] / 2 - 12, t[2]), 5)
    equipo((-1950, 900, 642), (210, 280, 150), 0); equipo((-1500, -1050, 642), (190, 210, 120), 8); equipo((500, 800, 642), (260, 260, 150), 0)
    # Chimeneas de la cocina, con sombrerete.
    for x, yy, r, h in ((980, -2250, 44, 330), (820, -2370, 28, 250), (180, -2300, 34, 210)):
        p.torno((x, yy, 640), [(r + 16, 0), (r + 16, 10), (r, 26), (r, h * .4), (r + 4, h * .4 + 2), (r + 4, h * .4 + 10), (r, h * .4 + 12), (r, h)], 'Oxido', 22)
        for k in range(4):
            a = tau * k / 4 + .4
            p.tubo([(x + r * cos(a), yy + r * sin(a), 636 + h), (x + r * cos(a), yy + r * sin(a), 664 + h)], 2.4, 'Negro', lados=6)
        p.torno((x, yy, 662 + h), [(r + 18, 0), (r + 19, 3), (r * .5, 20), (0, 25)], 'Metal', 22)
    # Depósito de agua sobre patas.
    with p.en((-1150, 1020, 642)):
        p.torno((0, 0, 170), [(0, -12), (96, 0), (106, 10), (106, 190), (100, 200), (30, 246), (22, 250), (22, 262), (0, 264)], 'Mostaza', 32)
        for z in (182, 270, 352):
            p.aro((0, 0, z), 107, 4, 'Oxido', seg=32, lados=8)
        for k in range(4):
            a = tau * k / 4 + pi / 4; q = (84 * cos(a), 84 * sin(a)); w = (112 * cos(a), 112 * sin(a))
            p.tubo([(*w, 0), (*q, 180)], 7, 'Gris', lados=10)
            a2 = a + tau / 4
            p.tubo([(*w, 10), (90 * cos(a2), 90 * sin(a2), 150)], 3, 'Metal', lados=6)
        p.tubo([(0, 0, 160), (0, 0, 20), (300, 0, 20)], 9, 'Metal', codo=24)
        for k in range(9):
            p.tubo([(-112, -16, 20 + k * 38), (-112, 16, 20 + k * 38)], 1.8, 'Metal', lados=6)
        for S in (-1, 1):
            p.tubo([(-112, S * 16, 0), (-112, S * 16, 372)], 2.4, 'Metal', lados=6)
    # Antena parabólica torcida.
    with p.en((-2050, -900, 642)):
        p.tubo([(0, 0, 0), (0, 0, 130)], 8, 'Metal'); p.base((0, 0, 0), (70, 70, 10), 'Oxido')
        with p.en((-14, 0, 150), (8, -52, 24)):
            p.torno((0, 0, 0), [(6, -6), (40, 4), (78, 24), (100, 44), (103, 45), (80, 21), (42, 0), (6, -12)], 'TelaClara', 32)
            for k in range(3):
                a = tau * k / 3
                p.tubo([(92 * cos(a), 92 * sin(a), 38), (0, 0, 92)], 1.8, 'Negro', lados=6)
            p.cil((0, 0, 94), 8, 20, 'Rojo', seg=14)
    for x, yy in ((-2380, 1330), (-2380, -1330)):
        p.tubo([(x, yy, 640), (x, yy, 990)], 3.5, 'Metal', lados=8); p.torno((x, yy, 990), [(0, 0), (7, 5), (7, 14), (0, 19)], 'NeonRojo', 12)
        for k in range(3):
            p.tubo([(x - 34 + 6 * k, yy, 850 + 45 * k), (x + 34 - 6 * k, yy, 850 + 45 * k)], 1.6, 'Metal', lados=6)


TOTEM, GIRO_TOTEM = (-2790, -1450, 0), -20      # entre la puerta y el muelle, vuelto hacia el estacionamiento


def bocado(w, h, r=45, R=115):
    """Contorno (y, z) de un panel con la esquina de abajo a la derecha mordida."""
    q = []
    for cy, cz, a0 in ((w / 2 - r, h / 2 - r, 0), (-w / 2 + r, h / 2 - r, 90), (-w / 2 + r, -h / 2 + r, 180)):
        q += [(cy + r * cos(radians(a0 + 15 * k)), cz + r * sin(radians(a0 + 15 * k))) for k in range(7)]
    for k in range(31):         # tres dientes
        t = k / 30; a = radians(180 - 90 * t); m = R + 17 * abs(sin(3 * pi * t))
        q.append((w / 2 + m * cos(a), -h / 2 + m * sin(a)))
    return q


def totem():
    """Letrero alto de carretera con el nombre por los dos lados. Lo de abierto y cerrado va en estado()."""
    p = Pieza('SM_L_Totem')
    with p.en(TOTEM, (0, 0, GIRO_TOTEM)):
        p.base((0, 0, -2), (150, 470, 34), 'Gris', bisel=7, seg=3); p.base((0, 0, 30), (112, 430, 10), 'Mostaza', bisel=3)
        for S in (-1, 1):
            p.tubo([(0, S * 150, 30), (0, S * 150, 985)], 21, 'Teal', lados=18)
            for z in (46, 250, 452):
                p.aro((0, S * 150, z), 22, 6, 'Metal', seg=20, lados=8)
        for z in (150, 350):
            p.tubo([(0, -150, z), (0, 150, z)], 7, 'Metal')
        p.tubo([(0, -150, 150), (0, 150, 350)], 4, 'Metal', lados=8); p.tubo([(0, 150, 150), (0, -150, 350)], 4, 'Metal', lados=8)
        # Caja donde va encendido el estado.
        p.caja((0, 0, 552), (64, 620, 150), 'Metal', bisel=9, seg=3); p.caja((0, 0, 552), (72, 590, 122), 'Negro', bisel=5)
        # Panel del nombre, mordido.
        with p.en((0, 0, 825)):
            c = bocado(700, 360)
            p.piel([[(x, a, b) for a, b in c] for x in (-34, 34)], 'Crema')
            for S in (-1, 1):
                p.piel([[(S * x, a * e, b * e) for a, b in c] for x, e in ((32, .925), (39, .925), (41, .915))], 'Rojo')
            P = [V((0, a * .963, b * .963)) for a, b in c]
            largo = [(P[(i + 1) % len(P)] - P[i]).length for i in range(len(P))]; tot = sum(largo); n = 46
            for k in range(n):
                d = tot * k / n
                for i, L in enumerate(largo):
                    if d <= L:
                        q = P[i].lerp(P[(i + 1) % len(P)], d / L); break
                    d -= L
                for S in (-1, 1):
                    p.torno((S * 34, q.y, q.z), [(5.6, 0), (5.6, 2.4), (3.6, 6.6), (0, 8.4)], 'LuzCalida', 10, eje='x', rot=(0, 180 if S < 0 else 0, 0))
            for S in (-1, 1):
                with p.en((0, 0, 0), (0, 0, 0 if S < 0 else 180)):
                    EN = LETRAS == 'EN'
                    p.texto('EL BOCADO', (-50, 0, 78), 78 if EN else 92, 'Rotulo', grosor=16, fuente=FUENTE, bisel=1.5, separa=1.05)
                    p.texto('DUDOSO', (-50, S * 55, -68), 132 if EN else 112, 'Rotulo', grosor=16, fuente=FUENTE, bisel=1.5, separa=1.05)
        # Flecha hacia la puerta.
        F = [(322, 565), (430, 565), (430, 610), (520, 540), (430, 470), (430, 515), (322, 515)]
        p.piel([[(x, a, b) for a, b in F] for x in (-24, 24)], 'Mostaza')
        for S in (-1, 1):
            for a, b in ((345, 540), (380, 540), (415, 540), (450, 540), (485, 540), (450, 568), (450, 512)):
                p.torno((S * 24, a, b), [(6.5, 0), (6.5, 2.4), (4, 7), (0, 9)], 'LuzCalida', 10, eje='x', rot=(0, 180 if S < 0 else 0, 0))
    return p


def estado(nombre, texto, neon):
    """Lo que cambia al abrir o cerrar: marcos de neón y palabra, en el tótem y sobre la puerta."""
    p = Pieza('SM_L_' + nombre)
    def marco(x, w, h, r):
        q = [(x, -w / 2, -h / 2), (x, w / 2, -h / 2), (x, w / 2, h / 2), (x, -w / 2, h / 2)]
        for a, b in zip(q, q[1:] + q[:1]):
            p.tubo([a, b], r, neon, lados=8)
    with p.en(TOTEM, (0, 0, GIRO_TOTEM)):
        for S in (-1, 1):
            with p.en((0, 0, 552), (0, 0, 0 if S < 0 else 180)):
                marco(-40, 556, 94, 3)
                p.texto(texto, (-44, 0, 0), 84, neon, grosor=12, fuente=FUENTE, bisel=1.2, separa=1.12)
    with p.en(PUERTA):
        marco(-15, 350, 46, 1.8)
        p.texto(texto, (-18, 0, 0), 40, neon, grosor=8, fuente=FUENTE, bisel=.8, separa=1.15)
    return p


def abierto():
    return estado('Abierto', 'ABIERTO', 'NeonVerde')


def cerrado():
    return estado('Cerrado', 'CERRADO', 'NeonRojo')


PUERTA = (-2702, 0, 380)        # caja colgada del borde de la marquesina


def letrero():
    """Letrero del frente y la sopera gigante de la azotea. Origen: el del edificio."""
    p = Pieza('SM_L_Letrero')
    with p.en((-2640, 0, 566)):
        c = redondo([(0, -640, -105), (0, 640, -105), (0, 640, 105), (0, -640, 105)], 70, 6, True)
        p.piel([[(x, q[1], q[2]) for q in c] for x in (92, -4)], 'Negro')
        c2 = [(-5, q[1] * .985, q[2] * .93) for q in c]
        p.piel([c2, [(-12, q[1], q[2]) for q in c2], [(-14, q[1] * .995, q[2] * .97) for q in c2]], 'Rojo')
        P = [V(q) for q in c]
        largo = [(P[(i + 1) % len(P)] - P[i]).length for i in range(len(P))]; tot = sum(largo); n = 62
        for k in range(n):      # bombillas del borde
            d = tot * k / n
            for i, L in enumerate(largo):
                if d <= L:
                    q = P[i].lerp(P[(i + 1) % len(P)], d / L); break
                d -= L
            q = V((0, q.y * .992, q.z * .955))
            p.cil((-8, q.y, q.z), 6.5, 7, 'Metal', eje='x', seg=10, bisel=1)
            p.torno((-11, q.y, q.z), [(4.6, 0), (4.6, 2), (3, 5.5), (0, 7)], 'LuzCalida', 10, eje='x', rot=(0, 180, 0))
        p.texto('EL BOCADO DUDOSO', (-24, 0, 8), 100, 'Rotulo', grosor=16, fuente=FUENTE, bisel=1.6, separa=1.06)
        p.texto('PUERTO DUDOSO', (-20, 0, -76), 25, 'Rotulo', grosor=8, fuente=FUENTE, bisel=.6, separa=1.08)
        for S in (-1, 1):
            p.tubo([(-24, S * 560, -78), (-24, S * 150, -78)], 3.2, 'NeonRojo', lados=8)
            for q in (560, 355, 150):
                p.caja((-16, S * q, -78), (12, 5, 9), 'Negro', bisel=1)
            for z in (-60, 60):
                p.tubo([(92, S * 420, z), (150, S * 420, z)], 7, 'Gris')
    p.caja(PUERTA, (26, 380, 66), 'Negro', bisel=5, seg=3)
    for S in (-1, 1):
        p.tubo([(PUERTA[0], S * 150, 410), (PUERTA[0], S * 150, 436), (-2670, S * 150, 436)], 3, 'Metal', codo=8, lados=8)
    # Andamio y sopera con algo vivo dentro.
    with p.en((-2330, 0, 640)):
        for S in (-1, 1):
            for x in (-60, 60):
                p.caja((x, S * 190, 70), (12, 12, 150), 'Gris', bisel=2)
            p.tubo([(-60, S * 190, 8), (60, S * 190, 138)], 3, 'Metal', lados=6); p.tubo([(-60, S * 190, 6), (-60, -S * 190, 138)], 3, 'Metal', lados=6)
        p.caja((0, 0, 148), (190, 470, 14), 'Diamante', bisel=3)
        with p.en((0, 0, 156), (0, 0, 0), 1.18):
            p.torno((0, 0, 0), [(0, 0), (66, 0), (70, 5), (62, 16), (58, 22), (96, 40), (136, 78), (158, 128), (164, 150), (170, 152), (171, 158), (165, 161), (156, 158), (150, 132)], 'Rojo', 48)
            p.torno((0, 0, 0), [(133.5, 72), (139, 77), (150.5, 101), (150, 104)], 'Crema', 48)
            p.torno((0, 0, 0), [(0, 141), (90, 141), (152, 139)], 'Mostaza', 40)
            for k in range(9):     # burbujas del caldo
                a, r = AZAR.uniform(0, tau), AZAR.uniform(40, 130)
                q = AZAR.uniform(7, 17)
                p.torno((r * cos(a), r * sin(a), 138), [(q, 0), (q * .9, q * .5), (q * .5, q * .87), (0, q)], 'LuzCalida', 12)
            # Tentáculos: uno saluda, otro agarra el borde.
            def tentaculo(pts, r0):
                P = [V(q) for q in pts]; S_ = []
                for i in range(len(P) - 1):
                    a, b, c_, d = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
                    for k in range(7):
                        t = k / 7
                        S_.append(.5 * (2 * b + (c_ - a) * t + (2 * a - 5 * b + 4 * c_ - d) * t * t + (3 * b - a - 3 * c_ + d) * t ** 3))
                S_.append(P[-1]); n = len(S_); filas = []; up = V((1, 0, 0))
                for i, q in enumerate(S_):
                    t = (S_[min(n - 1, i + 1)] - S_[max(0, i - 1)]).normalized(); l = t.cross(up).normalized(); u = l.cross(t).normalized()
                    r = r0 * (1 - .86 * (i / (n - 1)) ** 1.1)
                    filas.append([tuple(q + l * r * cos(tau * j / 14) + u * r * sin(tau * j / 14)) for j in range(14)])
                    if i % 2 == 0 and 3 < i < n - 3:
                        for g in (-.42, .42):
                            c0 = q - u * r * .9 * cos(g) + l * r * .9 * sin(g)
                            p.torno(tuple(c0), [(r * .27, -2), (r * .3, 2), (r * .15, 3), (r * .1, 1)], 'Crema', 10, rot=(0, 90, 0))
                p.piel(filas, 'Teal')
            tentaculo([(10, 62, 118), (0, 92, 215), (-10, 74, 300), (-14, 118, 368), (-10, 176, 366), (-8, 184, 318), (-6, 158, 304)], 29)
            tentaculo([(0, -92, 122), (-14, -136, 190), (-34, -180, 196), (-50, -192, 150), (-62, -178, 112)], 24)
            for S, h in ((-1, 226), (1, 246)):     # ojos en antena
                p.tubo([(-34, S * 24 - 14, 130), (-42, S * 30 - 14, h - 40), (-52, S * 30 - 14, h)], 9, 'Teal', codo=20)
                p.torno((-56, S * 30 - 14, h + 16), [(25 * cos(a), 25 * sin(a)) for a in [(-pi / 2 + pi * i / 12) for i in range(13)]], 'TelaClara', 24)
                p.torno((-66, S * 30 - 14 + 2, h + 18), [(16.5 * cos(a), 16.5 * sin(a)) for a in [(-pi / 2 + pi * i / 10) for i in range(11)]], 'Negro', 20)
                p.torno((-70, S * 30 - 22, h + 26), [(4.5, 0), (3, 5), (0, 9)], 'LuzCalida', 10, eje='x', rot=(0, 180, 0))
                p.torno((-54, S * 30 - 14, h + 20), [(27, 0), (26.5, 6), (20, 17), (10, 24.5), (0, 27)], 'Teal', 22, rot=(S * 9, 26, 0))
            with p.en((30, 40, 150), (-24, 16, 0)):    # cucharón
                p.tubo([(0, 0, -20), (0, 0, 190), (0, 20, 214), (0, 40, 206)], 6, 'Metal', codo=20)
    return p


def autoservicio():
    p = Pieza('SM_L_Autoservicio')
    # Ventanilla en el muro de la cocina (hueco 445..725).
    with p.en((585, -2800, 0), (0, 0, 90)):
        for S in (-1, 1):
            p.caja((-8, S * 146, 220), (60, 22, 260), 'Mostaza', bisel=5, seg=3)
        p.caja((-8, 0, 344), (64, 316, 26), 'Mostaza', bisel=6, seg=3); p.caja((-8, 0, 104), (60, 310, 18), 'Mostaza', bisel=5)
        p.caja((-34, 0, 118), (96, 296, 9), 'Metal', bisel=3)
        for S in (-1, 1):
            p.tubo([(-4, S * 110, 70), (-66, S * 110, 112)], 4, 'Oxido')
        # Vano hacia la cocina: jambas, dintel, piso y repisa de trabajo.
        for S in (-1, 1):
            p.caja((50, S * 198, 264), (104, 112, 528), 'Teal', bisel=3); p.caja((94, S * 150, 232), (18, 16, 256), 'Mostaza', bisel=3)
            p.caja((97, S * 198, 236), (10, 70, 220), 'Gris', bisel=2); p.caja((104, S * 198, 330), (6, 50, 6), 'LuzCalida', bisel=1.5)
        p.caja((50, 0, 440), (104, 300, 180), 'Teal', bisel=3); p.caja((94, 0, 360), (20, 330, 20), 'Mostaza', bisel=4)
        p.caja((104, 0, 440), (10, 250, 74), 'Negro', bisel=5); p.texto('PARA LLEVAR', (111, 0, 440), 38, 'Rotulo', grosor=5, rot=(0, 0, 180), fuente=FUENTE, bisel=.5, separa=1.05)
        p.caja((50, 0, 50), (104, 300, 100), 'Gris', bisel=3); p.caja((66, 0, 104), (120, 292, 8), 'Metal', bisel=3)
        for S in (-1, 1):
            p.caja((103, S * 70, 52), (6, 120, 70), 'Teal', bisel=2.5); p.tubo([(106, S * 70 - 30, 72), (113, S * 70 - 30, 72), (113, S * 70 + 30, 72), (106, S * 70 + 30, 72)], 2, 'Metal', codo=4)
        # Vidrio corredizo a medio abrir.
        for q, x in ((-70, 4), (18, 12)):
            for S in (-1, 1):
                p.caja((x, q + S * 68, 226), (6, 6, 206), 'Metal', bisel=1.5)
                p.caja((x, q, 226 + S * 103), (6, 140, 7), 'Metal', bisel=1.5)
        p.caja((8, -70, 226), (1.4, 132, 200), 'Cristal', bisel=.1)
        for k in range(3):      # comida lista para entregar
            p.base((-50, -96 + k * 26, 123), (22, 20, 28 - 5 * k), ['TelaClara', 'Madera', 'TelaClara'][k], bisel=1.2, afina=(.9, .9))
        p.torno((-54, 100, 123), [(8, 0), (10.5, 24), (11, 25), (11, 28), (0, 29)], 'Rojo', 18); p.tubo([(-54, 100, 148), (-56, 104, 170)], 1.2, 'TelaClara', lados=6)
        p.torno((-64, 66, 123), [(10, 0), (10, 2), (8, 7), (3, 9), (2, 12), (0, 12.5)], 'Metal', 18)
        toldo(p, (-10, 0, 366), 380, 200, 62, 0)
        # Rótulo de flecha con neón.
        with p.en((-26, 0, 470)):
            p.caja((0, 0, 0), (22, 420, 92), 'Negro', bisel=10, seg=3); p.caja((-12, 0, 0), (4, 404, 78), 'Teal', bisel=2)
            c = redondo([(-17, -205, -44), (-17, 205, -44), (-17, 205, 44), (-17, -205, 44)], 16, 4, True)
            p.barrer(c, [(2.6 * cos(tau * i / 8), 2.6 * sin(tau * i / 8)) for i in range(8)], 'NeonCian', cerrado=True, arriba=(1, 0, 0))
    # Pasamanos y guardas del carril.
    for x in (180, 990):
        p.torno((x, -2905, -3), [(17, 0), (17, 3), (13, 6), (13, 92), (10, 99), (0, 101)], 'Mostaza', 20)
        for z in (30, 62):
            p.aro((x, -2905, z), 13.4, 2.2, 'Negro', seg=20, lados=6)
    p.barrer([(x, -2862, 0) for x in (150, 1020)], [(-14, -3), (14, -3), (14, 12), (10, 16), (-10, 16), (-14, 12)], 'Mostaza')
    # Panel del menú con altavoz.
    with p.en((1790, -2830, 0), (0, 0, 62)):
        for S in (-1, 1):
            p.caja((0, S * 105, 60), (16, 16, 126), 'Gris', bisel=3)
        p.base((0, 0, -3), (90, 290, 14), 'Cubierta', bisel=4)
        p.caja((0, 0, 222), (34, 292, 214), 'Negro', bisel=10, seg=3); p.caja((0, 0, 338), (52, 310, 22), 'Rojo', bisel=7, seg=3)
        p.caja((-17, 0, 216), (4, 270, 186), 'Interior', bisel=1)
        for i in range(2):
            for j in range(3):
                yy, z = -88 + j * 88, 256 - i * 86
                p.caja((-20, yy, z), (3, 78, 74), 'TelaClara', bisel=1.5)
                dibujo(p, (-22, yy, z + 10), i * 3 + j)
                p.caja((-22, yy - 8, z - 26), (2, 46, 5), 'Rojo', bisel=.6); p.caja((-22, yy + 28, z - 26), (2, 14, 7), 'Mostaza', bisel=.6)
        p.tubo([(-20, 0, 345), (-46, 0, 352), (-46, 0, 344)], 2.6, 'Metal'); p.caja((-46, 0, 340), (12, 210, 9), 'Negro', bisel=2); p.caja((-46, 0, 334.5), (7, 200, 3), 'LuzCalida', bisel=.6)
    with p.en((1560, -2890, 0), (0, 0, 78)):
        p.base((0, 0, -3), (46, 46, 10), 'Negro', bisel=3); p.caja((0, 0, 66), (20, 22, 124), 'Gris', bisel=4)
        p.caja((-3, 0, 146), (34, 56, 60), 'Mostaza', bisel=9, seg=3)
        for k in range(5):
            p.caja((-20, 0, 158 - 7 * k), (4, 34, 3), 'Negro', bisel=1)
        p.cil((-20, 0, 124), 5, 5, 'NeonRojo', eje='x', seg=14)
    # Pórtico de altura a la entrada del carril.
    with p.en((2380, 0, 0)):
        for yy in (-2915, -3500):
            p.base((0, yy, -3), (56, 56, 18), 'Negro', bisel=4); p.tubo([(0, yy, 0), (0, yy, 425)], 11, 'Mostaza', lados=14)
            for z in (90, 170, 250, 330):
                p.aro((0, yy, z), 11.5, 2.4, 'Negro', seg=18, lados=6)
        p.tubo([(0, -2885, 418), (0, -3530, 418)], 9, 'Metal', lados=12)
        for yy in (-3100, -3320):
            p.cable((0, yy, 418), (0, yy, 372), 0, 1.4, 'Negro', n=2)
        p.cil((0, -3210, 366), 9, 420, 'Rojo', eje='y', seg=16)
        for k in range(7):
            p.cil((0, -3390 + 60 * k, 366), 9.5, 26, 'TelaClara', eje='y', seg=16, bisel=.6)
    return p


def dibujo(p, c, k):
    """Platos del menú en relieve."""
    x, yy, z = c
    if k % 3 == 0:
        p.torno((x, yy, z - 14), [(8, 0), (24, 14), (26, 20), (0, 20)], ['Teal', 'Rojo'][k // 3], 20); p.torno((x - 6, yy, z + 5), [(20, 0), (14, 9), (0, 13)], 'Mostaza', 18)
    elif k % 3 == 1:
        p.torno((x, yy, z - 16), [(11, 0), (15, 38), (16, 39), (0, 41)], ['Mostaza', 'Teal'][k // 3], 18); p.tubo([(x, yy, z + 22), (x - 2, yy + 8, z + 38)], 1.6, 'Rojo', lados=6)
    else:
        p.torno((x, yy, z - 14), [(27, 0), (28, 6), (0, 7)], 'Madera', 20); p.torno((x, yy, z - 7), [(26, 0), (27, 6), (0, 7)], 'Teal', 20); p.torno((x, yy, z), [(26, 0), (23, 12), (12, 19), (0, 21)], 'Mostaza', 20)
