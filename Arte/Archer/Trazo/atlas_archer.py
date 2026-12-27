"""Atlas de Archer, pintado con los pinceles de Arte/Ronin/atlas.py: noche violeta, plata y un filo de luz lila.

    <python de Blender> Arte/Archer/Trazo/atlas_archer.py

T_Archer_Color / T_Archer_Mascara / T_Archer_Luz, con los mismos canales que los de Filo.
"""
import inspect, sys
from pathlib import Path
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D))
import trazos_archer
import numpy as np
import atlas as A
from atlas import Lienzo, paso, col, poli, pincel, curva, tela, oro, plano, liso, vueltas, TELAS

A.TAREAS.clear()
pieza = A.pieza
NOCHE = ('07060f', '14112a', '27213f', '4c4270')
INDIGO = ('06060f', '101128', '1c1e3e', '383e68')
LILA = ('1a0a2c', '38165f', '66309c', '9c62cf')
CUERO = ('0b0710', '1f1524', '35263a', '564253')
ACERO = ('08080f', '191b2e', '30344e', '5c6388')
FILO, BRASA = '8f7fc0', ('3a1c78', '6236b0', '8a5fcb')


def prenda(nombre, cm, k, pal=NOCHE, alto=6., base=.30, cresta=1.4, filo=FILO, brasa=True):
    L = Lienzo(nombre, cm, k=k)
    h, l, f = tela(L, nombre, pal, filo=filo)
    if brasa:
        oro(L, nombre, base=base, alto=alto, cresta=cresta, h=h, f=f, pal=BRASA)
    return L


for _n, _cm, _k, _o in (
        ('capa', (170, 118), 100, dict(alto=7.)), ('esclavina', (110, 45), 200, dict(alto=4.)), ('falda', (170, 60), 300, dict(pal=INDIGO, alto=5.)),
        ('falda2', (130, 36), 400, dict(alto=4.)), ('manga1', (70, 20), 500, dict(alto=1.6, base=.2, cresta=.7)),
        ('calza', (62, 58), 600, dict(pal=INDIGO, brasa=False, filo='6f76c8'))):
    pieza(lambda n=_n, cm=_cm, k=_k, o=_o: prenda(n, cm, k, **o))


@pieza
def p_capucha():
    L = Lienzo('capucha', (62, 40), k=700)
    tela(L, 'capucha', NOCHE, filo=FILO)
    d = L.V * 40                                                              # distancia al borde de la capucha
    L.pon(paso(2.5, 2.42, d), LILA[2], som=.55)                               # ribete de seda con dos hilos de plata
    f = L.fbm(4, .8, 71)
    L.pon(paso(2.5, 2.42, d) * paso(.02, .06, f), LILA[3], som=.7)
    L.pon(paso(2.5, 2.42, d) * paso(-.10, -.14, f), LILA[1], som=.35)
    for c in (.22, 2.5):
        L.pon(paso(.16, .10, np.abs(d - c)), 'aea6d2', som=.85)
    L.pon(paso(.14, .08, np.abs(d - 2.78)), NOCHE[0], som=.1)
    L.pon(paso(.10, .05, np.abs(d - 1.36)) * ((L.X / 1.1) % 1 < .55), 'efeaff', som=.85)
    return L


def _rehecha(f, *cambios):
    """Una pieza de Filo con la paleta de Archer."""
    s = inspect.getsource(f).replace('@pieza\n', '')
    for a, b in cambios:
        assert a in s, (f.__name__, a)
        s = s.replace(a, b)
    ns = dict(A.__dict__)
    exec(s, ns)
    pieza(ns[f.__name__])


_rehecha(A.p_embozo, ("(TINTA, '1b132b', '35263c', '684b5c')", "('07060f', '16112c', '2b2447', '564a7c')"), ("'110c20'", "'0f0a26'"), ("'d98c4a'", "'8f7fc0'"), ("'eb9b45'", "'b9acdf'"),
         ("d=(TELAS", "pal=('3a1c78', '6236b0', '8a5fcb'), d=(TELAS"))
_rehecha(A.p_mascara, ("('08060f', '151024', '271c36', '45334d')", "('05040d', '0f0c22', '1c1838', '383466')"), ("'150f24'", "'0c0a1e'"), ("'6a4a62'", "'6a62a8'"), ("'6d4a5e'", "'8d84cc'"))
_rehecha(A.p_guante, ("('0a0710', '140e1c', '281c30', '453244')", "('07060f', '110e20', '221d38', '443c66')"), ("'7d5544'", "'6b5fa6'"))


@pieza
def p_obi():
    return A.vendaje('obi', (120, 18), 1000, 3.0, LILA, 'c39ae8', 2, .74)


@pieza
def p_cinta():
    L = Lienzo('cinta', (9, 50), k=1050)
    h, l, f = tela(L, 'cinta', LILA, filo='c39ae8')
    L.pon(paso(-.3, .3, 5 + 9 * L.fbm(1.2, 9, 41) - (1 - L.V) * 50) * .9, 'a868e0', som=.65)
    L.pon(paso(.30, .22, np.minimum(L.U, 1 - L.U) * 9), 'cbb0ec', som=.75)
    return L


pieza(lambda: liso('tunica', 1500, INDIGO)[0])
pieza(lambda: liso('negra', 1510, ('05040c', '0b0918', '151126', '282244'))[0])


def cuero_liso(nombre, k, pal=CUERO, cm=(16, 16), vert=True):
    """Cuero curtido: manchas anchas y apagadas para que no parezca madera."""
    L, fib, man = liso(nombre, k, pal, cm=cm, vert=vert)
    L.c = .32 * L.c + .68 * col(pal[2])
    L.som = .5 + (L.som - .5) * .5
    g = L.fbm(7, 5, 191)
    L.pon(paso(.16, .20, g) * .7, pal[3], som=.6)
    L.pon(paso(-.16, -.20, g) * .8, pal[1], som=.38)
    return L, fib * .4, man


@pieza
def p_cuero():
    L, fib, man = cuero_liso('cuero', 1520)
    return L


def metal(nombre, k, pal, cm=(16, 16), met=1.):
    L = Lienzo(nombre, cm, pal[2], k=k)
    f = L.fbm(9, 1.6, 95)
    L.pon(paso(-.07, -.10, f), pal[1], som=.38)
    L.pon(paso(.14, .17, f), pal[3], som=.64)
    L.met[:] = met
    return L, f


@pieza
def p_plata():
    return metal('plata', 1550, ('2e2b44', '615d7e', '8d89ab', 'c8c5de'))[0]


@pieza
def p_acero():
    return metal('acero', 1560, ACERO, met=.8)[0]


def ribete(L, x, y, a, b, g=.55):
    """Canto de plata alrededor de una placa de a x b cm, con su linea de tinta."""
    d = np.minimum(np.minimum(x, a - x), np.minimum(y, b - y))
    L.pon(paso(g + .22, g + .16, d), ACERO[0], som=.12, met=.0)
    L.pon(paso(g + .03, g - .03, d), '9d99bd', som=.7, met=1.)
    return d


def remaches(L, ps, r=.42):
    for x, y in ps:
        q = np.hypot(L.X - x, L.Y - y)
        L.pon(paso(r + .16, r + .10, q), ACERO[0], som=.1, met=0.)
        L.pon(paso(r + .03, r - .03, q), 'c9c4ec', som=.75, met=1.)
        L.pon(paso(r * .45, r * .3, np.hypot(L.X - x + r * .3, L.Y - y + r * .3)), 'ffffff', som=.95)


def rombo(L, cx, cy, a, b, luz=1.):
    """Amatista en rombo con cuatro caras."""
    x, y = (L.X - cx) / a, (L.Y - cy) / b
    d = np.abs(x) + np.abs(y)
    e = .035
    L.pon(paso(1.42, 1.36, d), ACERO[0], som=.1, met=0.)
    L.pon(paso(1.30, 1.24, d), 'aeaacb', som=.75, met=1.)
    L.pon(paso(1.04, .98, d), '2c0f5e', som=.4, met=0.)
    for m, c in (((x < 0) & (y < 0), 'd9b4ff'), ((x >= 0) & (y < 0), 'a565f5'), ((x < 0) & (y >= 0), '8541dc'), ((x >= 0) & (y >= 0), '5a22ab')):
        L.pon(paso(.92, .92 - e, d) * m, c, som=.6)
    L.pon(paso(.42, .38, d), 'efdcff', som=.9)
    L.glo = np.maximum(L.glo, paso(1.0, .9, d) * luz * .10)


@pieza
def p_greba():
    a, b = 15., 34.                                                          # placa de la espinilla: media cana clara y media oscura
    L, f = metal('greba', 1600, ACERO, (a, b), .55)
    x, y = L.X - a / 2, L.Y
    L.pon(paso(-.03, .03, x + .06 * f) * .85, ACERO[1], som=.30)
    L.pon(paso(-.03, .03, -x - 2.6 + 1.4 * f) * paso(-.03, .03, x + 4.6 - 1.2 * f), ACERO[3], som=.72)
    L.pon(paso(.16, .10, np.abs(x)), 'aeaacb', som=.85, met=1.)              # nervio
    L.pon(paso(.12, .07, np.abs(np.abs(x) - 4.7 + .05 * y)) * paso(3, 3.4, y) * paso(31, 30, y), '0a0a1a', som=.1)
    for c in (11.5, 17.5, 23.5):                                             # juntas en punta de flecha
        q = y - c - np.abs(x) * .42
        L.pon(paso(.16, .10, np.abs(q)) * paso(5.4, 5.2, np.abs(x)), ACERO[0], som=.08)
        L.pon(paso(.10, .05, np.abs(q - .22)) * paso(5.4, 5.0, np.abs(x)), '9b98cf', som=.8)
    rombo(L, a / 2, 6.6, 1.35, 2.5)
    ribete(L, L.X, L.Y, a, b)
    return L


@pieza
def p_rodilla():
    a, b = 13., 14.
    L, f = metal('rodilla', 1610, ACERO, (a, b), .55)
    x, y = L.X - a / 2, L.Y
    L.pon(paso(-.03, .03, x + .06 * f) * .85, ACERO[1], som=.30)
    L.pon(paso(-.03, .03, -x - 2.2 + 1.2 * f) * paso(-.03, .03, x + 4.2), ACERO[3], som=.72)
    L.pon(paso(.15, .10, np.abs(x)), 'aeaacb', som=.85, met=1.)
    for c in (4.6, 8.6):
        q = y - c - np.abs(x) * .35
        L.pon(paso(.16, .10, np.abs(q)), ACERO[0], som=.08)
        L.pon(paso(.24, .19, np.abs(q - .32)), 'b4afdd', som=.8, met=1.)
    ribete(L, L.X, L.Y, a, b, .5)
    return L


@pieza
def p_bota():
    L, fib, man = cuero_liso('bota', 1620, ('0a0711', '1a1222', '2d2136', '4d3d57'), cm=(46, 40))
    # costura trasera y arrugas del cuero sobre el tobillo
    d = np.minimum(np.abs(L.U - .5), 1.) * 46
    L.pon(paso(.16, .10, d), '0a0711', som=.1)
    L.pon(paso(.10, .05, np.abs(d - .65)) * ((L.Y / .9) % 1 < .55), 'a99ad8', som=.8)
    for k, c in enumerate((27., 30.2, 33.6, 36.6)):
        q = L.Y - c - 1.3 * np.sin(L.U * 4 * np.pi + k * 1.7) - 2 * fib
        L.pon(paso(.55, .0, q) * paso(-.02, .02, q) * paso(-.12, .0, man + .2), '0a0711', som=.12)
        L.pon(paso(-.75, -.6, q) * paso(-.02, -.10, q) * paso(-.05, .05, man), '4d3d57', som=.68)
    return L


@pieza
def p_coraza():
    L, fib, man = cuero_liso('coraza', 1630, cm=(90, 9), vert=False)
    y = L.Y
    L.pon(paso(1.9, 1.7, y + .5 * fib), CUERO[1], som=.25)                   # sombra de la banda de arriba
    L.pon(paso(.9, .7, y), CUERO[0], som=.08)
    L.pon(paso(6.5, 6.7, y) * paso(7.6, 7.4, y) * paso(-.1, 0, man), CUERO[3], som=.72)
    L.pon(paso(7.75, 7.85, y), CUERO[0], som=.1)
    L.pon(paso(7.98, 8.06, y), '9d99bd', som=.75, met=1.)
    remaches(L, [(x, 5.4) for x in np.arange(3, 90, 7.)], .5)
    return L


@pieza
def p_hombrera():
    a, b = 34., 13.
    L, f = metal('hombrera', 1640, ACERO, (a, b), .55)
    x, y = L.X - a / 2, L.Y
    L.pon(paso(-.05, .05, y - 7.4 - 1.6 * f - .02 * x * x), ACERO[1], som=.30)
    L.pon(paso(-.05, .05, y - 2.2 - f) * paso(.05, -.05, y - 4.6 - 1.5 * f) * paso(.05, -.05, np.abs(x + 3) - 8 - 9 * f), ACERO[3], som=.75)
    for s in (-1, 1):                                                        # filigrana que se abre desde el centro
        L.pon(pincel(x * s, y, curva([(.4, 9.6), (3.2, 7.6), (7, 8.6), (11, 7.0), (14.5, 8.4)], 30), list(.20 * np.sin(np.linspace(.3, 3.1, 30))), .04), 'b4afdd', som=.8, met=1.)
    ribete(L, L.X, L.Y, a, b, .6)
    remaches(L, [(3, 3.2), (a - 3, 3.2)], .55)
    return L


@pieza
def p_gema():
    L, f = metal('gema', 1650, ACERO, (12, 12), .6)
    r = np.hypot(L.X - 6, L.Y - 6)
    L.pon(paso(.10, .04, np.abs(r - 5.0) - .62), 'c9c4ec', som=.7, met=1.)
    for c in (4.28, 5.72):
        L.pon(paso(.12, .07, np.abs(r - c)), ACERO[0], som=.1, met=0.)
    rombo(L, 6, 6, 2.0, 3.1)
    return L


@pieza
def p_carcaj():
    L, fib, man = cuero_liso('carcaj', 1660, cm=(38, 60))
    x, y = (L.U * 38 + 19) % 38 - 19, L.Y
    for c in (3.2, 18, 42, 56.5):                                            # abrazaderas
        q = np.abs(y - c)
        L.pon(paso(1.75, 1.65, q), CUERO[0], som=.1)
        L.pon(paso(1.45, 1.38, q), CUERO[1], som=.4)
        L.pon(paso(.16, .10, np.abs(q - 1.2)), '9d99bd', som=.8, met=1.)
    for s in (-1, 1):
        L.pon(pincel(x * s, y, curva([(0, 21.5), (3.4, 26), (1.2, 30), (3.4, 34), (0, 38.5)], 40), [.17] * 40, .05), 'b9b3e2', som=.8, met=1.)
    d = np.abs(x) / 1.3 + np.abs(y - 30) / 3.0
    L.pon(paso(1.15, 1.05, d), CUERO[0], som=.1)
    L.pon(paso(.95, .88, d), 'a565f5', som=.6)
    L.pon(paso(.95, .88, d) * (x < 0), 'd9b4ff', som=.7)
    return L


@pieza
def p_pluma():
    L = Lienzo('pluma', (3, 10), LILA[2], k=1670)
    f = L.fbm(.4, 2.2, 95, sesgo=1.2)
    L.pon(paso(-.05, -.08, f), LILA[1], som=.35)
    L.pon(paso(.12, .15, f), LILA[3], som=.7)
    L.pon(paso(.10, .06, np.abs(L.U - .06)), 'efe6ff', som=.8)
    L.pon(paso(.80, .82, L.V) * paso(.93, .92, L.V), '1d0a35', som=.2)
    return L


@pieza
def p_cara():
    """Rostro en sombra: solo se leen los ojos encendidos."""
    L = Lienzo('cara', (20, 10), '0a0718', k=1300)
    X = A.CARA_X[0] + L.U * (A.CARA_X[1] - A.CARA_X[0])
    Z = A.CARA_Z[1] - L.V * (A.CARA_Z[1] - A.CARA_Z[0])
    aa = .015
    L.brd[:] = 0
    L.som[:] = .5
    L.pon(poli(X, Z, [(-1.2, 169.4), (-.2, 169.0), (.1, 164.4), (-1.3, 163.4)], aa), '130d2a')
    for s in (1, -1):
        x, z = X * s - 4.0, Z - 166.6
        c_, s_ = np.cos(.20), np.sin(.20)
        x, z = x * c_ + z * s_, -x * s_ + z * c_
        L.pon(poli(x, z, [(-3.0, -.9), (-2.4, 1.0), (.4, 1.9), (3.4, 1.6), (3.9, .2), (1.6, -1.3), (-1.0, -1.5)], .5), '1d1144')
        r = np.hypot(x / 3.0, z / 1.35)
        L.pon(paso(1.35, .55, r) * .75, '4a1f9a')
        ojo = poli(x, z, curva([(-2.5, -.62), (-1.2, .42), (.6, .92), (2.9, .86)], 30) + curva([(2.9, .86), (1.7, -.12), (.2, -.62), (-1.3, -.86), (-2.5, -.62)], 30)[1:-1], aa)
        L.pon(ojo, 'b06bff', som=.6)
        dentro = poli(x, z, curva([(-2.0, -.55), (-1.0, .22), (.6, .66), (2.3, .68)], 30) + curva([(2.3, .68), (1.4, -.04), (.1, -.42), (-1.1, -.64), (-2.0, -.55)], 30)[1:-1], aa)
        L.pon(dentro, 'f3e8ff', som=.8)
        L.glo = np.maximum(L.glo, np.maximum(ojo, .35 * paso(1.2, .6, r)))
        L.pon(pincel(x, z, [(-2.9, -.2), (-1.0, 1.25), (1.2, 1.75), (3.6, 1.5)], [.0, .16, .18, .0], aa), '030208')
    return L


from concurrent.futures import ThreadPoolExecutor
if __name__ == '__main__':
    with ThreadPoolExecutor(6) as p:
        list(p.map(lambda f: f().guarda(), A.TAREAS))
        list(p.map(lambda q: A.png(D / ('T_Archer_%s.png' % q[0]), q[1]), (('Color', A.COLOR), ('Mascara', A.MASC), ('Luz', A.LUZ))))
    print('ATLAS_OK', A.COLOR.shape, len(A.TAREAS))
