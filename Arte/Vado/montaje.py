"""Vado_unreal.jpg: la lámina aprobada a la izquierda y las fotos del motor al lado, a la misma altura.

blender -b --factory-startup -P Arte/Vado/montaje.py -- reposo.png espalda.png corriendo.png   (fotos de 1600x900 de -PruebaModelo -VadoQA)
"""
import os, sys
import bpy
import numpy as np
AQUI = os.path.dirname(os.path.abspath(__file__))
ALTO = 900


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


reposo, espalda, corriendo = sys.argv[sys.argv.index('--') + 1:][:3]
partes = [lee(os.path.join(AQUI, 'Vado_lamina.jpg'), 480, 70, 1040, 850), lee(reposo, 400, 70, 1000, 900), lee(espalda, 520, 50, 1080, 860), lee(corriendo, 560, 230, 1300, 900)]
raya = np.ones((ALTO, 10, 3), np.float32)
fila = np.concatenate([q for p in partes for q in (p, raya)][:-1], 1)
h, w = fila.shape[:2]
o = bpy.data.images.new('montaje', w, h)
o.colorspace_settings.name = 'Non-Color'
o.pixels.foreach_set(np.dstack([fila, np.ones((h, w))])[::-1].astype(np.float32).ravel())
o.filepath_raw, o.file_format = os.path.join(AQUI, 'Vado_unreal.jpg'), 'JPEG'
o.save()
print('VADO_MONTAJE', w, h)
