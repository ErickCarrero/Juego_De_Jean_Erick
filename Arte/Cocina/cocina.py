"""blender -b --python-exit-code 1 -P Arte/Cocina/cocina.py [-- Pieza ...]
Utensilios, ingredientes y platos de Puerto Madera. Usa el taller y el atlas de los clientes.
Frente hacia -Y (quien cocina), derecha en +X. Origen en la base; en los utensilios de mano, en el agarre."""
import sys, math
from pathlib import Path
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D.parent / 'Clientes'))
import bpy
import taller as T
from taller import *
from atlas import ID
M = lambda n: ID[n]
W = 'Raiz'


def aro(z, R, r, m, tris=500, **q): isla([toro((0, 0, z), R, r, M(m), W, **q)], max(.18, r * .45), tris, 1)
def gota(c, r, m, tris=90): isla([eli(c, r, M(m), W)], max(.12, (r if np.isscalar(r) else min(r)) * .4), tris, 1)
def hoja(c, g, e=1.0): isla([eli(c, (1.5 * e, 3.2 * e, .35 * e), M('hierba'), W, g=g), eli(c, (.25 * e, 3.4 * e, .5 * e), M('hierba'), W, .2, g=g)], .24 * e, 130, 1)


# ------------------------------------------------ utensilios
def Tabla():
    isla([caja((0, 0, 1.5), (46, 30, 3), 1.1, M('tabla'), W), cil((18.5, 0, 1.5), 2.6, 8, .4, M('tabla'), W, resta=True, k=.6),
          toro((0, 0, 3.05), 0.1, .1, M('tabla'), W)], .55, 900, 1, lados=16)
    isla([libre(lambda p: np.maximum(np.abs(np.maximum(np.abs(p[:, 0] + 2.5) - 17.5, np.abs(p[:, 1]) - 12)) - .45, np.abs(p[:, 2] - 3) - .14), (-21, -13, 2.7), (16, 13, 3.3), M('mango'), W)], .28, 900, 0)


def Cuchillo():
    isla([cap((0, -5, 0), (0, 5, .3), 1.25, 1.45, M('mango'), W, plano=1)], .35, 300, 1, lados=6)
    for y in (-3, 0, 3): gota((0, y, 0), (1.5, .45, .45), 'dorado', 50)
    isla([caja((0, 6.8, .2), (2.2, 1.6, 3.6), .5, M('dorado'), W)], .3, 160, 1)
    def filo(p):
        t = np.clip((p[:, 1] - 7) / 21, 0, 1); al = 1.9 - 1.7 * t ** 2.6; ba = -4.3 + 3.6 * t ** 3.2
        grosor = .16 + .16 * np.clip((p[:, 2] - ba) / 3, 0, 1)
        return np.maximum(np.maximum(np.abs(p[:, 0]) - grosor, np.maximum(p[:, 2] - al, ba - p[:, 2])), np.maximum(7 - p[:, 1], p[:, 1] - 28))
    isla([libre(filo, (-.6, 6.5, -5), (.6, 28.5, 2.5), M('acero'), W)], .2, 700, 0, lados=12)


def Parrilla():
    aro(1.0, 16, 1.0, 'hierro', 500); aro(1.0, 8, .8, 'hierro', 400)
    for k in range(4):
        a = k * math.pi / 2 + .785; c, s = math.cos(a), math.sin(a)
        isla([cadena([(17.5 * c, 17.5 * s, 0), (17 * c, 17 * s, 3.2), (6 * c, 6 * s, 3.2)], [.9] * 3, M('hierro'), W)], .4, 200, 1)


def Olla():
    isla([torno([(0, 13.2), (1.5, 14.6), (15, 15), (17, 15.6)], M('cobre_olla'), W, 1.1), cil((0, 0, .8), 13.8, 1.5, .5, M('cobre_olla'), W)], .5, 2200, 1, lados=16)
    aro(17, 15.4, .8, 'dorado', 600)
    for s in (1, -1):
        isla([cadena([(15 * s, -4, 13), (19.5 * s, -3.5, 13.6), (19.5 * s, 3.5, 13.6), (15 * s, 4, 13)], [1] * 4, M('dorado'), W)], .4, 340, 1)


def Sarten():
    isla([torno([(0, 13), (.8, 14.5), (4.6, 17), (5.4, 17.4)], M('hierro'), W, 1.0), cil((0, 0, .7), 14, 1.4, .4, M('hierro'), W)], .45, 1500, 1, lados=16)
    aro(5.3, 17, .55, 'acero', 500)
    isla([cap((0, -16.5, 4.2), (0, -22, 6), 1.5, 1.1, M('acero'), W), cap((0, -21, 5.8), (0, -36, 9), 1.5, 1.9, M('mango'), W, .4)], .4, 420, 1, lados=8)


def Cuchara():
    """Agarre en el origen; la pala cae hacia delante y abajo."""
    isla([cap((0, -3, 3), (0, 15, -17), .95, .8, M('tabla'), W), eli((0, 17.5, -19.6), (3.6, 4.6, 1.7), M('tabla'), W, 1.2, g=(-48, 0, 0)), eli((0, 17.6, -18.6), (2.6, 3.4, 1.4), M('mango'), W, .4, g=(-48, 0, 0), resta=True)], .35, 700, 1, lados=8)


def Espatula():
    isla([cap((0, -4, 3), (0, 5, -5), 1.4, 1.2, M('mango'), W)], .4, 200, 1); isla([cap((0, 5, -5), (0, 13, -14), .6, .6, M('acero'), W)], .3, 140, 1)
    isla([caja((0, 17, -16.6), (8.4, 10, .6), .28, M('acero'), W, g=(-20, 0, 0))] + [caja((x, 17, -16.6), (.9, 6, 3), .2, M('acero'), W, .3, g=(-20, 0, 0), resta=True) for x in (-2.4, 0, 2.4)], .28, 520, 0)


def Jarra():
    isla([cil((0, 0, 2.2), 11.5, 4.4, 1.2, M('grafito'), W)], .6, 420, 1); aro(4.6, 10.6, .8, 'dorado', 400)
    isla([cadena([(12.6, 0, 30), (19.5, 0, 28), (19, 0, 14), (11, 0, 9)], [1.5] * 4, M('grafito'), W)], .55, 380, 1)
    aro(36, 14.6, .7, 'acero', 500)
    isla([torno([(4.5, 9), (12, 10.4), (35.8, 14.6)], M('agua'), W, .9)], .55, 1900, 1, ranura=1)
    for z in (13, 19, 25): isla([caja((-3, -(9.4 + (z - 4.5) * .178) - .25, z), (4, .3, .5), .1, M('loza'), W)], .2, 40, 0)


def Tapa():
    isla([cil((0, 0, 1.2), 15, 2.4, .9, M('grafito'), W), cil((0, 0, 3.4), 6, 3, 1, M('grafito'), W, 1)], .6, 500, 1); gota((0, 0, 5.4), (2.6, 2.6, 1.4), 'dorado', 160)


def Aspas():
    isla([cap((0, 0, 0), (0, 0, 4), 1.1, .8, M('acero'), W)], .35, 160, 1)
    for k in range(4):
        a = k * math.pi / 2; c, s = math.cos(a), math.sin(a); z = 5 if k % 2 else 1.8
        isla([cadena([(0, 0, 3), (4 * c, 4 * s, 3), (7.4 * c, 7.4 * s, z)], [.7, .62, .2], M('acero'), W, .3)], .24, 160, 0)


# ------------------------------------------------ ingredientes
def Hongo():
    isla([cap((0, 0, 0), (.8, 0, 9), 2.6, 1.9, M('tallo'), W, .6)], .5, 320, 1)
    def somb(p):
        r = np.hypot(p[:, 0] - .8, p[:, 1]); z = p[:, 2] - 8.4
        return np.maximum((np.sqrt((r / 8.4) ** 2 + (np.maximum(z, 0) / 7) ** 2) - 1) * 7, np.maximum(-z - .8 + .25 * np.cos(np.arctan2(p[:, 1], p[:, 0] - .8) * 12), -((np.sqrt((r / 7.2) ** 2 + (np.maximum(z + 1, 0) / 3.2) ** 2) - 1) * 4)))
    isla([libre(somb, (-9, -9.5, 6.5), (10.5, 9.5, 17), M('hongo'), W)], .4, 1300, 1, lados=9)
    for k in range(7):
        a = 2.4 * k; r = 2 + k * .72; gota((.8 + r * math.cos(a), r * math.sin(a), 8.4 + 7 * math.sqrt(max(.04, 1 - (r / 8.4) ** 2))), .95 - .05 * k, 'punto_luz', 70)


def Huevo():
    isla([libre(lambda p: (np.sqrt((p[:, 0] ** 2 + p[:, 1] ** 2) / (6.3 - .10 * (p[:, 2] - 8)) ** 2 + ((p[:, 2] - 8) / 8.2) ** 2) - 1) * 6.4 + .25 * np.sin(p[:, 2] * 1.6 + 2 * np.sin(np.arctan2(p[:, 1], p[:, 0]) * 3)), (-8, -8, -.6), (8, 8, 17), M('loza'), W)], .45, 1100, 1, lados=9)
    for k in range(9): a = 2.4 * k; z = 3 + 1.3 * k; r = 6.1 * math.sqrt(max(.05, 1 - ((z - 8) / 8.2) ** 2)); gota((r * math.cos(a), r * math.sin(a), z), 1.0 + .3 * (k % 3), 'musgo', 80)


def Brasa():
    rel = lambda p: .55 * np.sin(p[:, 0] * .9 + 1) * np.sin(p[:, 1] * .8) * np.sin(p[:, 2] * .85 + 2)
    isla([eli((0, 0, 6.6), (7.2, 6.6, 6.4), M('brasa'), W), eli((4, 2, 9), (4, 4, 3.6), M('brasa'), W)], .5, 1000, 1, lados=9, relieve=rel)
    isla([eli((0, 0, 6.7), (6.9, 6.3, 6.3), M('brasa_viva'), W, relieve=None) if False else eli((0, 0, 6.7), (6.95, 6.35, 6.2), M('brasa_viva'), W)], .5, 700, 1)
    isla([cadena([(1, 0, 12.4), (1.6, .4, 15.5), (3.4, .6, 17)], [.9, .6, .3], M('tallo'), W)], .3, 120, 1); hoja((4.6, 1, 16.6), (12, 20, -60), 1.1)


def TrozoHongo():
    isla([eli((0, 0, 1.6), (4.6, 1.05, 2.9), M('hongo'), W, .3), libre(lambda p: p[:, 2] - 1.4, (-6, -3, -2), (6, 3, 1.4), 0, W, .3, resta=True), cap((0, 0, -1.8), (0, 0, 1.8), .95, .85, M('tallo'), W, .3, plano=1)], .28, 260, 1)
def TrozoHuevo():
    isla([eli((0, 0, .9), (4.4, 4, 1.05), M('loza'), W, .6), eli((.4, 0, 1.5), (2.1, 2.1, 1.6), M('yema'), W, .3)], .3, 300, 1)
def TrozoBrasa():
    isla([caja((0, 0, 1.7), (4.4, 3.8, 3.4), .9, M('carne'), W, g=(8, 12, 20))], .4, 160, 1); isla([caja((0, 0, 1.8), (4.0, 3.9, 1.1), .4, M('brasa_viva'), W, g=(8, 12, 20))], .3, 130, 1)


# ------------------------------------------------ en el fuego y en la jarra
def Caldo():
    isla([cil((0, 0, 0), 14, 1.4, .5, M('crema'), W)], .5, 700, 1, lados=9, relieve=lambda p: .12 * np.sin(p[:, 0] * .9) * np.sin(p[:, 1] * .8))
    for k in range(6): a = 2.4 * k; r = 3 + 1.5 * k; isla([eli((r * math.cos(a), r * math.sin(a), .7), (2.4, 1.6, .6), M('hongo'), W, g=(0, 0, 50 * k))], .3, 90, 1)
    for k in range(5): a = 2.4 * k + 1; r = 2.5 + 1.9 * k; hoja((r * math.cos(a), r * math.sin(a), .9), (0, 8, 70 * k), .55)
def Revuelto():
    isla([cil((0, 0, .9), 12.6, 1.7, .8, M('tortilla'), W)], .42, 900, 1, lados=9, relieve=lambda p: .5 * np.sin(p[:, 0] * .55 + 1) * np.sin(p[:, 1] * .6) + .8 * np.sin(np.arctan2(p[:, 1], p[:, 0]) * 5) * (np.hypot(p[:, 0], p[:, 1]) / 12.6) ** 4)
    for k in range(6): a = 2.4 * k; r = 2.5 + 1.4 * k; isla([eli((r * math.cos(a), r * math.sin(a), 1.75), (2.2, 1.5, .35), M('tostado'), W, g=(0, 0, 70 * k))], .25, 80, 1)
def _asado(z=0):
    isla([eli((0, 0, 4.6 + z), (10, 7.2, 4.7), M('carne'), W), eli((-5, 1, 5 + z), (6, 6, 4.4), M('tostado'), W, 2)], .5, 1100, 1, lados=8, relieve=lambda p: .3 * np.sin(p[:, 0] * .8) * np.sin(p[:, 1] * .9))
    isla([cap((9, 0, 5 + z), (16.5, 0, 6.6 + z), 1.25, 1.1, M('loza'), W), eli((17.4, 1.2, 6.8 + z), 1.7, M('loza'), W, .5), eli((17.4, -1.2, 6.8 + z), 1.7, M('loza'), W, .5)], .35, 320, 1)
    for x in (-5.5, -1.5, 2.5, 6): isla([cadena([(x - 1.4, -5.2, 7.2 + z), (x, 0, 9.35 + z - .015 * x * x), (x + 1.4, 5.2, 7.2 + z)], [.42, .55, .42], M('brasa_viva'), W)], .26, 180, 1)
def Asado(): _asado()
def _jugo(m):
    isla([torno([(5, 8.1), (12, 9.6), (30, 13)], M(m), W, 0)], .6, 700, 1, lados=9)
    isla([eli((0, 0, 30), (12.6, 12.6, 1.1), M('espuma'), W)], .5, 300, 1, relieve=lambda p: .35 * np.sin(p[:, 0] * 1.1) * np.sin(p[:, 1] * 1.2))
def Jugo0(): _jugo('jugo_azul')
def Jugo1(): _jugo('jugo_solar')
def Jugo3(): _jugo('jugo_brasa')


# ------------------------------------------------ platos servidos
def _loza(R=14.5):
    isla([torno([(0, R * .55), (.8, R * .62), (1.6, R * .93), (2.6, R)], M('loza'), W, .7), cil((0, 0, .5), R * .6, .9, .3, M('loza'), W)], .38, 1000, 1, lados=12); aro(2.5, R - .1, .38, 'loza_borde', 460)
def _pajita(x, y, z, m='pano'): isla([cadena([(x, y, z), (x + 2.6, y + 1, z + 13), (x + 6, y + 1.4, z + 15.4)], [.55] * 3, M(m), W)], .26, 220, 1)
def _rueda(c, g):
    isla([cil(c, 3.8, .9, .3, M('citrico'), W, g=g)], .3, 260, 1); isla([cil(c, 3.1, 1.15, .2, M('yema'), W, g=g)], .28, 200, 1)


def Plato0():
    """Brillo azul: copa alta con luz propia."""
    isla([cil((0, 0, .6), 5.6, 1.2, .5, M('loza'), W), cap((0, 0, 1), (0, 0, 4), 1.5, 1.1, M('agua'), W, .8)], .35, 400, 1)
    isla([torno([(4, 2), (6, 4.2), (12, 4.6), (18, 5.8), (21, 6.3)], M('jugo_azul'), W, 0)], .4, 800, 1); isla([torno([(3.6, 2.6), (6, 4.8), (12, 5.2), (18, 6.4), (25, 7.6)], M('agua'), W, .7)], .4, 1300, 1, ranura=1)
    isla([eli((0, 0, 21.4), (6.2, 6.2, 1.6), M('espuma'), W), eli((2, 1, 22.8), (3, 3, 1.8), M('espuma'), W), eli((-2, -1, 22.5), (2.8, 2.6, 1.6), M('espuma'), W)], .4, 420, 1)
    isla([eli((-7.2, -1, 26), (4.6, 1.0, 3.2), M('hongo'), W, .3, g=(0, -18, 0)), cap((-6.6, -1, 20), (-7.2, -1, 25), .9, .9, M('tallo'), W, .4)], .3, 320, 1)
    for i in range(4): gota((3.6 * math.cos(i * 1.7), 3.6 * math.sin(i * 1.7) - .5, 8 + i * 3), .7, 'punto_luz', 60)
    _pajita(2, 1.5, 12)


def Plato1():
    """Malteada solar: vaso de fuente con crema."""
    isla([cil((0, 0, .7), 6, 1.4, .5, M('loza'), W)], .35, 300, 1); isla([torno([(1.6, 3.6), (8, 4.4), (20, 6.2)], M('jugo_solar'), W, 0)], .4, 760, 1); isla([torno([(1.2, 4.2), (8, 5), (22, 7)], M('agua'), W, .7)], .4, 1200, 1, ranura=1)
    isla([cadena([(6 * math.cos(t) * (1 - t / 15.5), 6 * math.sin(t) * (1 - t / 15.5) * 1, 20.4 + t * .66) for t in np.linspace(0, 14, 34)], [2.5 - 1.9 * i / 33 for i in range(34)], M('espuma'), W, .9)], .4, 1100, 1)
    gota((0, 0, 31), 1.9, 'salsa', 200); isla([cadena([(0, 0, 32.4), (.8, 0, 34.6), (2.2, 0, 35.6)], [.25] * 3, M('hierba'), W)], .18, 70, 0)
    isla([cap((4.4, 3, 18), (8, 4.6, 32), 1.25, 1.25, M('tostado'), W)], .35, 260, 1); _pajita(-3.4, 1.5, 14, 'loza_borde')
    for k in range(6): a = 2.4 * k; gota((4.6 * math.cos(a), 4.6 * math.sin(a), 22.6 + .4 * k), .55, 'yema', 40)


def Plato3():
    """Sol de brasa: vaso corto sobre platillo, con una brasa encendida."""
    _loza(10.5)
    isla([torno([(2, 5.4), (14, 6.6)], M('jugo_brasa'), W, 0)], .4, 700, 1); isla([torno([(1.4, 6), (17, 7.6)], M('agua'), W, .7)], .4, 1100, 1, ranura=1)
    isla([caja((1.8, -1.6, 14.4), (4.6, 4.6, 4.6), .8, M('agua'), W, g=(16, 22, 30))], .4, 160, 1, ranura=1)
    isla([eli((-1.8, 1.4, 15.4), (3.1, 2.8, 2.7), M('brasa_viva'), W)], .35, 260, 1, relieve=lambda p: .35 * np.sin(p[:, 0] * 2) * np.sin(p[:, 1] * 2.1)); isla([eli((-1.8, 1.4, 15.9), (2.9, 2.6, 2.5), M('brasa'), W)], .35, 220, 1, relieve=lambda p: .6 * np.sin(p[:, 0] * 2.3 + 1) * np.sin(p[:, 1] * 2.1) + .15)
    _rueda((7.4, -1, 17.6), (70, 0, 20)); hoja((2.4, 3.6, 17.4), (30, 0, 30), .8); _pajita(0, 3.4, 10, 'grafito')
    for k in range(3): gota((8.2 * math.cos(k * .5 + 3.6), 8.2 * math.sin(k * .5 + 3.6), 3), .9, 'citrico', 60)


def Plato4():
    """Crema de polilla en cuenco hondo."""
    _loza(15)
    isla([torno([(1, 6), (2.4, 8.4), (6, 11.4), (9.4, 12.6)], M('loza'), W, .9), cil((0, 0, 1.6), 6.4, 1.4, .4, M('loza'), W)], .42, 1300, 1, lados=12); aro(9.4, 12.2, .55, 'loza_borde', 500)
    isla([cil((0, 0, 7.4), 11.3, 1.4, .4, M('crema'), W)], .42, 600, 1, lados=8, relieve=lambda p: .16 * np.sin(np.hypot(p[:, 0], p[:, 1]) * 1.2 + np.arctan2(p[:, 1], p[:, 0])))
    for k in range(4): a = 1.2 + .62 * k; isla([eli((5.2 * math.cos(a), 5.2 * math.sin(a), 9), (3.4, .85, 2.4), M('hongo'), W, .3, g=(24, 0, math.degrees(a) + 90)), cap((5.0 * math.cos(a), 5.0 * math.sin(a), 7.6), (5.2 * math.cos(a), 5.2 * math.sin(a), 9), .8, .8, M('tallo'), W, .3)], .28, 260, 1)
    isla([cadena([(6.4 * math.cos(t), 6.4 * math.sin(t) - .5, 8.3) for t in np.linspace(3.3, 5.6, 9)], [.35, .5, .6, .7, .6, .5, .5, .4, .3], M('jugo_azul'), W)], .24, 240, 1)
    hoja((-2, -1.6, 8.7), (6, 0, 40), .8); hoja((0, -2.6, 8.8), (0, 10, -30), .7)
    isla([cap((9, -10, 3.4), (16, -4, 10.6), .55, .75, M('acero'), W)], .3, 200, 1)


def Plato5():
    """Tortilla doblada con salsa."""
    _loza(16)
    isla([libre(lambda p: np.maximum((np.sqrt((p[:, 0] / 12.2) ** 2 + ((p[:, 1] + 4.5) / 10.2) ** 2 + ((p[:, 2] - 3) / 4.6) ** 2) - 1) * 4.6, -p[:, 1] - 4.8), (-13, -6, .5), (13, 7, 8.4), M('tortilla'), W), cap((-9.6, -4.4, 3.4), (9.6, -4.4, 3.4), 1.9, 1.9, M('yema'), W, 1.2)], .42, 1300, 1, lados=9, relieve=lambda p: .28 * np.sin(p[:, 0] * .8) * np.sin(p[:, 1] * .9))
    for x, y, a in ((-5, 1, 30), (1, 2.6, -20), (6, .6, 50), (-1, -1.5, 10)): isla([eli((x, y, 3 + 4.6 * math.sqrt(max(.05, 1 - (x / 12.2) ** 2 - ((y + 4.5) / 10.2) ** 2))), (2.3, 1.3, .35), M('tostado'), W, g=(0, 0, a))], .24, 90, 1)
    z = lambda x, y: 3.35 + 4.6 * math.sqrt(max(.03, 1 - (x / 12.2) ** 2 - ((y + 4.5) / 10.2) ** 2))
    isla([cadena([(x, y, z(x, y)) for x, y in [(-8 + 1.25 * i, 2.2 if i % 2 else -2.6) for i in range(14)]], [.42] * 14, M('salsa'), W)], .24, 620, 1)
    for k, (x, y) in enumerate(((-9, -9.6), (-6.4, -11), (-10.6, -7), (-7.6, -8.2))): hoja((x, y, 3.2 + .4 * (k % 2)), (8, 10, 50 * k), 1.05)
    for x, y in ((8, -9.4), (10.6, -7.4), (6, -11)): isla([eli((x, y, 3.6), 1.7, M('salsa'), W)], .32, 130, 1)
    for k in range(6): gota((-4 + 1.7 * k, .4 * (-1) ** k, z(-4 + 1.7 * k, 0) + .3), .42, 'hierba', 40)


def Plato6():
    """Asado fundidor sobre plancha de hierro."""
    isla([libre(lambda p: np.maximum((np.sqrt((p[:, 0] / 17) ** 2 + (p[:, 1] / 11.5) ** 2) - 1) * 12, np.abs(p[:, 2] - 1) - 1), (-18, -13, -.2), (18, 13, 2.2), M('tabla'), W)], .45, 700, 1, lados=14)
    isla([libre(lambda p: np.maximum(np.abs((np.sqrt((p[:, 0] / 14.6) ** 2 + (p[:, 1] / 9.4) ** 2 + (np.minimum(p[:, 2] - 4.6, 0) / 9) ** 2) - 1) * 10) - .45, p[:, 2] - 4.2), (-16, -11, 1), (16, 11, 4.4), M('hierro'), W), libre(lambda p: np.maximum((np.sqrt((p[:, 0] / 13.6) ** 2 + (p[:, 1] / 8.6) ** 2) - 1) * 9, np.abs(p[:, 2] - 2.3) - .5), (-15, -10, 1.6), (15, 10, 3), M('hierro'), W)], .42, 900, 1)
    _asado(2.4)
    _rueda((-9.4, -6.4, 4.6), (24, 0, 0)); _rueda((-5.4, -7.8, 4.4), (18, 14, 0)); hoja((4, -7.6, 4.6), (0, 0, 70), 1.2); hoja((7.6, -6.6, 4.8), (10, 0, 110), 1.1)
    for k in range(5): gota((-1 + 1.7 * k, 7.4 + .3 * (k % 2), 4), 1.35, 'yema', 90)
    isla([cadena([(-6, -3.6, 9.2), (-3, -4.8, 9.4), (0, -4.6, 9.8), (3.6, -5, 9), (6, -4.8, 7.6)], [.6, .8, .7, .8, .5], M('salsa'), W, .6)], .3, 260, 1)


LISTA = [Tabla, Cuchillo, Parrilla, Olla, Sarten, Cuchara, Espatula, Jarra, Tapa, Aspas, Hongo, Huevo, Brasa, TrozoHongo, TrozoHuevo, TrozoBrasa, Caldo, Revuelto, Asado, Jugo0, Jugo1, Jugo3,
         Plato0, Plato1, Plato3, Plato4, Plato5, Plato6]
if __name__ == '__main__':
    pedidos = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    (D / 'FBX').mkdir(exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.unit_settings.scale_length = .01
    for f in LISTA:
        if pedidos and f.__name__ not in pedidos: continue
        T.limpiar(); f()
        r = [T.material('M_Puerto', D.parent / 'Clientes')] + ([T.cristal('M_Pecera')] if any(T.SUPER) else [])
        r[0].name = 'M_Puerto'; r[-1].name = 'M_Pecera' if len(r) > 1 else 'M_Puerto'
        o = T.objeto('SM_C_' + f.__name__, r, None, max(3, max(v[2] for v in T.VERTS)), 9)
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
        bpy.ops.export_scene.fbx(filepath=str(D / 'FBX' / (o.name + '.fbx')), use_selection=True, object_types={'MESH'}, bake_anim=False, mesh_smooth_type='FACE', use_mesh_modifiers=False, colors_type='LINEAR', prioritize_active_color=True)
        for m in r: m.name = 'viejo'
        o['pieza'] = f.__name__; o.hide_render = True   # que no tape la oclusion de la siguiente
    # Bodegon para revisar
    obs = [o for o in bpy.data.objects if 'pieza' in o]
    for o in obs: o.hide_render = False
    for i, o in enumerate(obs): o.location = ((i % 7) * 44 - 132, 0, -(i // 7) * 52); o.rotation_euler = (math.radians(24), 0, math.radians(18))
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_EEVEE'; sc.render.resolution_x, sc.render.resolution_y = 1540, 1100; sc.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.25, .30, .38, 1)
    from mathutils import Vector
    for p, e in (((-300, -500, 500), 3.4), ((500, -300, 200), 1.6)):
        l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'SUN')); l.data.energy = e; l.rotation_euler = (-Vector(p)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(l)
    c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); c.data.type = 'ORTHO'; c.data.ortho_scale = 310; c.data.clip_end = 5000; c.location = (0, -1000, -66); c.rotation_euler.x = math.pi / 2; sc.collection.objects.link(c); sc.camera = c
    sc.render.filepath = str(D / 'bodegon.png'); bpy.ops.render.render(write_still=True)
    if not pedidos: bpy.ops.wm.save_as_mainfile(filepath=str(D / 'Cocina.blend'), compress=True)
    print('COCINA_OK', len(obs))
