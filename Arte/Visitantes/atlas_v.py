"""Atlas T_Visita_* (8x8 celdas) para las visitas humanas y las mascotas. Juegos de color A y B.
blender -b --factory-startup -P Arte/Visitantes/atlas_v.py"""
import sys, math
from pathlib import Path
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D.parent / 'Clientes'))
from atlas import *
import atlas as _a
D = Path(__file__).resolve().parent
P35 = N * .35   # los dibujos se repiten cada 0,35 de celda: asi la caja plegada de isla() no corta el dibujo


def punto(s):
    a = np.abs(((X / (P35 / 5)) % 1) - .5) * 2; f = (Y / (P35 / 6) + a * .9) % 1
    h = np.sin(f * math.pi); return .80 + h * .28 + fbm(5, s) * .15, h * 1.1, 0
def cuadros(s):
    t = lambda q: paso(.42, .46, np.abs((q / P35) % 1 - .5) * 2)
    l = lambda q: 1 - paso(.03, .05, np.abs((q / P35 + .5) % 1 - .5))
    return 1.30 - .42 * t(X) - .42 * t(Y) + .5 * (l(X) + l(Y)) * .5 + np.sin((X + Y) * 1.6) * .03, np.sin((X + Y) * 1.6) * .15, 0
def mezclilla(s): return 1 + np.sin((X + Y) * math.pi / 2.5) * .10 + fbm(5, s) * .45, np.sin((X + Y) * math.pi / 2.5) * .25 + fbm(20, s) * .2, 0
def flores(s):
    v = np.full((N, N), .92, np.float32); r = np.random.default_rng(s)
    for cx, cy, g, R in ((.25, .28, .3, .19), (.72, .62, 1.2, .21), (.28, .82, .7, .13), (.78, .13, 2., .12)):
        dx = ((X / P35 - cx + .5) % 1 - .5); dy = ((Y / P35 - cy + .5) % 1 - .5); q = np.hypot(dx, dy); a = np.arctan2(dy, dx) + g
        R2 = R * (.62 + .38 * np.abs(np.cos(a * 2.5))); v = np.where(q < R2, 1.72, v); v = np.where(q < R * .26, .55, v)
    return v + fbm(8, s) * .08, fbm(14, s) * .2, 0
def paja(s):
    a = np.sin(X / (P35 / 8) * math.tau) * np.sign(np.sin(Y / (P35 / 4) * math.tau)); return 1 + a * .16 + fbm(6, s) * .2, a * .8, 0
def pelo(s):
    f = fbm(3, s, (11, .7), 4); return 1 + f * .75, f * 1.5, 0
def pelaje(s):
    f = fbm(6, s, (5, 1), 4); c, b = celulas(90, s); return 1 + f * .55 + (1 - paso(0, 14, c)) * .12, f * 1.4, 0


LISTA = [
    # Cara
    ('piel1', lisa, 'eab592', 'c98d62', .5, 0, .03), ('piel2', lisa, '8d5a3a', 'efc1a0', .48, 0, .03), ('piel3', lisa, 'cf9468', '6b442d', .5, 0, .03), ('piel4', lisa, 'a86d47', 'f0c8a8', .48, 0, .03),
    ('rubor', lisa, 'e88a78', 'e88a78', .5, 0, .04), ('blanco_ojo', plano, 'f8f5ee', 'f8f5ee', .18, 0, .05), ('iris', plano, '6d3f1e', '3c7f6a', .15, 0, .08), ('pupila', plano, '120e12', '120e12', .08, 0, 0),
    ('punto_luz', plano, 'fffaf0', 'fffaf0', .3, 0, .9), ('ojo_negro', plano, '15101a', '15101a', .08, 0, 0), ('boca', lisa, '5a1a22', '5a1a22', .5, 0, 0), ('lengua', lisa, 'e0707a', 'e0707a', .4, 0, 0),
    # Pelo
    ('cana', pelo, 'cbc6c4', 'efe6d6', .6, 0, 0), ('castano', pelo, '5c3520', '2c2020', .5, 0, 0), ('negro', pelo, '2a2026', 'a5471f', .48, 0, 0), ('rizo', pelo, '35201a', 'c98f3a', .6, 0, 0),
    # Ropa
    ('rebeca', punto, 'b8506a', '4f8f8a', .85, 0, 0), ('vestido', flores, '3f5f8f', '8a4a7a', .7, 0, 0), ('medias', tela, '8f6a58', 'c9b49a', .7, 0, 0), ('zapato', cuero, '4a2a24', '33343f', .4, 0, 0),
    ('chaleco', lona, '5a5a3a', '7d3a24', .75, 0, 0), ('cuadros', cuadros, 'a8332a', '3a6a4a', .8, 0, 0), ('mezclilla', mezclilla, '3a557d', '4c4a52', .8, 0, 0), ('bota', cuero, '7a4a28', '3a302c', .55, 0, 0),
    ('gorra', lona, 'd98a2a', '2f6f9f', .7, 0, 0), ('camisa', flores, 'e0603a', '2f9f9a', .7, 0, 0), ('bermuda', lona, 'cbb58a', '6a7a5a', .75, 0, 0), ('paja', paja, 'e2c27c', 'c9a26a', .8, 0, 0),
    ('cinta', tela, 'c23a48', '2a4a7a', .7, 0, 0), ('mono', lona, 'e07a2a', '3f7fb0', .65, 0, 0), ('mono_claro', lona, 'f0e4cc', 'e8dcc0', .7, 0, 0), ('panuelo', cuadros, '2f8f9f', 'c0483a', .75, 0, 0),
    ('correa', cuero, '3a2620', '2a2830', .5, 0, 0), ('laton', metal, 'd6a24a', 'cfd4da', .3, .85, 0), ('grafito', metal, '2c323c', '2c323c', .45, .4, 0), ('lente', plano, '1a2430', '1a2430', .06, .2, 0),
    ('bolso', cuero, '7a3a5a', '3a5a4a', .45, 0, 0), ('perla', lisa, 'f4ecdf', 'f4ecdf', .2, 0, .08), ('suela', cuero, 'e6ddcb', 'e6ddcb', .7, 0, 0), ('luz_v', plano, '8ff0ff', '8ff0ff', .2, 0, 1),
    # Mascotas
    ('perro', pelaje, 'd98f45', '5a4238', .8, 0, 0), ('perro_claro', pelaje, 'f6e8d0', 'e9cfa6', .8, 0, 0), ('nariz', cuero, '241a1c', '241a1c', .25, 0, 0), ('collar', cuero, 'c8322c', '2f7fc0', .5, 0, 0),
    ('gato', pelaje, '6f7486', 'e08a3c', .78, 0, 0), ('gato_claro', pelaje, 'e9e6e2', 'fbeedb', .78, 0, 0), ('oreja', lisa, 'e79a9a', 'e79a9a', .6, 0, .05), ('iris_gato', plano, 'c9e04a', '5ad0a0', .12, 0, .4),
    ('pompon', pelaje, '66cfc0', 'cf8fe0', .85, 0, .06), ('pompon_b', pelaje, 'fff0b8', 'ffd0c0', .85, 0, .1), ('pata_p', lisa, '3a4a7a', '5a2f5a', .4, 0, 0), ('antena', lisa, 'ffd24a', '8affd0', .3, 0, .9),
    ('globo', piel, 'ffb145', '6fc4ff', .35, 0, .16), ('globo_panza', lisa, 'fff0d0', 'f0f4ff', .35, 0, .16), ('espina', lisa, 'e0552a', '4a5ad0', .4, 0, .1), ('aleta', lisa, 'ff7a5a', '9a7aff', .35, 0, .2),
    ('roca_v', roca, '7d8c98', 'a5826a', .85, 0, 0), ('musgo_v', musgo, '6fae3f', 'd99a3a', .9, 0, 0), ('tortuga', piel, '9ac069', 'c3a0d8', .55, 0, 0), ('cristal_v', lisa, '5fe0ff', 'ff9ae0', .15, 0, .8),
    # Equipo para respirar
    ('goma', cuero, '39424c', '3b3440', .55, 0, 0), ('tanque', lona, 'e6e0cf', 'f0a83a', .4, .1, 0), ('valvula', metal, 'c9502c', '2f8f9f', .4, .3, 0),
]
ID = {t[0]: i for i, t in enumerate(LISTA)}
assert len(LISTA) <= 64, len(LISTA)
if __name__ == '__main__': _a.generar(LISTA, D, 'T_Visita')
