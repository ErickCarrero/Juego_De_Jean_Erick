"""Emblemas del HUD y retrato de Vado.

    blender -b --factory-startup -P Arte/Vado/insignias.py

Escribe T_Hab_V_*.png aqui (los importa ImportarVado.py -SoloGolpes) y Content/Slate/Patrulla_Vado.png.
"""
import math
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector

AQUI = Path(__file__).resolve().parent
N = 512
Y, X = np.mgrid[0:N, 0:N] * 100. / N
TINTA, OXIDO, COBRE, AGUA, CLARA, CREMA = [np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]) for h in
                                           ('0b1c24', '7a3413', 'e08a3c', '118f86', '5cf2dc', 'fff1cf')]


class Hoja:
    def __init__(self):
        r = np.hypot(X - 50, Y - 50)
        self.c = TINTA + (np.array([.02, .17, .18])) * np.clip(1 - r / 75, 0, 1)[..., None]
        rng = np.random.default_rng(7)
        for x, y, t in rng.uniform((0, 0, .4), (100, 100, 1.3), (16, 3)):
            self.pon(np.hypot(X - x, Y - y) - t, OXIDO)

    def pon(self, d, color, a=1.):
        """Rellena donde la distancia con signo es negativa."""
        self.c += (color - self.c) * (np.clip(.5 - d * N / 200, 0, 1) * a)[..., None]

    def linea(self, puntos, w, color):
        for (ax, ay), (bx, by) in zip(puntos[:-1], puntos[1:]):
            ux, uy = bx - ax, by - ay
            t = np.clip(((X - ax) * ux + (Y - ay) * uy) / max(1e-6, ux * ux + uy * uy), 0, 1)
            self.pon(np.hypot(X - ax - t * ux, Y - ay - t * uy) - w / 2, color)

    def poli(self, puntos, color, borde=0):
        d, dentro = np.full((N, N), 1e9), np.zeros((N, N), bool)
        for (ax, ay), (bx, by) in zip(puntos, puntos[1:] + puntos[:1]):
            ux, uy = bx - ax, by - ay
            t = np.clip(((X - ax) * ux + (Y - ay) * uy) / (ux * ux + uy * uy), 0, 1)
            d = np.minimum(d, np.hypot(X - ax - t * ux, Y - ay - t * uy))
            if ay != by:
                dentro ^= ((ay > Y) != (by > Y)) & (X < ux * (Y - ay) / uy + ax)
        d = np.where(dentro, -d, d)
        if borde:
            self.pon(d - borde, TINTA)
        self.pon(d, color)

    def aro(self, x, y, r, ancho=1., giro=0., lleno=True):
        """Aro de cobre visto con escorzo `ancho`, con fondo turquesa y jirones."""
        c, s = math.cos(giro), math.sin(giro)
        u, v = ((X - x) * c + (Y - y) * s) / ancho, -(X - x) * s + (Y - y) * c
        q, a = np.hypot(u, v), np.arctan2(v, u)
        k = ancho if ancho < 1 else 1.
        for j in range(3):
            self.pon((np.abs(q - r * (1.2 + .07 * np.sin(3 * a + j * 2.1))) - r * .035) * k, OXIDO)
        self.pon((q - r * 1.13) * k, TINTA)
        if lleno:
            self.pon((q - r) * k, AGUA)
            self.pon(np.maximum((np.abs(((a / math.tau * 3 + q / r * 1.1) % 1) - .5) - .13) * r, q - r) * k, CLARA, .55)
            self.pon((q - r * .3) * k, CLARA, .7)
        self.pon((np.abs(q - r) - r * .12) * k, COBRE)
        self.pon((np.abs(q - r * 1.05) - r * .025) * k, CREMA)

    def puno(self, x, y, giro, t=1.):
        def g(p):
            c, s = math.cos(giro), math.sin(giro)
            return [(x + t * (a * c - b * s), y + t * (a * s + b * c)) for a, b in p]
        self.poli(g([(-34, -8), (-8, -9), (-8, 9), (-34, 8)]), COBRE, 2.6)
        self.poli(g([(-15, -11), (-6, -11), (-6, 11), (-15, 11)]), OXIDO, 2.2)
        self.poli(g([(-6, -12), (11, -13), (16, -8), (16, 9), (10, 13), (-6, 12)]), CREMA, 2.6)
        for b in (-5.5, .5, 6.5):
            self.linea(g([(4, b), (16, b)]), 1.5 * t, TINTA)

    def chispa(self, x, y, t, n=8, giro=0.):
        self.poli([(x + (t if i % 2 == 0 else t * .42) * math.cos(giro + i * math.pi / n), y + (t if i % 2 == 0 else t * .42) * math.sin(giro + i * math.pi / n))
                   for i in range(2 * n)], CREMA, 2)

    def guarda(self, nombre):
        m = np.clip(self.c, 0, 1).reshape(128, 4, 128, 4, 3).mean((1, 3))[::-1]
        im = bpy.data.images.new(nombre, 128, 128)
        im.pixels = np.dstack([m, np.ones((128, 128))]).astype(np.float32).ravel()
        im.filepath_raw, im.file_format = str(AQUI / f'T_Hab_{nombre}.png'), 'PNG'
        im.save()


def dibuja():
    h = Hoja(); h.chispa(78, 50, 21); h.aro(27, 50, 30, .45); h.puno(62, 50, 0, 1.05); h.guarda('V_Golpe')
    h = Hoja(); h.chispa(50, 50, 25, 9); h.aro(24, 50, 33, .4); h.aro(76, 50, 33, .4)
    for s in (-1, 1):
        h.poli([(50 + s * 48, 41), (50 + s * 48, 59), (50 + s * 39, 50)], CREMA, 2)
    h.guarda('V_Cierre')
    h = Hoja(); h.aro(30, 66, 24, .6, -.5); h.aro(66, 27, 17, .6, -.5)
    h.linea([(96, 92), (45, 72)], 9, TINTA); h.linea([(96, 92), (45, 72)], 5, COBRE)
    h.linea([(70, 30), (92, 48)], 9, TINTA); h.linea([(70, 30), (92, 48)], 5, COBRE)
    h.pon(np.hypot(X - 91, Y - 48) - 9, TINTA); h.pon(np.hypot(X - 91, Y - 48) - 6.5, CREMA); h.guarda('V_Desvio')
    h = Hoja()
    for i, (y, l, o) in enumerate(((28, 58, 30), (43, 74, 12), (58, 66, 20), (73, 46, 34))):
        p = [(o - 6 + l * t, y + 5 * math.sin(t * 6.5 + i)) for t in np.linspace(0, 1, 26)]
        h.linea(p, 11, TINTA); h.linea(p, 7, OXIDO if i % 2 else COBRE)
    h.pon(np.hypot((X - 73) / .95, Y - 45) - 21, TINTA); h.pon(np.hypot((X - 73) / .95, Y - 45) - 18, AGUA)
    h.poli([(73, 30), (78, 45), (73, 60), (68, 45)], CREMA, 1.5); h.guarda('V_Niebla')
    h = Hoja(); h.aro(27, 52, 37, .52); h.aro(73, 52, 37, .52)
    for s, y in ((1, 44), (-1, 60)):
        h.linea([(50 - s * 17, y), (50 + s * 10, y)], 9, TINTA); h.linea([(50 - s * 17, y), (50 + s * 10, y)], 5, CREMA)
        h.poli([(50 + s * 9, y - 8), (50 + s * 9, y + 8), (50 + s * 20, y)], CREMA, 2)
    h.guarda('V_Paso')
    h = Hoja(); h.chispa(50, 50, 21, 9)
    for i in range(6):
        a = i * math.pi / 3 + math.pi / 6
        h.aro(50 + 37 * math.cos(a), 50 + 37 * math.sin(a), 12.5, .5, a)
        h.puno(50 + 23 * math.cos(a), 50 + 23 * math.sin(a), a + math.pi, .5)
    h.guarda('V_Cruce')
    h = Hoja(); h.aro(50, 20, 34, .38, math.pi / 2); h.chispa(50, 84, 17, 9); h.puno(50, 66, math.pi / 2, 1.15); h.guarda('V_Caida')
    h = Hoja(); h.aro(50, 50, 36, 1., 0, False)
    for i in range(12):
        a = i * math.pi / 6
        h.linea([(50 + 24 * math.cos(a), 50 + 24 * math.sin(a)), (50 + 28 * math.cos(a), 50 + 28 * math.sin(a))], 2, CLARA)
    h.poli([(70, 24), (57, 57), (43, 43)], CREMA, 2); h.poli([(30, 76), (57, 57), (43, 43)], COBRE, 2)
    h.pon(np.hypot(X - 50, Y - 50) - 4.5, TINTA); h.guarda('V_Rumbo')


def retrato():
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Vado.blend'))
    s, u = bpy.context.scene, 1.
    cuerpo = bpy.data.objects['SKM_Vado']
    if max(cuerpo.dimensions) < 10:
        u = .01
    if 'SM_VadoAro' in bpy.data.objects:
        bpy.data.objects['SM_VadoAro'].hide_render = True
    cam = bpy.data.objects.new('Retrato', bpy.data.cameras.new('Retrato'))
    s.collection.objects.link(cam)
    foco = u * Vector((0, 0, 163))
    cam.location = foco + Vector((-150, -390, 5)) * u
    q = (foco - cam.location).to_track_quat('-Z', 'Y')
    cam.rotation_euler = q.to_euler()
    cam.data.type, cam.data.ortho_scale, cam.data.clip_end = 'ORTHO', 66 * u, 2000 * u
    s.camera = cam

    def fondo(xy, z, color):
        me = bpy.data.meshes.new('Fondo')
        me.from_pydata([foco + q @ (Vector((x, y, z)) * cam.data.ortho_scale) for x, y in xy], [], [tuple(range(len(xy)))])
        o = bpy.data.objects.new('Fondo', me)
        s.collection.objects.link(o)
        m = bpy.data.materials.new('Fondo')
        m.use_nodes = True
        e = m.node_tree.nodes.new('ShaderNodeEmission')
        e.inputs[0].default_value = (*color, 1)
        m.node_tree.links.new(e.outputs[0], next(n for n in m.node_tree.nodes if n.type == 'OUTPUT_MATERIAL').inputs[0])
        me.materials.append(m)
    fondo([(-1, -1), (1, -1), (1, 1), (-1, 1)], -2.1, (.006, .045, .05))
    fondo([(.03 + .47 * math.cos(i * math.tau / 96), .03 + .47 * math.sin(i * math.tau / 96)) for i in range(96)], -2, (.02, .42, .37))
    fondo([(-1, -1), (1, -1), (1, .57), (-1, -.69)], -1.9, (.42, .13, .03))
    s.render.resolution_x = s.render.resolution_y = 256
    s.render.resolution_percentage, s.render.film_transparent = 100, False
    s.render.image_settings.file_format = 'PNG'
    s.render.filepath = str(AQUI.parents[1] / 'Content/Slate/Patrulla_Vado.png')
    bpy.ops.render.render(write_still=True)


dibuja()
retrato()
print('VADO_INSIGNIAS_OK')
