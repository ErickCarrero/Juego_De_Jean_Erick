"""Atlas del Ronin: 32 celdas de 512 px en 4096 x 2048 (color, ORM y normal OpenGL).

Solo usa NumPy. Se puede correr con el Python que trae Blender:
    blender -b --factory-startup --python-exit-code 1 -P Arte/Ronin/atlas.py
ORM: R queda blanco (la oclusion va en los colores de vertice), G rugosidad, B metal.
"""
import math, struct, zlib
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parent
N, COL, FIL = 512, 8, 4
rng = np.random.default_rng(17)
Y, X = np.mgrid[:N, :N].astype(np.float32)
U, V = X / N, Y / N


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


h, v = tela(); oscuro = 1 - .22 * paso(.45, 1, V)
celda(0, '2b3049', .84, 0, v * oscuro, h * .045)                                   # hakama e indigo profundo
h, v = tela(.045, .20, 3); celda(1, '3d4766', .80, 0, v, h * .045)                 # kosode azul acero
celda(2, '3a3743', .7, 0, 1 + fbm(8, 5) * .2)
cuero = fbm(26, 71, octavas=3)
celda(3, '3b2a26', .56, 0, 1 + cuero * .45, cuero * .35)                          # cuero
h, v = tela(.07, .22, 11)
ribete = une(trazo(X - 22, 2.4), trazo(X - 490, 2.4))
celda(4, 'a3202c', .66, 0, v * (.9 + .16 * np.sin((U + V) * 2 * math.pi)), h * .045)       # seda carmesi
raya = fbm(5, 21, (.4, 9), 3)
celda(5, 'c9924c', .34, .92, 1 + raya * .28, raya * .10)                          # laton
lam = (V * 6) % 1
laca = 1 - .55 * paso(.86, 1, lam) + .30 * np.exp(-((lam - .16) / .09) ** 2)
cordon = np.zeros((N, N))
for f in range(6):
    for q in range(0, 9):
        cordon = une(cordon, hoja(q * 64 - 14, f * 85.3 + 74, 40, 5.5, math.radians(-58)), hoja(q * 64 + 28, f * 85.3 + 74, 40, 5.5, math.radians(-122)))
celda(6, '262a38', .30, .35, laca * (1 + fbm(7, 33) * .25), laca * .6, [(cordon, (.62, .10, .13), .7, 0, .5)])   # laca con cordones
celda(7, '23212c', .72, 0, 1 + cuero * .3, cuero * .25)                           # guante y mascara
celda(8, 'b98262', .58, 0, 1 + fbm(5, 60) * .12)                                  # piel
paja = np.sin(X * math.pi / 8) * .5 + .5
fibra = fbm(30, 81, (3, .12), 3)
nudo = trazo((Y % 128) - 64, 3.0)
celda(9, 'c7954f', .74, 0, .78 + paja * .28 + fibra * .5 + fbm(3, 7) * .35 - nudo * .28, paja * .55 + fibra * .4 - nudo * .5)  # paja trenzada
celda(10, '6b4327', .62, 0, 1 + fibra * .6, fibra * .4)                           # bambu oscuro
celda(11, 'edd09a', .26, .85, 1 + raya * .15)                                     # oro claro
h, v = tela(.045, .20, 6)
celda(12, '394262', .80, 0, v * (1.05 - .30 * paso(.35, 1, V)), h * .045, [(greca(V), ORO, .36, .75, .55)])        # haori bordado
h, v = tela(.07, .2, 15)
fleco = une(trazo(Y - 470, 3), trazo(Y - 484, 6), ribete, flor(256, 372, 74, .72), flor(256, 214, 30, .72))
celda(13, '9c1d2a', .64, 0, v * (1.05 - .25 * paso(.2, 1, V)), h * .045, [(fleco, CREMA, .7, 0, .35)])               # cola del obi
celda(14, 'e8dcc4', .62, 0, 1 + fbm(12, 8) * .08)                                 # hueso
h, v = tela(.05, .15, 19); celda(15, '6d5a72', .66, 0, v, h * .045)                 # vivo malva
h, v = tela(.08, .24, 23)
borde = une(trazo(X - 20, 3), trazo(X - 492, 3), trazo(Y - 486, 7), trazo(Y - 466, 2.2))
ondas = np.zeros((N, N))
for k in range(4):
    ondas = une(ondas, flor(128 + 256 * (k % 2), 60 + 116 * k, 34, .55))
celda(16, '9a1f2c', .72, 0, v * (1.0 - .28 * paso(.55, 1, V)), h * .05, [(borde, ORO, .38, .7, .4), (ondas * .75, (.66, .20, .16), .7, 0, .15)])  # bufanda
pelo = fbm(40, 101, (3, .06), 3)
celda(17, '1c1a24', .42, 0, 1 + pelo * 1.3, pelo * .7)                            # pelo
h, v = tela(.05, .1, 27); celda(18, 'd9cbb0', .8, 0, v, h * .045)                   # cuello crema
celda(19, 'd8452a', .5, 0, np.ones((N, N)))                                       # acento
for i in range(20, 32):
    celdas[i] = celdas[1]


def png(ruta, img):
    img = np.asarray(img, np.uint8)
    al, an, _ = img.shape
    crudo = b''.join(b'\0' + f.tobytes() for f in img)
    def t(n, d):
        return struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    ruta.write_bytes(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>IIBBBBB', an, al, 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(crudo, 6)) + t(b'IEND', b''))


color, orm, normal = (np.zeros((N * FIL, N * COL, 3), np.float32) for _ in range(3))
for i, (c, r, m, h) in celdas.items():
    z = slice(i // COL * N, (i // COL + 1) * N), slice(i % COL * N, (i % COL + 1) * N)
    color[z] = c
    orm[z] = np.dstack([np.ones_like(r), r, m])
    gy, gx = np.gradient(h)
    n = np.dstack([-gx * 1.9, gy * 1.9, np.ones_like(gx)])
    normal[z] = n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5
for nombre, a in (('Color', color), ('ORM', orm), ('Normal', normal)):
    png(D / ('T_Ronin_%s.png' % nombre), np.rint(a * 255).clip(0, 255))
print('ATLAS_OK', color.shape)
