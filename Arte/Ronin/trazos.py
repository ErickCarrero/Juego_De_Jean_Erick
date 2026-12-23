"""Trazado comun de Filo: donde vive cada prenda en el atlas y por donde pasan sus pliegues.

`ronin.py` levanta la tela con estos pliegues y `atlas.py` pinta sombra, luz y oro sobre las mismas lineas,
como en una ilustracion. Si cambias una semilla, regenera las dos cosas.
"""
import numpy as np

LADO = 4096
# x, y, ancho y alto en pixeles, con y hacia abajo
SITIO = {
    'capa': (0, 0, 2048, 1024), 'falda': (2048, 0, 2048, 1024),
    'espalda': (0, 1024, 1024, 1024), 'paja': (1024, 1024, 1024, 1024), 'cara': (2048, 1024, 2048, 1024),
    'cuello': (0, 2048, 1024, 512), 'faja': (1024, 2048, 1024, 512), 'falda2': (2048, 2048, 1024, 1024),
    'manga1': (3072, 2048, 1024, 512), 'manga2': (3072, 2560, 1024, 512), 'obi': (0, 2560, 1024, 512), 'hakama': (1024, 2560, 1024, 512),
    'pelo': (0, 3072, 1024, 1024)}
for _i, _n in enumerate(('kosode', 'venda', 'guante', 'cuero', 'oro', 'piel', 'bambu', 'mascara', 'emblema', 'hoja', 'mango', 'negra')):
    SITIO[_n] = (1024 + 512 * (_i % 6), 3072 + 512 * (_i // 6), 512, 512)
CARA_X, CARA_Z = (-10., 10.), (162.5, 172.5)      # centimetros que cubre el lienzo de la cara


def uv(nombre, u, v):
    """u a lo ancho, v de arriba abajo de la prenda, las dos de 0 a 1."""
    x, y, a, h = SITIO[nombre]
    m = 3
    return ((x + m + np.clip(u, 0, 1) * (a - 2 * m)) / LADO, 1 - (y + m + np.clip(v, 0, 1) * (h - 2 * m)) / LADO)


class Tela:
    """Pliegues angulosos: planos rectos que nacen a distinta altura y se abren hacia el bajo roto."""
    COL = 5

    def __init__(s, k, semilla, rasgo=0., var=.5, arranque=.45, deriva=.7, cerrada=False):
        r = np.random.default_rng(semilla)
        s.k, s.rasgo, s.cerrada, s.semilla = k, rasgo, cerrada, semilla
        w = 1 + var * (r.random(k) * 2 - 1)
        s.b = np.concatenate([[0], np.cumsum(w) / w.sum()])
        s.q = .28 + .44 * r.random(k)
        s.t0 = arranque * r.random(k) ** 1.4
        s.am = .55 + .75 * r.random(k)
        s.d = (r.random(k + 1) * 2 - 1) * deriva * .5 * np.diff(s.b).min()
        s.d[0] = s.d[-1] = 0
        n = k * s.COL
        s.h = r.random(n + 1) ** 1.2 * np.where(np.arange(n + 1) % 2, 1., .35)
        s.h[np.arange(n + 1) % s.COL == 2] *= .25
        if cerrada:
            s.h[-1] = s.h[0]
        s.nodos = np.array([float(s.u(j, 1.)) for j in range(n + 1)])

    def lim(s, i, t):
        return s.b[i] + s.d[i] * np.asarray(t) ** 1.5

    def u(s, j, t):
        """Columna j de la malla a la altura t."""
        i, f = divmod(j, s.COL)
        if i == s.k:
            return s.lim(s.k, t)
        q = s.q[i]
        f = (0, q * .5, q, q + (1 - q) / 3, q + 2 * (1 - q) / 3)[f]
        a = s.lim(i, t)
        return a + (s.lim(i + 1, t) - a) * f

    def borde(s, u):
        """Donde termina la tela: 1 es el largo completo."""
        return 1 - s.rasgo * np.interp(u, s.nodos, s.h)

    def __call__(s, u, t):
        """altura 0..1 (1 en la arista), lado -1..1, fuerza 0..1, numero de pliegue."""
        u, t = np.broadcast_arrays(np.asarray(u, float), np.asarray(t, float))
        h, l, f, n = (np.zeros(u.shape) for _ in range(4))
        for i in range(s.k):
            a, b = s.lim(i, t), s.lim(i + 1, t)
            m = (u >= a) & ((u < b) | (i == s.k - 1))
            x = np.clip((u - a) / (b - a), 0, 1)
            q = s.q[i]
            hh = np.where(x < q, x / q, (1 - x) / (1 - q))
            z = np.clip((t - s.t0[i]) / .38, 0, 1)
            h, l = np.where(m, hh, h), np.where(m, np.where(x < q, -1., 1.), l)
            f, n = np.where(m, z * z * (3 - 2 * z) * s.am[i], f), np.where(m, i, n)
        return h, l, f, n


def _capas(f, q):
    k = np.floor(f)
    x = f - k
    return np.where(x < q, x / q, (1 - x) / (1 - q)), x, k


def vueltas(u, v, n, giro=1, q=.78):
    """Vendaje en espiral: capas que montan una sobre otra. Devuelve altura 0..1, fase y numero de vuelta."""
    return _capas(v * n + u * giro + .16 * np.sin(2 * np.pi * u + 1) + .10 * np.sin(4 * np.pi * u), q)


def canto(v):
    """Por donde baja el borde del embozo que queda encima."""
    return .085 - .24 * v + .012 * np.sin(11 * v)


def cruce(u, v, n=2.3, q=.72, cae=.62, sesgo=.75, ancho=105.):
    """Embozo cruzado: dos caidas en diagonal que se montan en el pecho y se juntan en la nuca.

    Devuelve altura 0..1, fase, y distancia en cm al canto que cruza (positiva en la capa de encima)."""
    w = (np.asarray(u, float) + .5) % 1 - .5
    a = 2 * np.pi * w
    e = (w - canto(v)) * ancho
    e = np.where(w < -.36, 99., e)                                     # por la espalda no hay canto
    lado = np.where(e > 0, 1., -1.)
    f = v * n - cae * np.cos(a) + sesgo * lado * np.sin(a) + .10 * np.sin(3 * a + 1.3 * lado) + .06 * np.sin(5 * a + 4 * v)
    h, x, _ = _capas(f + 4, q)
    z = np.clip(e / 4.5, 0, 1)
    h = np.where(e > 0, 1 - (1 - h) * z, h * np.clip(-e / 6, 0, 1))
    return h, x, e


TELAS = {
    'capa': Tela(13, 5, .15, var=.75, arranque=.42, deriva=1.3), 'espalda': Tela(7, 8, .22, var=.7, arranque=.35, deriva=1.2),
    'falda': Tela(15, 3, .17, var=.75, arranque=.40, deriva=1.2), 'falda2': Tela(11, 12, .26, var=.75, arranque=.35, deriva=1.2),
    'cuello': Tela(18, 21, .07, cerrada=True), 'manga1': Tela(6, 31, .24, var=.7, cerrada=True, arranque=.3), 'manga2': Tela(6, 37, .24, var=.7, cerrada=True, arranque=.3),
    'hakama': Tela(8, 41, 0, var=.7, cerrada=True, arranque=.25), 'faja': Tela(3, 45, .17, var=.7, arranque=.25), 'giron': Tela(2, 53, .22, arranque=.2), 'cinta': Tela(1, 51, .12, arranque=.1)}
