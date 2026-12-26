"""Texturas repetibles del restaurante (python + numpy + Pillow). Uso: python texturas.py"""
import numpy as np
from PIL import Image
from pathlib import Path
N = 1024
SAL = Path(__file__).resolve().parent / 'Texturas'
az = np.random.default_rng(41)
fy, fx = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N, indexing='ij')


def ruido(exp=2.0, minimo=1, maximo=400, ax=1.0, ay=1.0):
    """Ruido fractal que repite sin costura, normalizado por rango a 0..1."""
    f = np.hypot(fx * ax, fy * ay); f[0, 0] = 1
    a = np.where((f >= minimo) & (f <= maximo), f ** (-exp / 2 - .5), 0)
    r = np.fft.ifft2(a * np.exp(2j * np.pi * az.random((N, N)))).real
    return rango(r)


def rango(r):
    o = np.empty(r.size); o[np.argsort(r, axis=None)] = np.linspace(0, 1, r.size)
    return o.reshape(r.shape)


def suave(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def borroso(r, s):
    return np.fft.ifft2(np.fft.fft2(r) * np.exp(-2 * (np.pi * s / N) ** 2 * (fx ** 2 + fy ** 2))).real


def normal(h, fuerza):
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * fuerza; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * fuerza
    n = np.dstack([-dx, -dy, np.ones_like(h)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
    return n * .5 + .5     # verde hacia abajo de la imagen: convención DirectX


def mezcla(paleta, t):
    p = np.array(paleta, float); x = np.clip(t, 0, 1) * (len(p) - 1); i = np.minimum(x.astype(int), len(p) - 2); f = (x - i)[..., None]
    return p[i] * (1 - f) + p[i + 1] * f


def guardar(n, a):
    Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(SAL / ('T_L_' + n + '.png'))


yy, xx = np.mgrid[0:N, 0:N] / N
# Campo de óxido: manchas grandes con borde picado. R es uniforme, así Oxido=0.3 cubre un 30 %.
campo = rango(ruido(2.6, 2, 60) * .72 + ruido(1.2, 12, 400) * .28)
tono = ruido(2.0, 1, 200)
ray = np.zeros((N, N))
for _ in range(240):       # rayones finos
    x, y0, a, l = az.random() * N, az.random() * N, az.normal(0, .5) + (np.pi / 2 if az.random() < .3 else 0), int(az.integers(30, 190)); v = az.random() * .8 + .2
    k = np.arange(l * 2) / 2
    ray[(y0 + k * np.sin(a)).astype(int) % N, (x + k * np.cos(a)).astype(int) % N] = v * np.sin(np.pi * np.arange(l * 2) / (l * 2)) ** .4
ray = np.clip(borroso(ray, .7) * 2.2, 0, 1)
chorro = rango(ruido(1.5, 3, 300, ax=.22, ay=5.0) * .8 + ruido(1.5, 4, 80) * .2)      # chorreado vertical
guardar('Campo', np.dstack([campo, tono, ray, chorro]))
fino, medio = ruido(.6, 40, 480), ruido(1.6, 8, 200)
oc = mezcla([(.16, .06, .035), (.33, .13, .055), (.52, .23, .085), (.66, .34, .13), (.75, .45, .2)], medio * .62 + fino * .38)
guardar('OxidoC', oc * (0.86 + .2 * tono[..., None]))
guardar('OxidoN', normal(borroso(medio * .6 + fino * .5, 1.0), 5.5))
# Pintura: brochazos leves y golpes.
golpe = np.zeros((N, N))
for _ in range(60):
    cx, cy, r = az.random(), az.random(), az.uniform(.006, .03)
    d = np.hypot((xx - cx + .5) % 1 - .5, (yy - cy + .5) % 1 - .5) / r; golpe -= np.where(d < 1, (1 - d ** 2) ** 2, 0) * r * 16
guardar('PinturaN', normal(borroso(ruido(1.6, 3, 120), 2) * 1.1 + golpe + borroso(fino, 1) * .06, 5))
# Chapa de rombos.
g = 16; h = np.zeros((N, N))
u, v = xx * g, yy * g; ui, vi = np.floor(u), np.floor(v); a, b = u - ui - .5, v - vi - .5
par = (ui + vi) % 2 == 0; p, q = np.where(par, a + b, a - b) / 1.414, np.where(par, a - b, a + b) / 1.414
h = suave(1.0, .55, np.sqrt((p / .5) ** 2 + (q / .15) ** 2)); guardar('DiamanteN', normal(borroso(h, 1.2) * 1.5, 4)); 
# Cubierta: losas metálicas grandes con juntas y tornillos.
def losas(n, junta):
    j = np.zeros((N, N)); d = np.minimum(np.abs(((yy * n) % 1) - .5) * -1 + .5, 9) / n; fila = np.floor(yy * n)
    ux = (xx * n / 2 + (fila % 2) * .5) % 1; dx = (.5 - np.abs(ux - .5)) / (n / 2); return np.minimum(d, dx), fila * 7 + np.floor((xx * n / 2 + (fila % 2) * .5) % (n / 2))
d, ident = losas(4, 0); junta = suave(.0055, .002, d)
val = np.array([az.random() for _ in range(64)])[(ident % 64).astype(int)]
tor = np.zeros((N, N))
for fila in range(4):
    for c in range(4):
        for sx, sy in ((.018, .02), (-.018, .02), (.018, .23), (-.018, .23)):
            cx = (c * .5 - (fila % 2) * .25 + sx) % 1; cy = fila * .25 + sy; tor = np.maximum(tor, suave(.006, .0045, np.hypot((xx - cx + .5) % 1 - .5, (yy - cy + .5) % 1 - .5)))
guardar('CubiertaN', normal(borroso(-junta * 1.6 + tor * .9 + fino * .05, .8), 4))
base = .72 + .16 * val + .2 * (tono - .5) + .12 * (fino - .5); base = base * (1 - .62 * junta) + .1 * tor
mancha = suave(.80, .93, ruido(3, 2, 40)); base *= 1 - .38 * mancha
guardar('CubiertaC', np.dstack([base * 1.0, base * .985, base * .96]))
# Madera: ocho tablas.
t = np.floor(yy * 8); des = np.array([az.random() for _ in range(8)])[t.astype(int)]; veta = ruido(1.6, 2, 420, ax=9, ay=.6)
veta = np.take_along_axis(veta, ((xx * N + des[..., ] * N).astype(int) % N), 1)
dt = np.minimum((yy * 8) % 1, 1 - (yy * 8) % 1) / 8; ex = np.abs(((xx + des) % 1) - .5); junta = np.maximum(suave(.006, .002, dt), suave(.499, .4965, .5 - ex) * 0 + suave(.004, .0015, .5 - ex))
m = mezcla([(.42, .25, .14), (.62, .4, .23), (.8, .57, .36), (.9, .7, .48)], veta * .8 + .2 * des) * (.78 + .3 * des[..., None]); m *= (1 - .78 * junta)[..., None]
guardar('MaderaC', m); guardar('MaderaN', normal(borroso(-junta * 1.3 + veta * .22, .9), 4))
