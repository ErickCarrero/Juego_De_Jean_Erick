"""Atlas T_Puerto_* (8x8 celdas) para clientes, comida y utensilios. Dos juegos de color: A y B."""
import sys, math
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D))
from taller import png, COL, FIL
N = 256
Y, X = np.mgrid[0:N, 0:N].astype(np.float32)
U, V = X / N, Y / N


def ruido(f, s, est=(1, 1)):
    r = np.random.default_rng(s); fx, fy = max(1, round(f * est[0])), max(1, round(f * est[1]))
    g = r.random((fy, fx)); x, y = U * fx, V * fy
    i, j = x.astype(int), y.astype(int); a, b = x - i, y - j
    a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
    q = lambda jj, ii: g[jj % fy, ii % fx]
    return (q(j, i) * (1 - a) + q(j, i + 1) * a) * (1 - b) + (q(j + 1, i) * (1 - a) + q(j + 1, i + 1) * a) * b


def fbm(f, s, est=(1, 1), o=4):
    return sum((ruido(f * 2 ** k, s + k, est) - .5) / 2 ** k for k in range(o))


def celulas(n, s):
    r = np.random.default_rng(s); p = r.random((n, 2)) * N
    d = np.stack([np.hypot(np.abs((X - a + N / 2) % N - N / 2), np.abs((Y - b + N / 2) % N - N / 2)) for a, b in p], 0)
    d.sort(0); return d[0], d[1] - d[0]


def paso(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


# tipo -> (valor, altura, rugosidad extra)
def piel(s):
    c, b = celulas(46, s); m = 1 + fbm(5, s) * .30 + (1 - paso(0, 9, c)) * .16
    return m, (1 - paso(0, 10, c)) * .5 + fbm(20, s) * .25, 0
def lisa(s): return 1 + fbm(4, s) * .20, fbm(10, s) * .15, 0
def tela(s):
    t = np.sin(X * math.pi / 2) * np.sin(Y * math.pi / 2); return 1 + t * .05 + fbm(6, s) * .24, t * .12 + fbm(16, s) * .2, 0
def lona(s):
    t = np.sin((X + Y) * math.pi / 3); return 1 + t * .07 + fbm(5, s) * .3, t * .2 + fbm(12, s) * .3, 0
def roca(s):
    c, b = celulas(15, s); g = 1 - paso(0, 5, b); return 1 + fbm(9, s) * .4 - g * .42, -g * 1.2 + fbm(22, s) * .7, 0
def metal(s):
    r = fbm(6, s, (.5, 9), 3); a = paso(.18, .34, fbm(6, s + 9)); return 1 + r * .22 + a * .15, r * .12, a * .18
def cuero(s): return 1 + fbm(24, s, o=3) * .38, fbm(28, s, o=3) * .5, 0
def musgo(s):
    c, b = celulas(120, s); return .8 + (1 - paso(0, 13, c)) * .5, (1 - paso(0, 12, c)) * 1.2, 0
def plano(s): return np.ones((N, N)), np.zeros((N, N)), 0
def madera(s):
    f = fbm(5, s, (.4, 11), 4); return 1 + f * .5, f * .4, 0
def fruta(s):
    c, b = celulas(26, s); return 1 + fbm(6, s) * .3 + (1 - paso(3, 6, c)) * .55, (1 - paso(2, 7, c)) * .5, 0
def espuma(s):
    c, b = celulas(90, s); return .92 + paso(0, 4, b) * .1, paso(0, 6, b) * .7, 0


# id: (nombre, tipo, color A, color B, rugosidad, metal, luz)
LISTA = [
    # Lumbrea, medusa farol
    ('velo', piel, '8fd8e6', 'e9a0c8', .32, 0, .30), ('velo_borde', lisa, 'f4c9ff', 'ffe3a1', .3, 0, .55), ('cuello_medusa', lisa, '5fa9c6', 'b96a9e', .4, 0, .05),
    ('gabardina', lona, 'e8b23c', '3f8f7c', .62, 0, 0), ('forro', tela, '7a3b52', 'd9c49a', .8, 0, 0), ('bota_goma', lisa, '2f5d6e', '8c3a35', .3, 0, 0),
    ('punto_luz', plano, 'fff3c4', 'fff3c4', .3, 0, 1.0), ('ojo_negro', plano, '0d1022', '0d1022', .08, 0, 0),
    # Bruk, bruto de basalto
    ('basalto', roca, '6d7f92', '9a7d6c', .82, 0, 0), ('basalto_claro', roca, '94a6b3', 'c4a78d', .8, 0, 0), ('musgo', musgo, '6fae3f', 'd99a3a', .9, 0, 0),
    ('colmillo', lisa, 'efe2c2', 'efe2c2', .4, 0, 0), ('peto', lona, '8a4f33', '3d5a86', .72, 0, 0), ('correa', cuero, '3a2a28', '2a2c3a', .55, 0, 0),
    ('casco', metal, 'f0a52c', 'd5483a', .38, .2, 0), ('lampara', plano, 'fff0b0', 'c8fff0', .3, 0, 1.0),
    # Vexi, cuatro brazos
    ('piel_vexi', piel, '9b6fd0', '4fb09a', .42, 0, 0), ('piel_vexi_claro', lisa, 'd9a6e8', 'a9ebc9', .42, 0, .04), ('tunica', tela, '2c2450', '6a2338', .7, 0, 0),
    ('tunica_panel', tela, '4a3a86', 'a33f4c', .66, 0, 0), ('dorado', metal, 'd9a441', 'cfd6de', .3, .85, 0), ('faja', tela, 'd6455a', 'e6c04a', .68, 0, 0),
    ('iris', plano, 'ffc83a', 'ff8a4a', .15, 0, .35), ('blanco_ojo', plano, 'f6f3ea', 'f6f3ea', .2, 0, 0),
    # Glorp, pez piloto
    ('cobre', metal, 'c9764a', '5f8c88', .36, .7, 0), ('traje', lona, '37506b', '7b4f86', .7, 0, 0), ('fuelle', cuero, '22303f', '35243f', .6, 0, 0),
    ('pez', lisa, 'ff8f4d', '6fd0ff', .3, 0, .10), ('branquia', lisa, 'ff4f7a', 'ffd84f', .35, 0, .18), ('panza', lisa, 'ffe0b8', 'e6f7ff', .35, 0, .05),
    ('esfera_reloj', plano, 'f4ecd2', 'f4ecd2', .4, 0, .15), ('aguja', plano, 'c8322c', 'c8322c', .4, 0, 0),
    # Boca y detalles
    ('boca', lisa, '4a1230', '4a1230', .5, 0, 0), ('lengua', lisa, 'e06a7f', 'e06a7f', .4, 0, 0), ('parpado', lisa, '6fb6cf', 'c980ad', .4, 0, 0), ('grafito', metal, '2f3846', '2f3846', .5, .4, 0),
    ('agua', plano, '5fd0e0', '5fd0e0', .1, 0, .2), ('pupila', plano, '120e1c', '120e1c', .08, 0, 0), ('mejilla', lisa, 'ff9fb0', 'ff9fb0', .5, 0, .05), ('papel', tela, 'eadfc4', 'eadfc4', .8, 0, 0),
    # Utensilios
    ('acero', metal, 'c3ccd2', 'c3ccd2', .24, .9, 0), ('hierro', metal, '2b2f38', '2b2f38', .5, .6, 0), ('tabla', madera, 'c08a52', 'c08a52', .62, 0, 0), ('mango', madera, '5b3524', '5b3524', .55, 0, 0),
    ('loza', lisa, 'f1ece0', 'f1ece0', .22, 0, 0), ('loza_borde', plano, '2f7f8e', '2f7f8e', .25, 0, 0), ('cobre_olla', metal, 'd07a45', 'd07a45', .28, .85, 0), ('pano', tela, 'd6574a', 'd6574a', .85, 0, 0),
    # Comida
    ('hongo', fruta, '3fc7e0', '3fc7e0', .4, 0, .35), ('tallo', lisa, 'e9e3cf', 'e9e3cf', .6, 0, .05), ('crema', espuma, 'f2e6c4', 'f2e6c4', .45, 0, 0), ('hierba', musgo, '5fae4a', '5fae4a', .7, 0, 0),
    ('yema', lisa, 'ffb52e', 'ffb52e', .22, 0, .08), ('tortilla', fruta, 'f3c75a', 'f3c75a', .5, 0, 0), ('tostado', cuero, 'b8652a', 'b8652a', .5, 0, 0), ('carne', cuero, '8a3a24', '8a3a24', .38, 0, 0),
    ('brasa', roca, '3a2422', '3a2422', .7, 0, 0), ('brasa_viva', roca, 'ff7a1f', 'ff7a1f', .5, 0, .9), ('jugo_azul', lisa, '38b9f0', '38b9f0', .12, 0, .35), ('jugo_solar', lisa, 'ffc23a', 'ffc23a', .15, 0, .28),
    ('jugo_brasa', lisa, 'ff6a3a', 'ff6a3a', .15, 0, .35), ('espuma', espuma, 'fff7e6', 'fff7e6', .5, 0, 0), ('salsa', lisa, 'c23a2a', 'c23a2a', .2, 0, 0), ('citrico', fruta, 'ff9a3a', 'ff9a3a', .4, 0, .05),
]
ID = {t[0]: i for i, t in enumerate(LISTA)}
assert len(LISTA) <= 64, len(LISTA)


def hexa(c): return np.array([int(c[i:i + 2], 16) for i in (0, 2, 4)], np.float32) / 255


def generar(LISTA=LISTA, D=D, juego='T_Puerto'):
    T = (N * FIL, N * COL, 3)
    A, B, orm, nor, luz = (np.zeros(T, np.float32) for _ in range(5))
    for i, (_, tipo, ca, cb, rug, met, lu) in enumerate(LISTA):
        z = slice(i // COL * N, (i // COL + 1) * N), slice(i % COL * N, (i % COL + 1) * N)
        v, h, re = tipo(100 + 7 * i)
        v = np.clip(v, .2, 1.8)[..., None]
        for img, c in ((A, ca), (B, cb)):
            c = hexa(c); img[z] = np.where(v < 1, c * v, c + (1 - c) * (v - 1) * .8)
        orm[z] = np.dstack([np.ones((N, N)), np.clip(rug + re + (h - h.mean()) * .06, .04, 1) * np.ones((N, N)), np.full((N, N), met)])
        gy, gx = np.gradient(h * 1.0); n = np.dstack([-gx * 2.2, gy * 2.2, np.ones_like(gx)]); nor[z] = n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5
        luz[z] = A[z] * lu
    for k, a in (('ColorA', A), ('ColorB', B), ('ORM', orm), ('Normal', nor), ('Luz', luz)):
        png(D / ('%s_%s.png' % (juego, k)), np.rint(a * 255).clip(0, 255))
    print('ATLAS_OK', len(LISTA))


if __name__ == '__main__': generar()
