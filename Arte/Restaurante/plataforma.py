"""Plataforma flotante: cubierta con pintura, bajos con motores, baranda y farolas. Mismo origen que la tienda."""
X0, X1, Y0, Y1, OCH = -6600, 2750, -3750, 2700, 620
PLANTA = [(X0 + OCH, Y0), (X1 - OCH, Y0), (X1, Y0 + OCH), (X1, Y1 - OCH), (X1 - OCH, Y1), (X0 + OCH, Y1), (X0, Y1 - OCH), (X0, Y0 + OCH)]
CARRIL = -3200


def encoger(P, d):
    """Desplaza el octágono hacia dentro."""
    cx, cy = (X0 + X1) / 2, (Y0 + Y1) / 2
    hx, hy = (X1 - X0) / 2, (Y1 - Y0) / 2
    return [(cx + (q[0] - cx) * (hx - d) / hx, cy + (q[1] - cy) * (hy - d) / hy) for q in P]


def raya(p, a, b, w, mat='PinturaBlanca', z=-1.6):
    a, b = V((*a, z)), V((*b, z)); d = b - a
    p.caja((a + b) / 2, (d.length, w, 1.2), mat, bisel=.1, seg=1, rot=(0, 0, math_deg(atan2(d.y, d.x))))


def math_deg(a):
    return a * 180 / pi


def flecha(p, c, yaw, mat='PinturaBlanca', e=1):
    with p.en((c[0], c[1], -1.6), (0, 0, yaw), e):
        p.losa([(-120, -14), (20, -14), (20, -52), (120, 0), (20, 52), (20, 14), (-120, 14)], -.6, .6, mat)


def cubierta():
    p = Pieza('SM_L_Cubierta')
    p.losa(PLANTA, -46, -2, 'Cubierta', bisel=4)
    # Chapones con textura de rombos: paso peatonal, terraza y muelle de la nave.
    for x in range(-4000, -2640, 330):
        p.caja((x + 165, 0, -3), (322, 900, 6), 'Diamante', bisel=1.6)
    for i in range(3):
        for j in range(3):
            p.caja((-3500 + i * 330, 700 + j * 330, -3), (322, 322, 6), 'Madera', bisel=1.6)
    p.losa([(-6260, -2560), (-3560, -2560), (-3420, -2420), (-3420, -1300), (-3560, -1160), (-6260, -1160), (-6400, -1300), (-6400, -2420)], -3, 0, 'Diamante', bisel=1)
    # Borde del muelle, rayado amarillo y negro.
    def seguridad(a, b, w=26):
        a, b = V((*a, 0)), V((*b, 0)); n = max(2, round((b - a).length / 60)); d = (b - a)
        for i in range(n):
            q0, q1 = a.lerp(b, i / n), a.lerp(b, (i + 1) / n)
            raya(p, q0[:2], q1[:2], w, 'Mostaza' if i % 2 else 'Negro', .4)
    seguridad((-6240, -2540), (-3570, -2540)); seguridad((-6240, -1180), (-3570, -1180))
    seguridad((-6380, -2410), (-6380, -1310)); seguridad((-3440, -2410), (-3440, -1310))
    p.texto('MUELLE 1', (-3740, -1860, .4), 120, 'PinturaBlanca', grosor=.8, rot=(0, 90, 180), bisel=0)
    # Carril del autoservicio.
    for yy in (CARRIL - 255, CARRIL + 255):
        raya(p, (2390 if yy < CARRIL else 2640, yy), (-700, yy), 13, 'Pintura')
    for i in range(16):
        raya(p, (-820 - i * 350, CARRIL + 255), (-1000 - i * 350, CARRIL + 255), 11, 'Pintura')
    for x in (2300, 1250, -250, -1700, -3400, -5200):
        flecha(p, (x, CARRIL), 180)
    p.texto('PEDIDOS', (1720, CARRIL, -1.4), 110, 'PinturaBlanca', grosor=.8, rot=(0, 90, 180), bisel=0)
    raya(p, (585 - 190, CARRIL - 240), (585 - 190, CARRIL + 240), 22)
    # Estacionamiento: cuatro plazas.
    for i in range(5):
        raya(p, (-5950 + i * 430, 1900), (-5950 + i * 430, 2520), 12)
    raya(p, (-5950, 2520), (-4230, 2520), 12)
    for i in range(4):
        p.base((-5735 + i * 430, 2475, -2), (230, 26, 17), 'Mostaza' if i % 2 else 'Metal', bisel=5, seg=3)
    flecha(p, (-5000, 1380), 0, e=.9)
    # Paso de peatones entre estacionamiento, muelle y puerta.
    for i in range(7):
        raya(p, (-4120, -390 + i * 130), (-4420, -390 + i * 130), 58)
    # Canto grueso con costillas, luces de borde y pestaña antideslizante.
    franja(p, PLANTA, -46, -6, 14, 'Negro', dentro=-30, cerrado=True, r=0)
    franja(p, PLANTA, -6, 6, 20, 'Mostaza', dentro=-22, cerrado=True, r=0, bisel=4)
    franja(p, PLANTA, -150, -46, 6, 'Gris', dentro=-30, cerrado=True, r=0, bisel=6)
    franja(p, PLANTA, -168, -150, 18, 'Metal', dentro=-30, cerrado=True, r=0, bisel=4)
    P = [V((*q, 0)) for q in PLANTA]
    for i, a in enumerate(P):
        b = P[(i + 1) % 8]; L = (b - a).length; n = round(L / 310); d = (b - a).normalized(); f = V((-d.y, d.x, 0)) * -1
        yaw = math_deg(atan2(f.y, f.x))
        for k in range(n):
            q = a.lerp(b, (k + .5) / n) + f * 10
            p.caja((q.x, q.y, -98), (22, 34, 98), 'Metal' if k % 3 else 'Oxido', bisel=4, rot=(0, 0, yaw))
            if k % 2 == 0:
                q += f * 13
                p.caja((q.x, q.y, -98), (6, 14, 56), 'LuzCalida', bisel=2, rot=(0, 0, yaw))
    # Remiendos soldados.
    for _ in range(22):
        x, yy = AZAR.uniform(X0 + 500, X1 - 300), AZAR.uniform(Y0 + 300, Y1 - 300)
        if (-2700 < x and -3000 < yy < 1600) or (-6450 < x < -3300 and -2700 < yy < -1050) or (-3800 < x < -2400 and 400 < yy < 1700):
            continue
        with p.en((x, yy, -2), (0, 0, AZAR.choice([0, 90, AZAR.uniform(-9, 9)]))):
            w, h = AZAR.uniform(120, 260), AZAR.uniform(90, 180)
            p.caja((0, 0, .4), (w, h, 2), AZAR.choice(['Oxido', 'Diamante', 'Metal']), bisel=.8)
    for x, yy in ((-3950, 1750), (-2900, -1900), (1900, 2100), (-6000, 700)):
        p.cil((x, yy, -1), 46, 4, 'Gris', seg=28); p.aro((x, yy, 0), 46, 3, 'Metal', lados=8)
        for k in range(5):
            p.caja((x, yy - 28 + 14 * k, 1.6), (60, 5, 2), 'Negro', bisel=.5)
    return p


def bajos():
    """Lo que se ve al mirar la plataforma desde lejos: casco invertido, vigas, motores y manojos de tubos."""
    p = Pieza('SM_L_Bajos')
    def oct(d, z):
        return [(q[0], q[1], z) for q in encoger(PLANTA, d)]
    capas = [oct(30, -46), oct(60, -230), oct(330, -300), oct(420, -470), oct(1150, -640), oct(1300, -760), oct(1900, -860)]
    p.piel(capas, 'Gris')
    for d, z in ((52, -236), (340, -306), (420, -474), (1170, -646), (1310, -764)):
        q = oct(d, z)
        p.barrer(q, [(-14, -12), (18, -12), (22, -6), (22, 6), (18, 12), (-14, 12)], 'Metal', cerrado=True)
    # Costillas que siguen el casco.
    for i in range(8):
        a, b = PLANTA[i], PLANTA[(i + 1) % 8]
        n = 7 if i in (0, 4) else 4 if i in (2, 6) else 2
        for k in range(n):
            t = (k + .5) / n
            pts = [tuple(V(c[i]).lerp(V(c[(i + 1) % 8]), t)) for c in capas]
            p.barrer(pts, [(-16, -12), (16, -12), (16, 14), (11, 19), (-11, 19), (-16, 14)], 'Oxido' if (i + k) % 3 == 0 else 'Metal', arriba=(0, 0, 1))
    # Reactor central.
    cx, cy = (X0 + X1) / 2, (Y0 + Y1) / 2
    p.torno((cx, cy, -1560), [(0, -20), (150, -20), (190, 20), (260, 40), (300, 110), (300, 160), (360, 190), (360, 330), (430, 380), (520, 470), (640, 560), (900, 730)], 'Gris', 48)
    p.torno((cx, cy, -1590), [(0, 0), (138, 0), (150, 14), (138, 20)], 'LuzFria', 40)
    for z, R in ((-1444, 304), (-1330, 364), (-1240, 364), (-1160, 446)):
        p.aro((cx, cy, z), R, 13, 'Mostaza' if R == 304 else 'Metal', seg=48, lados=8)
    for k in range(10):
        a = tau * k / 10
        with p.en((cx, cy, 0), (0, 0, k * 36)):
            p.caja((372, 0, -1300), (28, 46, 120), 'Oxido' if k % 3 else 'Mostaza', bisel=5); p.caja((388, 0, -1300), (6, 20, 80), 'LuzFria', bisel=2)
            p.tubo([(330, 60, -1180), (560, 60, -1010), (900, 60, -830)], 15, 'Oxido' if k % 2 else 'Metal', codo=60)
    # Motores de las cuatro esquinas.
    for sx, x in ((-1, X0 + 700), (1, X1 - 700)):
        for sy, yy in ((-1, Y0 + 620), (1, Y1 - 620)):
            with p.en((x, yy, -300)):
                p.torno((0, 0, -560), [(0, 60), (200, 30), (236, 0), (262, 8), (286, 60), (300, 190), (300, 340), (270, 400), (210, 440), (190, 520), (0, 520)], 'Gris', 40)
                p.torno((0, 0, -560), [(0, 58), (190, 40), (196, 34), (0, 46)], 'LuzFria', 36)
                for z, r in ((-470, 296), (-320, 306), (-230, 304)):
                    p.aro((0, 0, z), r, 11, 'Mostaza' if z == -320 else 'Metal', seg=40, lados=8)
                for k in range(12):
                    with p.en((0, 0, 0), (0, 0, k * 30)):
                        p.caja((304, 0, -395), (22, 40, 120), 'Metal' if k % 4 else 'Oxido', bisel=4)
                for k in range(3):
                    with p.en((0, 0, 0), (0, 0, k * 120 + 30)):
                        p.tubo([(250, 0, -180), (330, 0, -60), (330, 0, 60)], 17, 'Metal', codo=60)
    # Depósitos y tuberías colgados.
    for i in range(4):
        with p.en((-4200 + 700 * i, -2950 if i % 2 else 2020, -430)):
            p.torno((0, 0, 0), [(0, -230), (50, -224), (84, -190), (90, -160), (90, 160), (84, 190), (50, 224), (0, 230)], ['Mostaza', 'TelaClara', 'Oxido', 'Teal'][i], 28, eje='x')
            for q in (-120, 120):
                p.aro((q, 0, 0), 92, 7, 'Negro', eje='x', seg=28, lados=6)
                for S in (-1, 1):
                    p.tubo([(q, S * 88, 0), (q, S * 88, 190)], 7, 'Metal')
    for yy, r, m in ((-2500, 22, 'Oxido'), (-2430, 13, 'Metal'), (1500, 24, 'Metal'), (1575, 13, 'Mostaza')):
        p.tubo([(-5700, yy, -560), (-3000, yy, -690), (-1000, yy, -690), (1900, yy, -560)], r, m, codo=200)
    for i in range(9):
        a = (-5600 + 800 * i, AZAR.uniform(-2500, 1500), -760); b = (a[0] + 620, a[1] + AZAR.uniform(-300, 300), -760)
        p.cable(a, b, AZAR.uniform(60, 170), 6, 'Negro')
    # Pasarela de mantenimiento con antenas colgantes.
    for x, yy, h in ((-5200, 900, 520), (900, -2100, 640), (1500, 1000, 460)):
        p.tubo([(x, yy, -400), (x, yy, -700 - h)], 9, 'Metal'); p.torno((x, yy, -712 - h), [(0, -14), (13, -5), (13, 7), (0, 14)], 'NeonRojo', 14)
        for k in range(4):
            p.tubo([(x - 60 + 9 * k, yy, -800 - k * 60), (x + 60 - 9 * k, yy, -800 - k * 60)], 4, 'Metal', lados=6)
    return p


def baranda():
    p = Pieza('SM_L_Baranda')
    # Tramos con aberturas para el carril (entrada y salida) y hueco de despegue del muelle.
    P = encoger(PLANTA, 34)
    tramos = [[(X1 - 34, CARRIL + 420), P[3], P[4], P[5], P[6], (X0 + 34, CARRIL + 420)],
              [(X0 + 34 + 120, CARRIL - 260), P[0], P[1], (X1 - 34 - 120, CARRIL - 260)]]
    # Las esquinas del carril están achaflanadas: la segunda baranda sigue el borde largo.
    tramos[1] = [P[0], P[1]]
    for t in tramos:
        for a, b in zip(t, t[1:]):
            a, b = V((*a, 0)), V((*b, 0)); n = max(1, round((b - a).length / 260)); d = (b - a).normalized(); yaw = math_deg(atan2(d.y, d.x))
            for i in range(n + 1):
                q = a.lerp(b, i / n)
                with p.en((q.x, q.y, 0), (0, 0, yaw)):
                    p.base((0, 0, -3), (30, 34, 9), 'Negro', bisel=2); p.caja((0, 0, 55), (12, 14, 112), 'Mostaza', bisel=3)
                    p.torno((0, 0, 110), [(9, 0), (10, 4), (7, 9), (0, 11)], 'Metal', 12)
            for i in range(n):
                q = a.lerp(b, (i + .5) / n); L = (b - a).length / n - 22
                with p.en((q.x, q.y, 0), (0, 0, yaw)):
                    if (i * 7 + int(a.x)) % 9 == 0:       # panel publicitario viejo
                        p.caja((0, 0, 52), (L, 4, 72), AZAR.choice(['Rojo', 'Teal', 'TelaClara']), bisel=1.4)
                        p.caja((0, 3, 52), (L - 24, 2, 9), 'Crema', bisel=.4)
                    else:
                        for k in range(5):
                            p.caja((-L / 2 + L * (k + .5) / 5, 0, 48), (3.2, 3.2, 82), 'Metal', bisel=.7, seg=1)
                        p.caja((0, 0, 16), (L, 5, 5), 'Metal', bisel=1, seg=1)
        p.tubo([(*q, 104) for q in t], 6.2, 'Metal', lados=12)
        p.tubo([(*q, 88) for q in t], 3, 'Oxido', lados=8)
    return p


def farola():
    p = Pieza('SM_L_Farola')
    p.base((0, 0, -3), (62, 62, 12), 'Negro', bisel=4)
    p.torno((0, 0, 8), [(22, 0), (23, 8), (15, 20), (13, 60), (11, 66), (9, 70), (7.5, 330), (0, 332)], 'Teal', 20)
    for z in (70, 78, 200):
        p.aro((0, 0, z), 10, 2.6, 'Metal', seg=20, lados=8)
    p.tubo([(0, 0, 330), (0, 0, 430), (95, 0, 430), (95, 0, 398)], 6, 'Teal', codo=70, lados=12)
    p.tubo([(0, 0, 350), (62, 0, 418)], 2.6, 'Metal', lados=8)
    p.torno((95, 0, 366), [(48, 0), (50, 3), (42, 14), (22, 24), (13, 34), (10, 40), (0, 41)], 'Rojo', 30)
    p.torno((95, 0, 366), [(45, 0), (40, 10), (0, 18)], 'Crema', 30)
    p.torno((95, 0, 356), [(0, 0), (12, 3), (17, 13), (12, 24), (0, 25)], 'LuzCalida', 18)
    p.caja((-12, 0, 130), (12, 20, 34), 'Gris', bisel=2.5); p.caja((-19, 0, 136), (3, 9, 9), 'NeonCian', bisel=1)
    return p
