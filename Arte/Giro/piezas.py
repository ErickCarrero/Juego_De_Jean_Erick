"""Emblemas del HUD, retrato y relampagos sueltos de Giro. Se corre despues de giro.py.

    python Arte/Giro/piezas.py

Escribe T_Hab_G_*.png, Content/Slate/Patrulla_Giro.png, SM_GiroChispa0..2.fbx (un rayo de 1 m hacia +X) y SM_GiroAnillo.fbx (radio de medio metro, eje Z).
En los relampagos el rojo de vertice es 1 en el nucleo y 0 en el halo, como en el cuerpo. Usa la clase Hoja y el retrato de Arte/Vado/insignias.py.
"""
import math, random, sys
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector as V
AQUI = Path(__file__).resolve().parent
ref = AQUI.parent / 'Vado' / 'insignias.py'
s = ref.read_text(encoding='utf-8').rsplit('\ndibuja()\nretrato()', 1)[0]
for a, b in (("Path(__file__).resolve().parent", "Path(%r)" % str(AQUI)), ('Vado.blend', 'Giro.blend'), ('SKM_Vado', 'SKM_Giro'), ('Patrulla_Vado', 'Patrulla_Giro'),
             ("('0b1c24', '7a3413', 'e08a3c', '118f86', '5cf2dc', 'fff1cf')", "('0d1226', '27408f', 'f0b21c', '2a63d8', '8fdcff', 'fffbe0')"), ('[.02, .17, .18]', '[.05, .10, .30]'),
             ('(.006, .045, .05)', '(.010, .016, .060)'), ('(.02, .42, .37)', '(.05, .20, .75)'), ('(.42, .13, .03)', '(.80, .40, .02)'), ('((0, 0, 163))', '((0, 4, 172))'), ('66 * u, 2000', '88 * u, 2000')):
    assert a in s, a
    s = s.replace(a, b)
# dos tambores flotando a los lados de la cabeza
a = "    cam = bpy.data.objects.new('Retrato'"
assert s.count(a) == 1
s = s.replace(a, '''    for x, z, g in ((41, 151, .25), (-43, 178, -.5)):
        o = bpy.data.objects['SM_GiroTambor'].copy()
        s.collection.objects.link(o)
        o.hide_render = False
        o.hide_set(False)
        o.location, o.rotation_mode, o.rotation_euler = (x, 14, z), 'XYZ', (math.pi / 2, 0, g)
''' + a)
exec(compile(s, str(ref), 'exec'))


def rayo(h, puntos, w=6., c=None):
    h.linea(puntos, w + 5, TINTA)
    h.linea(puntos, w, CLARA if c is None else c)
    h.linea(puntos, w * .42, CREMA)


def lanza(h, x, y, giro, t=1.):
    """Vara de Giro: mango azul, anillo de cobre y punta de luz."""
    c, s = math.cos(giro), math.sin(giro)
    g = lambda p: [(x + t * (a * c - b * s), y + t * (a * s + b * c)) for a, b in p]
    h.poli(g([(-34, -3.5), (6, -3.5), (6, 3.5), (-34, 3.5)]), COBRE, 2.4)
    for q in (-24, -15, -6):
        h.linea(g([(q, -3), (q, 3)]), 1.8 * t, TINTA)
    h.poli(g([(4, -8), (10, -8), (10, 8), (4, 8)]), COBRE, 2.2)
    h.poli(g([(10, -6), (34, 0), (10, 6)]), CREMA, 2.4)


def emblemas():
    h = Hoja()
    h.pon(np.hypot(X - 50, (Y - 66) / .5) - 32, TINTA); h.pon(np.hypot(X - 50, (Y - 66) / .5) - 28, CREMA); h.pon(np.abs(np.hypot(X - 50, (Y - 66) / .5) - 28) - 2.5, COBRE)
    lanza(h, 30, 36, 1.0, .8); lanza(h, 70, 36, math.pi - 1.0, .8); h.guarda('G_Redoble')
    h = Hoja()
    for y in (30, 50, 70):
        rayo(h, [(4, y), (18, y - 5), (28, y + 4), (44, y)], 3.5)
    lanza(h, 54, 50, 0, 1.25); h.guarda('G_Lanza')
    h = Hoja()
    for k, a in enumerate((1., .55)):                                              # la copia detras, el cuerpo delante
        x = 34 + 30 * k
        col = (CLARA, COBRE)[k]
        h.poli([(x - 13, 88), (x - 9, 48), (x + 9, 48), (x + 13, 88)], col, 2.4)
        h.pon(np.hypot(X - x, Y - 36) - 12.5, TINTA); h.pon(np.hypot(X - x, Y - 36) - 10, col)
        for q in (-1, 1):
            h.linea([(x + q * 7, 28), (x + q * 13, 19), (x + q * 9, 13), (x + q * 14, 4)], 3.4, col)
        h.linea([(x - 7, 36), (x - 2, 33), (x + 2, 38), (x + 7, 35)], 2.6, TINTA)
    h.guarda('G_Imagen')
    h = Hoja()
    for x, c in ((20, AGUA), (46, CLARA)):
        h.poli([(x, 16), (x + 22, 16), (x + 40, 50), (x + 22, 84), (x, 84), (x + 18, 50)], c, 3)
    h.guarda('G_Quiebro')
    h = Hoja()
    for i, (y, x) in enumerate(((22, 20), (40, 6), (60, 12), (78, 26))):
        rayo(h, [(x, y), (x + 16, y - 6), (x + 26, y + 5), (x + 44, y - 2)], 4.5, COBRE)
    h.poli([(58, 8), (90, 8), (72, 42), (92, 42), (50, 94), (61, 56), (44, 56)], COBRE, 3); h.poli([(64, 14), (80, 14), (64, 47), (80, 47), (60, 73), (68, 51), (52, 51)], CREMA); h.guarda('G_Fondo')
    h = Hoja()
    for r, k in ((40, 0.), (28, 1.6), (15, 3.2)):
        p = [(50 + r * (1 + .10 * (i % 2)) * math.cos(k + i * .42), 50 + r * (1 + .10 * (i % 2)) * math.sin(k + i * .42)) for i in range(13)]
        rayo(h, p, 5.)
    h.chispa(50, 50, 10, 6); h.guarda('G_Vortice')
    h = Hoja(); h.chispa(50, 84, 19, 9)
    rayo(h, [(22, 14), (76, 24), (28, 36), (68, 46), (36, 57)], 4.); lanza(h, 50, 46, math.pi / 2, 1.1); h.guarda('G_Taladro')
    h = Hoja()
    for x in (16, 40):
        rayo(h, [(x - 12, 62), (x, 55), (x + 8, 66), (x + 24, 58)], 4.5)
    for i, x in enumerate((24, 50, 78)):
        h.pon(np.hypot(X - x, Y - 40) - 11, TINTA); h.pon(np.hypot(X - x, Y - 40) - 8.5, (CLARA, CLARA, COBRE)[i])
    h.guarda('G_Rebufo')


def tubo(vs, fs, col, P, w, rojo, cerrado):
    """Tubo de cuatro lados; acaba en punta si no se cierra."""
    n, b = len(P), len(vs)
    for i, p in enumerate(P):
        a, c = P[(i - 1) % n] if cerrado or i else p, P[(i + 1) % n] if cerrado or i < n - 1 else p
        t = (c - a).normalized()
        u = t.cross(V((0, 0, 1)) if abs(t.z) < .9 else V((0, 1, 0))).normalized()
        v = t.cross(u)
        r = w if cerrado else w * (.12 + .88 * math.sin(math.pi * (.06 + .88 * i / (n - 1))) ** .7)
        for k in range(4):
            g = math.tau * k / 4 + .4
            vs.append(p + (u * math.cos(g) + v * math.sin(g)) * r)
            col.append((rojo, 0, 0, 1))
    for i in range(n if cerrado else n - 1):
        j = (i + 1) % n
        for k in range(4):
            fs.append((b + i * 4 + k, b + i * 4 + (k + 1) % 4, b + j * 4 + (k + 1) % 4, b + j * 4 + k))


def pieza(nombre, caminos, cerrado=False):
    vs, fs, col = [], [], []
    for P, w in caminos:
        tubo(vs, fs, col, P, w, 1., cerrado)
        tubo(vs, fs, col, P, w * 2.6, 0., cerrado)
    me = bpy.data.meshes.new(nombre)
    me.from_pydata([tuple(v) for v in vs], [], fs)
    me.polygons.foreach_set('use_smooth', [True] * len(fs))
    c = me.color_attributes.new('AO', 'BYTE_COLOR', 'POINT')
    for d, q in zip(c.data, col):
        d.color = q
    me.color_attributes.active_color = c
    me.uv_layers.new(name='UVMap')
    me.materials.append(next(m for m in bpy.data.materials if m.name.split('.')[0] == 'Rayo'))
    o = bpy.data.objects.new(nombre, me)
    bpy.context.scene.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=str(AQUI / (nombre + '.fbx')), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=False, bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
    print(nombre, len(fs), [round(x, 1) for x in o.dimensions])


def relampagos():
    for k in range(3):
        r = random.Random(40 + k)
        P = [V((100 * (i + (r.uniform(-.25, .25) if 0 < i < 9 else 0)) / 9, 0 if i in (0, 9) else r.uniform(-7, 7), 0 if i in (0, 9) else r.uniform(-7, 7))) for i in range(10)]
        caminos = [(P, 1.1)]
        for _ in range(2):
            a = P[r.randrange(2, 7)]
            q = V((r.uniform(.5, 1), r.uniform(-1, 1), r.uniform(-1, 1)))
            caminos.append(([a, a + q * 8 + V((0, 2, -3)), a + q * 15, a + q * 24], .6))
        pieza('SM_GiroChispa%d' % k, caminos)
    r = random.Random(9)
    pieza('SM_GiroAnillo', [([V((50 * q * math.cos(math.tau * i / 28), 50 * q * math.sin(math.tau * i / 28), r.uniform(-3, 3))) for i in range(28) for q in (r.uniform(.90, 1.08),)], w) for w in (1.1, .7)], True)


emblemas()
retrato()
relampagos()
print('GIRO_PIEZAS_OK')
