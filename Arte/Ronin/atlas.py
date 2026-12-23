"""Atlas del Ronin en 4096 x 4096 (color, ORM, normal OpenGL y luz propia).

Arriba hay 32 celdas de 512 px (0 a 31). Abajo hay 8 lienzos de 1024 px (100 a 107) para las telas grandes, el
sombrero y la cara. Las telas van pintadas como ilustracion: sombra de borde duro, luz calida y filo dorado roto.

Solo usa NumPy. Se puede correr con el Python que trae Blender:
    blender -b --factory-startup --python-exit-code 1 -P Arte/Ronin/atlas.py
ORM: R queda blanco (la oclusion va en los colores de vertice), G rugosidad, B metal.
"""
import math, struct, zlib
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parent
COL, FIL = 8, 8


def lienzo(n):
    """Cambia el tamano de la celda que se esta pintando."""
    global N, X, Y, U, V
    N = n
    Y, X = np.mgrid[:N, :N].astype(np.float32)
    U, V = X / N, Y / N


lienzo(512)


def ruido(celdas, semilla, alargar=(1, 1)):
    """Ruido de valor que repite en los bordes, suavizado."""
    r = np.random.default_rng(semilla)
    cx, cy = max(1, int(celdas * alargar[0])), max(1, int(celdas * alargar[1]))
    g = r.random((cy, cx))
    fx, fy = U * cx, V * cy
    ix, iy = fx.astype(int), fy.astype(int)
    tx, ty = fx - ix, fy - iy
    tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
    a = g[iy % cy, ix % cx] * (1 - tx) + g[iy % cy, (ix + 1) % cx] * tx
    b = g[(iy + 1) % cy, ix % cx] * (1 - tx) + g[(iy + 1) % cy, (ix + 1) % cx] * tx
    return a * (1 - ty) + b * ty - .5


def fbm(celdas, semilla, alargar=(1, 1), octavas=4):
    return sum(ruido(celdas * 2 ** i, semilla + i * 7, alargar) * .55 ** i for i in range(octavas))


def paso(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def trazo(d, r):
    """Linea suave: d distancia en px, r medio grosor en px."""
    return np.clip(r - np.abs(d) + .5, 0, 1)


def arco(cx, cy, r, g, desde=-math.pi, hasta=math.pi):
    dx, dy = X - cx, Y - cy
    a = np.arctan2(dy, dx)
    return trazo(np.hypot(dx, dy) - r, g) * ((a >= desde) & (a <= hasta))


def hoja(cx, cy, largo, ancho, ang):
    """Petalo afilado que nace en (cx, cy)."""
    c, s = math.cos(ang), math.sin(ang)
    t = ((X - cx) * c + (Y - cy) * s) / largo
    q = -(X - cx) * s + (Y - cy) * c
    w = ancho * np.sqrt(np.clip(4 * t * (1 - t), 0, 1)) * (1 - .35 * t)
    return np.clip(w - np.abs(q) + .5, 0, 1) * ((t > 0) & (t < 1))


def une(*m):
    o = m[0]
    for k in m[1:]:
        o = np.maximum(o, k)
    return o


def tela(hilo=.05, veta=.16, s=0):
    """Tejido cruzado de lectura gruesa mas variacion pintada."""
    h = np.sin(X * math.pi / 4) * np.sin(Y * math.pi / 4)
    pintura = fbm(3, 40 + s, (1, .5)) * veta
    caida = fbm(9, 90 + s, (1.6, .25), 2) * .09
    return h, 1 + h * hilo + pintura + caida


ORO, CREMA = (.80, .56, .25), (.88, .79, .62)
celdas = {}


def celda(i, hexa, rug, metal=0., valor=None, alto=None, capas=()):
    """capas: (mascara, color, rugosidad, metal, relieve)."""
    base = np.array(list(bytes.fromhex(hexa)), np.float32) / 255
    v = np.ones((N, N)) if valor is None else valor
    c = base[None, None] * v[..., None]
    r = np.full((N, N), rug) + (v - 1) * -.25
    m = np.full((N, N), metal)
    h = np.zeros((N, N)) if alto is None else alto.copy()
    for k, col, rr, mm, rel in capas:
        kk = k[..., None]
        grano = (1 + fbm(24, 300 + i, octavas=2) * .25)[..., None]
        c = c * (1 - kk) + kk * np.array(col)[None, None] * grano
        r = r * (1 - k) + k * rr
        m = m * (1 - k) + k * mm
        h = h + k * rel
    celdas[i] = (np.clip(c, 0, 1), np.clip(r, .06, .97), np.clip(m, 0, 1), h)


def greca(fondo_v):
    """Orla de olas, peonias y rayos en hilo de oro. Abajo de la celda."""
    m = np.zeros((N, N))
    for x in range(0, N + 1, 128):
        for j in range(4):
            m = une(m, arco(x, 486, 62 - 14 * j, 2.6 - .3 * j, -math.pi, 0))
        for j in range(2):
            m = une(m, arco(x + 64, 486, 34 - 13 * j, 2.2, -math.pi, 0))
    for x in range(64, N + 1, 128):
        for a, l, w in [(-90, 96, 11), (-118, 74, 9), (-62, 74, 9), (-146, 50, 7), (-34, 50, 7)]:
            for dx in (-N, 0, N):
                m = une(m, hoja(x + dx, 446, l, w, math.radians(a)))
    m = une(m, trazo(Y - 492, 3.2), trazo(Y - 502, 1.6))
    return m


def flor(cx, cy, r, ey=1.):
    dx, dy = X - cx, (Y - cy) / ey
    d, a = np.hypot(dx, dy), np.arctan2(dy, dx)
    p = np.clip(r * (.62 + .38 * np.cos(6 * a)) - d + .5, 0, 1) * np.clip(d - r * .2, 0, 1)
    return une(p * .9, trazo(d - r * 1.22, 2.4), np.clip(r * .13 - d + .5, 0, 1))


def col(h):
    return np.array(list(bytes.fromhex(h)), np.float32) / 255


def mezcla(a, b, m):
    m = m[..., None] if np.ndim(m) == 2 else m
    return a * (1 - m) + b * m


NARANJA, DORADO, LUZ_ORO = col('c06a2a'), col('cc7a28'), col('eba745')


def pano(sombra, medio, luz, s, filo=NARANJA, dir=(1.9, .32), celdas_=5, trazos=1., rug=.82, sesgo=0.):
    """Tela pintada: tres tonos de borde duro, pinceladas y lineas calidas rotas junto a los pliegues."""
    p = fbm(celdas_, 500 + s, dir, 4)
    # Las telas oscuras van casi negras y algo calidas: las luces de la mina las aclaran mucho.
    sombra, medio, luz = col(sombra), col(medio), col(luz)
    if medio[0] < .40:
        sombra, medio, luz = (x * k * np.array([1.04, .94, .84], np.float32) for x, k in ((sombra, .70), (medio, .62), (luz, .60)))
    p = p + fbm(3, 540 + s, (.8, .8), 2) * .35
    fino = fbm(26, 600 + s, (dir[0], dir[1] * .5), 2)
    grano = fbm(60, 620 + s, octavas=2)
    q = p + fino * .10 + sesgo
    c = np.ones((N, N, 3), np.float32) * medio
    c = mezcla(c, sombra, paso(-.045, -.085, q))
    c = mezcla(c, sombra * .62, paso(-.23, -.27, q) * .9)
    c = mezcla(c, luz, paso(.115, .150, q) * (.60 + .4 * paso(-.1, .1, fino)))
    linea = np.exp(-((q - .20) / .014) ** 2) * paso(-.02, .12, fbm(9, 640 + s, (1, .6), 3)) * trazos
    c = mezcla(c, filo, np.clip(linea, 0, 1) * .85)
    c = c * (1 + grano * .16 + fino * .10)[..., None]
    h = p * 5 + np.sin(X * math.pi / 3) * np.sin(Y * math.pi / 3) * .035
    return [c, np.full((N, N), rug, np.float32) - paso(.1, .2, q) * .08, np.zeros((N, N), np.float32), h]


def capa(t, m, color, rug, metal, relieve):
    t[0] = mezcla(t[0], np.asarray(color, np.float32), np.clip(m, 0, 1))
    t[1] = t[1] * (1 - m) + rug * m
    t[2] = t[2] * (1 - m) + metal * m
    t[3] = t[3] + relieve * m
    return t


def orla(t, s, base=.07, alto=.20, metal=.25, d=None):
    """Oro a brochazos que sube desde el borde roto de la tela, con salpicaduras."""
    d = 1 - V if d is None else d
    onda = fbm(3, 700 + s, (1.4, .05), 3) + .22
    puas = fbm(16, 720 + s, (1.6, .16), 3)
    lim = base + alto * np.clip(onda, 0, 1) * 1.5 + puas * .16
    m = paso(0, .008, lim - d)
    gotas = fbm(46, 740 + s, (1, .8), 2)
    m = m * paso(-.33, -.27, gotas)
    m = une(m, paso(.36, .40, gotas) * paso(alto + base + .12, base, d))
    tono = fbm(12, 760 + s, (1.4, .5), 3)
    oro = mezcla(np.ones((N, N, 3), np.float32) * DORADO, LUZ_ORO, paso(.08, .13, tono))
    oro = mezcla(oro, col('8a4a1c'), paso(-.16, -.21, tono) * .8)
    capa(t, m, oro, .46, metal, .9)
    return capa(t, paso(.018, .012, d), col('7a4018'), .6, .1, 0)


def pon(i, t):
    c, r, m, h = t
    celdas[i] = (np.clip(c, 0, 1), np.clip(r, .06, .97), np.clip(m, 0, 1), h)


def liso(hexa, rug, metal=0., var=.12, s=0, grano=8):
    f = fbm(grano, 800 + s, octavas=4)
    return [np.ones((N, N, 3), np.float32) * col(hexa) * (1 + f * var * 2)[..., None], np.full((N, N), rug, np.float32) + f * .1,
            np.full((N, N), metal, np.float32), f * .5]


def metal_pintado(s=0, oscuro='7d4a1a', medio='c98a35', claro='ffd98a'):
    """Oro de ilustracion: bandas duras de sombra y brillo."""
    f = fbm(4, 830 + s, (.5, 3), 3)
    c = np.ones((N, N, 3), np.float32) * col(medio)
    c = mezcla(c, col(oscuro), paso(-.08, -.12, f))
    c = mezcla(c, col(claro), paso(.17, .2, f))
    return [c, np.full((N, N), .30, np.float32), np.full((N, N), .75, np.float32), f * 1.2]


# --- celdas pequenas
NEGRO, TINTA, CLARO = '17141f', '2b2635', '4a4152'
pon(0, orla(pano('15131e', '262232', '3d3648', 1), 1, .02, .05))                    # hakama
pon(1, pano('16141f', '2a2535', '453c4c', 2, trazos=.8))                            # kosode
pon(2, liso('3a3743', .7))
t = pano('1b1513', '2f2523', '4c3a31', 3, celdas_=8, dir=(1, 1), trazos=.5, rug=.6); pon(3, t)   # cuero
pon(4, pano('5a1220', '9c2429', 'c93f35', 4, filo=col('f0a04a'), dir=(.45, 1.7), rug=.7))        # seda carmesi, pliegues a lo largo
pon(5, metal_pintado(5))                                                           # laton
pon(6, liso('241f2b', .45, .1))
pon(7, pano('121019', '221d28', '37303c', 7, celdas_=7, dir=(1, 1), trazos=.35, rug=.74))        # tela negra
pon(8, liso('c98a63', .55, var=.06))                                                # piel
paja = np.sin(X * math.pi / 8) * .5 + .5
fibra = fbm(30, 81, (3, .12), 3)
pon(9, [col('c08048') * (.8 + paja * .25 + fibra * .5)[..., None], np.full((N, N), .74), np.zeros((N, N)), paja * .55 + fibra * .4])
t = liso('8f5630', .62, var=.2, s=10, grano=5); f = fbm(3, 811, (.4, 5), 3)
t[0] = mezcla(t[0], col('cf8a47'), paso(.10, .16, f)); t[0] = mezcla(t[0], col('5a321f'), paso(-.12, -.18, f)); pon(10, t)   # varilla de bambu
pon(11, metal_pintado(11, 'a86a22', 'e8b04c', 'fff0b8'))                            # oro claro
celdas[12] = celdas[1]; celdas[13] = celdas[4]
pon(14, liso('e8dcc4', .62, var=.06))
pon(15, pano('3a2d38', '5d4a55', '8a6c66', 15, dir=(.6, 1.6)))                      # malva
celdas[16] = celdas[4]
# pelo: raiz abajo, punta arriba; mechones con reflejo calido
m = fbm(9, 101, (3, .10), 3)
c = np.ones((N, N, 3), np.float32) * col('0a090d')
c = mezcla(c, col('12121b'), paso(.05, .10, m)); c = mezcla(c, col('050406'), paso(-.10, -.14, m))
punta = paso(.62, .02, V) * .55 + fbm(14, 131, (3, .14), 3)
c = mezcla(c, col('c9702c'), paso(.50, .56, punta)); c = mezcla(c, col('f2b04e'), paso(.68, .74, punta))
pon(17, [c, np.full((N, N), .80), np.zeros((N, N)), m * 3])
pon(18, pano('2a222c', '4a3d48', '6f5a5c', 18, dir=(.5, 1.6)))                       # cuello interior
pon(19, liso('d8452a', .5))
pon(20, pano('16131f', '2d2737', '514552', 20, dir=(.5, 2.0), celdas_=5, trazos=1.3))  # embozo, pliegues a lo largo
pon(21, orla(pano('3f2f37', '63504f', '8f7362', 21, dir=(.9, 1.3), trazos=1.2, sesgo=.03), 21, .05, .10))   # manga interior
pon(22, orla(pano('16131f', '2c2636', '4b404f', 22), 22, .05, .17))                  # girones de la capa


def rejilla(paso_, ancho, ang=1.):
    a, b = (X + Y * ang) % paso_, (X - Y * ang) % paso_
    return une(trazo(a - paso_ / 2, ancho), trazo(b - paso_ / 2, ancho))


t = pano('100e16', '211c27', '37303b', 23, celdas_=8, dir=(.5, 2)); vuelta = (V * 9 + U * 1.0) % 1
t[0] = mezcla(t[0], col('0b0910'), paso(.86, .93, vuelta)); t[0] = mezcla(t[0], col('4a3d44'), np.exp(-((vuelta - .10) / .05) ** 2) * .8); t[3] += paso(0, .5, vuelta) * 3
g = rejilla(128, 5.5); t[3] += g * 2.5
pon(23, capa(t, g, col('7d5a40'), .7, 0, 0))                                         # vendas con cordon cruzado
pon(24, pano('131018', '26202a', '3b323c', 24, dir=(.5, 2.2), trazos=.5))            # mascara
t = pano('100e16', '231d28', '372f3a', 25, celdas_=7, dir=(1, 1), trazos=.3); g = rejilla(85.34, 3.2); t[3] += g * 1.6
pon(25, capa(t, g, col('5d4436'), .7, 0, 0))                                         # guante
pon(26, pano('4d0f1c', '96222a', 'cc4636', 26, filo=col('f3a850'), dir=(.35, 2.6), celdas_=4, trazos=1.4, rug=.7, sesgo=.07))  # faja
# hoja de la katana: u = del lomo al filo, v = de la guarda (abajo) a la punta (arriba)
c = np.ones((N, N, 3), np.float32) * col('3a3f52')
raya = fbm(6, 900, (.3, .9), 3)
c = mezcla(c, col('20212e'), paso(.42, .40, U)); c = mezcla(c, col('6d7690'), paso(.05, .09, raya) * paso(.40, .44, U))
temple = U - .74 - .035 * np.sin(Y / N * 60) - .03 * fbm(8, 905, (.2, 1), 2)
c = mezcla(c, col('eef3ff'), paso(-.01, .01, temple)); c = mezcla(c, col('ffd9a0'), paso(.95, .97, U))
t = [c, np.full((N, N), .24), np.full((N, N), .55), raya * .3]
romb = paso(1.0, .90, np.abs((V * 14) % 1 - .5) * 2.3 + np.abs(U - .21) / .13) * paso(.60, .62, V)
pon(28, capa(t, romb, col('e0a03a'), .3, .7, 1))
# mango: trenza oscura con rombos dorados
a, b = (U * 4 + V * 8) % 1, (U * 4 - V * 8) % 1
rom = paso(.10, .16, np.minimum(np.minimum(a, 1 - a), np.minimum(b, 1 - b)) - .12)
t = pano('18121d', '33273a', '56424f', 29, celdas_=9, dir=(1, 1)); t[3] -= rom * 3
pon(29, capa(t, rom, col('d89636'), .35, .6, 0))
for i in (27, 30, 31):
    celdas[i] = celdas[1]

# --- lienzos grandes
lienzo(1024)
pon(100, orla(pano('14121d', '272232', '463c4b', 40, trazos=1.2), 40, .05, .15))      # faldon
pon(101, orla(pano('15121d', '292334', '4c4150', 41, trazos=1.4), 41, .09, .22))      # manto del hombro
pon(102, orla(pano('14111c', '282232', '493e4d', 42, trazos=1.3), 42, .05, .16))      # capa de la espalda
# sombrero visto desde arriba: paneles de paja entre varillas
dx, dy = X - N / 2, Y - N / 2
R, A = np.hypot(dx, dy) / (N * .49), np.arctan2(dy, dx) / (2 * math.pi) + .5
an, se = 7, 24
ra = R * an; anillo = np.floor(ra); sector = np.floor(A * se)
azar = np.random.default_rng(5).random((an + 3, se + 1))
tono = azar[np.clip(anillo, 0, an + 2).astype(int), sector.astype(int)]
hebra = np.sin(ra * 2 * math.pi * 3.0) * .5 + .5                                      # tiras concentricas
cruz = np.sin(A * se * 2 * math.pi * 4) * np.sign(np.sin(ra * math.pi * 3.0))
f = fbm(40, 950, octavas=3); g = fbm(7, 951, octavas=4)
c = mezcla(np.ones((N, N, 3), np.float32) * col('9c5530'), col('b9743d'), paso(.35, .8, tono))
c = mezcla(c, col('733a26'), paso(.32, .08, tono) * .8)
c = mezcla(c, col('5c3022'), paso(-.12, -.17, g + f * .3) * .6)
c = mezcla(c, col('dc944c'), paso(.16, .20, g + f * .3) * .65)
c = c * (.70 + .22 * hebra + .10 * cruz + f * .22)[..., None]
da = np.abs((A * se) % 1 - .5); dr = np.abs(ra % 1 - .5)
c = mezcla(c, col('3b1f18'), une(paso(.40, .47, da), paso(.40, .47, dr)) * .75)       # sombra junto a la varilla
c = mezcla(c, col('ffc574'), paso(.955, .975, R) * .8)
pon(103, [c, np.full((N, N), .72), np.zeros((N, N)), hebra * 1.6 + cruz * .9 + f * 1.5])


# cara vista de frente: 20 cm de ancho por 22 de alto, x a la derecha del dibujo
def cm(x, z):
    return (X / N * 20 - 10 - x), (178 - Y / N * 22 - z)


f = fbm(5, 960, octavas=3)
c = np.ones((N, N, 3), np.float32) * col('cf8d63')
_, zz = cm(0, 0); xx, _ = cm(0, 0)
sombra = zz - (169.6 - .10 * np.abs(xx) + .5 * np.sin(xx * 2.1) + .35 * np.sin(xx * 5.3))
c = mezcla(c, col('7c4636'), paso(-.05, .05, sombra) * .95)                           # sombra dura del sombrero y el flequillo
c = mezcla(c, col('8a4e3b'), paso(1.15, 1.0, np.abs(xx) * 1.0 + np.maximum(0, zz - 167.5) * .5) * paso(170, 166, zz) * .55)
c = mezcla(c, col('f0b07c'), paso(.42, .30, np.abs(xx + .15)) * paso(163, 164, zz) * paso(167.6, 167, zz))
c = mezcla(c, col('95553f'), paso(6.6, 7.6, np.abs(xx)) * .8)
brillo = np.zeros((N, N, 3), np.float32)
for s in (1, -1):
    x, z = cm(4.0 * s, 166.7); x = x * s                                              # x crece hacia afuera
    z = z - x * .20
    alto_ = 1.30 * np.sqrt(np.clip(1 - (np.abs(x) / 3.0) ** 2.4, 0, 1)); bajo = -.95 * np.sqrt(np.clip(1 - (np.abs(x + .1) / 2.9) ** 2.2, 0, 1))
    tapa = np.minimum(alto_, .62 + .10 * x)                                            # parpado recto: mirada dura
    ojo = paso(-.03, .03, tapa - z) * paso(-.03, .03, z - bajo) * (np.abs(x) < 3)
    # cuenca y contorno
    c = mezcla(c, col('5a3029'), np.exp(-((z - .9) / 1.1) ** 2 - (x / 3.4) ** 2) * .75)
    borde = paso(.42, .30, np.abs(z - tapa) - .10 * (x + 3) / 3) * (x > -2.9) * (x < 3.7) * paso(.9, .6, np.abs(z - tapa))
    c = mezcla(c, col('efe3cf'), ojo)
    c = mezcla(c, col('9a8578'), ojo * paso(.55, .35, tapa - z))
    rr = np.hypot(x + .15, (z + .05) * 1.0)
    iris = ojo * paso(1.24, 1.18, rr)
    c = mezcla(c, col('5a2c08'), iris)
    ama = ojo * paso(1.08, 1.02, rr)
    tint = mezcla(np.ones((N, N, 3), np.float32) * col('f0a81c'), col('ffe667'), paso(.1, -.5, z))
    c = mezcla(c, tint, ama)
    pup = ojo * paso(1., .9, np.hypot((x + .15) / .34, z / .62))
    c = mezcla(c, col('140a08'), pup)
    br = ojo * paso(.24, .18, np.hypot(x + .55, z - .22)); c = mezcla(c, np.ones(3, np.float32), br)
    brillo = mezcla(brillo, tint, ama * (1 - pup))
    c = mezcla(c, col('100b12'), borde)
    c = mezcla(c, col('2a1718'), paso(.14, .08, np.abs(z - bajo)) * (np.abs(x) < 2.8) * .85)
    # ceja afilada que baja hacia la nariz
    zc = z - (1.75 + .16 * x)
    gr = .62 * np.clip((x + 3.5) / 1.6, 0, 1) * np.clip((4.6 - x) / 5.5, 0, 1) ** .7
    c = mezcla(c, col('14101c'), paso(-.04, .04, gr - np.abs(zc + fbm(30, 970, (1, 1), 2) * .25)) * (x > -3.4) * (x < 4.6))
    # ceno
    c = mezcla(c, col('5e2f28'), paso(.10, .05, np.abs(cm(.75 * s, 0)[0] * s - (zz - 168.4) * .15)) * (zz > 167.2) * (zz < 169.2))
c = c * (1 + f * .10)[..., None]
pon(104, [c, np.full((N, N), .55), np.zeros((N, N)), f * .3])
LUZ_CARA = brillo
t = orla(pano('520f1c', '9a232b', 'd0463a', 45, filo=col('f3a850'), dir=(2.2, .3), trazos=1.4, rug=.68, sesgo=.08), 45, .015, .05)
pon(105, t)                                                                          # puntas de la faja
for i in (106, 107):
    celdas[i] = celdas[102]


def png(ruta, img):
    img = np.asarray(img, np.uint8)
    al, an, _ = img.shape
    crudo = b''.join(b'\0' + f.tobytes() for f in img)
    def t(n, d):
        return struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    ruta.write_bytes(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>IIBBBBB', an, al, 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(crudo, 6)) + t(b'IEND', b''))


T = 512
color, orm, normal, brillo = (np.zeros((T * FIL, T * COL, 3), np.float32) for _ in range(4))
for i, (c, r, m, h) in celdas.items():
    if i < 100:
        z = slice(i // COL * T, (i // COL + 1) * T), slice(i % COL * T, (i % COL + 1) * T)
    else:
        k = i - 100
        z = slice(T * (4 + k // 4 * 2), T * (6 + k // 4 * 2)), slice(k % 4 * 2 * T, (k % 4 * 2 + 2) * T)
        if i == 104:
            brillo[z] = LUZ_CARA
    color[z] = c
    orm[z] = np.dstack([np.ones_like(r), r, m])
    gy, gx = np.gradient(h)
    n = np.dstack([-gx * 1.9, gy * 1.9, np.ones_like(gx)])
    normal[z] = n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5
for nombre, a in (('Color', color), ('ORM', orm), ('Normal', normal), ('Luz', brillo[::2, ::2])):
    png(D / ('T_Ronin_%s.png' % nombre), np.rint(a * 255).clip(0, 255))
print('ATLAS_OK', color.shape)
