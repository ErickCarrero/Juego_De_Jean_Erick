"""Plano de Saldo Final (planeta Ganga). Única fuente de medidas: de aquí salen las mallas de Blender (hacer.py)
y Source/JeanErick/SaldoPlano.inl (choque, luces, botín, enemigos y rutas). Centímetros, X al fondo, Y a la derecha.
python plano.py  -> comprueba el plano, escribe el .inl y Plano.png"""
import math, random, json
from pathlib import Path
D = Path(__file__).resolve().parent
AZ = random.Random(31122026)

CASCO = {z: [] for z in ('Estacionamiento', 'Plaza', 'AlaModa', 'AlaComidas', 'Almacen')}   # zona -> [(c, t, mat, giro)]
CHOQUE = []        # (centro, tamaño, cabeceo, guiñada)
PROPS = []         # (tipo, x, y, z, guiñada, escala)
LUCES = []         # (x, y, z, clase, estado, zona)   estado 0 apagada 1 encendida 2 parpadea
BOTIN = []         # (x, y, z, tipo)  tipo: 0 espora 1 lata 2 perfume 3 tostadora 4 queso
REGISTROS, MANIQUIES, PUESTOS, LINTERNAS = [], [], [], []
LOCALES = []       # dict
NODOS, ARISTAS = [], []

# Choque de cada mueble: [(cx, cy, cz, sx, sy, sz)] con el frente hacia +X.
FORMAS = {
    'Maniqui0': [(0, 0, 95, 46, 46, 190)], 'Maniqui1': [(0, 0, 95, 46, 46, 190)], 'Maniqui2': [(0, 0, 95, 46, 46, 190)], 'Maniqui3': [(0, 0, 95, 46, 46, 190)],
    'Perchero': [(0, 0, 75, 60, 170, 150)], 'Gondola': [(0, 0, 95, 90, 300, 190)], 'Estante': [(0, 0, 110, 50, 200, 220)],
    'Mostrador': [(0, 0, 52, 80, 240, 104)], 'Registradora': [], 'Tarima': [(0, 0, 14, 200, 200, 28)], 'Probador': [(-55, 0, 120, 10, 130, 240), (0, -65, 120, 120, 10, 240), (0, 65, 120, 120, 10, 240)],
    'Zapatos': [(0, 0, 80, 50, 180, 160)], 'Banqueta': [(0, 0, 24, 50, 130, 48)], 'Perfumes': [(0, 0, 60, 90, 90, 120)], 'Sofa': [(0, 0, 45, 95, 210, 90)], 'Cama': [(0, 0, 32, 210, 160, 64)],
    'Mesa': [(0, 0, 38, 90, 90, 76)], 'Silla': [(0, 0, 45, 46, 46, 90)], 'Lampara': [(0, 0, 80, 36, 36, 160)], 'Televisores': [(0, 0, 110, 60, 260, 220)], 'Neveras': [(0, 0, 110, 90, 250, 220)],
    'Peluche': [(0, 0, 75, 100, 110, 150)], 'Juguetes': [(0, 0, 95, 60, 200, 190)], 'Banca': [(0, 0, 24, 55, 180, 48)], 'Maceta': [(0, 0, 40, 100, 100, 80)], 'Basurero': [(0, 0, 50, 50, 50, 100)],
    'Expendedora': [(0, 0, 100, 85, 100, 200)], 'Auto': [(0, 0, 55, 425, 182, 110), (-15, 0, 137, 210, 150, 65)], 'Farola': [(0, 0, 300, 40, 40, 600)], 'Cono': [], 'Cajas': [(0, 0, 60, 110, 130, 120)], 'Racks': [(0, 0, 240, 120, 420, 480)],
    'Carros': [(0, 0, 50, 220, 60, 100)], 'CarroSuelto': [(0, 0, 50, 95, 58, 100)], 'Info': [(0, 0, 55, 210, 210, 110)], 'HongoG': [(0, 0, 70, 104, 104, 140)], 'HongoM': [(0, 0, 17, 34, 34, 34)], 'HongoP': [], 'HongoPared': [], 'Escombro': [(0, 0, 22, 130, 130, 44)],
    'Caja': [(0, 0, 50, 70, 230, 100)], 'Cocina': [(0, 0, 50, 90, 320, 100)], 'Columna': [(0, 0, 240, 80, 80, 480)], 'Papeles': [], 'Tubo': [], 'Foco': [], 'Colgante': [], 'Montacargas': [], 'Radio': [], 'Armario': [(0, 0, 130, 70, 220, 260)],
    **{'Afiche%d' % i: [] for i in range(8)},
    'Valla': [(0, 0, 60, 30, 240, 120)], 'Altavoz': [], 'Fuente': [], 'Botiquin': [(0, 0, 105, 45, 200, 210)], 'Lentes': [(0, 0, 80, 60, 200, 160)], 'Boveda': [(0, 0, 120, 60, 240, 240)], 'Puesto': [(0, 0, 55, 90, 520, 110)],
}


def caja(z, x0, x1, y0, y1, z0, z1, mat, choca=True, cab=0, visible=True):
    c, t = ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), (x1 - x0, y1 - y0, z1 - z0)
    assert min(t) > 0, (z, x0, x1, y0, y1, z0, z1)
    if visible:
        CASCO[z].append((c, t, mat, cab))
    if choca:
        CHOQUE.append((c, t, cab, 0))


def piso(z, x0, x1, y0, y1, h, mat): caja(z, x0, x1, y0, y1, h - 40, h, mat)
def techo(z, x0, x1, y0, y1, h, mat='Techo'): caja(z, x0, x1, y0, y1, h, h + 40, mat)


def muro(z, eje, k, a, b, z0, z1, mat, huecos=(), g=30, dintel=None):
    """eje 'x': muro en x=k que corre por y de a a b. huecos: [(a, b, alto)] desde z0."""
    def p(a, b, z0, z1, mat, **o):
        if b - a > 1 and z1 - z0 > 1:
            caja(z, *((k - g / 2, k + g / 2, a, b) if eje == 'x' else (a, b, k - g / 2, k + g / 2)), z0, z1, mat, **o)
    q = a
    for h0, h1, alto in sorted(huecos):
        p(q, h0, z0, z1, mat); p(h0, h1, z0 + alto, z1, dintel or mat); q = h1
    p(q, b, z0, z1, mat)


def rampa(z, x0, x1, y0, y1, z0, z1, mat, g=30, peldanos=0):
    """Plano inclinado de (x0, z0) a (x1, z1). Con peldaños se ve una escalera y se sube por el plano que pasa a media altura."""
    L, a = math.hypot(x1 - x0, z1 - z0), math.degrees(math.atan2(z1 - z0, x1 - x0))
    n = (-math.sin(math.radians(a)), math.cos(math.radians(a)))
    c = ((x0 + x1) / 2 - n[0] * g / 2, (y0 + y1) / 2, (z0 + z1) / 2 - n[1] * g / 2)
    CHOQUE.append((c, (L, y1 - y0, g), a, 0))
    if not peldanos:
        CASCO[z].append((c, (L, y1 - y0, g), mat, a)); return
    h, p = (z1 - z0) / peldanos, (x1 - x0) / peldanos
    for i in range(peldanos):
        x, t = x0 + p * i, z0 + h * (i + .5)
        caja(z, x, x + p, y0, y1, max(z0 - 5, t - 40), t, mat, choca=False)
        caja(z, x, x + 4, y0, y1, t, t + .6, 'Mostaza', choca=False)
    CASCO[z].append(((c[0] - n[0] * 34, c[1], c[2] - n[1] * 34), (L - 60, y1 - y0 + 24, 20), 'Metal', a))   # vientre


def poner(t, x, y, yaw=0, z=0, e=1.0):
    PROPS.append((t, x, y, z, yaw, e))
    r = math.radians(yaw)
    for cx, cy, cz, sx, sy, sz in FORMAS[t]:
        CHOQUE.append(((x + (cx * math.cos(r) - cy * math.sin(r)) * e, y + (cx * math.sin(r) + cy * math.cos(r)) * e, z + cz * e), (sx * e, sy * e, sz * e), 0, yaw))


def nodo(n, x, y, z=0):
    NODOS.append((n, x, y, z)); return len(NODOS) - 1


def une(*n):
    ix = {q[0]: i for i, q in enumerate(NODOS)}
    for a, b in zip(n, n[1:]):
        ARISTAS.append((ix[a], ix[b]))


def luz(x, y, z, clase, estado, zona): LUCES.append((x, y, z, clase, estado, zona))


# ---------------------------------------------------------------- estacionamiento
E = 'Estacionamiento'
piso(E, -9200, -2400, -3600, 3600, 0, 'Asfalto')
for a, b, k, eje in ((-3600, 3600, -9200, 'x'), (-9200, -2400, -3600, 'y'), (-9200, -2400, 3600, 'y')):
    muro(E, eje, k, a, b, 0, 260, 'Hormigon', g=50)
for k, y0, y1, x0, x1 in ((0, -3700, 3700, -9300, -9200), (1, -3700, -3600, -9300, -2300), (2, 3600, 3700, -9300, -2300)):
    caja(E, x0, x1, y0, y1, 260, 3200, 'Hormigon', visible=False)
caja(E, -2300, -2200, -3700, -720, 480, 3200, 'Hormigon', visible=False); caja(E, -2300, -2200, 720, 3700, 480, 3200, 'Hormigon', visible=False); caja(E, -2300, -2200, -720, 720, 490, 3200, 'Hormigon', visible=False)
muro(E, 'x', -2385, -3700, 3700, 0, 1150, 'Fachada', huecos=[(-420, 420, 380)], g=40)
caja(E, -2720, -2405, -620, 620, 400, 440, 'Rojo'); caja(E, -2720, -2690, -620, 620, 440, 520, 'Crema', choca=False)
for s in (-1, 1):
    caja(E, -2700, -2650, s * 580 - 25, s * 580 + 25, 0, 400, 'Metal')
    caja(E, -2412, -2404, min(s * 900, s * 3500), max(s * 900, s * 3500), 150, 200, 'Rojo', choca=False)
for i in range(9):                       # rayas de las plazas
    for s in (-1, 1):
        x = -8700 + i * 300
        if x < -7700 or s:
            caja(E, x, x + 12, min(s * 2350, s * 2900), max(s * 2350, s * 2900), 0, 1.2, 'PinturaBlanca', choca=False)
for i in range(18):
    for s in (-1, 1):
        x = -8700 + i * 330
        caja(E, x, x + 12, min(s * 3000, s * 3540), max(s * 3000, s * 3540), 0, 1.2, 'PinturaBlanca', choca=False)
for i in range(6):                       # paso de peatones
    caja(E, -3500 + i * 130, -3430 + i * 130, -300, 300, 0, 1.3, 'PinturaBlanca', choca=False)
for i, (x, s, g) in enumerate([(-8500, -1, 88), (-7510, -1, 93), (-6190, -1, 86), (-5200, -1, 91), (-3550, -1, 96), (-8200, 1, -90), (-6850, 1, -86), (-5860, 1, -94), (-4540, 1, -88), (-3220, 1, -97), (-3650, 0, 24)]):
    poner('Auto', x + 150 if s else x, s * 3260 if s else -1850, g)
for x, y, e in ((-7600, -2100, 0), (-7600, 2100, 1), (-5200, 2300, 0), (-5000, -2300, 2), (-3150, -1300, 1), (-3150, 1300, 2)):
    poner('Farola', x, y, 90 if y < 0 else -90); luz(x, y + (170 if y < 0 else -170), 610, 1, e, 0)
poner('Carros', -3000, 900, 90); poner('Carros', -3000, 1180, 90)
for x, y in ((-3900, -900), (-4600, 1900), (-7000, -1700), (-2900, -2500), (-8300, 900)):
    poner('CarroSuelto', x, y, AZ.uniform(0, 360))
for x, y, e in ((-8700, -2700, 1.5), (-7300, 2850, 1.2), (-4300, -2800, 1.6), (-2650, 2300, 1.3), (-2650, -1500, 1.0)):
    poner('HongoG', x, y, AZ.uniform(0, 360), 0, e)
for i in range(16):
    poner('HongoM', AZ.uniform(-8900, -2700), AZ.choice((-1, 1)) * AZ.uniform(2050, 3450), AZ.uniform(0, 360), 0, AZ.uniform(.7, 1.3))
poner('Cono', -3300, 520, 0); poner('Cono', -3300, -520, 40); poner('Valla', -2950, -760, 12)
poner('Papeles', -3400, 200, 30); poner('Papeles', -4900, -1100, 100)
luz(-2560, 0, 385, 0, 2, 0)

# ---------------------------------------------------------------- plaza
P = 'Plaza'
piso(P, -2400, -1200, -720, 720, 0, 'Terrazo'); techo(P, -2400, -1200, -720, 720, 450)
for s in (-1, 1):
    muro(P, 'y', s * 705, -2400, -1200, 0, 450, 'Pared')
piso(P, -1200, 2000, -1700, 1700, 0, 'Terrazo')
A_P = 1000
for x0, x1, y0, y1 in ((-1200, 2000, -1700, -500), (-1200, 2000, 500, 1700), (-1200, -100, -500, 500), (900, 2000, -500, 500)):
    techo(P, x0, x1, y0, y1, A_P)
caja(P, -100, 900, -500, 500, 1030, 1040, 'Cristal')
for i in range(5):
    caja(P, -110 + i * 250, -90 + i * 250, -500, 500, 1000, 1030, 'Metal', choca=False); caja(P, -100, 900, -510 + i * 250, -490 + i * 250, 1000, 1030, 'Metal', choca=False)
muro(P, 'x', -1200, -1700, 1700, 0, A_P, 'Pared', huecos=[(-690, 690, 430)])
muro(P, 'y', -1700, -1200, 2000, 0, A_P, 'Pared', huecos=[(15, 785, 430)])
muro(P, 'y', 1700, -1200, 2000, 0, A_P, 'Pared', huecos=[(15, 785, 430)])
# La puerta de personal mide 280 x 355: el hueco es de su medida, con marco, y no queda paso a los lados ni por arriba.
muro(P, 'x', 2000, -1700, 1700, 0, A_P, 'Pared', huecos=[(-142, 142, 356)])
for s in (-1, 1): caja(P, 1978, 2022, min(s * 141, s * 162), max(s * 141, s * 162), 0, 372, 'Metal')
caja(P, 1978, 2022, -162, 162, 356, 372, 'Metal')
B = 480                                  # altura del balcón
for s in (-1, 1):
    y0, y1 = sorted((s * 1200, s * 1685))
    caja(P, -1185, 1985, y0, y1, B - 40, B, 'Terrazo')
    caja(P, -1185, 1985, min(s * 1190, s * 1204), max(s * 1190, s * 1204), B - 60, B + 4, 'Rojo', choca=False)
    y0, y1 = sorted((s * 960, s * 1200))
    caja(P, 0, 260, y0, y1, B - 40, B, 'Terrazo')
    rampa(P, -900, 0, y0, y1, 0, B, 'Escalera', peldanos=36)
    for x in (-600, 1300):
        poner('Columna', x, s * 1240, 0)
    # barandas: tramos sin la llegada de la escalera ni el puente
    for x0, x1 in ((-1185, 0), (260, 1550)):
        caja(P, x0, x1, min(s * 1200, s * 1210), max(s * 1200, s * 1210), B, B + 100, 'Baranda')
    caja(P, 0, 260, min(s * 960, s * 970), max(s * 960, s * 970), B, B + 100, 'Baranda'); caja(P, 250, 260, y0, y1, B, B + 100, 'Baranda')
    for q in (960, 1190):                # costados de la escalera
        y = s * q; L, a = math.hypot(900, B), math.degrees(math.atan2(B, 900))
        c = (-450, y + s * 5, B / 2 + 45); CASCO[P].append((c, (L, 10, 90), 'Baranda', a)); CHOQUE.append((c, (L, 10, 90), a, 0))
        CASCO[P].append(((c[0], c[1], c[2] + 54), (L, 18, 9), 'Goma', a)); CASCO[P].append(((c[0], c[1], c[2] - 66), (L, 22, 62), 'Metal', a))   # pasamanos y faldón
caja(P, 1550, 1985, -1200, 1200, B - 40, B, 'Terrazo'); caja(P, 1550, 1560, -1200, 1200, B, B + 100, 'Baranda')
for i in range(20):                      # fuente: vaso en 20 lados
    a = math.tau * i / 20
    CHOQUE.append(((400 + 365 * math.cos(a), 365 * math.sin(a), 30), (36, 120, 60), 0, math.degrees(a)))
CHOQUE.append(((400, 0, 200), (110, 110, 400), 0, 0)); PROPS.append(('Fuente', 400, 0, 0, 0, 1.0))
poner('Info', -640, -620, 0)
for x, y, g in ((-650, 620, 90), (1150, 700, 90), (1150, -700, -90), (1250, 0, 180)):
    poner('Banca', x, y, g)
for x, y in ((-890, 430), (1700, 900), (1700, -900), (900, 1000), (900, -1000)):
    poner('Maceta', x, y, AZ.uniform(0, 360))
poner('Basurero', -950, -300); poner('Basurero', 1500, 480)
poner('Expendedora', -1900, 640, -90); poner('Expendedora', -1770, 640, -90)
poner('CarroSuelto', -1500, -420, 60); poner('Escombro', 1300, 1000, 20); poner('Escombro', -300, 700, 70); poner('Valla', 1650, 350, 0)
poner('Papeles', -1100, 100, 0); poner('Papeles', 700, 700, 200); poner('Papeles', 1000, -500, 120)
for x, y in ((-900, -1560), (600, -1560), (1300, 1560), (-700, 1560)):
    poner('Banca', x, y, 90 if y < 0 else -90, B)
poner('Maceta', 1800, 600, 0, B); poner('Maceta', 1800, -600, 0, B); poner('HongoG', -1050, 1500, 0, B, 1.2)
for x, y in ((-1000, -900), (200, -500), (800, 480), (1850, -1100), (1850, 1100), (-1050, 1000)):
    poner('HongoM', x, y, AZ.uniform(0, 360), 0, AZ.uniform(.7, 1.2))
for x, y, e in ((-2000, 0, 2), (-1400, 0, 1)):
    luz(x, y, 445, 0, e, 1)
for i, (x, y, e) in enumerate([(-700, 0, 1), (-700, -900, 0), (-700, 900, 2), (1500, 0, 2), (1200, 800, 1), (1200, -800, 0)]):
    luz(x, y, 990, 2, e, 1)
for x, y, e in ((-800, -1450, 2), (400, -1450, 1), (1500, -1450, 0), (-800, 1450, 0), (400, 1450, 2), (1500, 1450, 1)):
    luz(x, y, 436, 0, e, 1)
# segundo piso: locales con la persiana echada y algo que llevarse
for s in (-1, 1):
    for x0 in (-1000, -250, 900):
        a, b = sorted((s * 1678, s * 1686)); caja(P, x0, x0 + 560, a, b, B + 8, B + 320, 'Chapa', choca=False)
        a, b = sorted((s * 1664, s * 1686)); caja(P, x0 - 16, x0 + 576, a, b, B + 320, B + 372, ('Rojo', 'Teal', 'Mostaza')[(x0 // 50 + s) % 3], choca=False)
        for x in (x0 - 16, x0 + 560): caja(P, x, x + 16, a, b, B, B + 320, 'Metal', choca=False)
BOTIN += [(-1080, -1380, B + 40, 3), (1750, -1560, B + 40, 2), (1800, 150, B + 40, 3), (-900, 1400, B + 40, 1), (1000, 1420, B + 40, 0)]
LINTERNAS += [(-1290, -560, 0), (1750, 1450, B), (-1050, -1450, B)]

# ---------------------------------------------------------------- alas
A_L = 480


def tienda(zona, y0, izq, es, en, clase, piso_mat, pared):
    """Local de 1600 x 1400 con vitrinas a los lados de la puerta. u: por el pasillo; v: hacia adentro."""
    k = 0 if izq else 800
    X = lambda v: -v if izq else 800 + v
    xa, xb = sorted((X(0), X(1400)))
    piso(zona, xa, xb, y0, y0 + 1600, 0, piso_mat); techo(zona, xa, xb, y0, y0 + 1600, 400)
    muro(zona, 'x', X(1400), y0, y0 + 1600, 0, 400, pared)
    muro(zona, 'y', y0, xa, xb, 0, 400, pared, g=20); muro(zona, 'y', y0 + 1600, xa, xb, 0, 400, pared, g=20)
    # frente: zócalo, vidrio y dintel
    for a, b in ((0, 590), (1010, 1600)):
        caja(zona, k - 15, k + 15, y0 + a, y0 + b, 0, 45, 'Zocalo'); caja(zona, k - 2, k + 2, y0 + a + 20, y0 + b - 20, 45, 300, 'Cristal')
        for q in (a, (a + b) / 2, b):
            caja(zona, k - 8, k + 8, y0 + q - 8, y0 + q + 8, 45, 300, 'Metal', choca=False)
    caja(zona, k - 15, k + 15, y0, y0 + 1600, 300, A_L, 'Marquesina')
    i = len(LOCALES)
    n = 'L%d' % i
    LOCALES.append(dict(es=es, en=en, caja=(xa, xb, y0, y0 + 1600), z=0, dentro=(X(620), y0 + 800), puerta=(X(-160), y0 + 800), rotulo=(X(-22), y0 + 800, 390, 0 if izq else 180), clase=clase))
    nodo(n + 'd', X(620), y0 + 800); nodo(n + 'p', X(90), y0 + 800)

    def m(t, u, v, yaw=0, z=0, e=1.0):
        poner(t, X(v), y0 + u, yaw if izq else 180 - yaw, z, e)

    def b(u, v, z, t): BOTIN.append((X(v), y0 + u, z, t))
    def r(u, v, z=104):
        m('Registradora', u, v, 0, z); REGISTROS.append((X(v), y0 + u, z))
    def q(u, v, yaw, pose): MANIQUIES.append((X(v), y0 + u, yaw if izq else 180 - yaw, pose))
    def f(u, v): LINTERNAS.append((X(v), y0 + u, 0))
    for _ in range(3):
        m('HongoM', AZ.choice((60, 1540)), AZ.uniform(200, 1300), AZ.uniform(0, 360), 0, AZ.uniform(.6, 1.1))
    m('Papeles', 700, 300, 40); m('Tubo', 800, 500, 0, 396); m('Tubo', 800, 1000, 0, 396)
    if AZ.random() < .5:
        m('HongoPared', 1200, 1384, 0, 200)
    return m, b, r, q, f


# ala oeste: hogar y moda
W = 'AlaModa'
piso(W, 0, 800, -7300, -1700, 0, 'Terrazo2'); techo(W, 0, 800, -7300, -1700, A_L)
Y = [-3500, -5300, -7100]
for y0 in Y:                              # machones entre locales
    for k in (0, 800):
        muro(W, 'x', k, y0 - 200, y0, 0, A_L, 'Pared') if y0 != -7100 else muro(W, 'x', k, -7300, y0, 0, A_L, 'Pared')
for k in (0, 800):
    muro(W, 'x', k, -1900, -1685, 0, A_L, 'Pared')

m, b, r, q, f = tienda(W, Y[0], True, 'TRAJES ETERNOS', 'ETERNAL SUITS', 'moda', 'Alfombra', 'ParedVino')
m('Tarima', 330, 170); m('Tarima', 1270, 170)
for u, v, p in ((290, 170, 0), (370, 150, 2), (1230, 150, 1), (1310, 190, 3)): m('Maniqui%d' % p, u, v, 0, 28)
for u, v in ((330, 560), (330, 860), (1270, 560), (1270, 860)): m('Perchero', u, v, 90)
for u, v, p in ((560, 700, 1), (1040, 720, 0), (560, 1010, 3)): m('Maniqui%d' % p, u, v, AZ.choice((0, 90, -90)))
q(1040, 1000, 0, 2); q(620, 430, 180, 0)
for i in range(3): m('Probador', 170 + i * 150, 1310)
m('Mostrador', 1200, 1200); r(1240, 1200); b(1140, 1200, 125, 2); b(470, 1310, 40, 2); b(330, 710, 40, 0)

m, b, r, q, f = tienda(W, Y[1], True, 'PAR PERDIDO', 'LOST PAIR', 'zapatos', 'Baldosa', 'ParedAzul')
for u in (250, 480, 1120, 1350): m('Zapatos', u, 1345)
for u in (300, 1300):
    for v in (350, 650, 950): m('Zapatos', u, v, 90)
for u, v in ((610, 500), (1000, 850)): m('Banqueta', u, v, 90)
m('Mostrador', 800, 1200); r(840, 1200); b(740, 1200, 125, 2); b(300, 800, 40, 0); b(1300, 500, 40, 0); b(100, 1250, 40, 3); m('Peluche', 1480, 1250, -30); q(1100, 1050, 0, 1)

m, b, r, q, f = tienda(W, Y[2], True, 'AROMAS DE AYER', "YESTERDAY'S SCENTS", 'perfumes', 'Baldosa', 'ParedVino')
for u, v in ((400, 350), (1200, 350), (400, 700), (1200, 700), (800, 880)): m('Perfumes', u, v)
for u in (300, 520, 1080, 1300): m('Estante', u, 1350)
m('Mostrador', 800, 1100); r(860, 1100); b(740, 1100, 125, 2); b(400, 520, 40, 2); b(1200, 880, 40, 2); b(1450, 1200, 40, 0); f(180, 1180)

m, b, r, q, f = tienda(W, Y[0], False, 'HOGAR SIN NADIE', 'EMPTY NEST', 'hogar', 'Madera', 'ParedVerde')
m('Sofa', 350, 420, 180); m('Mesa', 350, 620); m('Lampara', 180, 420); m('Sofa', 350, 850); m('Cama', 1250, 400, 90); m('Lampara', 1420, 330); m('Cama', 1250, 760, 90)
m('Mesa', 1000, 1050); m('Silla', 930, 1050, 90); m('Silla', 1075, 1050, -90); m('Estante', 300, 1350); m('Estante', 520, 1350); m('Maniqui2', 700, 420, 90)
q(330, 1060, 0, 3)
m('Mostrador', 1330, 1230); r(1370, 1230); b(1270, 1230, 125, 3); b(1000, 1050, 100, 3); b(560, 1230, 40, 0)

m, b, r, q, f = tienda(W, Y[1], False, 'CHISPA FINAL', 'LAST SPARK', 'electro', 'Baldosa', 'ParedAzul')
for u in (240, 520, 1080, 1360): m('Televisores', u, 1340)
for u in (330, 1270):
    for v in (380, 760): m('Estante', u, v, 90)
m('Radio', 500, 640, 0); m('Mostrador', 560, 1040); r(610, 1040); b(1080, 900, 40, 3); b(330, 560, 40, 3); b(1450, 200, 40, 0)
ESTRELLA = (800 + 1180, Y[1] + 800, 40); ETIQUETA = (800 + 1040, Y[1] + 510, 104); LOCAL_ESTRELLA = len(LOCALES) - 1

m, b, r, q, f = tienda(W, Y[2], False, 'RISA VIEJA', 'OLD GIGGLES', 'juguetes', 'Alfombra', 'ParedVerde')
for u in (280, 1320):
    for v in (350, 700, 1050): m('Juguetes', u, v, 90)
m('Peluche', 620, 620, 20); m('Peluche', 1000, 900, -30, 0, 1.25); m('Peluche', 560, 1080, 60, 0, .8); m('Tarima', 800, 1260); m('Peluche', 800, 1260, 0, 28, 1.5)
m('Mostrador', 1330, 1300); r(1380, 1300); b(1270, 1300, 125, 0); b(280, 520, 40, 3); b(640, 860, 40, 0); q(980, 480, 180, 1)

# gran armario: laberinto
G = 'AlaModa'
X0, X1, Y0, Y1 = -1400, 2200, -9700, -7300
piso(G, X0, X1, Y0, Y1, 0, 'Alfombra'); techo(G, X0, X1, Y0, Y1, A_L)
muro(G, 'y', Y1, X0, X1, 0, A_L, 'ParedVino', huecos=[(100, 700, 340)]); muro(G, 'y', Y0, X0, X1, 0, A_L, 'ParedVino')
muro(G, 'x', X0, Y0, Y1, 0, A_L, 'ParedVino'); muro(G, 'x', X1, Y0, Y1, 0, A_L, 'ParedVino')
i = len(LOCALES)
LOCALES.append(dict(es='GRAN ARMARIO', en='BIG WARDROBE', caja=(X0, X1, Y0, Y1), z=0, dentro=(400, -8250), puerta=(400, -7100), rotulo=(400, Y1 + 20, 405, 90), clase='armario'))
nodo('L%dd' % i, 400, -8250); nodo('L%dp' % i, 400, -7480)
# tabiques bajos del laberinto (por eje): dejan pasos de 2 m o más
for eje, k, a, z1 in (('y', -7850, -1385, -150), ('x', -150, -8300, -7850), ('y', -7850, 950, 1750), ('x', 950, -8250, -7850), ('y', -8650, -950, 150), ('y', -8650, 700, 2185),
                      ('x', 700, -9050, -8650), ('y', -9150, -1100, 200), ('x', 1450, -9450, -9000), ('x', -650, -8450, -8100)):
    muro(G, eje, k, a, z1, 0, 270, 'Tabique', g=24)
for x, y, g in ((-1340, -8150, 0), (-1340, -8420, 0), (2140, -8100, 180), (2140, -7650, 180), (900, -9640, 90), (1180, -9640, 90), (-300, -9640, 90)):
    poner('Armario', x, y, g)
for x, y, g in ((-900, -7560, 90), (-500, -7560, 90), (1300, -7560, 90), (1500, -8350, 0), (1850, -8350, 0), (400, -8850, 90), (-300, -8900, 90), (1050, -9300, 0), (-900, -8350, 0)):
    poner('Perchero', x, y, g)
for x, y, g, p in ((-1200, -7480, -45, 0), (-250, -7650, 180, 1), (1120, -7720, -90, 2), (1150, -7950, 0, 3), (1700, -8050, 180, 0), (1990, -7450, -135, 1), (200, -8000, 90, 2), (600, -8050, 120, 3), (150, -8450, 45, 0),
                   (650, -8450, 160, 1), (-350, -8300, 0, 2), (-1150, -8850, 20, 3), (-500, -9000, 90, 0), (0, -9400, 90, 1), (500, -9500, 90, 2), (900, -8900, 0, 3), (1250, -8850, -90, 0), (1750, -8900, 180, 1), (2050, -9300, 150, 2), (1250, -9250, 90, 3), (-1250, -9500, 45, 0), (-800, -9500, 90, 1)):
    poner('Maniqui%d' % p, x, y, g)
for x, y, g, p in ((300, -8450, 90, 1), (1100, -8420, 170, 2), (-700, -8850, 60, 0), (1700, -9250, 120, 3), (-100, -9050, 90, 2), (1900, -8880, 180, 0)):
    MANIQUIES.append((x, y, g, p))
for i in range(3): poner('Probador', -1310, -8650 - i * 150 - 100, 0)
TARJETA_A = (1980, -9560, 95); poner('Mesa', 1980, -9560, 0)
poner('Mostrador', 860, -7480, 90); poner('Registradora', 900, -7480, 90, 104); REGISTROS.append((900, -7480, 104))
BOTIN += [(-1200, -9250, 40, 2), (-1250, -7980, 40, 2), (1950, -8000, 40, 3), (400, -9300, 40, 0), (1200, -9500, 40, 0), (-850, -8650 - 250, 40, 3), (1600, -7480, 40, 2)]
for x, y in ((-1000, -9300), (1950, -8500), (200, -9550), (1600, -7700)): poner('HongoM', x, y, 0, 0, 1.2)
poner('HongoG', 1300, -8150, 0, 0, 1.1); LINTERNAS.append((-1250, -7700, 0))

# ala este: súper y comidas
C = 'AlaComidas'
piso(C, 0, 800, 1700, 5300, 0, 'Terrazo2'); techo(C, 0, 800, 1700, 5300, A_L)
YE = [1900, 3700]
for k in (0, 800):
    muro(C, 'x', k, 1685, 1900, 0, A_L, 'Pared'); muro(C, 'x', k, 3500, 3700, 0, A_L, 'Pared')

m, b, r, q, f = tienda(C, YE[0], True, 'FARMACIA CASI', 'ALMOST PHARMACY', 'farmacia', 'Baldosa', 'ParedVerde')
for u in (250, 480, 1120, 1350): m('Botiquin', u, 1350)
for u in (330, 1270):
    for v in (380, 700): m('Gondola', u, v, 90)
m('Mostrador', 800, 1080); r(850, 1080); b(740, 1080, 125, 0); b(560, 540, 40, 0); b(1450, 1000, 40, 0); f(1430, 250)

m, b, r, q, f = tienda(C, YE[1], True, 'VISTA NUBLADA', 'BLURRY VISION', 'optica', 'Alfombra', 'ParedAzul')
for u in (300, 1300):
    for v in (350, 680, 1010): m('Lentes', u, v, 90)
for u in (560, 1040): m('Maniqui%d' % (u % 3), u, 700)
m('Mostrador', 800, 1200); r(850, 1200); b(740, 1200, 125, 2); b(300, 520, 40, 0); b(1120, 1250, 40, 3); q(800, 560, 180, 2)

m, b, r, q, f = tienda(C, YE[0], False, 'COLCHÓN HONDO', 'DEEP MATTRESS', 'colchones', 'Alfombra', 'ParedVino')
for u in (330, 1270):
    for v in (330, 640, 950): m('Cama', u, v, 90)
m('Lampara', 170, 500); m('Lampara', 1440, 800); m('Mostrador', 800, 1230); r(850, 1230); b(740, 1230, 125, 3); b(330, 800, 40, 0); b(1270, 1130, 40, 0); m('Peluche', 800, 980, 180)

m, b, r, q, f = tienda(C, YE[1], False, 'BANCO DE CUPONES', 'COUPON BANK', 'banco', 'Terrazo', 'ParedVerde')
m('Boveda', 800, 1340); m('Mostrador', 500, 850); m('Mostrador', 1100, 850); r(500, 850); r(1100, 850); m('Banca', 300, 420, 90); m('Banca', 1300, 420, 90); m('Valla', 1150, 600, 90)
b(800, 1200, 40, 3); b(620, 1150, 40, 2); b(1450, 1200, 40, 0)

# patio de comidas
X0, X1, Y0, Y1, H = -1400, 2200, 5300, 7300, 560
piso(C, X0, X1, Y0, Y1, 0, 'Ajedrez'); techo(C, X0, X1, Y0, Y1, H)
muro(C, 'y', Y0, X0, X1, 0, H, 'Pared', huecos=[(15, 785, 430)]); muro(C, 'x', X0, Y0, Y1, 0, H, 'ParedAzul'); muro(C, 'x', X1, Y0, Y1, 0, H, 'ParedAzul')
muro(C, 'y', Y1, X0, X1, 0, H, 'ParedVerde', huecos=[(100, 700, 340), (1500, 1900, 300)])
i = len(LOCALES)
LOCALES.append(dict(es='PATIO DE BOCAS', en='MOUTH COURT', caja=(X0, X1, Y0, Y1), z=0, dentro=(400, 6300), puerta=(400, 5150), rotulo=(400, Y0 - 20, 452, -90), clase='comidas'))
nodo('L%dd' % i, 400, 6300); nodo('L%dp' % i, 400, 5480)
for x in (-1050, -550, 950, 1350):
    for y in (5650, 6150, 6650):
        poner('Mesa', x, y, AZ.uniform(-12, 12)); poner('Silla', x + 85, y, 180 + AZ.uniform(-20, 20)); poner('Silla', x - 85, y, AZ.uniform(-20, 20))
poner('Puesto', 1980, 5750, 180); poner('Puesto', 1980, 6500, 180); poner('Cocina', 2140, 6500, 180); poner('Puesto', -1180, 7120 - 260, 0)
COCINA = (1890, 6500, 0); poner('Registradora', 1980, 5650, 180, 110); REGISTROS.append((1980, 5650, 110))
BOTIN += [(1980, 5880, 130, 1), (-1300, 5450, 40, 0), (-800, 6900, 40, 1), (1150, 7100, 40, 0), (-1180, 6860, 130, 1)]
for x, y in ((-1300, 6300), (1100, 5450), (300, 6900), (650, 6750)): poner('HongoM', x, y, 0, 0, 1.1)
poner('HongoG', -750, 7050, 0, 0, 1.3); poner('Basurero', 850, 5450); poner('Maceta', 60, 6300 + 500); poner('Papeles', 500, 6000, 70); LINTERNAS.append((-1290, 6000, 0))

# súper
X0, X1, Y0, Y1, H = -1400, 2200, 7300, 10200, 520
piso(C, X0, X1, Y0, Y1, 0, 'Baldosa'); techo(C, X0, X1, Y0, Y1, H); muro(C, 'y', Y1, X0, X1, 0, H, 'ParedVerde'); muro(C, 'x', X0, Y0, Y1, 0, H, 'ParedVerde'); muro(C, 'x', X1, Y0, Y1, 0, H, 'ParedVerde')
i = len(LOCALES)
LOCALES.append(dict(es='SÚPER HONGO', en='SUPER FUNGUS', caja=(X0, X1, Y0, Y1), z=0, dentro=(400, 8150), puerta=(400, 7140), rotulo=(400, Y1 - 2920, 420, -90), clase='super'))
nodo('L%dd' % i, 400, 8150); nodo('L%dp' % i, 400, 7470)
for x in (-900, -350, 1150, 1700):
    poner('Caja', x, 7800, 0); poner('Registradora', x, 7760, 90, 100); REGISTROS.append((x, 7760, 100)) if x in (-350, 1150) else None
for x in (-950, -500, -50, 850, 1300, 1750):
    for y in (8500, 8800, 9100, 9400):
        poner('Gondola', x, y, 0 if (x + y) % 100 else 180)
for y in (8350, 8600, 8850, 9100, 9350, 9600): poner('Neveras', -1340, y, 0); poner('Neveras', 2140, y, 180)
for x in (-900, -640, -380, 500, 760, 1020): poner('Neveras', x, 10140, -90)
muro(C, 'x', 1350, 9750, 10185, 0, 300, 'Tabique', g=24); muro(C, 'y', 9750, 1350, 1800, 0, 300, 'Tabique', g=24)
TARJETA_B = (1500, 10080, 95); poner('Mesa', 1500, 10080)
BOTIN += [(-720, 8650, 40, 1), (-270, 9250, 40, 1), (150, 8500, 40, 1), (650, 9300, 40, 1), (1080, 8800, 40, 1), (1530, 9100, 40, 1), (-1230, 8480, 40, 4), (2030, 9200, 40, 4), (-600, 10020, 40, 4), (900, 10020, 40, 4), (-1250, 9950, 40, 0), (1980, 7600, 40, 0), (0, 9700, 40, 0)]
for x, y in ((-1250, 7500), (250, 9900), (1950, 9950), (400, 8900), (1850, 8200)): poner('HongoM', x, y, 0, 0, 1.2)
poner('HongoG', 400, 9700, 0, 0, 1.5); poner('CarroSuelto', 200, 7750, 70); poner('CarroSuelto', 620, 9150, 10); poner('Escombro', -1200, 8100, 0); poner('Papeles', 300, 8400, 0); LINTERNAS.append((2050, 7450, 0))

# ---------------------------------------------------------------- almacén
Z, FA = 'Almacen', -450
piso(Z, 2000, 2900, -300, 300, 0, 'Hormigon'); techo(Z, 2000, 4100, -300, 300, 380, 'Hormigon')
for s in (-1, 1): muro(Z, 'y', s * 300, 2015, 4100, FA - 40, 380, 'Bloque')
rampa(Z, 2900, 4110, -300, 300, 0, FA, 'Hormigon', g=40)
piso(Z, 4100, 9000, -2400, 2400, FA, 'Hormigon'); techo(Z, 4100, 9000, -2400, 2400, 520, 'Chapa')
muro(Z, 'x', 4100, -2400, 2400, FA, 520, 'Bloque', huecos=[(-285, 285, 400)]); muro(Z, 'x', 9000, -2400, 2400, FA, 520, 'Bloque', huecos=[(-190, 190, 330)])
for s in (-1, 1): muro(Z, 'y', s * 2400, 4100, 9000, FA, 520, 'Bloque')
caja(Z, 9000, 9400, -205, 205, FA - 40, FA, 'Metal'); caja(Z, 9385, 9415, -205, 205, FA, FA + 340, 'Chapa'); caja(Z, 9000, 9400, -205, 205, FA + 330, FA + 360, 'Metal')
for s in (-1, 1): caja(Z, 9000, 9400, min(s * 190, s * 215), max(s * 190, s * 215), FA, FA + 340, 'Chapa')
for x in range(4600, 8900, 560):
    for s in (-1, 1): poner('Racks', x, s * 2280, 90 if s < 0 else -90, FA)
for x in (4350, 4350): pass
for x, y in ((4500, 1500), (4450, -1500), (8700, 1500), (8650, -1450), (8800, 900)): poner('Cajas', x, y, AZ.uniform(0, 90), FA, 1.2)
for x, y in ((5600, 1650), (7600, -1650), (5600, -1650), (7600, 1650)): poner('Columna', x, y, 0, FA, 1.0); caja(Z, x - 35, x + 35, y - 35, y + 35, FA + 470, 520, 'Hormigon')
CINTAS = [(5000, 8300, 760, 1000, 1), (5000, 8300, -1000, -760, -1)]
for x0, x1, y0, y1, s in CINTAS:
    caja(Z, x0, x1, y0, y1, FA, FA + 6, 'Cinta'); caja(Z, x0, x1, y0 - 12, y0, FA, FA + 12, 'Mostaza', choca=False); caja(Z, x0, x1, y1, y1 + 12, FA, FA + 12, 'Mostaza', choca=False)
for x, y, e in ((4900, 0, 2), (6600, 1500, 1), (6600, -1500, 1), (8300, 0, 1), (5300, -1700, 0), (7900, 1700, 2)): luz(x, y, 500, 2, e, 4)
luz(2450, 0, 375, 0, 2, 4); luz(3500, 0, 375, 0, 1, 4); luz(9200, 0, FA + 325, 0, 1, 4)
poner('Expendedora', 2300, 235, -90); poner('Cajas', 2700, -210, 0, 0, .8); BOTIN += [(8700, 1900, FA + 40, 3), (4300, -2000, FA + 40, 0), (4300, 2000, FA + 40, 1), (2500, -220, 40, 0)]
JEFE = (7200, 0, FA); ARENA = (6600, 0, FA, 2250); SALIDA = (9200, 0, FA); PUERTA = (2000, 0, 0); MONTA = (-2900, 1900, 0)
poner('Montacargas', -2560, 1900, 180)
caja(E, -2620, -2405, 1690, 2110, 0, 360, 'Chapa')

# luces de los pasillos: reparto fijo y desigual
patron = [1, 2, 0, 1, 0, 2, 1, 0, 1, 2, 0, 1]
for i in range(11): luz(400, -1950 - i * 500, A_L - 6, 0, patron[i], 2); poner('Tubo', 400, -1950 - i * 500, 0, A_L - 4)
for i in range(7): luz(400, 1950 + i * 500, A_L - 6, 0, patron[(i + 4) % 12], 3); poner('Tubo', 400, 1950 + i * 500, 0, A_L - 4)
for i, (x, y) in enumerate(((-900, 5800), (400, 5800), (1500, 5800), (-900, 6800), (400, 6800), (1500, 6800))): luz(x, y, 550, 0, (2, 1, 0, 0, 2, 1)[i], 3); poner('Tubo', x, y, 0, 556)
for x, y in ((-2000, 0), (-1400, 0), (-800, -1450), (400, -1450), (1500, -1450), (-800, 1450), (400, 1450), (1500, 1450)): poner('Tubo', x, y, 0, 446 if x < -1200 else 438)
for x, y, z, c, e, zz in LUCES:
    if c == 2: poner('Foco', x, y, 0, z + 8)
for y in (-2400, -3600, -4900, -5800, 3200, 5000):          # pasillos vivos
    poner('Banca', 400, y, 0); poner('Maceta', 400, y - 190 if y < 0 else y + 190, AZ.uniform(0, 360), 0, .8)
for y in (-2900, -5700, 3300): poner('Papeles', 250, y, AZ.uniform(0, 360)); poner('Basurero', 60, y - 400 if y < 0 else y - 400 + 850)
for y in (-4200, -6600, 2100, 4100): poner('Altavoz', 400, y, 0, A_L - 2)
poner('CarroSuelto', 620, -3050, 40); poner('CarroSuelto', 640, -5000, 200); poner('Escombro', 640, -6150, 10); poner('CarroSuelto', 200, 3900, 130)
for y in (-2700, -4500, -6200, 2400, 4900): poner('HongoM', AZ.choice((70, 730)), y, 0, 0, AZ.uniform(.9, 1.3))
for y in (-3600, -5400, 3600): poner('Colgante', 400, y, 90, 380)

k = 0
for y in (-1792, -3600, -5400, -7200, 1792, 3600):      # afiches en los machones
    for x, g in ((16, 0), (784, 180)): poner('Afiche%d' % (k * 3 % 8), x, y, g, 190); k += 1
for x, y, g in ((-2150, -689, 90), (-1550, -689, 90), (-2250, 689, -90), (-1480, 689, -90), (-1184, -1100, 0), (-1184, 1300, 0), (1984, 700, 180), (1984, -700, 180), (-800, 5316, 90), (1500, 5316, 90), (-1384, 6400, 0), (-1000, 7284, -90), (1200, 7284, -90), (-700, -7316, -90), (1600, -7316, -90), (-600, 7316, 90), (1000, 7316, 90), (-2408, -1100, 180), (-2408, 1150, 180)):
    poner('Afiche%d' % (k * 3 % 8), x, y, g, 200); k += 1

# ---------------------------------------------------------------- rutas de la horda
nodo('ext', -3300, 0); nodo('ext2', -4600, 1300); nodo('ext3', -4600, -1300); nodo('vest', -1800, 0); nodo('ent', -1000, 0)
nodo('po', -150, -650); nodo('pe', -150, 650); nodo('pn', 1150, -450); nodo('pn2', 1150, 450); nodo('n', 1600, 100); nodo('po2', 400, -850); nodo('pe2', 400, 850)
for n, s in (('o', -1), ('e', 1)):      # escaleras y segundo piso
    nodo('s0' + n, -1120, s * 1080); nodo('s1' + n, -880, s * 1080, 14); nodo('s2' + n, -10, s * 1080, B - 4); nodo('s3' + n, 130, s * 1080, B); nodo('s4' + n, 130, s * 1400, B); nodo('s5' + n, 1680, s * 1400, B)
nodo('s6', 1680, 0, B)
nodo('doe', 250, -1700); nodo('dee', 250, 1700)
for i, y in enumerate((-2700, -3600, -4500, -5400, -6300, -7100)): nodo('w%d' % i, 200, y)
for i, y in enumerate((2700, 3600, 4500, 5150)): nodo('e%d' % i, 600, y)
nodo('sup2', 1700, 7300); nodo('com2', 1700, 7000); nodo('com3', 700, 6900)
une('ext2', 'ext', 'vest', 'ent', 'po', 'po2', 'doe', 'w0', 'w1', 'w2', 'w3', 'w4', 'w5'); une('ext3', 'ext'); une('ent', 'pe', 'pe2', 'dee', 'e0', 'e1', 'e2', 'e3'); une('po2', 'pn', 'n', 'pn2', 'pe2'); une('pn', 'pn2')
for n, i in ((0, 0), (1, 2), (2, 4), (3, 0), (4, 2), (5, 4)): une('w%d' % i, 'L%dp' % n, 'L%dd' % n)
une('ent', 's0o', 's1o', 's2o', 's3o', 's4o', 's5o', 's6', 's5e', 's4e', 's3e', 's2e', 's1e', 's0e', 'ent')
une('w5', 'L6p', 'L6d')
for n, i in ((7, 0), (8, 2), (9, 0), (10, 2)): une('e%d' % i, 'L%dp' % n, 'L%dd' % n)
une('e3', 'L11p', 'L11d'); une('L11p', 'com3', 'L12p', 'L12d'); une('com3', 'com2', 'sup2')

# dónde nace cada criatura: (x, y, z, clase)  0 comprador 1 carrito 3 promotora 4 acaparador 5 guardia
PUESTOS += [(x, y, 0, 0) for x, y in ((-3900, 1500), (-4200, -1700), (-7900, -1300), (-600, 200), (1200, 550), (900, -1150), (550, -2300), (250, -3300), (600, -4000), (200, -4800), (550, -5500), (250, -6700), (500, -7650),
                                      (200, 2300), (600, 3000), (250, 3700), (600, 4300), (100, 5700), (650, 6100), (-200, 6700), (100, 8000), (1500, 8150))]
PUESTOS += [(650, -3600, 0, 1), (400, -6900, 0, 1), (600, 4800, 0, 1), (-150, 7950, 0, 1), (-3400, -300 - 900, 0, 1), (1750, -200, 0, 5), (300, -4300, 0, 3), (400, 6450, 0, 3), (1700, 8200, 0, 4), (-650, -7650, 0, 4)]


# ================================================================= comprobaciones
def dentro(p, c, holgura):
    (cx, cy, cz), (sx, sy, sz), cab, yaw = c
    r = math.radians(yaw); dx, dy, dz = p[0] - cx, p[1] - cy, p[2] - cz
    lx, ly = dx * math.cos(r) + dy * math.sin(r), -dx * math.sin(r) + dy * math.cos(r)
    if cab:
        q = math.radians(cab); lx, dz = lx * math.cos(q) + dz * math.sin(q), -lx * math.sin(q) + dz * math.cos(q)
    return abs(lx) < sx / 2 + holgura and abs(ly) < sy / 2 + holgura and abs(dz) < sz / 2


def libre(x, y, z, h=42, alturas=(45, 100, 170)):
    return not any(dentro((x, y, z + a), c, h) for a in alturas for c in CHOQUE)


def suelo(x, y, z):
    return any(dentro((x, y, z - 8), c, 0) for c in CHOQUE)


def comprobar():
    mal = []
    for n, x, y, z in NODOS:
        if not libre(x, y, z): mal.append(('nodo', n, x, y))
    for a, b in ARISTAS:
        A, B_ = NODOS[a], NODOS[b]; L = math.dist(A[1:], B_[1:]); k = max(2, int(L / 40))
        for i in range(k + 1):
            t = i / k; p = [A[j] + (B_[j] - A[j]) * t for j in (1, 2, 3)]
            if not libre(*p, h=38): mal.append(('tramo', A[0], B_[0], [round(v) for v in p])); break
    for q in PUESTOS:
        if not libre(q[0], q[1], q[2], 40): mal.append(('puesto', q))
    for q in MANIQUIES:
        if not libre(q[0], q[1], 0, 26): mal.append(('maniqui', q))
    for q in BOTIN:
        if any(dentro((q[0], q[1], q[2]), c, 12) for c in CHOQUE): mal.append(('botin', q))
    for q in LINTERNAS:
        if any(dentro((q[0], q[1], q[2] + 25), c, 12) for c in CHOQUE): mal.append(('linterna', q))
    # alcance a pie: inundación por casillas desde la rampa de la nave
    P0, paso = (-4345, 205), 60
    vis, cola = {}, [(0, 0, 0)]; vis[(0, 0)] = 0
    planos = [c for c in CHOQUE]
    from collections import defaultdict
    celda = defaultdict(list)
    for c in planos:
        r = math.hypot(c[1][0], c[1][1]) / 2 + 60 if c[3] % 90 else None
        ex, ey = (r, r) if r else ((c[1][0] / 2 + 60, c[1][1] / 2 + 60) if c[3] % 180 == 0 else (c[1][1] / 2 + 60, c[1][0] / 2 + 60))
        for i in range(int((c[0][0] - ex) // 200), int((c[0][0] + ex) // 200) + 1):
            for j in range(int((c[0][1] - ey) // 200), int((c[0][1] + ey) // 200) + 1): celda[i, j].append(c)
    def alto(x, y, z):
        """suelo más alto alcanzable (escalón de 45)"""
        m = None
        for c in celda[int(x // 200), int(y // 200)]:
            for dz in range(-60, 50, 6):
                if dentro((x, y, z + dz), c, 0) and (m is None or z + dz > m): m = z + dz
        return m
    from collections import deque
    cola = deque([(0, 0, 0.0)]); hechos = {(0, 0, 0): 1}; puntos = []
    while cola:
        i, j, z = cola.popleft(); puntos.append((P0[0] + i * paso, P0[1] + j * paso, z))
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            x, y = P0[0] + (i + di) * paso, P0[1] + (j + dj) * paso; h = alto(x, y, z)
            if h is None or h > z + 47: continue
            if any(dentro((x, y, h + a), c, 34) for a in (60, 110, 170) for c in celda[int(x // 200), int(y // 200)]): continue
            k = (i + di, j + dj, round(h / 100))
            if k not in hechos: hechos[k] = 1; cola.append((i + di, j + dj, h))
    def cerca(p, r): return any(math.dist(p[:2], q[:2]) < r and abs(p[2] - q[2]) < 190 for q in puntos)
    for nom, L, r in (('botin', BOTIN, 150), ('registro', REGISTROS, 170), ('linterna', LINTERNAS, 120), ('maniqui', MANIQUIES, 100), ('puesto', PUESTOS, 100)):
        for q in L:
            if not cerca(q, r): mal.append(('sin acceso', nom, q))
    for nom, q in dict(estrella=ESTRELLA, etiqueta=ETIQUETA, tarjetaA=TARJETA_A, tarjetaB=TARJETA_B, cocina=COCINA, jefe=JEFE, salida=SALIDA, puerta=PUERTA, info=(-640, -480, 0), monta=(-2800, 1900, 0)).items():
        if not cerca(q, 190): mal.append(('sin acceso', nom, q))
    return mal, puntos


def escribir():
    F = lambda v: ('%.1f' % v).rstrip('0').rstrip('.') if abs(v) > .05 else '0'
    tipos = sorted({p[0] for p in PROPS}); o = []
    o.append('// GENERADO por Arte/SaldoFinal/plano.py. No editar a mano: cambia el plano y vuelve a correrlo.\nnamespace PlanoSaldo\n{')
    o.append('struct FCaja { FVector3f C, T; float Cab, Gir; };\ninline const FCaja Choque[]={')
    o += ['{{%s,%s,%s},{%s,%s,%s},%s,%s},' % tuple(map(F, (*c, *t, a, g))) for c, t, a, g in CHOQUE]
    o.append('};\ninline const TCHAR* const Tipos[]={' + ','.join('TEXT("%s")' % t for t in tipos) + '};')
    o.append('struct FProp { uint8 T; float X,Y,Z,G,E; };\ninline const FProp Props[]={')
    o += ['{%d,%s,%s,%s,%s,%s},' % (tipos.index(t), F(x), F(y), F(z), F(g), '%.2f' % e) for t, x, y, z, g, e in PROPS]
    o.append('};\n// Clase: 0 tubo de techo, 1 farola, 2 foco de nave alta. Estado: 0 apagada, 1 encendida, 2 parpadea.\nstruct FLuz { float X,Y,Z; uint8 Clase,Estado,Zona; };\ninline const FLuz Luces[]={')
    o += ['{%s,%s,%s,%d,%d,%d},' % (F(x), F(y), F(z), c, e, q) for x, y, z, c, e, q in LUCES]
    o.append('};\n// Tipo: 0 espora, 1 lata, 2 perfume, 3 tostadora, 4 queso.\nstruct FPunto { float X,Y,Z; uint8 Tipo; };\ninline const FPunto Botin[]={')
    o += ['{%s,%s,%s,%d},' % (F(x), F(y), F(z), t) for x, y, z, t in BOTIN]
    o.append('};\ninline const FVector3f Registros[]={' + ','.join('{%s,%s,%s}' % tuple(map(F, q)) for q in REGISTROS) + '};')
    o.append('inline const FVector3f Linternas[]={' + ','.join('{%s,%s,%s}' % tuple(map(F, q)) for q in LINTERNAS) + '};')
    o.append('struct FManiqui { float X,Y,G; uint8 Pose; };\ninline const FManiqui Maniquies[]={' + ','.join('{%s,%s,%s,%d}' % (F(x), F(y), F(g), p) for x, y, g, p in MANIQUIES) + '};')
    o.append('// Clase: 0 comprador, 1 carrito, 3 promotora, 4 acaparador, 5 guardia.\ninline const FPunto Puestos[]={' + ','.join('{%s,%s,%s,%d}' % (F(x), F(y), F(z), t) for x, y, z, t in PUESTOS) + '};')
    o.append('struct FLocal { const TCHAR* Nombre; const TCHAR* Ingles; float X0,X1,Y0,Y1; FVector3f Dentro,Puerta,Rotulo; float Giro; uint8 Nodo; };\ninline const FLocal Locales[]={')
    ix = {q[0]: i for i, q in enumerate(NODOS)}
    o += ['{TEXT("%s"),TEXT("%s"),%s,%s,%s,%s,{%s,%s,0},{%s,%s,0},{%s,%s,%s},%s,%d},' % (l['es'], l['en'], *map(F, (*l['caja'], *l['dentro'], *l['puerta'], *l['rotulo'][:3], l['rotulo'][3])), ix['L%dd' % i]) for i, l in enumerate(LOCALES)]
    o.append('};\ninline const FVector3f Nodos[]={' + ','.join('{%s,%s,%s}' % tuple(map(F, q[1:])) for q in NODOS) + '};')
    o.append('inline const uint8 Aristas[][2]={' + ','.join('{%d,%d}' % q for q in ARISTAS) + '};')
    o.append('struct FCinta { float X0,X1,Y0,Y1,Sentido; };\ninline const FCinta Cintas[]={' + ','.join('{%s,%s,%s,%s,%s}' % tuple(map(F, q)) for q in CINTAS) + '};')
    for n, q in dict(Estrella=ESTRELLA, Etiqueta=ETIQUETA, TarjetaA=TARJETA_A, TarjetaB=TARJETA_B, Cocina=COCINA, Jefe=JEFE, Arena=ARENA[:3], Salida=SALIDA, Puerta=PUERTA, Informacion=(-640, -620, 110), Maquina=(-1900, 590, 100), Montacargas=(-2800, 1900, 0)).items():
        o.append('inline const FVector %s(%s,%s,%s);' % (n, *map(F, q)))
    o.append('inline constexpr float RadioArena=%s;\ninline constexpr int32 LocalEstrella=%d;\ninline constexpr float Fondo=%s;\n}\n' % (F(ARENA[3]), LOCAL_ESTRELLA, F(FA)))
    (D.parents[1] / 'Source/JeanErick/SaldoPlano.inl').write_text('\n'.join(o), encoding='utf8')


def dibujar(puntos):
    from PIL import Image, ImageDraw
    k = .09; im = Image.new('RGB', (int(18800 * k), int(20200 * k)), '#10131a'); d = ImageDraw.Draw(im)
    T = lambda x, y: ((x + 9300) * k, (y + 9900) * k)
    for x, y, z in puntos: X, Y = T(x, y); d.rectangle((X - 2.7, Y - 2.7, X + 2.7, Y + 2.7), fill='#27404a' if z < 100 else '#4a5a27')
    for (cx, cy, cz), (sx, sy, sz), a, g in CHOQUE:
        if sz <= 40 or sx > 3000 and sy > 3000 or sz > 2000: continue
        r = math.radians(g); e = [(cx + u * sx / 2 * math.cos(r) - v * sy / 2 * math.sin(r), cy + u * sx / 2 * math.sin(r) + v * sy / 2 * math.cos(r)) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        d.polygon([T(*q) for q in e], outline='#c9b48a')
    for a, b in ARISTAS: d.line([T(*NODOS[a][1:3]), T(*NODOS[b][1:3])], fill='#4fd0ff', width=2)
    for L, c in ((BOTIN, '#ffd24a'), (PUESTOS, '#ff5a4a'), (MANIQUIES, '#ff7bff'), (LINTERNAS, '#ffffff'), (REGISTROS, '#58ff8a')):
        for q in L: X, Y = T(q[0], q[1]); d.ellipse((X - 5, Y - 5, X + 5, Y + 5), fill=c)
    im.save(D / 'Plano.png')


if __name__ == '__main__':
    mal, pts = comprobar(); dibujar(pts)
    for q in mal: print('MAL', q)
    print('choque', len(CHOQUE), 'props', len(PROPS), 'luces', len(LUCES), 'botin', len(BOTIN), 'nodos', len(NODOS), 'alcance', len(pts), 'fallos', len(mal))
    escribir()
