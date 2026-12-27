"""Trazado de Archer: sitio de cada prenda en su atlas y pliegues. Reutiliza las clases de Arte/Ronin/trazos.py.

Al importarlo ocupa el lugar de `trazos`, para que los ayudantes de Filo (ronin.py y atlas.py) trabajen con el atlas de Archer.
"""
import sys
from pathlib import Path
import numpy as np
RONIN = Path(__file__).resolve().parents[2] / 'Ronin'
sys.dont_write_bytecode = True
sys.path.insert(0, str(RONIN))
import trazos
from trazos import Tela, vueltas, cruce, canto, LADO

trazos.SITIO.clear()
trazos.SITIO.update({
    'capa': (0, 0, 2048, 1024), 'falda': (2048, 0, 2048, 1024), 'capucha': (0, 1024, 2048, 1024), 'cara': (2048, 1024, 2048, 1024),
    'esclavina': (0, 2048, 1024, 1024), 'cuello': (1024, 2048, 1024, 512), 'obi': (1024, 2560, 1024, 512), 'falda2': (2048, 2048, 1024, 1024),
    'manga1': (3072, 2048, 1024, 512), 'calza': (3072, 2560, 1024, 512)})
for _i, _n in enumerate(('tunica', 'cuero', 'guante', 'negra', 'plata', 'acero', 'greba', 'rodilla', 'bota', 'coraza', 'hombrera', 'mascara', 'gema', 'cinta', 'carcaj', 'pluma')):
    trazos.SITIO[_n] = (512 * (_i % 8), 3072 + 512 * (_i // 8), 512, 512)
trazos.TELAS.clear()
trazos.TELAS.update({
    'capa': Tela(13, 105, .20, var=.8, arranque=.40, deriva=1.3), 'esclavina': Tela(9, 108, .20, var=.7, arranque=.30, deriva=1.2),
    'falda': Tela(13, 103, .22, var=.75, arranque=.35, deriva=1.2), 'falda2': Tela(9, 112, .28, var=.75, arranque=.3, deriva=1.2),
    'capucha': Tela(9, 121, 0, var=.6, arranque=.30, deriva=1.0), 'cuello': Tela(18, 21, .07, cerrada=True),
    'manga1': Tela(6, 131, .16, var=.7, cerrada=True, arranque=.3), 'calza': Tela(7, 141, 0, var=.7, cerrada=True, arranque=.2),
    'cinta': Tela(2, 153, .16, arranque=.15), 'lazo': Tela(2, 157, .10, arranque=.15)})
SITIO, TELAS, uv = trazos.SITIO, trazos.TELAS, trazos.uv
