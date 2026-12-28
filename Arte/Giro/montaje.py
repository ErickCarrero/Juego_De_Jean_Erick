"""Giro_unreal.jpg: la lámina aprobada (frente) y Giro_vistas (espalda) a la izquierda y las fotos del motor (fotos.py) a la derecha.

blender -b --factory-startup -P Arte/Giro/montaje.py [-- salida.jpg]
"""
import os, sys
import bpy
import numpy as np
AQUI = os.path.dirname(os.path.abspath(__file__))
VISTAS = os.path.join(AQUI, '..', '..', 'Saved', 'Vistas')
ALTO, HUECO = 560, 8


def lee(ruta, x0, y0, x1, y1):
    i = bpy.data.images.load(os.path.abspath(ruta))
    i.colorspace_settings.name = 'Non-Color'
    w, h = i.size
    p = np.empty(w * h * 4, np.float32)
    i.pixels.foreach_get(p)
    p = p.reshape(h, w, 4)[::-1, :, :3][y0:y1, x0:x1]
    h, w = p.shape[:2]
    n = round(w * ALTO / h)
    y, x = np.linspace(0, h - 1, ALTO), np.linspace(0, w - 1, n)
    a, b = y.astype(int), x.astype(int)
    c, d = np.minimum(a + 1, h - 1), np.minimum(b + 1, w - 1)
    u, v = (y - a)[:, None, None], (x - b)[None, :, None]
    return (p[a][:, b] * (1 - v) + p[a][:, d] * v) * (1 - u) + (p[c][:, b] * (1 - v) + p[c][:, d] * v) * u


def fila(partes):
    raya = np.ones((ALTO, HUECO, 3), np.float32)
    return np.concatenate([q for p in partes for q in (p, raya)][:-1], 1)


L = os.path.join(AQUI, 'Giro_lamina.jpg')
foto = lambda n, x0=150, x1=850, y0=0, y1=1000: lee(os.path.join(VISTAS, 'giro_%s.png' % n), x0, y0, x1, y1)
filas = [fila([lee(L, 585, 5, 1065, 805), foto('reposo'), foto('lado'), foto('trote', 100, 900)]),
         fila([lee(os.path.join(AQUI, 'Giro_vistas.jpg'), 2090, 100, 2890, 1433), foto('espalda'), foto('carrera'), foto('fondo', 100, 900)])]
ancho = max(f.shape[1] for f in filas)
filas = [np.pad(f, ((0, HUECO), (0, ancho - f.shape[1]), (0, 0)), constant_values=1) for f in filas]
todo = np.concatenate(filas)[:-HUECO]
h, w = todo.shape[:2]
o = bpy.data.images.new('montaje', w, h)
o.colorspace_settings.name = 'Non-Color'
o.pixels.foreach_set(np.dstack([todo, np.ones((h, w))])[::-1].astype(np.float32).ravel())
o.filepath_raw = os.path.abspath(sys.argv[sys.argv.index('--') + 1]) if '--' in sys.argv else os.path.join(AQUI, 'Giro_unreal.jpg')
o.file_format = 'JPEG'
o.save(quality=88)
print('GIRO_MONTAJE', w, h)
