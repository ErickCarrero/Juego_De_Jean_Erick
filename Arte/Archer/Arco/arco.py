"""Arco de Archer con el acabado dibujado de Trazo. Reemplaza a SM_D_F9UmbralArco (mismo nombre).

    blender -b --factory-startup --python-exit-code 1 -P Arte/Archer/Arco/arco.py

Ejes del juego, en cm: +X hacia el blanco, Z a lo largo, origen en la empuñadura. La cuerda no va en la malla: la coloca
ArcoVisualJE.h entre las muescas (CUERDA, 0, +-ALTO). Las palas quedan siempre delante de esa recta; `holgura` lo comprueba.
"""
import sys
from math import sin, cos, pi
from pathlib import Path
import bpy, bmesh
import numpy as np
from mathutils import Vector as V
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent / 'Trazo'))
import trazos_archer
SRC = (trazos_archer.RONIN / 'ronin.py').read_text(encoding='utf-8')
sitio = trazos_archer.uv
CUERDA, ALTO = -15.5, 78.                    # iguales a ArcoVisualJE.h
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system, sc.unit_settings.scale_length = 'METRIC', .01


def trae(a, b):
    exec(compile(SRC[SRC.index(a):SRC.index(b, SRC.index(a))], 'ronin:' + a, 'exec'), globals())


trae('class Malla:', 'def mezcla(')
trae('def rejilla(', 'def torno(')
trae('def tubo(', 'def cadena(')
trae('def hornear(', 'def armar(')
W = 'arco'                                   # sin huesos

# ---------------------------------------------------------------- pala: linea media (x, z) y seccion (medio grueso, medio ancho)
EJE = [(.4, 0), (1.6, 9), (3.6, 18), (4.6, 28), (3.4, 39), (-.4, 50), (-5.6, 60), (-10.2, 69), (-13.0, 76), (-12.6, 82), (-8.6, 87.5), (-3.6, 89.5)]
SEC = [(1.75, 1.75), (1.85, 1.8), (1.95, 2.5), (1.55, 2.7), (1.25, 2.45), (1.08, 2.15), (.95, 1.85), (.9, 1.6), (.95, 1.45), (.85, 1.2), (.55, .8), (.06, .08)]


def pala(s, n=52):
    c = curva([(x, 0, s * z) for x, z in EJE], n)
    r = [(np.interp(t, np.linspace(0, 1, len(SEC)), [q[0] for q in SEC]), np.interp(t, np.linspace(0, 1, len(SEC)), [q[1] for q in SEC])) for t in np.linspace(0, 1, n)]
    return c, r


def marco(c, i):
    t = (c[min(i + 1, len(c) - 1)] - c[max(i - 1, 0)]).normalized()
    y = V((0, 1, 0))
    f = y.cross(t).normalized()
    return t, (f if f.x > 0 else -f), y      # f: cara que mira al blanco


# seccion con cantos vivos: lomo ancho, vientre algo mas estrecho
PERFIL = [(1, 0), (.92, .55), (.45, 1), (-.45, .96), (-.95, .5), (-1, 0), (-.95, -.5), (-.45, -.96), (.45, -1), (.92, -.55)]


def anillo(c, r, i, extra=0.):
    t, f, y = marco(c, i)
    a, b = r[i]
    return [c[i] + f * (p * (a + extra)) + y * (q * (b + extra)) for p, q in PERFIL]


for s in (1, -1):
    c, r = pala(s)
    n = len(c)
    parte = 'Pala'
    rejilla([anillo(c, r, i) for i in range(4, n)], 'acero', W, True, True, lambda j, i: (i / 10, 1 - j / (n - 5)))
    parte = 'Nervio'                         # lomo de plata, como los ribetes de la armadura
    fil = []
    for i in range(12, n - 3):
        t, f, y = marco(c, i)
        a, b = r[i]
        g = .55 * min(1, (i - 11) / 4, (n - 3 - i) / 6)
        fil.append([c[i] + f * (a * .8) - y * (b * .34), c[i] + f * (a + .1 + g) - y * (b * .13), c[i] + f * (a + .1 + g) + y * (b * .13), c[i] + f * (a * .8) + y * (b * .34)])
    rejilla(fil, 'plata', W, False, False, lambda j, i: (i / 3, j / (len(fil) - 1)), linea=.5)
    parte = 'Virola'
    for i0, k in ((9, 2), (21, 2), (44, 2)):
        rejilla([anillo(c, r, i, e) for i, e in ((i0, 0.), (i0, .38), (i0 + k, .38), (i0 + k, 0.))], 'plata', W, True, False, lambda j, i: (i / 10, j / 3), linea=.7)
    parte = 'Barba'                          # dos hojas de acero en el lomo: la silueta del arco anterior, sin tapar la cuerda
    for j, (i0, largo) in enumerate(((12, 16.), (17, 11.5))):
        t, f, y = marco(c, i0)
        base = c[i0] + f * (r[i0][0] * .4)
        d = (t * .86 + f * (.52 - .06 * j)).normalized()
        q = curva([base, base + d * largo * .5 + f * 1.6, base + d * largo + f * .5 + t * 1.2], 9)
        filas = []
        for m, p in enumerate(q):
            u = m / 8
            an, gr = 3.0 * (1 - u) ** .75 + .04, (.62 - .05 * j) * (1 - u) + .03
            h = d.cross(y).normalized()
            filas.append([p + h * an, p + y * gr, p - h * an, p - y * gr])
        rejilla(filas, 'acero', W, True, True, lambda a, b: (b / 4, 1 - a / 8), linea=.8)
    parte = 'Muesca'                         # encaje donde se apoya la cuerda
    p = V((CUERDA, 0, s * ALTO))
    m = min(range(n), key=lambda i: abs(c[i].z - s * ALTO))
    t, f, y = marco(c, m)
    tubo('plata', W, [c[m] - y * (r[m][1] + .55), c[m] + y * (r[m][1] + .55)], .62, 8, linea=.6)
    tubo('plata', W, [c[m] - f * r[m][0] * .5, p + V((-.35, 0, 0))], [.95, .5], 8, linea=.6)
    parte = 'Gema'
    i0 = 11
    t, f, y = marco(c, i0)
    for lado in (1, -1):
        g = c[i0 + 1] + y * lado * r[i0 + 1][1]
        pts = [[g + t * (2.3 * cos(q) * e) + f * (1.05 * sin(q) * e) + y * lado * h for q in [2 * pi * k / 6 for k in range(6)]] for e, h in ((1, -.4), (.95, .25), (.45, .75))]
        rejilla(pts, 'gema', W, True, 'fin', lambda j, i: (.5 + (.45, .4, .2)[j] * cos(2 * pi * i / 6), .5 + (.45, .4, .2)[j] * sin(2 * pi * i / 6)), linea=.6)

parte = 'Empunadura'
mango = curva([(.4, 0, z) if abs(z) < 1 else ((.4 + abs(z) * .1), 0, z) for z in (-11, -6, 0, 6, 11)], 25)
filas = []
for i, p in enumerate(mango):
    v = .16 * (i % 2)                        # vueltas de cuero
    filas.append([p + V(((1.85 + v) * cos(a), (1.65 + v) * sin(a), .5 * sin(a))) for a in [2 * pi * k / 14 for k in range(14)]])
rejilla(filas, 'cuero', W, True, True, lambda j, i: (i / 14, 1 - j / 24))
for s in (1, -1):
    tubo('plata', W, [(1.35, 0, s * 9.8), (1.5, 0, s * 11.4)], 2.35, 14, linea=.7)


# ---------------------------------------------------------------- comprobar antes de guardar
def holgura():
    """Distancia minima de la cuerda (reposo y tensada) a las palas, sin contar la muesca."""
    pala_ = np.array([M.v[i] for k in ('Pala', 'Nervio', 'Virola', 'Barba', 'Gema', 'Empunadura') for i in M.partes[k]])
    peor = {}
    for nombre, nudo in (('reposo', (CUERDA, 0, 0)), ('media', (-40, 0, 0)), ('tensa', (-68, 0, 0)), ('tensa_baja', (-66, 5, -10)), ('tensa_alta', (-66, -5, 10))):
        for s in (1, -1):
            a, b = np.array(nudo, float), np.array((CUERDA, 0, s * ALTO))
            q = pala_[(pala_[:, 2] * s > 0) & (np.abs(pala_[:, 2]) < ALTO - 6)]
            t = np.clip(((q - a) @ (b - a)) / ((b - a) @ (b - a)), 0, 1)[:, None]
            peor[nombre, s] = float(np.linalg.norm(q - a - t * (b - a), axis=1).min())
            delante = q[:, 0] - (a + t * (b - a))[:, 0]
            assert delante.min() > .5, (nombre, s, delante.min())
    print('HOLGURA', {k: round(v, 2) for k, v in peor.items()})
    assert min(peor.values()) > .6


holgura()
N = 'SM_D_F9UmbralArco'
me = bpy.data.meshes.new(N)
me.from_pydata(M.v, [], M.f)
me.uv_layers.new().data.foreach_set('uv', np.array(M.uv, np.float32).ravel())
bm = bmesh.new()
bm.from_mesh(me)
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
bm.to_mesh(me)
bm.free()
assert not me.validate()
tmp = bpy.data.objects.new('Horno', me)
sc.collection.objects.link(tmp)
ao = hornear(me, tmp)
bpy.data.objects.remove(tmp, do_unlink=True)
nv = len(M.v)
ng = np.empty(nv * 3, np.float32)
me.vertices.foreach_get('normal', ng)
ng = ng.reshape(-1, 3)
caras = [tuple(p.vertices) for p in me.polygons]
uvs = np.empty(len(me.loops) * 2, np.float32)
me.uv_layers[0].data.foreach_get('uv', uvs)
uvs = uvs.reshape(-1, 2)
ini = [p.loop_start for p in me.polygons]
# segunda piel volteada: la linea de tinta
f2 = caras + [tuple(nv + i for i in reversed(c)) for c in caras]
u2 = np.concatenate([uvs] + [uvs[a:a + len(c)][::-1] for a, c in zip(ini, caras)])
final = bpy.data.meshes.new(N)
final.from_pydata(M.v + M.v, [], f2)
final.uv_layers.new().data.foreach_set('uv', u2.ravel())
for m in ('Amatista', 'Linea'):
    final.materials.append(bpy.data.materials.new(m))
final.polygons.foreach_set('material_index', np.array([0] * len(caras) + [1] * len(caras), np.int32))
final.polygons.foreach_set('use_smooth', np.ones(len(f2), bool))
co = final.color_attributes.new('AO', 'FLOAT_COLOR', 'POINT')
final.color_attributes.active_color = co
col = np.ones((2 * nv, 4), np.float32)
col[:, 0], col[:, 1], col[:, 2] = np.tile(ao, 2), np.tile(np.array(M.linea), 2), 0
co.data.foreach_set('color', col.ravel())
final.normals_split_custom_set_from_vertices(np.concatenate([ng, ng]).tolist())
ob = bpy.data.objects.new(N, final)
sc.collection.objects.link(ob)
bpy.ops.object.select_all(action='DESELECT')
ob.select_set(True)
bpy.context.view_layer.objects.active = ob
# Mismos ejes que Arte/Archer/Exportar.py: alli la malla ya iba en ejes del juego.
bpy.ops.export_scene.fbx(filepath=str(AQUI / (N + '.fbx')), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', apply_unit_scale=True, mesh_smooth_type='FACE', colors_type='LINEAR', prioritize_active_color=True, path_mode='STRIP')
bpy.ops.wm.save_as_mainfile(filepath=str(AQUI / 'Arco.blend'))
print('ARCO_OK', nv, 'vertices', sum(len(c) - 2 for c in caras), 'triangulos', [round(x, 1) for x in ob.dimensions])
