"""Visitas humanas (Rosa, Ramon, Pia, Noa) y mascotas (Perro, Gato, Pompon, Globito, Guijarro). Frente hacia -Y, izquierda en +X.
Las personas se modelan a 172 cm y al final se estiran con talla(): asi cada una tiene su cuerpo y su esqueleto."""
import sys
from pathlib import Path
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent / 'Clientes')); sys.path.insert(0, str(AQUI))
import taller as T
from taller import *
import modelos as MO
from modelos import huesos, mano, ojo, sonrisa, grito, cara, falda, suelo
from atlas_v import ID
M = lambda n: ID[n]
MO.M = M   # las piezas de cara y mano usan el atlas de las visitas


def talla(E, h=1.0, w=1.0, c=1.0, z0=142.0, baja=5.0):
    """Estira el cuerpo por debajo del cuello (h alto, w ancho) y escala la cabeza c por separado."""
    def f(p):
        x, y, z = p; t = max(0, min(1, (z - z0 + 4) / 8)); t = t * t * (3 - 2 * t); k = w * (1 - t) + c * t
        if z < z0 - 8: k = w
        # El cuello se acorta: la cabeza baja y lo que hay entre hombros y barbilla se comprime.
        zz = z - baja * max(0, min(1, (z - 138) / 12))
        return (x * k, y * k, zz * h if zz < z0 else z0 * h + (zz - z0) * c)
    VERTS[:] = [f(p) for p in VERTS]
    return {n: (f(a), f(b), p) for n, (a, b, p) in E.items()}


def lentes(m='laton', vidrio=None, r=4.6):
    for s in (1, -1):
        isla([toro((5.6 * s, -15.6, 165.5), r, .55, M(m), 'Cabeza', g=(90, 0, 8 * s))], .4, 300, 1)
        if vidrio: isla([eli((5.6 * s, -15.4, 165.5), (r, .9, r), M(vidrio), 'Cabeza', g=(0, 0, 8 * s))], .5, 160, 1)
        isla([cadena([(10 * s, -14.6, 166), (13 * s, -8, 166.5), (13.2 * s, 1, 165)], [.5] * 3, M(m), 'Cabeza')], .4, 110, 1)
    isla([cadena([(-1.6, -16.4, 166), (0, -16.8, 166.8), (1.6, -16.4, 166)], [.5] * 3, M(m), 'Cabeza')], .35, 70, 1)


def cabeza(piel, cejas, nariz=1.0, mandibula=1.0, mejillas=True, pestana=False, papada=0.0, iris='iris', r=3.5, dz=0.0):
    """Craneo, mandibula, orejas, nariz, ojos, cejas y boca."""
    p = M(piel); q = [eli((0, 0, 167), (12.6, 13.6, 14), p, 'Cabeza', 5), eli((0, -4.5, 157), (9.6 * mandibula, 9.6, 8.6), p, 'Cabeza', 6), eli((0, -9, 152.6), (4.6 * mandibula, 4.6, 3.6), p, 'Cabeza', 5)]
    for s in (1, -1): q += [eli((6.4 * s, -10.2, 159.5), (4.6, 3.8, 3.8), p, 'Cabeza', 4), eli((12.9 * s, .5, 163.5), (2, 3.3, 4.3), p, 'Cabeza', 1.4, g=(0, 0, 18 * s)), cap((2.6 * s, -13.6, 170.3), (8.6 * s, -11.4, 170.4), 1.5, 1.2, p, 'Cabeza', 3), eli((5.4 * s, -15.6, 165), 3.0, p, 'Cabeza', 2.4, resta=True)]
    q += [cap((0, -13.8, 166.5), (0, -16.2, 161.4), 1.5 * nariz, 2.2 * nariz, p, 'Cabeza', 2.4), eli((1.7 * nariz, -14.9, 160.8), 1.35 * nariz, p, 'Cabeza', 1.4), eli((-1.7 * nariz, -14.9, 160.8), 1.35 * nariz, p, 'Cabeza', 1.4)]
    if papada: q.append(eli((0, -5, 149.5), (8.6, 7.6, 4 + 2 * papada), p, 'Cabeza', 5))
    isla(q, .72, 3000, 2, lados=16)
    isla([cap((0, 1.5, 136), (0, .5, 154), 6.0, 6.0, p, 'Cuello')], .9, 320, 1, lados=12)
    for s in (1, -1):
        ojo((5.3 * s, -12.0, 165), r, s, iris=iris, parpado=piel, ri=.60)
        isla([cadena([(2.4 * s, -14.7, 170.6 + dz), (5.8 * s, -14.6, 171.9 + dz), (9.3 * s, -12.0, 170.6 + dz)], [.75, .95, .5], M(cejas), 'Cabeza')], .4, 170, 1)
        if mejillas: isla([eli((7.6 * s, -13.5, 159.6), (2.3, 1.0, 1.5), M('rubor'), 'Cabeza', g=(0, 0, 32 * s))], .4, 90, 1)
        if pestana: isla([cadena([(6.2 * s, -15.6, 167.7), (8.6 * s, -14.1, 167.8), (10.4 * s, -12.6, 168.9)], [.35, .5, .25], M('ojo_negro'), 'Cabeza')], .3, 70, 1)
    sonrisa((0, -14.4, 156.6), 3.5, .6, .28); grito((0, -13.2, 155.9), (2.7, 1.8, 2.4))


HUESOS = lambda extra=(): huesos(88, 100, 116, (0, 0, 139), (0, 0, 149), (0, 0, 182), (17, 0, 133), (24, 2.5, 109), (27, -4, 87), (28, -6, 77), (8.6, 0, 88), (9.2, -1.2, 48), (9.2, 2.2, 9), (9.2, -14, 2),
                                  cara((5.3, -12.0, 165), 3.5, (0, -14.4, 156.6), (0, -13.2, 155.9)) + [('Carga', (0, -36, 109), (0, -36, 115), 'Pecho'), ('Mascara', (0, -10, 157), (0, -20, 157), 'Cabeza')] + list(extra))
TRONCO = lambda p: 'Cadera' if p[2] < 97 else {'Cadera': .5, 'Torso': .5} if p[2] < 102 else 'Torso' if p[2] < 114 else 'Pecho'


def brazos(manga, piel, corta=False, r=1.0, puno=None):
    for s, l in ((1, 'I'), (-1, 'D')):
        if corta:
            isla([cap((14.5 * s, 0, 133.5), (21.6 * s, 1.6, 116.5), 6.6 * r, 6.9 * r, M(manga), 'Brazo' + l)], .85, 420, 2, lados=16)
            isla([cap((19 * s, 1.2, 121), (24 * s, 2.5, 109), 4.3 * r, 4.0 * r, M(piel), 'Brazo' + l), cap((24 * s, 2.5, 109), (27 * s, -4, 87), 4.1 * r, 3.0 * r, M(piel), 'Ante' + l)], .75, 620, 2, lados=14)
        else:
            isla([cap((14.5 * s, 0, 133.5), (24 * s, 2.5, 109), 6.6 * r, 5.4 * r, M(manga), 'Brazo' + l), cap((24 * s, 2.5, 109), (26.8 * s, -3.4, 89), 5.4 * r, 4.6 * r, M(manga), 'Ante' + l)], .85, 860, 2, lados=16)
            isla([toro((26.7 * s, -3.2, 89.6), 4.2 * r, 1.15, M(puno or manga), 'Ante' + l, g=(16, -8 * s, 0), plano=1.7)], .55, 220, 1)
        isla([cap((26.6 * s, -2.9, 91), (27.2 * s, -4.4, 86), 3.0 * r, 2.8 * r, M(piel), 'Ante' + l)] + mano('Mano' + l, (27.2 * s, -4.4, 86.5), (.08 * s, -.22, -1), 4.9 * r, M(piel), s, 4, .42), .46, 980, 1, lados=14)


def piernas(tela, r=1.0, largo=10, piel=None):
    for s, l in ((1, 'I'), (-1, 'D')):
        if largo < 40: isla([cap((8.0 * s, 0, 90), (9.2 * s, -1.2, 48), 8.6 * r, 6.4 * r, M(tela), 'Muslo' + l), cap((9.2 * s, -1.2, 48), (9.2 * s, 1.6, largo + 4), 6.4 * r, 5.8 * r, M(tela), 'Pierna' + l)], 1, 900, 2, lados=18)
        else:
            isla([cap((8.0 * s, 0, 90), (9.0 * s, -.8, largo), 8.8 * r, 8.4 * r, M(tela), 'Muslo' + l, 3), libre(lambda p: p[:, 2] - largo, (-40, -40, 20), (40, 40, largo), resta=True, k=.8)], .95, 620, 2, lados=18)
            isla([cap((9.0 * s, -.6, largo + 6), (9.2 * s, -1.2, 48), 5.8 * r, 4.9 * r, M(piel), 'Muslo' + l), cap((9.2 * s, -1.2, 48), (9.2 * s, 3.2, 32), 4.9 * r, 5.0 * r, M(piel), 'Pierna' + l), cap((9.2 * s, 3.2, 32), (9.2 * s, 2.2, 8), 5.0 * r, 3.2 * r, M(piel), 'Pierna' + l)], .8, 760, 2, lados=14)


def zapatos(m, suela='suela', cana=0, r=1.0, tapa=None):
    for s, l in ((1, 'I'), (-1, 'D')):
        x = 9.2 * s
        isla([eli((x, -9, 4.8), (5.2 * r, 9.2 * r, 4.6), M(m), 'Pie' + l, 3), eli((x, 2, 5.8), (4.7 * r, 6.2, 5.8), M(m), 'Pie' + l, 3), suelo(40)] + ([cap((x, 2, 8), (x, 1.6, cana), 5.4 * r, 6.6 * r, M(m), 'Pierna' + l, 2)] if cana else []), .65, 760, 2, lados=13)
        isla([libre(lambda p, x=x: np.maximum(np.minimum(np.hypot((p[:, 0] - x) / (5.7 * r), (p[:, 1] + 8.6) / (10 * r)), np.hypot((p[:, 0] - x) / (5.2 * r), (p[:, 1] - 2) / 7)) * 5.6 - 5.6, np.abs(p[:, 2] - 1) - 1.1), (x - 8, -21, -1), (x + 8, 11, 3), M(suela), 'Pie' + l)], .55, 260, 1)
        if cana: isla([toro((x, 1.6, cana), 6.3 * r, 1.4, M(tapa or m), 'Pierna' + l, plano=1.6)], .6, 260, 1)


def tronco(m, perfil, sy=.68, extra=(), tris=2400, w=TRONCO, onda=None):
    isla([torno(perfil, M(m) if isinstance(m, str) else m, w, 0, sy=sy, onda=onda, k=3)] + list(extra), 1, tris, 3, lados=20)


# ---------------------------------------------------------------- Rosa, abuela de vestido y rebeca
def rosa():
    E = HUESOS([('Bolso', (24.5, -8, 92), (24.5, -8, 74), 'AnteI')])
    cabeza('piel1', 'cana', .95, 1.02, papada=.8, r=3.5)
    # Pelo recogido en mono
    pelo = [eli((0, 3.4, 170.5), (14.2, 13.4, 13), M('cana'), 'Cabeza', 3), eli((8, -8.4, 177), (7, 6, 4.6), M('cana'), 'Cabeza', 3), eli((-7, -8.8, 177.4), (7.6, 6, 4.4), M('cana'), 'Cabeza', 3), eli((0, -9.8, 162), (12.4, 9, 13), resta=True, k=2)]
    for s in (1, -1): pelo.append(eli((12.4 * s, -1.5, 168), (3.4, 5.4, 6), M('cana'), 'Cabeza', 3))
    isla(pelo, .8, 1500, 2, lados=13, relieve=lambda p: .35 * np.sin(p[:, 0] * 1.5 + p[:, 1] * .5))
    isla([eli((0, 9.5, 184), (8.6, 8.2, 7.4), M('cana'), 'Cabeza', 2)], .7, 620, 1, lados=9, relieve=lambda p: .4 * np.sin(np.arctan2(p[:, 0], p[:, 1] - 9.5) * 3 + p[:, 2] * .8)); isla([toro((0, 8.6, 178.4), 6, 1.3, M('cinta'), 'Cabeza', g=(-14, 0, 0))], .6, 260, 1)
    lentes('laton', r=4.9)
    for s in (1, -1): isla([eli((13.6 * s, .2, 158), 1.35, M('perla'), 'Cabeza')], .35, 80, 1)
    # Vestido con vuelo y rebeca abierta
    ond = lambda a, z: np.clip((86 - z) / 46, 0, 1) * (1.5 * np.sin(a * 8) + .7 * np.sin(a * 13 + 1)); f = falda(38, 94, tope=.86, ancho=10); w = lambda p: f(p) if p[2] < 94 else TRONCO(p)
    isla([torno([(36, 24), (50, 23), (68, 21.5), (84, 20.5), (98, 18.6), (112, 19.2), (124, 18.6), (132, 15.6), (138, 9)], M('vestido'), w, 0, sy=.78, onda=ond), eli((0, -8.5, 120), (15.5, 8.6, 8.5), M('vestido'), 'Pecho', 5), torno([(32, 22.4), (50, 21), (72, 18)], 0, w, 0, sy=.78, onda=ond, resta=True, k=.6)], 1, 3300, 2, lados=22)
    def abierta(p): return np.maximum(np.abs(p[:, 0]) - 5.5 - np.clip(124 - p[:, 2], 0, 60) * .07, p[:, 1] + 2)
    isla([torno([(76, 23.4), (88, 22.6), (100, 20.6), (114, 21), (126, 20), (134, 16.6), (139, 10.4)], M('rebeca'), lambda p: 'Cadera' if p[2] < 90 else TRONCO(p), 0, sy=.79, k=3), eli((0, -9, 120), (17, 9.6, 9.6), M('rebeca'), 'Pecho', 5), libre(abierta, (-14, -40, 60), (14, 0, 150), resta=True, k=1), torno([(70, 22), (88, 21.2), (100, 19.2), (114, 19.6), (126, 18.6), (133, 15)], 0, 'Torso', 0, sy=.78, resta=True, k=.6)], .95, 2600, 2, lados=15)
    for z in (92, 102, 112): isla([eli((8.4, -15.2 - (2.8 if z > 108 else 0), z), (1.2, .8, 1.2), M('perla'), TRONCO((0, 0, z)))], .35, 60, 1)
    isla([toro((0, -1.6, 137), 8.6, 1.0, M('perla'), 'Pecho', g=(20, 0, 0))], .5, 360, 1, relieve=lambda p: .42 * np.cos(np.arctan2(p[:, 0], p[:, 1]) * 26))
    brazos('rebeca', 'piel1', r=1.06, puno='rebeca')
    for s, l in ((1, 'I'), (-1, 'D')): isla([cap((8.4 * s, 0, 56), (9.2 * s, -1, 46), 6, 5.4, M('medias'), 'Muslo' + l), cap((9.2 * s, -1, 46), (9.2 * s, 2.2, 8), 5.4, 3.8, M('medias'), 'Pierna' + l)], .85, 520, 2, lados=14)
    zapatos('zapato', 'zapato')
    # Bolso colgado del antebrazo
    isla([libre(lambda p: np.maximum(np.hypot((p[:, 1] + 8) / 13, (p[:, 2] - 72) / np.where(p[:, 2] > 72, 7.5, 9.5)) * 9 - 9, np.abs(p[:, 0] - 25.5) - 3.6 + .0), (21, -23, 60), (30, 7, 82), M('bolso'), 'Bolso')], .7, 620, 2, lados=12)
    isla([cadena([(25.5, -15, 78), (25, -14, 88), (24.8, -7, 94.5), (24.6, 0, 89), (25.4, 1, 78)], [.9] * 5, M('bolso'), 'Bolso', 1), eli((25.5, -8, 80.4), (2, 1.8, 1.6), M('laton'), 'Bolso', .3)], .5, 300, 1)
    respirador('cinta', (18.6, 106, 130, 5.6, 1, 'Pecho'), (-1.5, 18.6, 133))
    return talla(E, .86, 1.03, 1.02), 156


# ---------------------------------------------------------------- Ramon, camionero estelar
def ramon():
    E = HUESOS()
    cabeza('piel3', 'castano', 1.25, 1.16, mejillas=True, r=3.3, dz=-1.5)
    # Barba poblada y bigote
    fib = lambda p: .5 * np.sin(p[:, 0] * 1.7 + np.sin(p[:, 2] * .4)) * np.clip((168 - p[:, 2]) / 8, 0, 1)
    isla([eli((0, -6.5, 153), (12.2, 10.4, 10), M('castano'), 'Cabeza', 4), eli((0, -10, 146.5), (8.4, 7, 8), M('castano'), 'Cabeza', 4), eli((11.6, -2.4, 161), (2.8, 4.4, 7), M('castano'), 'Cabeza', 3), eli((-11.6, -2.4, 161), (2.8, 4.4, 7), M('castano'), 'Cabeza', 3), eli((0, -12.6, 164.5), (8.8, 7.5, 6.2), resta=True, k=2), eli((0, -17.4, 156.2), (4.4, 3.2, 2.0), resta=True, k=1)], .7, 2000, 1, lados=10, relieve=fib)
    isla([cap((.8, -16.0, 159.3), (6.6, -13.8, 156.8), 1.9, .9, M('castano'), 'Cabeza', 1), cap((-.8, -16.0, 159.3), (-6.6, -13.8, 156.8), 1.9, .9, M('castano'), 'Cabeza', 1)], .45, 420, 1, lados=8)
    # Gorra con visera
    isla([eli((0, 1.4, 172.5), (14.4, 15, 12), M('gorra'), 'Cabeza', 1), libre(lambda p: p[:, 2] - 171.5, (-20, -20, 150), (20, 22, 171.5), resta=True, k=.6)], .75, 800, 2, lados=16)
    isla([libre(lambda p: np.maximum(np.maximum(np.hypot(p[:, 0] / 12.6, (p[:, 1] + 12) / 14.5) * 12 - 12, p[:, 1] + 8), np.abs(p[:, 2] - 172.4 + (p[:, 0] / 12) ** 2 * 2.4 + np.clip(-14 - p[:, 1], 0, 20) * .16) - .75), (-15, -29, 164), (15, -6, 176), M('gorra'), 'Cabeza')], .55, 520, 1)
    isla([toro((0, 1.2, 172), 14.4, 1.0, M('correa'), 'Cabeza', plano=1.7)], .6, 360, 1); isla([eli((0, -13.6, 177.4), (4.8, 1.6, 3.6), M('mono_claro'), 'Cabeza', g=(-14, 0, 0))], .5, 160, 1); isla([eli((0, 1.4, 184.6), 1.5, M('correa'), 'Cabeza')], .4, 60, 1)
    # Camisa de cuadros, barriga y chaleco abierto
    b = [eli((0, -7.5, 106), (20.5, 17, 15), M('cuadros'), {'Torso': .7, 'Cadera': .3}, 7)]
    tronco('cuadros', [(88, 17), (98, 19.6), (110, 20.6), (124, 21.4), (132, 18), (138, 10)], .76, b, 2700)
    def frente(p): return np.maximum(np.abs(p[:, 0]) - 8.5 - np.clip(126 - p[:, 2], 0, 40) * .12, p[:, 1] - 0)
    isla([torno([(86, 20.6), (98, 22.4), (110, 23), (124, 23.4), (133, 19.6), (139, 11.6)], M('chaleco'), TRONCO, 0, sy=.80, k=3), eli((0, -7.5, 106), (22.4, 18.6, 16.6), M('chaleco'), {'Torso': .7, 'Cadera': .3}, 7), libre(frente, (-20, -44, 60), (20, 2, 150), resta=True, k=1.2),
          torno([(80, 19), (98, 20.8), (110, 21.4), (124, 21.8), (132, 18)], 0, 'Torso', 0, sy=.78, resta=True, k=.6), eli((0, -7.5, 106), (20.8, 17.2, 15.2), resta=True, k=1)], 1, 2600, 2, lados=17)
    for s in (1, -1): isla([caja((14 * s, -17.4, 122), (8, 2.4, 7), 1.1, M('chaleco'), 'Pecho', g=(0, 0, 26 * s)), caja((14 * s, -18.6, 125), (8.6, 2, 2.4), .8, M('chaleco'), 'Pecho', g=(0, 0, 26 * s))], .6, 260, 1)
    isla([toro((0, 0, 137.5), 9.6, 2.2, M('cuadros'), 'Pecho', g=(14, 0, 0), plano=1.3)], .7, 420, 1, lados=16)
    isla([torno([(86, 18.4), (91.4, 18.6)], M('correa'), 'Cadera', 0, sy=.80)], .8, 420); isla([caja((0, -15.6, 88.6), (7.6, 2.4, 5.2), .9, M('laton'), 'Cadera')], .5, 160, 1)
    isla([eli((0, 0, 86), (17.6, 14, 9), M('mezclilla'), 'Cadera', 4)], 1, 600, 2, lados=18)
    brazos('cuadros', 'piel3', r=1.22, puno='cuadros'); piernas('mezclilla', 1.12, 17); zapatos('bota', 'grafito', 24, 1.16, 'correa')
    # Llaves en el cinto
    isla([toro((17, -8, 82), 2.6, .5, M('laton'), 'Cadera', g=(0, 90, 0)), cap((17.4, -8, 79), (17.8, -9.4, 72), .9, .6, M('laton'), 'Cadera'), cap((17.4, -7, 79), (17.8, -5.6, 73), .9, .6, M('laton'), 'Cadera')], .4, 240, 1)
    respirador('gorra', (25.5, 100, 130, 6.2, 2, 'Pecho'), (-6.8, 25.5, 133.6), 1.1)
    return talla(E, 1.05, 1.16, 1.06), 194


# ---------------------------------------------------------------- Pia, turista con camara
def pia():
    E = HUESOS([('Camara', (0, -16, 112), (0, -16, 104), 'Torso'), ('PeloIa', (7, 10, 158), (8, 13, 140), 'Cabeza'), ('PeloIb', (8, 13, 140), (8, 14, 120), 'PeloIa'), ('PeloDa', (-7, 10, 158), (-8, 13, 140), 'Cabeza'), ('PeloDb', (-8, 13, 140), (-8, 14, 120), 'PeloDa')])
    cabeza('piel2', 'negro', .85, .92, pestana=True, r=3.8)
    def wp(p):
        if p[2] > 156: return 'Cabeza'
        i = max(0, min(1, .5 + p[0] / 12)); t = max(0, min(1, (156 - p[2]) / 10)); h = max(0, min(1, (146 - p[2]) / 14))
        o = {'Cabeza': 1 - t}
        for l, k in (('I', i), ('D', 1 - i)): o['Pelo%sa' % l] = t * k * (1 - h); o['Pelo%sb' % l] = t * k * h
        return {a: v for a, v in o.items() if v > 0}
    isla([eli((0, 3, 169), (14, 13.6, 13.4), M('negro'), 'Cabeza', 3), cap((0, 8, 164), (0, 11.5, 126), 12.4, 9, M('negro'), wp, 5, plano=1), eli((8.4, -7.6, 171.5), (5.6, 6, 4.6), M('negro'), 'Cabeza', 3), eli((-7.6, -8.4, 171.8), (7, 5.6, 4.2), M('negro'), 'Cabeza', 3), libre(lambda p: 173.5 - p[:, 2], (-30, -30, 173.5), (30, 30, 200), resta=True, k=1), eli((0, -10, 161.6), (12.2, 9.4, 13), resta=True, k=2),
          libre(lambda p: 5.0 - p[:, 1] + np.clip(p[:, 2] - 150, 0, 40), (-30, -30, 100), (30, 6, 152), resta=True, k=2)], .85, 2600, 2, lados=13, pesos=None, relieve=lambda p: .4 * np.sin(p[:, 0] * 1.4 + .3 * np.sin(p[:, 2] * .3)))
    # Sombrero de paja de ala ancha
    ala = lambda p: np.maximum(np.hypot(p[:, 0], p[:, 1] - 2) - 27, np.abs(p[:, 2] - 177 - 1.6 * np.sin(np.arctan2(p[:, 0], p[:, 1]) * 2 + .6) + np.hypot(p[:, 0], p[:, 1] - 2) * .10) - .8)
    isla([libre(ala, (-29, -27, 168), (29, 31, 183), M('paja'), 'Cabeza'), cil((0, 2, 183), 13.6, 13, 4, M('paja'), 'Cabeza', 2.5, r2=11.6)], .85, 1700, 2, lados=12); isla([torno([(178, 14.6), (182.4, 14.2)], M('cinta'), 'Cabeza', 0, oy=2)], .7, 420, 1)
    # Lentes de sol levantados sobre el ala no: en el cuello de la camisa
    f_ = lambda a, z: np.clip((92 - z) / 14, 0, 1) * 1.0 * np.sin(a * 6)
    tronco('camisa', [(78, 19), (90, 18.4), (100, 15.6), (112, 16.4), (124, 17), (131, 14.6), (137, 8.4)], .70, [eli((0, -6.6, 120), (13.2, 7.4, 7.2), M('camisa'), 'Pecho', 5)], 2600, onda=f_)
    for s in (1, -1): isla([libre(lambda p, s=s: np.maximum(np.abs((p[:, 2] - 134.5) - (p[:, 1] + 8) * .45) - .7, np.hypot((p[:, 0] - 6.4 * s) / 5.4, (p[:, 1] + 6) / 7) * 5 - 5), (6.4 * s - 6, -14, 128), (6.4 * s + 6, 2, 142), M('camisa'), 'Pecho')], .5, 260, 1, lados=20)
    isla([eli((0, 0, 86), (15.4, 11.8, 9), M('bermuda'), 'Cadera', 4)], 1, 460, 2, lados=18); piernas('bermuda', .92, 58, 'piel2'); brazos('camisa', 'piel2', True, .86); zapatos('mono_claro', 'suela', r=.94)
    for s, l in ((1, 'I'), (-1, 'D')): isla([toro((9.2 * s, 2.1, 12), 3.6, 1.2, M('cinta'), 'Pierna' + l, plano=1.8)], .5, 180, 1)
    # Camara con correa
    isla([caja((0, -18.6, 107), (13, 6, 8.6), 1.6, M('grafito'), 'Camara'), caja((0, -18, 112), (5.4, 4.6, 2.6), .9, M('grafito'), 'Camara', 1)], .55, 460, 1); isla([caja((0, -18.6, 107), (13.4, 6.3, 3.6), 1.2, M('correa'), 'Camara')], .55, 220, 1)
    isla([cil((0, -23.4, 107), 3.7, 5, .8, M('laton'), 'Camara', g=(90, 0, 0))], .45, 260, 1); isla([eli((0, -25.8, 107), (2.9, 1.0, 2.9), M('lente'), 'Camara')], .4, 110, 1); isla([eli((4.6, -18, 112), (1.3, 1.3, .9), M('cinta'), 'Camara')], .35, 60, 1)
    for s in (1, -1): isla([cadena([(6 * s, -17, 109), (9 * s, -14.4, 122), (9 * s, -9, 133), (6.6 * s, 1, 140), (0, 6.6, 141)], [.75] * 5, M('correa'), ['Torso', 'Pecho', 'Pecho', 'Pecho'])], .5, 320, 1)
    respirador('valvula', (15.5, 88, 112, 4.6, 2, 'Torso'), (-4.8, 16, 115), .94)
    return talla(E, .97, .97, 1.0), 172


# ---------------------------------------------------------------- Noa, mensajera de mono espacial
def noa():
    E = HUESOS()
    cabeza('piel4', 'rizo', .95, .94, pestana=True, r=3.7)
    # Melena de rizos
    r = np.random.default_rng(5); q = [eli((0, 4, 171), (16, 15, 14), M('rizo'), 'Cabeza', 4)]
    for k in range(46):
        a = 2.4 * k; z = -.35 + 1.33 * ((k + .5) / 46); s_ = math.sqrt(max(0, 1 - min(1, z) ** 2)); d = V3(math.sin(a) * s_ * 18.5, math.cos(a) * s_ * 17.4 + 4, 170 + z * 17)
        if d[1] < -7 and d[2] < 176: continue
        q.append(eli(d, 4.8 + 1.5 * r.random(), M('rizo'), 'Cabeza', 1.6))
    q.append(eli((0, -13, 161.8), (11.4, 9.4, 12.6), resta=True, k=2)); isla(q, .95, 3300, 1, lados=9)
    # Diadema con auriculares
    isla([cadena([(15.4 * math.sin(a), .8, 166 + 16 * math.cos(a)) for a in np.linspace(-1.5, 1.5, 11)], [1.25] * 11, M('mono_claro'), 'Cabeza')], .6, 420, 1)
    for s in (1, -1): isla([cil((15.6 * s, .8, 164.4), 5.2, 4, 1.3, M('mono_claro'), 'Cabeza', g=(0, 90, 0))], .6, 320, 1); isla([cil((18 * s, .8, 164.4), 3.4, 1.4, .5, M('luz_v'), 'Cabeza', g=(0, 90, 0))], .45, 120, 1)
    isla([cadena([(-15, -3, 161), (-12.4, -13, 156.6), (-6.4, -17.4, 154.4)], [.55] * 3, M('grafito'), 'Cabeza'), eli((-6, -17.6, 154.3), 1.2, M('grafito'), 'Cabeza')], .4, 130, 1)
    pan = 'mono'
    tronco(pan, [(82, 17.6), (92, 17.4), (101, 14.8), (112, 16), (124, 17.4), (131, 15), (137, 9)], .70, [eli((0, -6, 120), (12.6, 7, 7), M(pan), 'Pecho', 5)], 2700)
    for s in (1, -1): isla([cadena([(6.5 * s, -10.6, 102), (6.8 * s, -12.6, 114), (7.2 * s, -13.4, 121), (8.4 * s, -10, 130), (10, -2, 134.6) if s > 0 else (-10, -2, 134.6)], [1.15] * 5, M('mono_claro'), ['Torso', 'Pecho', 'Pecho', 'Pecho'])], .5, 320, 1)
    isla([cap((0, -13.6, 96), (0, -13.6, 121), .55, .55, M('laton'), TRONCO, .3)], .35, 180, 1); isla([torno([(97, 16.2), (101.4, 15.8)], M('correa'), 'Torso', 0, sy=.74)], .7, 380); isla([caja((0, -12, 99.2), (5.6, 2, 4.6), .8, M('laton'), 'Torso')], .45, 130, 1)
    for s in (1, -1): isla([caja((13.6 * s, -5, 94), (4, 9, 8.6), 1.4, M('correa'), 'Cadera')], .6, 240, 1)
    isla([eli((0, 0, 86), (15.8, 12.2, 9), M('mono'), 'Cadera', 4)], 1, 460, 2, lados=18)
    brazos('mono', 'piel4', r=.93, puno='mono_claro'); piernas('mono', .98, 19); zapatos('mono_claro', 'grafito', 27, 1.04, 'mono')
    for s, l in ((1, 'I'), (-1, 'D')): isla([toro((21.4 * s, 1.6, 117), 6.1, 1.3, M('mono_claro'), 'Brazo' + l, g=(0, 17 * s, 0), plano=1.8)], .6, 240, 1); isla([eli((9.2 * s, -6.6, 49), (4.6, 2.4, 6), M('mono_claro'), {'Pierna' + l: .5, 'Muslo' + l: .5})], .6, 200, 1)
    # Panuelo y mochila propulsora
    isla([toro((0, -.4, 138), 8.4, 2.7, M('panuelo'), 'Pecho', g=(12, 0, 0), plano=1.2), eli((3, -9.6, 134), (3.2, 2.2, 5), M('panuelo'), 'Pecho', 1.5, g=(0, 22, 0)), eli((-3, -9.6, 134), (3.0, 2.2, 4.4), M('panuelo'), 'Pecho', 1.5, g=(0, -24, 0))], .7, 760, 1, lados=16)
    isla([caja((0, 15.4, 121), (21, 9, 24), 3.6, M('mono_claro'), 'Pecho')], .85, 700, 1); isla([caja((0, 19.6, 124), (13, 3, 9), 1.3, M('mono'), 'Pecho')], .6, 240, 1)
    for s in (1, -1):
        isla([cap((7.2 * s, 17, 106), (7.2 * s, 17, 112), 3.6, 4, M('grafito'), 'Pecho')], .6, 240, 1); isla([cil((7.2 * s, 17, 102.6), 2.6, 1.2, .4, M('luz_v'), 'Pecho')], .45, 90, 1)
        isla([cadena([(9 * s, 11, 128), (11.6 * s, 0, 136.4), (11.4 * s, -10.4, 128), (12.6 * s, -9, 114), (12 * s, 10, 110)], [1.3] * 5, M('correa'), 'Pecho')], .55, 420, 1)
    respirador('mono', None, (-8, 15, 133), .95)
    return talla(E, .99, .98, 1.0), 176


def respirador(color='valvula', tanque=None, sale=(-7, 14, 128), ancho=1.0):
    """Mascara de goma en su propio hueso (se baja para comer), manguera por encima del hombro y tanque.
    tanque: (y, z bajo, z alto, radio, cuantos, hueso)."""
    a = ancho
    isla([eli((0, -13.6, 157.0), (8.2 * a, 6.2, 6.6), M('goma'), 'Mascara', 2), eli((0, -17.6, 159.6), (4.2, 3.2, 4.6), M('goma'), 'Mascara', 2.5), eli((0, -6.6, 157), (8.6 * a, 6.4, 7.4), resta=True, k=1)], .55, 1100, 2, lados=12)
    isla([cil((0, -20.6, 156.4), 3.5, 3.4, .8, M(color), 'Mascara', g=(90, 0, 0))], .45, 300, 1)
    isla([toro((0, -22.2, 156.4), 2.3, .5, M('laton'), 'Mascara', g=(90, 0, 0)), eli((0, -22.0, 156.4), (1.7, .7, 1.7), M('luz_v'), 'Mascara', .2)], .35, 200, 1)
    for s in (1, -1): isla([cil((7.4 * a * s, -17.0, 153.8), 3.0, 4.0, .9, M('tanque'), 'Mascara', g=(90, 0, 42 * s)), cil((8.9 * a * s, -18.7, 153.8), 2.1, 1.2, .4, M('goma'), 'Mascara', g=(90, 0, 42 * s))], .5, 340, 1)
    # Correa por debajo de las orejas
    isla([cadena([(8 * a * s, -13, 157.6), (11.5 * a * s, -5, 157.2), (11.4 * a * s, 3, 157.2), (6.8 * s, 11.2, 157.6), (0, 13.2, 157.8)], [.85] * 5, M('correa'), ['Mascara', 'Cabeza', 'Cabeza', 'Cabeza']) for s in (1, -1)], .5, 520, 1, lados=8)
    x, y, z = sale; e = -1 if x < 0 else 1
    isla([cadena([(9.4 * a * e, -17.0, 152.2), (13.4 * e, -17.4, 146.6), (15.4 * e, -12.4, 141.4), (14.6 * e, -3, 140.6), (12.8 * e, 7, 139.4), (abs(x + 2 * e) * e, y - .6, 135.4), (x, y, z)], [1.35] * 7, M('goma'), ['Mascara', {'Mascara': .5, 'Pecho': .5}, 'Pecho', 'Pecho', 'Pecho', 'Pecho'], 1)], .5, 1100, 1, lados=8, relieve=lambda p: .16 * np.sin(p[:, 0] * 3 + p[:, 1] * 3 + p[:, 2] * 3))
    if tanque:
        ty, a0, a1, r, n, w = tanque
        for k in range(n):
            tx = (k - (n - 1) / 2) * (2 * r + 1)
            isla([cap((tx, ty, a0 + r), (tx, ty, a1 - r), r, r, M('tanque'), w)], .7, 520, 2, lados=16); isla([cil((tx, ty, a1 + .6), 1.7, 3.4, .5, M('laton'), w), cil((tx, ty, a1 + 2.8), 2.7, 1.4, .5, M(color), w)], .45, 240, 1)
            isla([toro((tx, ty, a0 + (a1 - a0) * q), r + .1, .75, M(color if q > .5 else 'correa'), w, plano=2.0) for q in (.27, .70)], .5, 420, 1, lados=16)
        isla([caja((0, ty - r + .2, (a0 + a1) / 2), (max(14, n * 2 * r + 4), 2.6, (a1 - a0) * .62), 1.2, M('correa'), w)], .6, 300, 1)


def bozal(c, r, tanque, k=1.0):
    """Mascarilla de hocico y dos tanques chicos en un arnes. c: punta del hocico; r: radio."""
    x, y, z = c
    isla([cap((0, y + 5.6 * k, z), (0, y, z), r * 1.22, r * 1.02, M('goma'), 'Cabeza', 1.5)], .5, 620, 2, lados=10); isla([cil((0, y - r * .95, z), r * .62, 2.0 * k, .5, M('valvula'), 'Cabeza', g=(90, 0, 0))], .4, 220, 1); isla([eli((0, y - r * 1.22, z), (r * .3, .5, r * .3), M('luz_v'), 'Cabeza')], .3, 80, 1)
    for s in (1, -1): isla([cil((r * 1.1 * s, y - .4, z - r * .35), r * .5, 2.4 * k, .5, M('tanque'), 'Cabeza', g=(90, 0, 48 * s))], .4, 200, 1)
    ty, tz, tr, tl, cuerpo, cy = tanque
    isla([toro((0, cy + d, tz - tr - cuerpo + .6), cuerpo + .5, .95, M('valvula'), 'Pecho', g=(90, 0, 0), plano=1.8) for d in (0, 9 * k)], .55, 620, 1, lados=14)
    for s in (1, -1): isla([cap((tr * 1.06 * s, ty - tl, tz), (tr * 1.06 * s, ty + tl, tz), tr, tr, M('tanque'), 'Pecho')], .5, 320, 2, lados=12); isla([cil((tr * 1.06 * s, ty - tl - tr - .5, tz), tr * .45, 1.6, .3, M('laton'), 'Pecho', g=(90, 0, 0))], .35, 100, 1)
    isla([cadena([(r * 1.3, y + 1, z - r * .3), (r * 1.9, y + 7 * k, z - r * 1.3), (r * 1.7, (y + ty) / 2, (z + tz) / 2 - .5), (tr * 1.06, ty - tl - tr - 1, tz)], [.85 * k] * 4, M('goma'), ['Cabeza', 'Cuello', 'Pecho'], 1)], .45, 360, 1, lados=8)


# ---------------------------------------------------------------- mascotas de cuatro patas
def cuadrupedo(alto, largo, x, patas_y, rodilla, r_cab, cabeza, ojos, r_ojo, cola, extra=()):
    """Huesos comunes. alto: lomo; las patas llevan dos tramos y pie."""
    d, t = patas_y
    o = {'Raiz': ((0, 0, 0), (0, 0, 8), None), 'Cadera': ((0, t, alto), (0, 0, alto), 'Raiz'), 'Pecho': ((0, 0, alto), (0, d, alto + 1), 'Cadera'), 'Cuello': ((0, d - 1, alto + 3), cabeza, 'Pecho'), 'Cabeza': (cabeza, (cabeza[0], cabeza[1] - r_cab, cabeza[2]), 'Cuello')}
    for s, l in ((1, 'I'), (-1, 'D')):
        for f, yy, p in (('D', d, 'Pecho'), ('T', t, 'Cadera')):
            k = 2.5 if f == 'D' else -2.5
            o['Pata' + f + l] = ((x * s, yy, alto - 3), (x * s, yy + k, rodilla), p); o['Cana' + f + l] = ((x * s, yy + k, rodilla), (x * s, yy, 3.4), 'Pata' + f + l); o['Pie' + f + l] = ((x * s, yy, 3.4), (x * s, yy - 5, 1.6), 'Cana' + f + l)
        c = (ojos[0] * s, ojos[1], ojos[2]); o['Parpado' + l] = (c, (c[0], c[1] - r_ojo, c[2]), 'Cabeza')
    for i in range(len(cola) - 1): o['Cola' + 'abc'[i]] = (cola[i], cola[i + 1], 'Cadera' if not i else 'Cola' + 'abc'[i - 1])
    for n, a, b, p in extra: o[n] = (a, b, p)
    return o


def patas(E, m, r, m2=None, w=1.0):
    for f in 'DT':
        for l in 'ID':
            a, b, c = E['Pata' + f + l][0], E['Cana' + f + l][0], E['Pie' + f + l][0]
            isla([cap(a, b, r * 1.55 * w, r * 1.05, M(m), 'Pata' + f + l, 2), cap(b, c, r * 1.05, r * .9, M(m2 or m), 'Cana' + f + l, 2), eli((c[0], c[1] - r * .75, r * .72), (r * 1.15, r * 1.65, r * .85), M(m2 or m), 'Pie' + f + l, 2), suelo(60)], .55, 620, 2, lados=9)


def perro():
    """Paticorto de orejas enormes, pecho claro y panuelo."""
    E = cuadrupedo(24, 40, 6.6, (-13, 14), 12.5, 12, (0, -21, 38), (5.2, -31.6, 43.4), 2.9, [(0, 19, 27), (0, 25, 32), (0, 29, 38)], [('OrejaI', (6.5, -20, 49), (10, -19, 64), 'Cabeza'), ('OrejaD', (-6.5, -20, 49), (-10, -19, 64), 'Cabeza'), ('Lengua', (0, -36, 33.6), (0, -40, 31), 'Cabeza')])
    pel = lambda p, n: M('perro_claro') if n[2] < -.35 or (p[1] < -12 and abs(p[0]) < 7.5 and p[2] < 32) or p[1] > 19.5 and abs(p[0]) < 5 else M('perro')
    fr = lambda p: .35 * np.sin(p[:, 0] * 1.5 + p[:, 2]) * np.sin(p[:, 1] * 1.1)
    isla([cap((0, -11, 24.5), (0, 13, 24.5), 10.6, 10.4, pel, lambda p: 'Pecho' if p[1] < 0 else 'Cadera', 4), eli((0, -14, 26), (10.4, 9.4, 12), pel, 'Pecho', 5), cap((0, -15, 30), (0, -20, 38), 8.4, 8, pel, 'Cuello', 5)], .85, 2300, 2, lados=11, relieve=fr)
    ca = lambda p, n: M('perro_claro') if (abs(p[0]) < 2.6 + max(0, 42 - p[2]) * .5 and p[1] < -24) or p[2] < 34.5 else M('perro')
    isla([eli((0, -22, 41.5), (11.6, 11, 10.4), ca, 'Cabeza', 4), cap((0, -29, 38), (0, -36.5, 36.6), 5.6, 4.0, ca, 'Cabeza', 4), eli((7, -26, 37), (4.6, 5, 4.6), ca, 'Cabeza', 3), eli((-7, -26, 37), (4.6, 5, 4.6), ca, 'Cabeza', 3)], .6, 2500, 2, lados=11)
    isla([eli((0, -40.2, 38.8), (2.5, 1.8, 1.9), M('nariz'), 'Cabeza')], .35, 160, 1); isla([cadena([(-4, -36.2, 34.6), (-1.7, -39, 34.0), (0, -39.6, 35.2), (1.7, -39, 34.0), (4, -36.2, 34.6)], [.35, .5, .5, .5, .35], M('nariz'), 'Cabeza')], .3, 200, 1)
    for s, l in ((1, 'I'), (-1, 'D')):
        ojo((5.2 * s, -31.0, 43.4), 2.7, s, iris='iris', parpado='perro', ri=.74); isla([eli((5 * s, -31.4, 47.9), (1.9, 1.0, .9), M('perro_claro'), 'Cabeza')], .35, 60, 1)
        def ore(p, s=s, g=0.0):
            t = np.clip((p[:, 2] - 47) / 18, -.2, 1.1); cx = (6.2 + 4.2 * t) * s; return np.maximum(np.abs(p[:, 0] - cx) - (5.0 - g) * np.sqrt(np.clip(1.02 - t, 0, 1.3)) * 1.02, np.abs(p[:, 1] + 20 + g * 2.2 - (p[:, 0] - cx) ** 2 * .06) - 1.5 + g * .55)
        isla([libre(ore, (min(1 * s, 17 * s), -25, 45), (max(1 * s, 17 * s), -14, 67), M('perro'), 'Oreja' + l)], .6, 520, 2, lados=11); isla([libre(lambda p, o=ore: o(p, g=1.3), (min(1 * s, 17 * s), -26, 47), (max(1 * s, 17 * s), -17, 64), M('oreja'), 'Oreja' + l)], .5, 260, 1)
    patas(E, 'perro', 3.9, 'perro_claro', 1.1)
    isla([cadena([(0, 18, 27), (0, 24, 32), (0, 28.6, 38)], [4.4, 4.6, 2.2], pel, ['Colaa', 'Colab'])], .6, 420, 1, lados=9, relieve=fr)
    isla([toro((0, -16.4, 31.6), 9.2, 1.5, M('collar'), 'Cuello', g=(-28, 0, 0), plano=1.3)], .5, 380, 1); isla([cil((0, -25.4, 26.6), 2, .8, .3, M('laton'), 'Cuello', g=(80, 0, 0))], .35, 90, 1)
    bozal((0, -38.4, 37.4), 5.0, (4, 40.4, 3.3, 5.6, 10.8, -3))
    return E, 66


def gato():
    E = cuadrupedo(25, 40, 4.6, (-11, 13), 13.5, 10, (0, -18, 36), (4.2, -25.4, 38.6), 2.7, [(0, 17, 27), (0, 24, 36), (0, 23, 48), (0, 18, 57)], [('OrejaI', (5, -17, 43), (7, -17, 51), 'Cabeza'), ('OrejaD', (-5, -17, 43), (-7, -17, 51), 'Cabeza')])
    ray = lambda p, n: M('gato_claro') if n[2] < -.45 or (p[1] < -14 and abs(p[0]) < 4.5 and p[2] < 30) else M('gato')
    isla([cap((0, -9, 25), (0, 11, 25.4), 7.4, 7.9, ray, lambda p: 'Pecho' if p[1] < 0 else 'Cadera', 4), eli((0, -11.6, 26), (7, 6.6, 8.6), ray, 'Pecho', 4), cap((0, -12, 29), (0, -17, 36), 5.6, 5.4, ray, 'Cuello', 4)], .7, 1700, 2, lados=9)
    ca = lambda p, n: M('gato_claro') if p[2] < 35.4 and p[1] < -20 else M('gato')
    isla([eli((0, -18.6, 37.6), (9.8, 8.6, 8.2), ca, 'Cabeza', 4), eli((1.9, -26, 34.4), (2.5, 2.2, 2.0), ca, 'Cabeza', 1.6), eli((-1.9, -26, 34.4), (2.5, 2.2, 2.0), ca, 'Cabeza', 1.6), eli((0, -25, 32.6), (2.2, 2, 1.6), ca, 'Cabeza', 1.6)], .5, 1700, 2, lados=9)
    isla([eli((0, -28.2, 36), (1.2, .8, .8), M('oreja'), 'Cabeza')], .25, 80, 1)
    for s, l in ((1, 'I'), (-1, 'D')):
        ojo((4.2 * s, -24.8, 38.8), 2.7, s, iris='iris_gato', parpado='gato', ri=.86)
        cono = lambda p, s=s, g=0.0: np.maximum(np.hypot(p[:, 0] - (5.4 + (p[:, 2] - 43) * .18) * s, (p[:, 1] + 17 + g) * 1.8) - np.clip(52.6 - p[:, 2], 0, 12) * .46 + g * .7, 41 - p[:, 2])
        isla([libre(cono, (min(0, 13 * s), -22, 40), (max(0, 13 * s), -12, 54), M('gato'), 'Oreja' + l)], .45, 320, 1, lados=9); isla([libre(lambda p, c=cono: c(p, g=1.2), (min(0, 13 * s), -23, 42), (max(0, 13 * s), -14, 53), M('oreja'), 'Oreja' + l)], .4, 160, 1)
        for k in (-1, 0, 1): isla([cadena([(3.4 * s, -26.8, 34.6 + k * .5), (8 * s, -27.4, 34.8 + k * 1.3), (12.4 * s, -25.6, 34.2 + k * 2.2)], [.16, .14, .08], M('gato_claro'), 'Cabeza')], .2, 40, 0)
    patas(E, 'gato', 2.6, 'gato_claro')
    isla([cadena([(0, 16, 27), (0, 21.6, 31), (0, 24.2, 38), (0, 23, 48), (0, 18.4, 56)], [2.5, 2.4, 2.4, 2.3, 1.9], lambda p, n: M('gato_claro') if p[2] > 52 else M('gato'), ['Colaa', 'Colaa', 'Colab', 'Colac'])], .5, 620, 1, lados=9)
    isla([toro((0, -14, 31.4), 5.9, 1.0, M('collar'), 'Cuello', g=(-32, 0, 0), plano=1.3)], .4, 280, 1); isla([eli((0, -20, 27.6), 1.5, M('laton'), 'Cuello')], .3, 90, 1)
    bozal((0, -27.2, 35.0), 3.4, (3, 37.2, 2.7, 5, 7.8, -3), .8)
    return E, 58


def pompon():
    """Bola de pelo de seis patitas, ojos enormes y dos antenas con luz."""
    E = {'Raiz': ((0, 0, 0), (0, 0, 8), None), 'Cadera': ((0, 0, 20), (0, 0, 32), 'Raiz'), 'Cabeza': ((0, 0, 25), (0, 0, 42), 'Cadera')}
    for s, l in ((1, 'I'), (-1, 'D')):
        for k, yy in enumerate((-9, 0, 9)): E['Pata%d%s' % (k, l)] = ((9 * s, yy, 14), (12 * s, yy, 7), 'Cadera'); E['Cana%d%s' % (k, l)] = ((12 * s, yy, 7), (13 * s, yy - 1, 1.5), 'Pata%d%s' % (k, l))
        E['Parpado' + l] = ((6.6 * s, -14.2, 27.5), (6.6 * s, -20, 27.5), 'Cabeza'); E['Antena' + l + 'a'] = ((5 * s, -3, 38), (8 * s, -5, 48), 'Cabeza'); E['Antena' + l + 'b'] = ((8 * s, -5, 48), (13 * s, -9, 56), 'Antena' + l + 'a')
    r = np.random.default_rng(3); mech = lambda p, n: M('pompon_b') if (p[1] < -10 and p[2] < 23) or n[2] > .93 and p[2] > 38 else M('pompon'); q = [eli((0, 0, 25), (16, 16, 15.4), mech, 'Cabeza', 3)]
    for k in range(120):   # mechones
        z = 1 - 2 * (k + .5) / 120; a = 2.39996 * k; s_ = math.sqrt(1 - z * z); d = V3(s_ * math.sin(a), s_ * math.cos(a), z)
        if d[1] < -.72 and -.15 < d[2] < .5 and abs(d[0]) < .62: continue
        b = V3(0, 0, 25) + d * V3(15, 15, 14.4); e = b + d * (5 + 2.4 * r.random()) + V3(0, 1.4, -2.8 + 1.2 * r.random()); q.append(cap(b, e, 3.2, .7, mech, 'Cabeza', 1.7))
    isla(q, .75, 5200, 1, lados=9)
    for s, l in ((1, 'I'), (-1, 'D')):
        ojo((6.6 * s, -13.6, 27.5), 5.0, s, iris='iris_gato', parpado='pompon', ri=.80)
        isla([cadena([(5 * s, -3, 37), (6.2 * s, -3.6, 43), (8 * s, -5, 48), (13 * s, -9, 56)], [1.0, .8, .7, .55], M('pata_p'), ['Antena%sa' % l, 'Antena%sa' % l, 'Antena%sb' % l])], .4, 260, 1); isla([eli((13.4 * s, -9.3, 57), 2.5, M('antena'), 'Antena%sb' % l)], .45, 200, 1)
        for k in range(3):
            a, b, c = E['Pata%d%s' % (k, l)][0], E['Cana%d%s' % (k, l)][0], E['Cana%d%s' % (k, l)][1]
            isla([cap(a, b, 2.4, 2.0, M('pata_p'), 'Pata%d%s' % (k, l)), cap(b, c, 2.0, 2.0, M('pata_p'), 'Cana%d%s' % (k, l)), eli((c[0] + .4 * s, c[1] - 1.4, 1.5), (2.9, 3.6, 1.9), M('pata_p'), 'Cana%d%s' % (k, l)), suelo(40)], .45, 300, 1, lados=6)
    isla([cadena([(-2.6, -17.4, 21.4), (0, -18.0, 20.5), (2.6, -17.4, 21.4)], [.4, .6, .4], M('boca'), 'Cabeza')], .3, 100, 1); isla([eli((.9, -17.8, 19.8), (.7, .5, .9), M('blanco_ojo'), 'Cabeza')], .22, 50, 1)
    return E, 58


def globito():
    """Pez globo que flota atado a una cuerda."""
    C = (0, 0, 92)
    E = {'Raiz': ((0, 0, 0), (0, 0, 8), None), 'Cadera': (C, (0, -14, 92), 'Raiz'), 'Cabeza': (C, (0, -15, 94), 'Cadera'), 'Colaa': ((0, 16, 93), (0, 26, 95), 'Cadera'), 'Colab': ((0, 26, 95), (0, 35, 97), 'Colaa'), 'AletaI': ((15, -2, 91), (25, 0, 92), 'Cadera'), 'AletaD': ((-15, -2, 91), (-25, 0, 92), 'Cadera')}
    for i, z in enumerate((74, 56, 38, 20)): E['Cuerda%d' % i] = ((0, 0, z), (0, 0, z - 18), 'Cadera' if not i else 'Cuerda%d' % (i - 1))
    for s, l in ((1, 'I'), (-1, 'D')): E['Parpado' + l] = ((9 * s, -12, 97), (9 * s, -18, 97), 'Cabeza')
    m = lambda p, n: M('globo_panza') if p[2] < 88 - .1 * p[1] else M('globo')
    isla([eli((0, 0, 92), (17.4, 18, 17), m, 'Cadera', 4), cap((0, 12, 93), (0, 22, 94.4), 9, 3.6, m, 'Cadera', 5), eli((0, -17.4, 88.4), (4.4, 2.8, 2.8), M('globo_panza'), 'Cadera', 2.4)], .85, 2300, 2, lados=14)
    isla([toro((0, -19.6, 88.4), 2.0, 1.0, M('aleta'), 'Cadera', g=(90, 0, 0))], .4, 220, 1)
    for k in range(34):
        z = 1 - 2 * (k + .5) / 34; a = 2.39996 * k; s_ = math.sqrt(1 - z * z); d = V3(s_ * math.sin(a), s_ * math.cos(a), z)
        if d[1] < -.62 or d[1] > .86: continue
        b = V3(*C) + d * V3(16.8, 17.4, 16.4); isla([cap(b, b + d * 5.4 + V3(0, 1.4, 0), 1.5, .3, M('espina'), 'Cadera')], .5, 46, 0)
    for s, l in ((1, 'I'), (-1, 'D')):
        ojo((9 * s, -12.4, 97), 4.6, s, iris='iris_gato', parpado='globo', ri=.68)
        isla([libre(lambda p, s=s: np.maximum(np.abs(p[:, 2] - 92 - .8 * np.sin(p[:, 1] * 1.5)) - .9, np.hypot((p[:, 0] - 20 * s) / 7.4, (p[:, 1] - .5) / 6.6) * 7 - 7), (min(12 * s, 29 * s), -8, 88), (max(12 * s, 29 * s), 9, 96), M('aleta'), 'Aleta' + l)], .5, 320, 1)
    isla([libre(lambda p: np.maximum(np.abs(p[:, 0] - .7 * np.sin(p[:, 2] * .9)) - .9, np.hypot((p[:, 1] - 30) / 8, (p[:, 2] - 96) / (5 + np.clip(p[:, 1] - 24, 0, 14) * .5)) * 7 - 7), (-3, 21, 82), (3, 40, 110), M('aleta'), lambda p: 'Colaa' if p[1] < 27 else 'Colab')], .55, 420, 1)
    isla([libre(lambda p: np.maximum(np.abs(p[:, 0]) - .8, np.hypot((p[:, 1] - 3) / 9, (p[:, 2] - 109) / 7) * 7 - 7), (-2, -8, 100), (2, 14, 118), M('aleta'), 'Cadera')], .5, 260, 1)
    isla([cadena([(0, 0, 75)] + [(.8 * math.sin(k), .8 * math.cos(k), 75 - 5 * k) for k in range(1, 15)], [.5] * 15, M('cinta'), lambda p: 'Cuerda%d' % max(0, min(3, int((74 - p[2]) / 18))))], .4, 420, 0); isla([toro((0, 0, 75.4), 2.2, .7, M('laton'), 'Cadera', g=(90, 0, 0))], .35, 160, 1)
    return E, 118


def guijarro():
    """Tortuguita de roca con jardin y cristales en la espalda."""
    E = cuadrupedo(17, 36, 11, (-11, 12), 9, 8, (0, -21, 19), (4.4, -28.6, 23.4), 2.4, [(0, 18, 13), (0, 24, 11), (0, 28, 9)])
    pl = lambda p: 1.1 * np.sin(p[:, 0] * .42 + 1) * np.sin(p[:, 1] * .40) + .5 * np.sin(p[:, 0] * .9) * np.sin(p[:, 1] * .8 + 2)
    cz = lambda p, n: M('musgo_v') if n[2] > .72 and p[2] > 30 else M('roca_v')
    isla([eli((0, 1, 20), (19, 20.5, 18), cz, lambda p: 'Pecho' if p[1] < -2 else 'Cadera', 3), libre(lambda p: p[:, 2] - 16.5, (-24, -24, 0), (24, 26, 16.5), resta=True, k=2)], .9, 2600, 1, lados=22, relieve=pl)
    isla([torno([(14, 20.6), (17.6, 21.2)], M('roca_v'), 'Cadera', 0, oy=1, sy=1.05)], .8, 520, 1, lados=16); isla([eli((0, 1, 14.6), (16, 17.6, 6.4), M('tortuga'), 'Cadera')], .9, 520, 2, lados=12)
    isla([cap((0, -15, 16), (0, -21, 19), 5.6, 5.8, M('tortuga'), 'Cuello', 3), eli((0, -24, 21), (7.4, 7.6, 6.4), M('tortuga'), 'Cabeza', 3), eli((0, -30, 19), (4.8, 3.6, 3.4), M('tortuga'), 'Cabeza', 3)], .6, 1200, 2, lados=9)
    isla([cadena([(-4, -31, 18.4), (-2, -33.2, 17.6), (0, -33.7, 17.5), (2, -33.2, 17.6), (4, -31, 18.4)], [.3, .45, .45, .45, .3], M('boca'), 'Cabeza')], .3, 130, 1)
    for s in (1, -1): ojo((4.4 * s, -28.0, 23.4), 2.5, s, iris='iris', parpado='tortuga', ri=.76)
    patas(E, 'tortuga', 4.2, None, 1.15)
    isla([cadena([(0, 17, 13), (0, 24, 11), (0, 28.6, 9)], [3.2, 2, .6], M('tortuga'), ['Colaa', 'Colab'])], .5, 220, 1)
    for x, yy, z, a, h, r_ in ((-6, 5, 35, (-.35, .2, 1), 13, 3.4), (-1, 10, 34, (.1, .5, 1), 9, 2.7), (-11, 0, 33, (-.8, -.1, 1), 8, 2.4)):
        d = V3(*a); d = d / np.linalg.norm(d); u = V3(1, 0, 0) - d * d[0]; u /= np.linalg.norm(u); v = np.cross(d, u); b = V3(x, yy, z)
        def cr(p, b=b, d=d, u=u, v=v, h=h, r_=r_):
            q_ = p - b; t = q_ @ d; A = np.max(np.stack([np.abs(q_ @ (u * math.cos(k * math.pi / 3) + v * math.sin(k * math.pi / 3))) for k in range(3)]), 0); return np.maximum(A - r_ * np.clip((h - t) / (h * .35), 0, 1), -t - 4)
        isla([libre(cr, b - 16, b + 16, M('cristal_v'), 'Cadera')], .4, 200, 0)
    for x, yy, a in ((7, -3, 0), (9, 5, 1), (4, 2, 2), (3, -8, 3)): isla([cadena([(x, yy, 33), (x + math.sin(a), yy, 39), (x + 3 * math.sin(a), yy + 2 * math.cos(a), 44)], [.6, .5, .4], M('musgo_v'), 'Cadera'), eli((x + 3 * math.sin(a), yy + 2 * math.cos(a), 45), 1.7, M('antena'), 'Cadera', .3)], .4, 200, 1)
    return E, 50


PERSONAS = {'Rosa': rosa, 'Ramon': ramon, 'Pia': pia, 'Noa': noa}
MASCOTAS = {'Perro': perro, 'Gato': gato, 'Pompon': pompon, 'Globito': globito, 'Guijarro': guijarro}
TODOS = {**PERSONAS, **MASCOTAS}
