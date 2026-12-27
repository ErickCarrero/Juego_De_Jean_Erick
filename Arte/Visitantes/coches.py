"""Vehiculos voladores de los visitantes. Cada uno tiene cuerpo, capota de vidrio con bisagra atras y un asiento.
blender -b --factory-startup --python-exit-code 1 -P Arte/Visitantes/coches.py -- [nombres] [--exportar] [--foto=salida.png]
Medidas de Unreal: frente hacia +X, Y a la derecha. El origen queda a 24 cm del piso cuando esta estacionado."""
import sys, os, time
from pathlib import Path
AQUI = Path(__file__).resolve().parent
exec(compile((AQUI.parent / 'Restaurante' / 'taller.py').read_text(encoding='utf8'), 'taller.py', 'exec'))
import numpy as np
from mathutils.bvhtree import BVHTree
D = AQUI
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
COLORES.update({'Pintura1': (.05, .30, .33), 'Pintura2': (.75, .66, .48), 'Cromo': (.75, .76, .78), 'Asiento': (.42, .07, .05), 'Interior2': (.06, .065, .08), 'Vidrio': (.55, .85, .95), 'Faro': (1, .82, .5),
                'Piloto': (1, .06, .04), 'Impulso': (.2, .65, 1), 'Goma2': (.02, .02, .024), 'Madera2': (.33, .16, .07), 'Lona2': (.55, .42, .25), 'Laton': (.72, .42, .14), 'Roca2': (.16, .17, .21), 'Hoja': (.14, .32, .08), 'Aguja2': (.9, .85, .7)})
LUCES.update({'Faro': 5, 'Piloto': 5, 'Impulso': 7})


def curva(tabla, n):
    """Interpola con Catmull-Rom (sin rebotes) una tabla de estaciones."""
    T = np.array(tabla, float); x = T[:, 0]; X = np.linspace(x[0], x[-1], n); out = [X]
    for c in range(1, T.shape[1]):
        y_ = T[:, c]; h = np.diff(x); d = np.diff(y_) / h; m = np.zeros(len(x))
        for i in range(1, len(x) - 1):
            if d[i - 1] * d[i] > 0:
                w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; m[i] = (w1 + w2) / (w1 / d[i - 1] + w2 / d[i])
        m[0], m[-1] = d[0], d[-1]
        i = np.clip(np.searchsorted(x, X, 'right') - 1, 0, len(h) - 1); t = (X - x[i]) / h[i]
        out.append((2 * t ** 3 - 3 * t ** 2 + 1) * y_[i] + (t ** 3 - 2 * t ** 2 + t) * h[i] * m[i] + (-2 * t ** 3 + 3 * t ** 2) * y_[i + 1] + (t ** 3 - t ** 2) * h[i] * m[i + 1])
    return np.stack(out, 1)


class Cuerpo:
    """Volumen liso de x0 a x1. tabla: (x, medio ancho, z abajo, z arriba, exponente). Los extremos se cierran redondos."""
    def __init__(s, tabla, punta=(26, 26), n=54, m=44, vientre=0.0):
        filas = curva(tabla, n); L = []
        a, b = filas[0], filas[-1]
        def tapa(f, largo, S):
            q = []
            for k in range(1, 9):
                t = k / 8; e = max(.02, math_cos(t)); c = (f[2] + f[3]) / 2; h = (f[3] - f[2]) / 2
                q.append(np.array([f[0] + S * largo * sin(t * pi / 2), f[1] * (.0 + e), c - h * e, c + h * e, f[4] + (2.2 - f[4]) * t]))
            return q
        L = tapa(a, punta[0], -1)[::-1] + list(filas) + tapa(b, punta[1], 1)
        s.L = L; s.m = m; s.vientre = vientre
        s.P = [[s.punto(f, j / m) for j in range(m)] for f in L]
        me = s.malla(); s.bvh = BVHTree.FromBMesh(me); me.free()

    def punto(s, f, u):
        x, w, z0, z1, e = f; a = tau * u; g = lambda v: abs(v) ** (2 / e) * (1 if v >= 0 else -1)
        c, h = (z0 + z1) / 2, (z1 - z0) / 2; ca, sa = g(cos(a)), g(sin(a))
        return (x, w * ca * (1 - s.vientre * max(0, -sa) ** 1.5), c + h * sa)

    def malla(s, mats=None, pieza=None):
        b = bmesh.new(); F = [[b.verts.new(y(p)) for p in fila] for fila in s.P]
        for i in range(len(F) - 1):
            for j in range(s.m):
                k = (j + 1) % s.m; b.faces.new((F[i][j], F[i + 1][j], F[i + 1][k], F[i][k]))
        b.faces.new(F[0]); b.faces.new(F[-1][::-1])
        bmesh.ops.recalc_face_normals(b, faces=b.faces[:]); return b

    def toca(s, o, d):
        """Punto y normal donde un rayo (en Unreal) toca el cuerpo."""
        r = s.bvh.ray_cast(y(o), y(d).normalized())
        return (V((r[0].x, -r[0].y, r[0].z)), V((r[1].x, -r[1].y, r[1].z))) if r[0] else (V(o), V((0, 0, 1)))

    def arriba(s, x, yy): return s.toca((x, yy, 400), (0, 0, -1))[0]
    def frente(s, yy, z):
        """Punto del morro. Se acerca al centro hasta tocar el cuerpo."""
        for k in range(40):
            a, n = s.toca((400, yy * (1 - k / 40), z), (-1, 0, 0))
            if a.x < 399: return a, n
        raise ValueError((yy, z))
    def lado(s, x, z, S):
        """Punto del costado. Si z cae fuera del cuerpo busca la altura mas cercana que lo toque."""
        for k in range(30):
            for dz in (k, -k):
                a, n = s.toca((x, S * 400, z + dz), (0, -S, 0))
                if abs(a.y) < 399: return a, n
        raise ValueError((x, z))


def math_cos(t): return cos(t * pi / 2)


def poner_malla(p, b, elegir, liso=True):
    """Reparte las caras de b en ranuras segun elegir(centro en Unreal, normal)."""
    grupos = {}
    b.normal_update()
    for f in b.faces:
        c = f.calc_center_median(); grupos.setdefault(elegir((c.x, -c.y, c.z), (f.normal.x, -f.normal.y, f.normal.z)), []).append(f.index)
    b.faces.ensure_lookup_table()
    for mat, idx in grupos.items():
        q = b.copy(); q.faces.ensure_lookup_table(); s_ = set(idx)
        bmesh.ops.delete(q, geom=[f for f in q.faces if f.index not in s_], context='FACES'); p.sumar(q, mat, liso=liso)
    b.free()


def restar(b, cortes):
    """Boolean exacto. Las caras nuevas quedan marcadas con material 1."""
    me = bpy.data.meshes.new('a'); b.to_mesh(me); b.free(); me.materials.append(material('Pintura1')); o = bpy.data.objects.new('a', me); bpy.context.scene.collection.objects.link(o)
    lista = []
    for c in cortes:
        mc = bpy.data.meshes.new('c'); c.to_mesh(mc); c.free(); mc.materials.append(material('Interior2')); oc = bpy.data.objects.new('c', mc); bpy.context.scene.collection.objects.link(oc)
        mo = o.modifiers.new('b', 'BOOLEAN'); mo.operation, mo.solver, mo.object = 'DIFFERENCE', 'EXACT', oc; mo.material_mode = 'TRANSFER'; lista.append(oc)
    dg = bpy.context.evaluated_depsgraph_get(); r = o.evaluated_get(dg).to_mesh(); q = bmesh.new(); q.from_mesh(r)
    for x in lista + [o]: bpy.data.objects.remove(x)
    return q


def tina(cx, rx, ry, z0, z1, e=2.4, n=48, afina=.86):
    """Hueco de la cabina."""
    b = bmesh.new(); g = lambda v: abs(v) ** (2 / e) * (1 if v >= 0 else -1); F = []
    for z, k in ((z0, afina * .9), (z0 + 6, afina * .98), (z0 + 20, afina), (z1, 1.0), (z1 + 200, 1.0)):
        F.append([b.verts.new(y((cx + rx * k * g(cos(tau * i / n)), ry * k * g(sin(tau * i / n)), z))) for i in range(n)])
    for i in range(len(F) - 1):
        for j in range(n): b.faces.new((F[i][j], F[i][(j + 1) % n], F[i + 1][(j + 1) % n], F[i + 1][j]))
    b.faces.new(F[0]); b.faces.new(F[-1]); bmesh.ops.recalc_face_normals(b, faces=b.faces[:]); return b


def cabina(p, q, c, cx, rx, ry, alto, piso, atras=0, e=2.4, aro=3.6, costillas=(), mat='Cromo', elegir=None, planos=()):
    """Corta la tina en el cuerpo c y monta aro (cuerpo) y burbuja (capota q, con el origen en la bisagra). Devuelve la bisagra."""
    g = lambda v: abs(v) ** (2 / e) * (1 if v >= 0 else -1); n = 56
    borde = []
    for i in range(n):
        a = tau * i / n; x, yy = cx + rx * g(cos(a)), ry * g(sin(a)); borde.append(V((x, yy, c.arriba(x, yy).z)))
    zs = [b.z for b in borde]; m = restar(c.malla(), [tina(cx, rx, ry, piso, max(zs) - 30, e)])
    caras = {f.index: f.material_index for f in m.faces}
    dentro = m.copy(); dentro.faces.ensure_lookup_table(); bmesh.ops.delete(dentro, geom=[f for f in dentro.faces if f.material_index != 1], context='FACES'); p.sumar(dentro, 'Interior2')
    bmesh.ops.delete(m, geom=[f for f in m.faces if f.material_index == 1], context='FACES')
    for o_, n_ in planos: bmesh.ops.bisect_plane(m, geom=m.verts[:] + m.edges[:] + m.faces[:], plane_co=y(o_), plane_no=y(n_), dist=.01)   # borde limpio entre colores
    poner_malla(p, m, elegir or (lambda c_, n_: 'Pintura1'))
    suave = []
    for i in range(n): suave.append(sum((borde[(i + k) % n] for k in (-2, -1, 0, 1, 2)), V((0, 0, 0))) / 5)
    b2 = [V((borde[i].x, borde[i].y, suave[i].z + 1.0)) for i in range(n)]
    p.barrer(b2, [(aro * cos(tau * k / 10), aro * sin(tau * k / 10)) for k in range(10)], mat, cerrado=True)
    bis = V((cx - rx, 0, b2[n // 2].z + 3)); zc = sum(b.z for b in b2) / n
    def dom(i, t, inf=0.0):
        a = b2[i % n]; f = t * pi / 2; k = cos(f) ** .86 if t < 1 else 0
        return V((cx + (a.x - cx) * k * (1 - .985 * inf) if False else cx + (a.x - cx) * k - atras * sin(f), a.y * k, a.z * (1 - sin(f)) + zc * sin(f) + alto * sin(f) + 3.0)) - bis
    N = 14; filas = [[dom(i, t / N) for i in range(n)] for t in range(N)]; b = bmesh.new(); uv = b.loops.layers.uv.verify()
    F = [[b.verts.new(y(v)) for v in f] for f in filas]; cima = b.verts.new(y(dom(0, 1)))
    for i in range(N - 1):
        for j in range(n): b.faces.new((F[i][j], F[i][(j + 1) % n], F[i + 1][(j + 1) % n], F[i + 1][j]))
    for j in range(n): b.faces.new((F[-1][j], F[-1][(j + 1) % n], cima))
    bmesh.ops.recalc_face_normals(b, faces=b.faces[:]); q.sumar(b, 'Vidrio')
    q.barrer([dom(i, 0) for i in range(n)], [(aro * .62 * cos(tau * k / 8), aro * .62 * sin(tau * k / 8)) for k in range(8)], mat, cerrado=True)
    for grados in costillas:   # nervios de metal sobre el vidrio
        i = round(grados / 360 * n) % n; h = (i + n // 2) % n
        cam = [dom(i, t / 16) for t in range(17)] + ([dom(h, t / 16) for t in range(15, -1, -1)] if grados % 180 else [])
        q.barrer(cam, [(1.9 * cos(tau * k / 8), 1.9 * sin(tau * k / 8)) for k in range(8)], mat)
    for S in (-1, 1): p.cil((bis.x - 1, S * 15, bis.z + 1), 4.4, 13, mat, eje='y', seg=16); q.cil((0, S * 28 * .3, 0), 3.4, 9, mat, eje='y', seg=14)
    return bis


def moldura(p, c, pts, S, mat='Cromo', r=2.2, alto=None, sale=.4, n=7):
    """Tira que sigue el costado: pts = (x, z)."""
    P = []
    for (x0, z0), (x1, z1) in zip(pts, pts[1:]):
        for k in range(n): t = k / n; P.append((x0 + (x1 - x0) * t, z0 + (z1 - z0) * t))
    P.append(pts[-1]); C = []
    for x, z in P:
        a, nn = c.lado(x, z, S); C.append(a + nn * sale)
    h = alto or r
    p.barrer(C, [(r * .55 * cos(tau * k / 8), h * sin(tau * k / 8)) for k in range(8)], mat)


def linea(p, c, pts, r=.75):
    """Junta de panel: puntos (origen, direccion) que se proyectan sobre el cuerpo."""
    C = []
    for o, d in pts: a, nn = c.toca(o, d); C.append(a + nn * .05)
    p.barrer(C, [(r * cos(tau * k / 6), r * .5 * sin(tau * k / 6)) for k in range(6)], 'Goma2')


def costura(p, c, x, S, z0, z1, n=12): linea(p, c, [((x, S * 400, z0 + (z1 - z0) * k / n), (0, -S, 0)) for k in range(n + 1)])


def impulsor(p, x, yy, z, r=34, mat='Cromo', cuerpo='Pintura1'):
    """Cojin antigravedad bajo el chasis."""
    p.torno((x, yy, z), [(r * .60, -15), (r * .86, -13), (r, -5), (r * 1.02, 3), (r * .92, 13), (r * .6, 20), (0, 21)], cuerpo, 32)
    p.aro((x, yy, z - 6), r * .98, 3.0, mat, seg=32, lados=10)
    p.torno((x, yy, z), [(0, -12), (r * .34, -13), (r * .58, -14.5), (r * .62, -14)], 'Impulso', 28)
    for k in range(3): p.aro((x, yy, z - 14.4), r * (.16 + .18 * k), 1.0, 'Goma2', seg=24, lados=6)


def tobera(p, x, yy, z, r=20, largo=34, mat='Cromo', cuerpo='Pintura1'):
    p.torno((x, yy, z), [(r * .3, 12), (r * .8, 10), (r * 1.02, 2), (r * 1.05, -largo * .5), (r * .92, -largo), (r * .80, -largo - 2), (r * .74, -largo + 6), (0, -largo + 9)], cuerpo, 30, eje='x')
    p.aro((x - largo + .5, yy, z), r * .88, 2.4, mat, eje='x', seg=30, lados=8)
    p.torno((x - largo + 8, yy, z), [(0, -2.2), (r * .5, -2), (r * .73, 0)], 'Impulso', 26, eje='x')


def faro(p, c, yy, z, r=15, x=300, aro='Cromo', mat='Faro', S=1, sale=0, parpado=None):
    a, n = c.toca((x * S, yy, z), (-S, 0, 0)); g = math_deg2(atan2(n.y, n.x)); xx = a.x - S * r * .30 + S * sale
    with p.en((xx, yy, z), (0, 0, g if S > 0 else g)):
        p.torno((0, 0, 0), [(r * 1.0, -r * .8), (r * 1.22, r * .05), (r * 1.18, r * .30), (r * 1.02, r * .38), (r * .94, r * .24)], aro, 30, eje='x')
        p.torno((0, 0, 0), [(r * .96, r * .2), (r * .82, r * .46), (r * .46, r * .64), (0, r * .70)], mat, 26, eje='x')
        if parpado: p.torno((r * .02, 0, r * .10), [(r * 1.26, -r * .4), (r * 1.34, r * .2), (r * 1.30, r * .62), (r * 1.20, r * .60)], parpado, 18, eje='x', arco=pi, rot=(-90 if True else 0, 0, 0))


def math_deg2(a): return a * 180 / pi


def butaca(p, x, yy, z, ancho=62, mat='Asiento', alto=62):
    p.caja((x + 6, yy, z - 9), (56, ancho, 18), mat, bisel=8, seg=4)
    p.caja((x - 24, yy, z + alto * .42), (17, ancho, alto), mat, bisel=8, seg=4, rot=(0, -10, 0))
    for k in range(4): p.caja((x - 15 , yy - ancho * .33 + ancho * .22 * k, z + alto * .40), (9, ancho * .19, alto * .74), mat, bisel=4, seg=3, rot=(0, -10, 0))


def mandos(p, x, yy, z, ancho=80, timon=17):
    """Tablero, volante e indicadores."""
    p.caja((x + 14, 0, z), (34, ancho, 20), 'Interior2', bisel=8, seg=4); p.caja((x - 1, 0, z + 5), (6, ancho * .86, 5), 'Cromo', bisel=2)
    for k, m in ((-1, 'Aguja2'), (1, 'Aguja2')): p.torno((x - 3, yy + k * 11, z + 13), [(6, 0), (6, 4), (0, 4)], m, 18, eje='x', rot=(0, 180, 0))
    p.tubo([(x, yy, z), (x - 24, yy, z + 6)], 2.6, 'Cromo', lados=8)
    p.aro((x - 25, yy, z + 7), timon, 2.1, 'Goma2', eje='x', seg=28, lados=8, rot=(0, -18, 0)); p.torno((x - 25, yy, z + 7), [(5, -2), (6, 0), (4, 3), (0, 4)], 'Cromo', 16, eje='x', rot=(0, 160, 0))
    for a in (90, 210, 330): p.tubo([(x - 25, yy, z + 7), (x - 25 - 5 * sin(radians(a)), yy + timon * cos(radians(a)), z + 7 + timon * .95 * sin(radians(a)))], 1.2, 'Cromo', lados=6)


FICHAS = {}


def burbuja():
    """Bola con cara simpatica: faros grandes, sonrisa y tres impulsores."""
    p, q = Pieza('SM_V_Burbuja'), Pieza('SM_V_BurbujaCapota')
    c = Cuerpo([(-128, 66, 34, 88, 2.3), (-100, 88, 22, 102, 2.5), (-40, 101, 16, 110, 2.6), (30, 102, 15, 108, 2.6), (90, 92, 18, 98, 2.5), (124, 72, 28, 86, 2.3)], punta=(34, 38), vientre=.12)
    bis = cabina(p, q, c, -14, 92, 76, 106, 34, atras=4, costillas=(0,), elegir=lambda a, n: 'Pintura2' if a[2] < 50 else 'Pintura1', planos=[((0, 0, 50), (0, 0, 1))])
    for S in (-1, 1):
        moldura(p, c, [(-140, 52), (-60, 50), (60, 50), (140, 53)], S, r=3.4, alto=3.4)
        costura(p, c, 52, S, 56, 100); costura(p, c, -52, S, 56, 102); linea(p, c, [((-52 + 104 * k / 10, S * 400, 57), (0, -S, 0)) for k in range(11)])
        a, n = c.lado(-30, 82, S); p.caja(a + n * 2, (20, 4, 4.5), 'Cromo', bisel=1.8)
        faro(p, c, S * 47, 71, 19, parpado='Pintura1'); faro(p, c, S * 46, 70, 11, S=-1, mat='Piloto')
        impulsor(p, 72, S * 64, 14, 31, cuerpo='Pintura2'); impulsor(p, -74, S * 62, 14, 31, cuerpo='Pintura2')
        # Aletitas y espejos como orejas
        p.piel([[(-84, S * (78 + d), 92 + h) for d, h in ((-5, 0), (5, 0), (4, 4), (-4, 4))], [(-130, S * (80 + d), 92 + h) for d, h in ((-4, 0), (6, -4), (5, 22), (0, 24))], [(-164, S * (84 + d), 96 + h) for d, h in ((-2, 10), (3, 8), (3, 28), (0, 29))]], 'Pintura1')
        p.tubo([(66, S * 80, 98), (72, S * 98, 114)], 1.8, 'Cromo', lados=8); p.torno((71, S * 103, 118), [(9, -3), (10.5, 0), (8, 6), (0, 9)], 'Pintura2', 20, eje='x')
    # Sonrisa
    C = []
    for k in range(13):
        t = -1 + k / 6; yy = 33 * t; a, n = c.toca((300, yy, 40 + 8 * t * t), (-1, 0, 0)); C.append(a + n * .8)
    p.barrer(C, [(2.6 * cos(tau * k / 8), 2.6 * sin(tau * k / 8)) for k in range(8)], 'Cromo')
    tobera(p, -146, 0, 52, 23, 30, cuerpo='Pintura2'); p.tubo([(-120, 34, 96), (-134, 34, 176)], 1.0, 'Cromo', lados=6); p.torno((-134.4, 34, 176), [(0, -5), (5, -2), (5.6, 2), (3, 6), (0, 7)], 'Piloto', 16)
    butaca(p, -46, 0, 64, 84); mandos(p, 46, 0, 92, 96)
    FICHAS['Burbuja'] = dict(asiento=(-30, 0, 66), bisagra=tuple(bis), baja=165, estelas=[(-178, 0, 52, 1.1)])
    return p, q


def crucero():
    """Descapotable largo de aletas, dos tonos y cromo."""
    p, q = Pieza('SM_V_Crucero'), Pieza('SM_V_CruceroCapota')
    c = Cuerpo([(-214, 80, 40, 80, 2.8), (-180, 92, 28, 92, 3.0), (-90, 99, 20, 97, 3.0), (20, 100, 18, 96, 3.0), (110, 97, 20, 91, 2.9), (190, 84, 26, 80, 2.7), (218, 72, 34, 72, 2.5)], punta=(16, 34), n=64, vientre=.10)
    def tono(a, n):
        lim = 58 + 12 * max(0, min(1, (a[0] + 40) / 200)) - 10 * max(0, min(1, (-40 - a[0]) / 160)); return 'Pintura2' if (a[2] < lim and a[2] > 30 and a[0] < 120) else 'Pintura1'
    bis = cabina(p, q, c, -34, 112, 74, 108, 34, atras=26, e=2.5, costillas=(66,), elegir=tono, planos=[((-40, 0, 58), (-12, 0, 200)), ((-40, 0, 58), (-10, 0, 160)), ((-200, 0, 48), (0, 0, 1)), ((120, 0, 0), (1, 0, 0)), ((-40, 0, 0), (1, 0, 0)), ((-200, 0, 0), (1, 0, 0)), ((0, 0, 30), (0, 0, 1))])
    for S in (-1, 1):
        moldura(p, c, [(-214, 47), (-110, 48), (-40, 57), (40, 68), (120, 70), (214, 60)], S, r=2.6, alto=2.2); moldura(p, c, [(-200, 31), (0, 28), (190, 33)], S, r=3.2, alto=4.6)
        costura(p, c, 46, S, 33, 92); costura(p, c, -66, S, 33, 95); a, n = c.lado(-46, 82, S); p.caja(a + n * 2, (22, 4, 4.4), 'Cromo', bisel=1.8)
        # Aletas de cohete
        f = [(-40, 93, 3, 1), (-100, 105, 6, 2.6), (-160, 122, 7.5, 3.4), (-214, 142, 7.5, 3), (-252, 158, 5, 1.6)]
        p.piel([[(x, S * (84 + d * k), z) for d, z in ((-1, 78), (1, 78), (.9, (78 + h) / 2 + 6), (e_ / k, h - 1), (0, h), (-e_ / k, h - 1), (-.9, (78 + h) / 2 + 6))] for x, h, k, e_ in f], 'Pintura1')
        p.barrer([(x, S * 84, h + .6) for x, h, k, e_ in f], [(-1.6, -1), (1.6, -1), (1.2, 1), (-1.2, 1)], 'Cromo')
        for z, r in ((104, 9.5), (82, 9.5)): p.torno((-222 - (z - 82) * .55, S * 84, z), [(r * 1.18, 8), (r * 1.22, -4), (r, -7)], 'Cromo', 24, eje='x'); p.torno((-222 - (z - 82) * .55, S * 84, z), [(0, -21), (r * .4, -16), (r * .85, -9), (r, -5)], 'Piloto', 22, eje='x')
        for yy, r in ((52, 12), (26, 9)): faro(p, c, S * (yy + 6), 60, r)
        impulsor(p, 128, S * 66, 14, 34, cuerpo='Interior2'); impulsor(p, -128, S * 68, 14, 34, cuerpo='Interior2'); tobera(p, -218, S * 42, 50, 16, 30, cuerpo='Cromo')
        p.tubo([(74, S * 82, 92), (80, S * 100, 104)], 1.7, 'Cromo', lados=8); p.torno((79, S * 105, 107), [(8, -4), (9, 0), (6, 8), (0, 12)], 'Cromo', 20, eje='x')
    # Parrilla de dientes, parachoques y adorno
    for k in range(9):
        yy = -36 + 9 * k; a, n = c.toca((400, yy, 43), (-1, 0, 0)); p.torno((a.x - 1, yy, 43), [(0, -9), (3.4, -7), (3.8, 0), (3.4, 7), (0, 9)], 'Cromo', 12)
    P = []
    for k in range(17): t = -1 + k / 8; a, n = c.frente(90 * t, 32); yy = a.y; P.append((a.x + 5 if abs(t) < .95 else a.x + 1, yy, 29))
    p.barrer(P, [(5 * cos(tau * k / 12), 6.5 * sin(tau * k / 12)) for k in range(12)], 'Cromo')
    for S in (-1, 1): p.torno((P[8][0] + 2 - 3, S * 40, 32), [(9, -4), (10, 4), (6, 14), (0, 18)], 'Cromo', 20, eje='x')
    linea(p, c, [((92 + 120 * k / 12, 0, 400), (0, 0, -1)) for k in range(13)])
    a = c.arriba(196, 0); p.piel([[(a.x - 34, d, a.z - 1 + h) for d, h in ((-1.5, 0), (1.5, 0), (0, 2))], [(a.x - 6, d, a.z - 2 + h) for d, h in ((-2.4, 0), (2.4, 0), (0, 13))], [(a.x + 20, d, a.z + 4 + h) for d, h in ((-.6, 0), (.6, 0), (0, 2))]], 'Cromo')
    butaca(p, -72, 0, 62, 128); mandos(p, 48, -30, 88, 122, 18); butaca(p, -118, 0, 66, 110, alto=44)
    FICHAS['Crucero'] = dict(asiento=(-56, -30, 64), bisagra=tuple(bis), baja=172, estelas=[(-250, 42, 50, .8), (-250, -42, 50, .8)])
    return p, q


def yunque():
    """Camioneta redonda y pesada, con caja de rocas y un jardincito."""
    p, q = Pieza('SM_V_Yunque'), Pieza('SM_V_YunqueCapota')
    c = Cuerpo([(-196, 98, 34, 100, 3.6), (-160, 108, 24, 108, 3.8), (-40, 112, 18, 112, 3.6), (40, 112, 18, 112, 3.4), (120, 104, 20, 108, 3.0), (176, 88, 26, 98, 2.7)], punta=(16, 46), n=58, vientre=.06)
    bis = cabina(p, q, c, 26, 96, 92, 112, 32, atras=0, e=3.0, aro=5, costillas=(90, 0), mat='Laton', elegir=lambda a, n: 'Pintura2' if 100 > a[2] > 78 and abs(a[1]) > 60 and a[0] < 120 else 'Pintura1', planos=[((0, 0, 100), (0, 0, 1)), ((0, 0, 78), (0, 0, 1)), ((120, 0, 0), (1, 0, 0))])
    # Caja trasera
    for S in (-1, 1):
        p.barrer([(-204, S * 96, 112), (-90, S * 100, 118)], [(-6, -14), (6, -14), (8, 0), (6, 13), (-6, 13), (-8, 0)], 'Pintura1'); p.tubo([(-204, S * 98, 128), (-88, S * 101, 134), (-82, S * 101, 116)], 4, 'Laton', codo=16)
        moldura(p, c, [(-190, 40), (0, 36), (170, 42)], S, 'Goma2', r=7, alto=8)
        for x in (-150, -90, 90, 140): a, n = c.lado(x, 60, S); p.torno(a + n * .2, [(4.4, -1), (4.6, 1), (2.8, 3), (0, 3.4)], 'Laton', 14, eje='y', rot=(0, 0, 0) if S < 0 else (180, 0, 0))
        costura(p, c, 84, S, 48, 106); costura(p, c, -52, S, 48, 108); a, n = c.lado(-34, 88, S); p.caja(a + n * 3, (26, 6, 6), 'Laton', bisel=2.6)
        impulsor(p, 112, S * 84, 16, 42, 'Laton', 'Interior2'); impulsor(p, -128, S * 84, 16, 42, 'Laton', 'Interior2')
        faro(p, c, S * 60, 70, 17, aro='Laton', parpado='Pintura1'); faro(p, c, S * 72, 76, 10, S=-1, mat='Piloto', aro='Laton')
        # Chimeneas detras de la cabina
        p.tubo([(-80, S * 82, 104), (-84, S * 84, 196), (-104, S * 88, 214)], 7, 'Cromo', codo=16, lados=14); p.torno((-81, S * 82, 118), [(11, -14), (12, 0), (11, 34), (8, 38)], 'Goma2', 20)
        tobera(p, -196, S * 50, 58, 21, 28, 'Laton', 'Interior2')
    p.barrer([(-206, -92, 118), (-206, 92, 118)], [(-6, -16), (6, -16), (7, 0), (6, 13), (-6, 13), (-7, 0)], 'Pintura2')
    p.caja((-146, 0, 111), (110, 184, 6), 'Goma2', bisel=2)
    R = random.Random(4)
    for x, yy, r in ((-168, -48, 30), (-128, -20, 26), (-172, 14, 24), (-120, 44, 22), (-162, 62, 27), (-118, -66, 21)):
        b = bmesh.new(); bmesh.ops.create_icosphere(b, subdivisions=3, radius=r); f = [V((R.uniform(-1, 1), R.uniform(-1, 1), R.uniform(-1, 1))).normalized() for _ in range(9)]
        for v in b.verts:
            for n in f:
                d = v.co.dot(n) - r * .78
                if d > 0: v.co -= n * d * .85
        p.sumar(b, 'Roca2', M.Translation(y((x, yy, 118 + r * .5))))
    for k in range(16):    # brotes entre las piedras
        a_, h = R.uniform(0, tau), R.uniform(16, 34); x, yy = -140 + R.uniform(-46, 40), R.uniform(-70, 70)
        p.barrer([(x, yy, 124), (x + 6 * cos(a_), yy + 6 * sin(a_), 134 + h * .7), (x + 16 * cos(a_), yy + 16 * sin(a_), 134 + h)], [(-4, 0), (0, -1.2), (4, 0), (0, 1.2)], 'Hoja')
    # Parachoques y parrilla de barrotes
    P = []
    for k in range(17): t = -1 + k / 8; a, n = c.frente(100 * t, 36); yy = a.y; P.append((a.x + 7, yy, 36))
    p.barrer(P, [(7 * cos(tau * k / 12), 11 * sin(tau * k / 12)) for k in range(12)], 'Laton')
    for k in range(5): yy = -28 + 14 * k; a, n = c.toca((400, yy, 66), (-1, 0, 0)); p.torno((a.x, yy, 68), [(0, -17), (4.4, -14), (5, 0), (4.4, 14), (0, 17)], 'Laton', 12)
    p.tubo([(214, -30, 40), (246, -30, 36), (246, -12, 30)], 4.4, 'Cromo', codo=9)   # gancho
    butaca(p, -20, 0, 58, 150, alto=70); mandos(p, 92, 0, 96, 130, 22)
    FICHAS['Yunque'] = dict(asiento=(-2, 0, 60), bisagra=tuple(bis), baja=188, estelas=[(-226, 50, 58, 1), (-226, -50, 58, 1)])
    return p, q


def batiscafo():
    """Capsula de buzo: remaches de laton, ojo de buey, periscopio y helice con aro."""
    p, q = Pieza('SM_V_Batiscafo'), Pieza('SM_V_BatiscafoCapota')
    c = Cuerpo([(-132, 48, 36, 92, 2.0), (-100, 72, 22, 104, 2.05), (-40, 90, 12, 112, 2.1), (40, 94, 10, 112, 2.1), (90, 84, 16, 104, 2.1), (118, 68, 26, 92, 2.0)], punta=(36, 36), vientre=0)
    bis = cabina(p, q, c, 22, 82, 74, 92, 34, atras=0, e=2.0, aro=5.4, costillas=(0, 60, 120), mat='Laton', elegir=lambda a, n: 'Pintura2' if a[0] < -62 or a[0] > 116 else 'Pintura1', planos=[((-62, 0, 0), (1, 0, 0)), ((116, 0, 0), (1, 0, 0))])
    for x in (-62, 116):
        P = [c.toca((x, 400 * cos(tau * k / 36), 62 + 400 * sin(tau * k / 36)), (0, -cos(tau * k / 36), -sin(tau * k / 36)))[0] for k in range(36)]
        P = [v for v in P if not (abs(v.x - 22) < 80 and v.z > 108)]
        p.barrer(P, [(3.6 * cos(tau * k / 8), 2.6 * sin(tau * k / 8)) for k in range(8)], 'Laton', cerrado=True)
        for v in P[::2]: p.torno(v + (v - V((x, 0, 62))).normalized() * 2, [(0, -2.4), (2.4, -1), (2.4, 1), (0, 2.4)], 'Cromo', 8)
    for S in (-1, 1):
        for x, r in ((-22, 16), (-90, 12)):
            a, n = c.lado(x, 66, S); g = -90 if S > 0 else 90
            with p.en(a, (0, 0, math_deg2(atan2(n.y, n.x)))): p.torno((0, 0, 0), [(r * .9, -3), (r * 1.25, -2), (r * 1.3, 2), (r * 1.1, 4.5), (r * .92, 3)], 'Laton', 28, eje='x'); p.torno((0, 0, 0), [(r * .95, 2), (r * .5, 5), (0, 6)], 'Vidrio' if False else 'Faro' if x < -60 else 'Interior2', 24, eje='x')
        faro(p, c, S * 38, 48, 14, aro='Laton'); impulsor(p, 58, S * 58, 10, 28, 'Laton', 'Interior2'); impulsor(p, -60, S * 54, 12, 26, 'Laton', 'Interior2')
        # Tanque lateral y aletas de pez
        p.torno((-20, S * 98, 38), [(0, -44), (8, -42), (13, -34), (14, 0), (13, 34), (8, 42), (0, 44)], 'Cromo', 22, eje='x')
        for x in (-40, 0): p.aro((x, S * 98, 38), 14.4, 1.8, 'Laton', eje='x', seg=22, lados=8)
        p.piel([[(-92 - 46 * t, S * (62 + 58 * t), 62 + dz * (1 - .5 * t) + 10 * t) for dz in (-3, 0, 3, 0)][:4] and [(-84 - 52 * t + dx * (1 - .45 * t), S * (58 + 54 * t), 64 + 8 * sin(t * 3) + dz * (1 - t * .6)) for dx, dz in ((-24, 0), (0, 3), (24, 0), (0, -3))] for t in [k / 6 for k in range(7)]], 'Pintura2')
    # Helice con aro
    p.tubo([(-160, 0, 64), (-186, 0, 64)], 9, 'Laton', lados=16); p.aro((-184, 0, 64), 42, 5, 'Pintura2', eje='x', seg=40, lados=12); p.aro((-184, 0, 64), 42, 1.5, 'Laton', eje='x', seg=40, lados=6)
    for k in range(4):
        with p.en((-184, 0, 64), (45 + 90 * k, 0, 0)): p.piel([[(dx * sin(a_), 6 + 31 * t, 0 + (5 + 5 * sin(t * pi)) * cos(a_)) for a_ in [tau * j / 8 for j in range(8)]] for t, dx in ((0, 2), (.3, 2.4), (.7, 2), (1, .8))], 'Laton')
    p.torno((-190, 0, 64), [(0, -10), (6, -7), (8, 0), (8, 8)], 'Cromo', 18, eje='x'); p.torno((-176, 0, 64), [(0, -1.5), (22, -1), (24, 1)], 'Impulso', 26, eje='x')
    p.tubo([(-84, 20, 104), (-84, 20, 172), (-62, 20, 172)], 5, 'Laton', codo=12, lados=14); p.torno((-60, 20, 172), [(6, -2), (8, 2), (8, 5), (6, 5)], 'Laton', 18, eje='x'); p.torno((-56, 20, 172), [(6, 0), (0, 2)], 'Vidrio' if False else 'Faro', 16, eje='x')
    butaca(p, -14, 0, 60, 88, alto=52); mandos(p, 74, 0, 88, 84, 15)
    FICHAS['Batiscafo'] = dict(asiento=(2, 0, 62), bisagra=tuple(bis), baja=160, estelas=[(-196, 0, 64, 1.2)])
    return p, q


def ranchera():
    """Familiar humana: costados de madera, portaequipajes con maletas y tabla."""
    p, q = Pieza('SM_V_Ranchera'), Pieza('SM_V_RancheraCapota')
    c = Cuerpo([(-206, 84, 30, 98, 3.4), (-160, 94, 20, 106, 3.4), (-60, 98, 16, 106, 3.2), (60, 98, 16, 102, 3.1), (140, 92, 18, 94, 3.0), (196, 78, 26, 84, 2.7)], punta=(16, 34), n=60, vientre=.08)
    bis = cabina(p, q, c, -4, 104, 78, 100, 32, atras=10, e=2.8, costillas=(60, 0), elegir=lambda a, n: 'Madera2' if 40 < a[2] < 76 and -190 < a[0] < 96 and abs(a[1]) > 60 else 'Pintura1', planos=[((0, 0, 40), (0, 0, 1)), ((0, 0, 76), (0, 0, 1)), ((-190, 0, 0), (1, 0, 0)), ((96, 0, 0), (1, 0, 0))])
    for S in (-1, 1):
        for z in (40, 76): moldura(p, c, [(-192, z), (-60, z), (96, z)], S, 'Pintura2', r=2.6, alto=2.6)
        moldura(p, c, [(96, 40), (97, 76)], S, 'Pintura2', r=2.6, alto=2.6); moldura(p, c, [(-192, 40), (-193, 76)], S, 'Pintura2', r=2.6, alto=2.6)
        for x in (-128, -34, 34): costura(p, c, x, S, 26, 100)
        for x in (-12, -108): a, n = c.lado(x, 88, S); p.caja(a + n * 2, (22, 4, 4.4), 'Cromo', bisel=1.8)
        faro(p, c, S * 56, 60, 15); faro(p, c, S * 66, 66, 11, S=-1, mat='Piloto'); impulsor(p, 118, S * 68, 14, 34, cuerpo='Interior2'); impulsor(p, -126, S * 68, 14, 34, cuerpo='Interior2'); tobera(p, -206, S * 40, 42, 14, 24, cuerpo='Cromo')
        p.tubo([(80, S * 80, 98), (86, S * 98, 110)], 1.7, 'Cromo', lados=8); p.torno((85, S * 103, 113), [(9, -3), (10, 0), (7, 7), (0, 10)], 'Pintura1', 20, eje='x')
        # Portaequipajes sobre la cola
        p.tubo([(-206, S * 62, 100), (-200, S * 62, 120), (-122, S * 62, 124), (-116, S * 62, 104)], 2.6, 'Cromo', codo=10)
    for x in (-190, -160, -130): p.tubo([(x, -62, 121), (x, 62, 121)], 2, 'Cromo', lados=8)
    def maleta(c_, t, m, g):
        with p.en(c_, (0, 0, g)):
            p.base((0, 0, 0), t, m, bisel=6, seg=4)
            for S in (-1, 1): p.caja((S * t[0] * .28, 0, t[2] / 2), (6, t[1] + 1.6, t[2] + 1.6), 'Goma2', bisel=1.5)
            p.tubo([(-9, t[1] / 2, t[2] * .55), (-9, t[1] / 2 + 6, t[2] * .55), (9, t[1] / 2 + 6, t[2] * .55), (9, t[1] / 2, t[2] * .55)], 1.4, 'Laton', codo=3, lados=8)
    maleta((-160, -26, 123), (78, 52, 24), 'Asiento', 4); maleta((-156, 32, 123), (66, 46, 30), 'Lona2', -6); maleta((-160, -20, 148), (58, 42, 20), 'Pintura2', 14)
    P = []
    for k in range(17): t = -1 + k / 8; a, n = c.frente(90 * t, 33); yy = a.y; P.append((a.x + 5, yy, 32))
    p.barrer(P, [(4.6 * cos(tau * k / 12), 6.5 * sin(tau * k / 12)) for k in range(12)], 'Cromo')
    for k in range(4):
        C = []
        for j in range(9): yy = -34 + 8.5 * j; a, n = c.toca((400, yy, 50 + 6 * k), (-1, 0, 0)); C.append(a + n * .8)
        p.barrer(C, [(1.6 * cos(tau * i / 6), 1.6 * sin(tau * i / 6)) for i in range(6)], 'Cromo')
    butaca(p, -40, 0, 60, 132); mandos(p, 74, -30, 88, 126, 18); butaca(p, -92, 0, 64, 116, alto=44)
    FICHAS['Ranchera'] = dict(asiento=(-24, -30, 62), bisagra=tuple(bis), baja=172, estelas=[(-232, 40, 42, .7), (-232, -40, 42, .7)])
    return p, q


def avispa():
    """Motoneta flotante con cesta lateral. Sin capota: se ve entero a quien maneja."""
    p = Pieza('SM_V_Avispa')
    c = Cuerpo([(-104, 22, 34, 70, 2.3), (-80, 33, 22, 82, 2.4), (-40, 34, 20, 82, 2.4), (-14, 24, 20, 66, 2.6)], punta=(26, 14), n=36, m=36)
    poner_malla(p, c.malla(), lambda a, n: 'Pintura2' if a[2] < 34 else 'Pintura1')
    p.piel([[(x, w * cos(a_), z + 5 * sin(a_)) for a_ in [tau * k / 20 for k in range(20)]] for x, w, z in ((-24, 22, 27), (0, 25, 25), (30, 25, 25), (52, 21, 28))], 'Goma2')
    # Escudo delantero curvo y manubrio
    fil = []
    for k in range(13):
        t = k / 12; z = 24 + 92 * t; w = 28 + 12 * sin(t * pi * .8) - 14 * t ** 3; x = 52 + 12 * t - 12 * t * t
        fil.append([(x + 12 * (1 - (j / 7 - 1) ** 2) , w * (j / 7 - 1), z) for j in range(15)] + [(x + 12 * (1 - (j / 7 - 1) ** 2) - 5, w * .96 * (j / 7 - 1), z) for j in range(14, -1, -1)])
    p.piel(fil, 'Pintura1')
    p.barrer([(64.5 + 12 * k / 12 - 12 * (k / 12) ** 2 + 1.2, 0, 24 + 92 * k / 12) for k in range(13)], [(-3.6, -1), (3.6, -1), (2.6, 2), (-2.6, 2)], 'Cromo', arriba=(1, 0, 0))
    p.tubo([(58, 0, 100), (50, 0, 122)], 5, 'Cromo'); p.tubo([(38, -34, 124), (48, -22, 124), (50, 0, 122), (48, 22, 124), (38, 34, 124)], 2.4, 'Cromo', codo=8)
    for S in (-1, 1): p.tubo([(39, S * 33, 124), (26, S * 42, 122)], 3.6, 'Goma2'); p.tubo([(44, S * 26, 125), (40, S * 36, 146)], 1.2, 'Cromo', lados=6); p.torno((40, S * 38, 150), [(8, -2), (9, 0), (7, 4), (0, 6)], 'Cromo', 18, eje='x')
    p.torno((62, 0, 122), [(9, -10), (13, -4), (14, 4), (12.6, 7)], 'Cromo', 26, eje='x'); p.torno((62, 0, 122), [(12.4, 5), (8, 10), (0, 12)], 'Faro', 24, eje='x')
    p.piel([[(x, w * cos(a_), z + 7 * sin(a_)) for a_ in [tau * k / 20 for k in range(20)]] for x, w, z in ((-92, 13, 88), (-84, 20, 88), (-50, 23, 86), (-20, 15, 84), (-12, 9, 82))], 'Asiento')
    impulsor(p, 60, 0, 12, 25, cuerpo='Pintura2'); impulsor(p, -62, 0, 12, 28, cuerpo='Pintura2'); tobera(p, -116, 0, 50, 13, 24, cuerpo='Cromo')
    for S in (-1, 1): p.torno((-114, S * 13, 72), [(0, -8), (5, -6), (6.4, 0), (6, 6)], 'Piloto', 16, eje='x')
    # Sidecar en forma de zapatilla
    s_ = Cuerpo([(-58, 26, 28, 66, 2.3), (-20, 33, 20, 70, 2.4), (24, 31, 20, 62, 2.4), (50, 22, 26, 50, 2.2)], punta=(18, 26), n=34, m=36)
    b = restar(s_.malla(), [tina(-22, 30, 24, 36, 60, 2.2, 32)]); d2 = b.copy(); bmesh.ops.delete(d2, geom=[f for f in d2.faces if f.material_index != 1], context='FACES'); bmesh.ops.delete(b, geom=[f for f in b.faces if f.material_index == 1], context='FACES')
    with p.en((-10, 82, 0)):
        poner_malla(p, b, lambda a, n: 'Pintura2' if a[2] < 38 else 'Pintura1'); p.sumar(d2, 'Interior2')
        p.barrer([s_.arriba(-22 + 30 * cos(tau * k / 32), 24 * sin(tau * k / 32)) for k in range(32)], [(2.6 * cos(tau * k / 8), 2.6 * sin(tau * k / 8)) for k in range(8)], 'Cromo', cerrado=True)
        impulsor(p, 0, 0, 12, 25, cuerpo='Pintura2'); a, n = s_.toca((300, 0, 42), (-1, 0, 0)); p.torno((a.x - 2, 0, 42), [(9, -4), (10, 2), (8, 5), (0, 8)], 'Faro', 20, eje='x'); p.caja((-22, 0, 38), (46, 36, 10), 'Asiento', bisel=4, seg=3)
    for x in (-40, 24): p.tubo([(x, 20, 34), (x, 56, 38)], 3.4, 'Cromo')
    FICHAS['Avispa'] = dict(asiento=(-34, 0, 91), bisagra=(0, 0, 0), baja=-95, estelas=[(-142, 0, 50, .6)], mascota=(-32, 82, 42))
    return p, None


def plazas():
    """Pintura y topes de dos filas nuevas de estacionamiento, iguales a la que ya existia."""
    p = Pieza('SM_V_Plazas')
    def raya(a, b, w):
        a, b = V((*a, -1.6)), V((*b, -1.6)); d = b - a; p.caja((a + b) / 2, (d.length, w, 1.2), 'PinturaBlanca', bisel=.1, seg=1, rot=(0, 0, math_deg2(atan2(d.y, d.x))))
    for fila, (y0, y1) in enumerate(((810, 1430), (-280, 340))):
        for i in range(5): raya((-5950 + i * 430, y0), (-5950 + i * 430, y1), 12)
        raya((-5950, y1), (-4230, y1), 12)
        for i in range(4): p.base((-5735 + i * 430, y1 - 45, -2), (230, 26, 17), 'Mostaza' if (i + fila) % 2 else 'Metal', bisel=5, seg=3)
    return p


def estela():
    """Llama blanda del motor: cono con el color de vertice como transparencia."""
    p = Pieza('SM_V_Estela'); p.torno((0, 0, 0), [(16, 0), (17, -12), (14, -50), (8, -110), (1, -190)], 'Impulso', 20, eje='x'); return p


MODELOS = {'Burbuja': burbuja, 'Crucero': crucero, 'Yunque': yunque, 'Batiscafo': batiscafo, 'Ranchera': ranchera, 'Avispa': avispa}
TINTES = {'Burbuja': ((.62, .20, .10), (.78, .68, .50)), 'Crucero': ((.20, .09, .34), (.78, .70, .56)), 'Yunque': ((.46, .24, .05), (.12, .22, .24)), 'Batiscafo': ((.05, .30, .33), (.62, .16, .05)), 'Ranchera': ((.10, .30, .20), (.75, .66, .48)), 'Avispa': ((.62, .42, .06), (.78, .70, .56))}


def vidrio_blender():
    m = material('Vidrio'); sh = m.node_tree.nodes['Principled BSDF']; sh.inputs['Alpha'].default_value = .16; sh.inputs['Roughness'].default_value = .05
    for n, r, me in (('Cromo', .16, 1), ('Laton', .26, .9), ('Pintura1', .22, .1), ('Pintura2', .24, .05), ('Asiento', .4, 0)): s_ = material(n).node_tree.nodes['Principled BSDF']; s_.inputs['Roughness'].default_value = r; s_.inputs['Metallic'].default_value = me


if __name__ == '__main__':
    iniciar(); pedidas = [a for a in ARGS if not a.startswith('--')] or ([] if '--extras' in ARGS else list(MODELOS)); foto = next((a[7:] for a in ARGS if a.startswith('--foto=')), None); ao = '--rapido' not in ARGS
    vidrio_blender(); puestos = []
    for i, n in enumerate(pedidas):
        r = MODELOS[n](); piezas = []
        for z in r:
            if z is None: continue
            if z.nombre.endswith('Capota'): o = z.cerrar(ao=False)
            else: o = z.cerrar(ao=ao, distancia=60)
            piezas.append(o)
            if '--exportar' in ARGS: exportar(o)
            else: o.data.calc_loop_triangles(); print('PIEZA', o.name, len(o.data.loop_triangles))
        puestos.append((n, piezas))
    if '--exportar' in ARGS:
        if '--extras' in ARGS:
            for f in (plazas, estela): exportar(f().cerrar(ao=False))
        candado = AQUI / '.candado'   # se puede correr un proceso por coche
        while True:
            try: os.close(os.open(candado, os.O_CREAT | os.O_EXCL)); break
            except FileExistsError: time.sleep(.2)
        try:
            registrar(); f = AQUI / 'Fichas.json'; d = json.loads(f.read_text()) if f.exists() else {}; d.update(FICHAS); f.write_text(json.dumps(d, indent=1, sort_keys=True))
        finally: os.remove(candado)
    if foto:
        foto = str(Path(foto).resolve())
        for i, (n, ps) in enumerate(puestos):
            x, yy = (i // 3) * -560, (i % 3) * 330 - 330
            for o in ps:
                b = FICHAS[n]['bisagra'] if o.name.endswith('Capota') else (0, 0, 0); g = radians(-28 if n in ('Batiscafo',) else -28)
                o.location = y((x + b[0] * cos(g) - b[1] * sin(g), yy + b[0] * sin(g) + b[1] * cos(g), 24 + b[2])); o.rotation_euler[2] = -g
                for k, m in enumerate(o.data.materials):
                    if m.name.startswith('Pintura') and n in TINTES:
                        m2 = m.copy(); m2.name = m.name + n; m2.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*TINTES[n][0 if '1' in m.name[:8] else 1], 1); o.data.materials[k] = m2
        s = Pieza('Suelo'); s.caja((0, 0, -3), (6000, 6000, 4), 'Cubierta', bisel=0); s.cerrar(ao=False)
        k = 1 if len(puestos) == 1 else 0
        estudio(foto, (820, -430, 420) if not k else (430, -390, 260), (-300, 10, 60) if not k else (0, -330, 80), lente=34 if not k else 32, res=(1200, 733), fondo=(.05, .07, .11), muestras=40, sol=3)
        if '--atras' in ARGS: estudio(foto.replace('.png', '_b.png'), (-1300, -520, 420) if not k else (-430, -760, 280), (-280, 10, 60) if not k else (0, -330, 80), lente=34, res=(1200, 733), fondo=(.05, .07, .11), muestras=40, sol=3)
    print('COCHES_OK')
