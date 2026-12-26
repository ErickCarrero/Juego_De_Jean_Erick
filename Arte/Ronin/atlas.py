"""Atlas de Filo en 4096 x 4096, pintado como la portada: tinta, dos tonos planos, brochazo calido y oro roto.

    <python de Blender> Arte/Ronin/atlas.py      (solo usa NumPy)

T_Ronin_Color   sRGB.
T_Ronin_Mascara R luz u oscuridad pintada (0,5 neutro), G borde de luz permitido, B metal, A pelo.
T_Ronin_Luz     R luz propia, G piel, B altura dentro del ojo (la usa el parpadeo).
Los pliegues salen de trazos.py, los mismos que levanta ronin.py.
"""
import struct, sys, zlib
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D))
from trazos import SITIO, TELAS, LADO, vueltas, cruce, CARA_X, CARA_Z

F = np.float32
COLOR = np.zeros((LADO, LADO, 3), np.uint8)
MASC = np.zeros((LADO, LADO, 4), np.uint8)
LUZ = np.zeros((LADO, LADO, 3), np.uint8)


def col(h):
    return np.array(list(bytes.fromhex(h)), F) / 255


def paso(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


class Lienzo:
    """Una prenda del atlas. cm: medida real para que el brochazo tenga el mismo tamano en todas."""

    def __init__(s, nombre, cm=(50, 25), fondo='302036', k=0):
        s.n, (s.x, s.y, s.w, s.h) = nombre, SITIO[nombre]
        yy, xx = np.mgrid[:s.h, :s.w].astype(F)
        s.U, s.V = (xx + .5) / s.w, (yy + .5) / s.h
        s.cm = cm
        s.X, s.Y = s.U * cm[0], s.V * cm[1]
        s.c = np.ones((s.h, s.w, 3), F) * col(fondo)
        s.som = np.full((s.h, s.w), .5, F)
        s.met, s.pel, s.glo, s.pie, s.par = (np.zeros((s.h, s.w), F) for _ in range(5))
        s.brd = np.ones((s.h, s.w), F)
        s.k = k

    def ruido(s, px, py, semilla, sesgo=0.):
        """Ruido de valor. px y py son el tamano de la mancha en cm. Repite de lado a lado."""
        cx, cy = max(1, round(s.cm[0] / px)), max(1, round(s.cm[1] / py))
        g = np.random.default_rng(semilla + s.k).random((cy + 1, cx)).astype(F)
        fx, fy = (s.X + s.Y * sesgo) / s.cm[0] * cx + 64 * cx, s.V * cy
        ix, iy = fx.astype(int), np.minimum(fy.astype(int), cy - 1)
        tx, ty = fx - ix, fy - iy
        tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
        ix %= cx
        jx = (ix + 1) % cx
        return (g[iy, ix] * (1 - tx) + g[iy, jx] * tx) * (1 - ty) + (g[iy + 1, ix] * (1 - tx) + g[iy + 1, jx] * tx) * ty - .5

    def fbm(s, px, py, semilla, oct=3, sesgo=0.):
        return sum(s.ruido(px / 2 ** i, py / 2 ** i, semilla + 17 * i, sesgo) * .55 ** i for i in range(oct))

    def pon(s, m, color=None, som=None, brd=None, met=None, pel=None):
        m = np.clip(m, 0, 1).astype(F)
        if color is not None:
            color = col(color) if isinstance(color, str) else color
            s.c = s.c * (1 - m[..., None]) + color * m[..., None]
        for a, v in (('som', som), ('brd', brd), ('met', met), ('pel', pel)):
            if v is not None:
                setattr(s, a, getattr(s, a) * (1 - m) + v * m)
        return s

    def guarda(s):
        z = slice(s.y, s.y + s.h), slice(s.x, s.x + s.w)
        q = lambda a: np.rint(np.clip(a, 0, 1) * 255).astype(np.uint8)
        COLOR[z] = q(s.c)
        MASC[z] = q(np.dstack([s.som, s.brd, s.met, s.pel]))
        LUZ[z] = q(np.dstack([s.glo, s.pie, s.par]))


# --------------------------------------------------------------------------------------------- dibujo
def seg(X, Y, a, b):
    """Distancia al segmento y avance 0..1."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    t = np.clip(((X - a[0]) * dx + (Y - a[1]) * dy) / (dx * dx + dy * dy + 1e-12), 0, 1)
    return np.hypot(X - a[0] - t * dx, Y - a[1] - t * dy), t


def poli(X, Y, ps, aa):
    d, dentro = np.full(X.shape, 1e9, F), np.zeros(X.shape, bool)
    for a, b in zip(ps, ps[1:] + ps[:1]):
        d = np.minimum(d, seg(X, Y, a, b)[0])
        if a[1] != b[1]:
            dentro ^= ((a[1] > Y) != (b[1] > Y)) & (X < (b[0] - a[0]) * (Y - a[1]) / (b[1] - a[1]) + a[0])
    return paso(-aa, aa, np.where(dentro, d, -d))


def pincel(X, Y, ps, gr, aa):
    """Trazo con grosor variable a lo largo de los puntos."""
    o = np.zeros(X.shape, F)
    for i, (a, b) in enumerate(zip(ps, ps[1:])):
        d, t = seg(X, Y, a, b)
        o = np.maximum(o, paso(-aa, aa, gr[i] + (gr[i + 1] - gr[i]) * t - d))
    return o


def curva(ps, n=24):
    ps = [np.array(p, float) for p in ps]
    q = [2 * ps[0] - ps[1]] + ps + [2 * ps[-1] - ps[-2]]
    o = []
    for k in range(n):
        t = k / (n - 1) * (len(ps) - 1)
        i = min(int(t), len(ps) - 2)
        t -= i
        a, b, c, d = q[i:i + 4]
        o.append(tuple(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3)))
    return o


# --------------------------------------------------------------------------------------------- telas
TINTA, SOMBRA, MEDIO, CLARO = '0a0814', '1b1327', '33243a', '624759'       # morado casi negro de la portada
FILO, ORO, ORO_L, ORO_S = 'c8763c', 'ee9430', 'ffc566', 'b05e2a'


def tela(L, nombre, pal=(TINTA, SOMBRA, MEDIO, CLARO), filo=FILO, luces=1., tinta=1.):
    """Pinta los planos de cada pliegue: uno en sombra, uno a media luz, arista calida y tinta en el fondo."""
    T = TELAS[nombre]
    h, l, f, n = T(L.U, L.V)
    ancho = L.cm[0] / T.k
    fibra = L.fbm(1.3, 9, 11, sesgo=.22)
    mancha = L.fbm(13, 15, 12, sesgo=.45)
    grano = L.ruido(.35, .8, 13)
    plano(L, pal, mancha, fibra, grano)
    lado = np.where(l > 0, 1., 0.)
    # la sombra nace en el fondo del pliegue y se abre en cuna hacia abajo
    abre = f * 1.75 + .55 * fibra
    s = lado * paso(-.02, .02, np.minimum(abre - .12, .86 + .4 * mancha) - h * .92) + (1 - lado) * paso(.02, -.02, h - np.minimum(abre - .3, .20 + .5 * fibra))
    L.pon(s, pal[1], som=.28)
    L.pon(lado * paso(-.02, .02, np.minimum(abre - .45, .40 + .5 * mancha) - h * .92) * .8, (col(pal[0]) + col(pal[1])) / 2, som=.18)
    c = (1 - lado) * paso(-.02, .02, h - .56 - .45 * fibra) * paso(-.02, .02, abre - .35 - (1 - h) * 1.1) * paso(-.12, -.08, mancha + fibra * .5)
    L.pon(c * .92, pal[3], som=.68)
    # tinta: cuna que nace fina y engorda hacia el bajo
    d = h * ancho * .5
    L.pon(paso(.05, -.05, d - .50 * f * tinta) * paso(.08, .2, f), pal[0], som=.10)
    # arista calida, a trazos
    ar = (1 - h) * ancho * .5
    roto_ = paso(.02, .08, L.ruido(5, 7, 15) + .5 * fibra)
    L.pon(paso(.03, -.03, ar - .20 * f) * roto_ * paso(.3, .45, f) * luces, filo, som=.8)
    return h, l, f


def plano(L, pal, mancha, fibra, grano):
    """Fondo de la tela: media luz con brochazos secos."""
    L.pon(np.ones_like(L.U), pal[2], som=.5)
    L.pon(paso(-.13, -.17, mancha + .6 * fibra) * .85, pal[1], som=.40)
    L.pon(paso(.24, .28, mancha + .7 * fibra) * .75, pal[3], som=.60)
    L.c *= (1 + grano * .14 + fibra * .12)[..., None]


def oro(L, nombre, base=.45, alto=6., cresta=1.6, h=None, f=None, pal=(ORO_S, ORO, ORO_L), d=None):
    """Oro a brochazo seco: manchas grandes y sueltas junto al bajo; en el resto solo queda el canto."""
    if d is None:
        d = (TELAS[nombre].borde(L.U) - L.V) * L.cm[1]
    zona = np.clip(L.ruido(24, 90, 31) * 3.4 + .10, -.35, 1)
    barba = L.fbm(1.7, 9, 33, sesgo=.55)
    sube = base + alto * zona + barba * (1.2 + 5.5 * np.clip(zona, 0, 1)) + (cresta * (h - .5) * f if h is not None else 0)
    m = paso(-.05, .05, sube - d)
    seco = L.fbm(1.1, 2.6, 35, 2, sesgo=.55)
    m = m * paso(-.36, -.32, seco - .10 * np.clip(d / max(alto, 1), 0, 1))         # calvas del pincel
    gota = L.fbm(.7, .8, 36, 2)
    m = np.maximum(m, paso(.42, .45, gota) * paso(-1.5, .5, sube + 2.2 - d) * (zona > .1))
    tono = L.fbm(3.2, 7, 37, sesgo=.55)
    c = np.ones_like(L.c) * col(pal[1])
    for a, b, t in ((-.06, -.09, pal[0]), (.20, .23, pal[2])):
        q = paso(a, b, tono)[..., None]
        c = c * (1 - q) + col(t) * q
    L.pon(m, c, som=.62)
    L.pon(paso(.30, .24, d) * paso(-.34, -.28, L.ruido(3, 9, 38)), pal[2], som=.8)      # canto de luz, a trozos
    return m


def prenda(nombre, cm, k, pal=(TINTA, SOMBRA, MEDIO, CLARO), dorado=True, **o):
    L = Lienzo(nombre, cm, k=k)
    h, l, f = tela(L, nombre, pal, **{x: y for x, y in o.items() if x in ('filo', 'luces', 'tinta')})
    if dorado:
        oro(L, nombre, h=h, f=f, **{x: y for x, y in o.items() if x in ('base', 'alto', 'cresta')})
    return L


TAREAS = []


def pieza(f):
    """Cada pieza se pinta aparte; al final corren varias a la vez."""
    TAREAS.append(f)
    return f


PIEL, PIEL_S, PIEL_T, PIEL_L = 'b75c44', '7f3833', '4f2028', 'dc8456'
MALVA = ('1c1020', '3f2838', '6d4a58', '9a6f74')
CARMESI = ('2c0a16', '641722', 'a8262b', 'dc4534')
for _n, _cm, _k, _o in (
        ('capa', (190, 46), 100, dict(alto=6.5)), ('espalda', (90, 60), 200, dict(alto=8.)), ('falda', (210, 66), 300, dict(alto=7.5)),
        ('falda2', (170, 40), 400, dict(alto=6.)), ('manga1', (70, 20), 500, dict(pal=MALVA, filo='f2b26a', base=.25, alto=2., cresta=.8)),
        ('manga2', (62, 20), 600, dict(pal=MALVA, filo='f2b26a', base=.25, alto=2., cresta=.8)), ('hakama', (80, 80), 700, dict(dorado=False))):
    pieza(lambda n=_n, cm=_cm, k=_k, o=_o: prenda(n, cm, k, **o))

# faja: seda roja con la punta que arde en naranja

@pieza
def p_faja():
    L = Lienzo('faja', (26, 70), k=800)
    h, l, f = tela(L, 'faja', CARMESI, filo='ff9a4a')
    d = (TELAS['faja'].borde(L.U) - L.V) * L.cm[1]
    fib = L.fbm(1.2, 9, 41)
    L.pon(paso(-.4, .4, 15 + 16 * fib + 5 * (h - .5) - d) * .92, 'ef6a2c', som=.6)
    L.pon(paso(-.3, .3, 7.5 + 12 * fib + 4 * (h - .5) - d), 'ffb347', som=.66)
    L.pon(paso(-.2, .2, 2.4 + 6 * fib - d), 'ffe08a', som=.75)
    L.pon(paso(.05, -.05, h * 3.2 - .34 * f) * paso(.1, .2, f), CARMESI[0], som=.1)
    L.pon(paso(.35, .25, np.minimum(L.U, 1 - L.U) * 26), 'ffb45e', som=.8)
    return L


def vendaje(nombre, cm, k, n, pal, filo, giro=1, q=.78):
    """Tela enrollada en capas (embozo y faja)."""
    L = Lienzo(nombre, cm, k=k)
    fib, man, gra = L.fbm(9, .9, 51), L.fbm(13, 5, 52), L.ruido(.8, .35, 53)
    plano(L, pal, man, fib, gra)
    h, x, v = vueltas(L.U, L.V, n, giro, q)
    alto = cm[1] / n
    L.pon(paso(.42 + .5 * fib + .5 * man, .38 + .5 * fib + .5 * man, x), pal[1], som=.32)
    L.pon(paso(.52, .56, x + .4 * fib + .3 * man) * paso(q + .02, q - .02, x) * paso(-.12, -.08, man + .4 * fib), pal[3], som=.68)
    b = (x - q) * alto                                                  # borde de cada vuelta
    L.pon(paso(.09, .05, np.abs(b + .10)) * paso(-.10, -.04, L.ruido(5, 3, 55) + .5 * fib), filo, som=.85)
    L.pon(paso(-.02, .03, b) + paso(.40, .30, x * alto), pal[0], som=.10)
    return L


@pieza
def p_embozo():
    pal, cm = (TINTA, '1b132b', '35263c', '684b5c'), (105, 34)
    L = Lienzo('cuello', cm, k=900)
    fib, man, gra = L.fbm(9, 1.1, 51, sesgo=.0), L.fbm(15, 6, 52), L.ruido(.8, .35, 53)
    plano(L, pal, man, fib, gra)
    frente = (L.U + .5) % 1                                             # el centro del lienzo es el pecho; la costura queda en la nuca
    h, x, e = cruce(frente, L.V)
    alto = cm[1] / 2.3
    L.pon(paso(.46 + .5 * fib + .5 * man, .42 + .5 * fib + .5 * man, x), pal[1], som=.30)
    L.pon(paso(.24 + .4 * fib, .20 + .4 * fib, x), '110c20', som=.18)
    L.pon(paso(.50, .54, x + .5 * fib + .35 * man) * paso(.74, .70, x) * paso(-.10, -.06, man + .5 * fib), pal[3], som=.70)
    b = (x - .72) * alto
    L.pon(paso(.12, .07, np.abs(b + .12)) * paso(-.06, .0, L.ruido(6, 4, 55) + .5 * fib), 'd98c4a', som=.85)
    L.pon(paso(-.02, .05, b) + paso(.7 + 2 * fib, .5 + 2 * fib, x * alto), pal[0], som=.08)
    en = e < 60
    L.pon(en * paso(-.05, .05, e) * paso(4.5 + 6 * fib, 4.2 + 6 * fib, e), pal[3], som=.70)
    L.pon(en * paso(.05, .11, e) * paso(.45, .38, e) * paso(-.3, -.2, L.ruido(3, 5, 58)), 'eb9b45', som=.85)
    L.pon(en * paso(.06, .0, e) * paso(-1.5 - 5 * np.abs(fib), -1.2 - 5 * np.abs(fib), e), pal[0], som=.05)
    oro(L, 'cuello', base=.3, alto=3.2, d=(TELAS['cuello'].borde(frente) - L.V) * cm[1])
    return L


@pieza
def p_obi():
    return vendaje('obi', (120, 18), 1000, 3.0, CARMESI, 'ff9a4a', 2, .74)


# sombrero visto desde arriba: esteras entre varillas, como en la portada

@pieza
def p_paja():
    L = Lienzo('paja', (74, 74), k=1100)
    dx, dy = L.X - 37, L.Y - 37
    R, A = np.hypot(dx, dy) / 36.3, np.arctan2(dy, dx) / (2 * np.pi) + .5
    SEC, ANI = 24, 6
    ra, sa = R * ANI, A * SEC
    az = np.random.default_rng(5).random((ANI + 3, SEC + 1, 4))
    i, j = np.clip(np.floor(ra), 0, ANI + 2).astype(int), np.floor(sa).astype(int) % SEC
    tono = az[i, j, 0]
    fr, fa = ra % 1, sa % 1
    cmr, cma = 36.3 / ANI, 2 * np.pi * np.maximum(R, .03) * 36.3 / SEC
    L.pon(np.ones_like(R), '98503c')
    L.pon(paso(.62, .66, tono), 'ab6246')
    L.pon(paso(.30, .26, tono), '7c3b30')
    polar = Lienzo('paja', (74, 74), k=1200)
    polar.U, polar.V = A.astype(F), np.clip(R, 0, .999).astype(F)
    polar.cm = (220, 36)
    fibr, manr = polar.fbm(.8, 9, 61), polar.fbm(9, 7, 62)
    L.pon(paso(.10, .14, fibr + .5 * manr) * .8, 'be7450')
    L.pon(paso(-.16, -.20, fibr + .5 * manr) * .8, '5e2927')
    # tablillas de cada estera
    filas = 4
    ff = fr * filas
    corr = az[i, j, 1] * .6 + np.floor(ff) * .37
    tab = (fa * 2.2 + corr) % 1
    raya = np.maximum(paso(.07, .035, np.minimum(ff % 1, 1 - ff % 1) * cmr / filas), paso(.07, .035, np.minimum(tab, 1 - tab) * cma / 2.2) * paso(.18, .22, R))
    L.pon(raya * paso(-.30, -.20, manr) * .85, '4a1d20', som=.35)
    # sombra de tinta al pie de cada varilla
    va, vr = np.minimum(fa, 1 - fa) * cma, np.minimum(fr, 1 - fr) * cmr
    L.pon(paso(.10, .0, fa * cma - .95 - .5 * manr) * paso(.12, .16, R), '3a1520', som=.25)
    L.pon(paso(.10, .0, fr * cmr - .80 - .4 * manr), '3a1520', som=.25)
    L.pon(paso(.42, .36, va) * paso(.05, .09, R), 'd08b52', som=.7)
    L.pon(paso(.40, .34, vr), 'd08b52', som=.7)
    L.pon(paso(.18, .13, np.abs(fa - .02) * cma) * paso(.05, .09, R) * paso(-.2, -.1, fibr), 'f5bd78', som=.85)
    L.pon(paso(.952, .960, R), 'f08a34', som=.7)
    L.pon(paso(.982, .988, R), 'ffd48a', som=.85)
    L.pon(R > .994, 'a8552a')
    L.brd[:] = paso(.93, .96, R)
    return L


# ------------------------------------------------------------------------------------------------ cara

@pieza
def p_cara():
    L = Lienzo('cara', (20, 10), 'b9614a', k=1300)
    X = CARA_X[0] + L.U * (CARA_X[1] - CARA_X[0])
    Z = CARA_Z[1] - L.V * (CARA_Z[1] - CARA_Z[0])
    L.c[:] = col(PIEL)
    aa = .012
    mov = L.ruido(3, 2, 71)
    # sombra del ala y del flequillo: borde quebrado, con la punta del mechon central
    pico = lambda c, w, b: np.maximum(0, 1 - np.abs(X - c) / w) * b
    bajo = 170.3 + .10 * X - pico(-1.0, 1.1, 1.5) - pico(3.1, .8, 1.5) - pico(-4.4, .7, .8) - pico(7.0, 2.0, 3.4) - pico(-7.0, 1.7, 3.6)
    L.pon(paso(-aa, aa, Z - bajo), PIEL_S, som=.05)
    L.pon(paso(-aa, aa, Z - bajo - .9 - .12 * X), PIEL_T, som=.0)
    # plano lateral de la nariz y cuenca
    L.pon(poli(X, Z, [(-1.05, 168.9), (-.45, 168.5), (-.50, 165.2), (-1.25, 163.4), (-1.55, 164.4), (-1.0, 166.6)], aa), PIEL_S, som=.2)
    L.pon(poli(X, Z, [(-.12, 168.0), (.30, 168.0), (.46, 164.0), (.10, 163.0)], aa) * .9, PIEL_L, som=.9)
    for s in (1, -1):
        x, z = X * s - 3.95, Z - 166.75
        # angulo feroz: el lagrimal queda bajo y la punta sube
        c_, s_ = np.cos(.12), np.sin(.12)
        x, z = x * c_ + z * s_, -x * s_ + z * c_
        # cuenca en sombra bajo la ceja y ojera
        L.pon(poli(x, z, [(-2.7, .1), (-2.3, 1.5), (0, 1.9), (2.6, 1.7), (3.2, .7), (1.8, .9), (.2, 1.0), (-1.4, .6)], aa), PIEL_S, som=.25)
        L.pon(poli(x, z, [(-2.5, -.55), (-1.4, -1.0), (.4, -1.22), (2.0, -.85), (1.2, -1.42), (-.6, -1.62), (-2.0, -1.2)], aa) * .75, PIEL_S, som=.35)
        L.pon(poli(x, z, [(-1.2, -1.75), (1.6, -1.50), (3.4, -.6), (3.1, -1.6), (1.4, -2.25)], aa) * .9, PIEL_L, som=.75)
        sup = curva([(-2.15, -.52), (-1.70, .02), (-.80, .50), (.30, .74), (1.30, .74), (2.05, .50), (2.50, .22)], 40)
        inf = curva([(-2.15, -.52), (-1.45, -.70), (-.40, -.86), (.70, -.84), (1.60, -.46), (2.50, .22)], 40)
        ojo = poli(x, z, sup + inf[::-1][1:-1], aa)
        L.pon(ojo, 'f3e6d4', som=.6)
        ys = np.interp(x, [p[0] for p in sup], [p[1] for p in sup])
        yi = np.interp(x, [p[0] for p in inf], [p[1] for p in inf])
        L.pon(ojo * paso(-aa, aa, z - (ys - .40)), 'a77a72', som=.4)          # sombra del parpado sobre el globo
        # iris: aro oscuro, ambar con degradado en dos cortes, pupila y dos brillos
        r = np.hypot(x - .22, (z + .02) * .94)
        ang = np.arctan2(z + .02, x - .22)
        L.pon(ojo * paso(-aa, aa, .98 - r), '4a1c0c', som=.5)
        L.pon(ojo * paso(-aa, aa, .86 - r), 'e0860f', som=.5)
        L.pon(ojo * paso(-aa, aa, .80 - np.hypot(x - .22, (z + .22) * 1.05)), 'ffc21f', som=.5)
        L.pon(ojo * paso(-aa, aa, .52 - np.hypot(x - .26, (z + .46) * 1.25)), 'fff07a', som=.5)
        L.pon(ojo * paso(.0, .06, .86 - r) * paso(.30, .36, r) * paso(.55, .8, np.cos(ang * 17)) * .35, 'a85408')
        iris = ojo * paso(-aa, aa, .84 - r)
        pup = ojo * paso(-aa, aa, 1 - np.hypot((x - .22) / .25, (z - .03) / .33)) 
        L.pon(ojo * paso(-aa, aa, z - (ys - .30)) * paso(-aa, aa, .98 - r), '6e2f0c')
        L.pon(pup, '1c0806')
        for bx, bz, br in ((-.20, .24, .19), (.56, -.30, .10)):
            b = ojo * paso(-aa, aa, br - np.hypot(x - bx, z - bz))
            L.pon(b, 'ffffff')
            iris = np.maximum(iris, b)
        L.glo = np.maximum(L.glo, iris * (1 - pup) * paso(-aa, aa, (ys - .30) - z))
        L.par = np.maximum(L.par, ojo * np.clip(.12 + .88 * (z - yi) / np.maximum(ys - yi, .05), .12, 1))
        # pestana de arriba en cuna, con punta hacia fuera; abajo, linea fina
        L.pon(pincel(x, z, sup + [(3.05, .55)], list(np.interp(np.linspace(0, 1, 40), [0, .15, .6, 1], [.06, .12, .19, .20])) + [.0], aa), '0b0610', som=.1)
        L.pon(pincel(x, z, inf[8:], list(np.linspace(.0, .055, 32)), aa), '3a1318', som=.2)
        L.pon(pincel(x, z, [(-2.15, -.52), (-2.55, -.80)], [.07, .0], aa), '1a0a10', som=.1)
        L.pon(pincel(x, z, curva([(-1.5, .62), (-.4, 1.02), (1.0, 1.14), (2.3, .86)], 16), list(np.sin(np.linspace(.2, 3.0, 16)) * .055), aa), '4c1d20', som=.2)
        # ceja: brochazo recto que cae hacia la nariz
        ceja = [(-2.95, .62), (-2.55, 1.18), (-1.2, 1.92), (.6, 2.62), (1.7, 2.92), (3.7, 2.62), (1.9, 2.42), (.4, 1.92), (-1.3, 1.10), (-2.5, .52)]
        L.pon(poli(x, z, ceja, aa), '0c0a1c', som=.1)
        L.pon(poli(x, z, [(-1.9, 1.38), (-.6, 1.98), (.9, 2.52), (.5, 2.22), (-.8, 1.70)], aa) * .8, '232048', som=.4)
        # entrecejo
        for a, b, g in (((-3.15, .75), (-3.35, 1.75), .06), ((-2.75, 1.45), (-2.95, 2.15), .045)):
            L.pon(pincel(x, z, [a, ((a[0] + b[0]) / 2 - .08, (a[1] + b[1]) / 2), b], [0, g, 0], aa), '4c1d20', som=.15)
    # cicatriz corta en el pomulo izquierdo: trazo de la mano del dibujo
    L.pon(paso(7.4, 7.6, np.abs(X) + .6 * mov), PIEL_S, som=.3)
    L.pie[:] = 1
    for m in (L.par,):
        L.pie *= 1 - np.clip(m * 9, 0, 1)
    return L


# ------------------------------------------------------------------------------------------------ pelo

@pieza
def p_pelo():
    L = Lienzo('pelo', (40, 30), '0d0b20', k=1400)       # cuatro mechones: u a lo ancho, v de la raiz a la punta
    q4 = (L.U * 4) % 1
    fib, man = L.fbm(1.9, 22, 81, 2), L.fbm(5, 16, 82, 2)
    L.pon(paso(.02, .06, fib + .3 * man) * .95, '141638', som=.55)
    L.pon(paso(.20, .24, fib + .3 * man) * paso(.10, .25, L.V) * paso(.75, .55, L.V), '252b5e', som=.68)
    L.pon(paso(-.18, -.22, fib + .3 * man), '05040e', som=.2)
    L.pon(paso(.56, .60, q4) * .75, '080716', som=.25)                       # media cara del mechon en sombra
    num = np.floor(L.U * 4)
    # canto encendido que nace fino a media altura y llena la punta
    canto = (.10 + .10 * (num % 2)) * paso(.42, .95, L.V) + .75 * paso(.80, 1.02, L.V) + .55 * fib * paso(.4, .7, L.V)
    q5 = np.where(num % 3 == 1, np.where(q4 < .64, .60 - q4, 9), q4 - .04)
    L.pon(paso(-.02, .02, canto - q5) * paso(.40, .48, L.V), 'a2411c', som=.6)
    L.pon(paso(-.02, .02, canto - .10 - q5) * paso(.50, .56, L.V), 'ea8226', som=.7)
    L.pon(paso(-.02, .02, canto - .26 - q5) * paso(.62, .68, L.V), 'ffbe55', som=.8)
    L.brd[:] = .35
    L.pel[:] = 1
    return L


# ------------------------------------------------------------------------------------------------ piezas chicas
def liso(nombre, k, pal, cm=(16, 16), filo=None, vert=True):
    L = Lienzo(nombre, cm, k=k)
    fib, man = (L.fbm(.8, 6, 91) if vert else L.fbm(6, .8, 91)), L.fbm(5, 7, 92)
    plano(L, pal, man, fib, L.ruido(.35, .7, 93))
    if filo:
        L.pon(paso(.03, .015, np.abs(man + .4 * fib - .20)) * paso(-.05, .05, L.ruido(4, 4, 94)), filo, som=.8)
    return L, fib, man


NEGRA = (TINTA, '120d1f', '241a30', '3b2c44')
pieza(lambda: liso('kosode', 1500, (TINTA, '150f22', '271c33', '43314c'))[0])
pieza(lambda: liso('negra', 1510, NEGRA)[0])
pieza(lambda: liso('cuero', 1520, ('0c0709', '1f1418', '38242a', '5e3d3a'))[0])


@pieza
def p_venda():
    L, fib, man = liso('venda', 1530, ('0a0710', '17101f', '2b1f33', '4a3645'), vert=False)
    vu = (L.V * 8 + L.U) % 1
    L.pon(paso(.40, .36, vu + .5 * fib), '17101f', som=.35)
    L.pon(paso(.16, .10, vu) + paso(.98, .99, vu), '08050d', som=.1)
    L.pon(paso(.045, .03, np.abs(vu - .90)) * paso(-.12, -.05, fib + man), 'b97a55', som=.8)
    for g in (1, -1):
        c = (L.U * 4 + g * L.V * 4) % 1
        L.pon(paso(.075, .055, np.abs(c - .5)), '08050d', som=.1)
        L.pon(paso(.045, .03, np.abs(c - .5)), '8a5a48', som=.7)
    return L


@pieza
def p_guante():
    L, fib, man = liso('guante', 1540, ('0a0710', '140e1c', '281c30', '453244'))
    for g in (1, -1):
        c = (L.U * 5 + g * L.V * 5) % 1
        L.pon(paso(.05, .03, np.abs(c - .5)), '0a0710', som=.15)
        L.pon(paso(.05, .03, np.abs(c - .42)) * paso(0, .1, man + fib), '7d5544', som=.75)
    return L


@pieza
def p_oro():
    L = Lienzo('oro', (16, 16), 'c9761f', k=1550)
    f = L.fbm(9, 1.6, 95)
    L.pon(paso(-.06, -.09, f), '8a4316', som=.35)
    L.pon(paso(.12, .15, f), 'f2ab3f', som=.65)
    L.pon(paso(.27, .30, f), 'ffe6a0', som=.85)
    L.pon(paso(.44, .46, L.ruido(.5, .5, 96)), '6a2f14')
    L.met[:] = 1
    return L


# piel lisa a la izquierda y oreja dibujada a la derecha

@pieza
def p_piel():
    L = Lienzo('piel', (16, 16), PIEL, k=1560)
    m = L.fbm(6, 6, 97)
    L.pon(paso(-.10, -.13, m) * (L.U < .5), PIEL_S, som=.4)
    L.pon(paso(.20, .23, m) * (L.U < .5), PIEL_L, som=.7)
    x, y = (L.U - .5) * 2, L.V
    aa = .008
    L.pon(poli(x, y, curva([(.30, .12), (.62, .10), (.80, .30), (.70, .55), (.45, .74), (.42, .55), (.30, .40), (.30, .12)], 40), aa) * (L.U > .5), PIEL_S, som=.2)
    L.pon(poli(x, y, curva([(.42, .30), (.60, .28), (.62, .45), (.46, .60), (.40, .45), (.42, .30)], 30), aa) * (L.U > .5), PIEL_T, som=.05)
    L.pon(pincel(x, y, curva([(.26, .30), (.36, .08), (.68, .05), (.88, .26), (.80, .56), (.55, .80)], 30), [.03] * 30, aa) * (L.U > .5), PIEL_L, som=.8)
    L.pie[:] = 1
    return L


@pieza
def p_bambu():
    L = Lienzo('bambu', (16, 16), 'c98248', k=1570)
    L.brd[:] = .55
    f = L.fbm(.9, 9, 98)
    L.pon(paso(-.10, -.13, f), 'a1542f', som=.4)
    L.pon(paso(.12, .15, f), 'efb06c', som=.7)
    return L


# mascara: u alrededor de la cara (0,5 al frente), v de arriba abajo

@pieza
def p_mascara():
    L, fib, man = liso('mascara', 1580, ('08060f', '151024', '271c36', '45334d'), cm=(40, 14))
    x, y = (L.U - .5) * 40, L.V * 14
    ax = np.abs(x)
    cuna = 2.9 + 2.3 * paso(9, 0, ax) - .10 * ax                              # doblez que cae en pico bajo la nariz
    L.pon(paso(.02, -.02, y - cuna) * paso(-.05, .0, x + .3) * .8, '150f24', som=.35)
    L.pon(paso(-.02, .02, y - cuna) * paso(.02, -.02, y - cuna - .55) * paso(11, 7, ax), '06040b', som=.05)
    L.pon(paso(.10, .06, np.abs(y - cuna + .10)) * paso(10, 5, ax) * paso(-.2, -.1, fib), '6a4a62', som=.8)
    L.pon(paso(.42, .36, y), '6d4a5e', som=.8)                                # canto superior
    L.pon(paso(.10, .05, np.abs(y - .52)), '06040b', som=.05)
    for a, b, g in (((1.0, 1.0), (6.5, 2.0), .10), ((-1.0, 1.0), (-6.5, 2.0), .10), ((2.5, 6.4), (8.5, 4.6), .16), ((-2.5, 6.4), (-8.5, 4.6), .16), ((1.2, 9.2), (7.5, 8.0), .14), ((-1.2, 9.2), (-7.5, 8.0), .14)):
        L.pon(pincel(x, y, [a, ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2 + .25), b], [0, g, 0], .03), '06040b', som=.1)
    return L


# emblema de seis petalos, plano sobre la tela

@pieza
def p_emblema():
    L = Lienzo('emblema', (12, 12), '1a1226', k=1590)
    x, y = L.X - 6, L.Y - 6
    r, a = np.hypot(x, y), np.arctan2(y, x)
    f = L.fbm(4, 1.5, 99)
    aa = .02
    pet = np.zeros_like(r)
    for i in range(6):
        t = np.pi / 6 + i * np.pi / 3
        u, w = (x * np.cos(t) + y * np.sin(t)) / 3.75, -x * np.sin(t) + y * np.cos(t)
        ww = .80 * np.sin(np.pi * np.clip(u, 0, 1) ** .85) ** .8
        pet = np.maximum(pet, paso(-aa, aa, ww - np.abs(w)) * (u > .10) * (u < 1))
        L.pon(paso(-aa, aa, ww * 1.0 + .16 - np.abs(w)) * (u > .06) * (u < 1.03), '08050d', som=.2)
    aro = paso(-aa, aa, .52 - np.abs(r - 4.95))
    L.pon(paso(-aa, aa, .74 - np.abs(r - 4.95)), '08050d', som=.2)
    g = np.maximum(np.maximum(aro, pet), paso(-aa, aa, .62 - r))
    c = np.ones_like(L.c) * col('e0943a')
    q = paso(-.02, .02, -x - y + 2 * f)[..., None]
    c = c * (1 - q) + col('ffd07a') * q
    q = paso(1.9, 2.0, x + y + 3 * f)[..., None]
    c = c * (1 - q) + col('a85c2a') * q
    L.pon(g, c, som=.72)
    L.pon(paso(.03, .015, np.abs(r - .62)), '3a1a10')
    return L


# hoja: u del lomo al filo, v de la guarda (arriba) a la punta (abajo)

@pieza
def p_hoja():
    L = Lienzo('hoja', (5, 80), '23203a', k=1600)
    f = L.fbm(1.5, 22, 101)
    L.pon(paso(.44, .42, L.U), '100d1e', som=.3)
    L.pon(paso(.05, .09, f) * paso(.44, .46, L.U), '4b4a78', som=.65)
    tem = L.U - .76 - .03 * np.sin(L.V * 60) - .05 * f
    L.pon(paso(-.012, .012, tem), 'dfe6ff', som=.9)
    L.pon(paso(-.012, .012, tem - .13), 'ffffff', som=1)
    L.pon(paso(.02, .04, tem) * paso(.10, .55, L.V) * .75, 'ffb46a')
    rom = np.abs((L.V * 13) % 1 - .5) * 2.4 + np.abs(L.U - .23) / .15
    L.pon(paso(1.12, 1.08, rom) * paso(.52, .50, L.V), '07050c', som=.1)
    L.pon(paso(1.0, .96, rom) * paso(.52, .50, L.V), 'f0a03a', som=.7)
    L.pon(paso(.62, .58, rom + (L.U - .23) * 3) * paso(.52, .50, L.V), 'ffe0a0', som=.85)
    return L


@pieza
def p_mango():
    L, fib, man = liso('mango', 1610, ('08060f', '171024', '2c2038', '4b3850'))
    a, b = (L.U * 4 + L.V * 8) % 1, (L.U * 4 - L.V * 8) % 1
    v = np.minimum(np.minimum(a, 1 - a), np.minimum(b, 1 - b))
    L.pon(paso(.16, .19, v), '08060f', som=.1)
    L.pon(paso(.22, .25, v), 'e59a3a', som=.7)
    L.pon(paso(.33, .36, v), 'ffe0a0', som=.8)
    return L


def png(ruta, img):
    al, an, ca = img.shape
    crudo = np.concatenate([np.zeros((al, 1), np.uint8), img.reshape(al, -1)], 1).tobytes()
    def t(n, d):
        return struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    ruta.write_bytes(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>IIBBBBB', an, al, 8, {3: 2, 4: 6}[ca], 0, 0, 0)) + t(b'IDAT', zlib.compress(crudo, 5)) + t(b'IEND', b''))


from concurrent.futures import ThreadPoolExecutor
if __name__ == '__main__':
    with ThreadPoolExecutor(6) as p:
        list(p.map(lambda f: f().guarda(), TAREAS))
        list(p.map(lambda q: png(D / ('T_Ronin_%s.png' % q[0]), q[1]), (('Color', COLOR), ('Mascara', MASC), ('Luz', LUZ))))
    print('ATLAS_OK', COLOR.shape, len(TAREAS))
