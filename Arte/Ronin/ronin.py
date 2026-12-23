"""Filo en Blender: cuerpo, pelo, ropa y katana con acabado de anime.

    blender -b --factory-startup --python-exit-code 1 -P Arte/Ronin/ronin.py

La ropa cae sobre un volumen comun del cuerpo (`cuerpo`), asi hombros, espalda y brazos son una sola prenda.
Las normales se mezclan con las de ese volumen para que la sombra sea amplia y limpia. La linea de dibujo es una
segunda piel volteada (material Linea). Los pliegues y el atlas comparten trazos.py.
"""
import bpy, bmesh, math, os, random, sys
from math import sin, cos, pi, atan2, hypot, exp
from mathutils import Vector as V
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D))
sys.dont_write_bytecode = True
from trazos import uv as sitio, TELAS, vueltas, cruce, canto, CARA_X, CARA_Z
os.chdir(D)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = 'METRIC'
sc.unit_settings.scale_length = .01
bpy.ops.import_scene.fbx(filepath=str(D.parent / 'Filo/Equipo/SKM_Filo_Cuerpo.fbx'), use_anim=False)
A = next(o for o in sc.objects if o.type == 'ARMATURE')
for o in list(sc.objects):
    if o != A:
        bpy.data.objects.remove(o, do_unlink=True)
A.scale = (1, 1, 1)
A.show_in_front = True
A.data.display_type = 'STICK'
A.name = 'Armature'
B = A.data.bones


def pos(b):
    return B[b].head_local.copy()


def paso(a, b, x):
    t = max(0., min(1., (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


# ------------------------------------------------------------------------------------------------ malla
class Malla:
    def __init__(s):
        s.v, s.f, s.uv, s.w, s.n, s.dentro, s.linea, s.tag, s.partes = [], [], [], [], [], [], [], {}, {}

    def vert(s, p, w, n=None, beta=.35, linea=1., dentro=0., tag=None):
        """n: normal del volumen; beta: cuanto pesa la normal propia de la malla."""
        i = len(s.v)
        s.v.append(tuple(p))
        k = w(V(p)) if callable(w) else w
        s.w.append({k: 1.} if isinstance(k, str) else k)
        s.n.append((tuple(n), beta) if n is not None else None)
        s.linea.append(linea)
        s.dentro.append(dentro)
        if tag:
            s.tag[i] = tag
        s.partes.setdefault(parte, []).append(i)
        return i

    def cara(s, idx, coords, celda):
        s.f.append(tuple(idx))
        s.uv.extend([tuple(map(float, sitio(celda, *c))) for c in coords])


M = Malla()
parte = ''


def mezcla(a, b, f):
    """Pesos: de a hacia b."""
    if f <= 0:
        return a
    if f >= 1:
        return b
    a = {a: 1.} if isinstance(a, str) else a
    b = {b: 1.} if isinstance(b, str) else b
    o = {k: v * (1 - f) for k, v in a.items()}
    for k, v in b.items():
        o[k] = o.get(k, 0) + v * f
    return o


def spine(p):
    z = p[2]
    for h, t, a, b in [(96, 106, 'pelvis', 'spine_02'), (106, 118, 'spine_02', 'spine_04'), (118, 140, 'spine_04', 'spine_05')]:
        if z < t:
            return mezcla(a, b, (z - h) / (t - h))
    return 'spine_05'


def rejilla(filas, celda, w, cerrada=True, tapas=False, coords=None, normales=None, beta=.35, linea=1., tag=None):
    """Superficie de filas de puntos. coords(j, i) -> (u, v) dentro de la celda."""
    n, L = len(filas[0]), len(filas)
    ids = [[M.vert(p, w, normales[j][i] if normales else None, beta, linea(j / (L - 1)) if callable(linea) else linea, tag=tag(j, i) if tag else None) for i, p in enumerate(r)] for j, r in enumerate(filas)]
    N = n if cerrada else n - 1
    coords = coords or (lambda j, i: (i / N, 1 - j / (L - 1)))
    for j in range(L - 1):
        for i in range(N):
            k = (i + 1) % n
            M.cara([ids[j][i], ids[j][k], ids[j + 1][k], ids[j + 1][i]], [coords(j, i), coords(j, i + 1), coords(j + 1, i + 1), coords(j + 1, i)], celda)
    if tapas:
        for j in ([L - 1] if tapas == 'fin' else [0, L - 1]):
            r = list(range(n))
            M.cara([ids[j][i] for i in (r if j else r[::-1])], [(.5 + .3 * cos(2 * pi * i / n), .5 + .3 * sin(2 * pi * i / n)) for i in (r if j else r[::-1])], celda)
    return ids


def torno(celda, w, niveles, n=24, x=0, y=0, deforma=None, tapas=True, coords=None, **o):
    filas = []
    for j, l in enumerate(niveles):
        z, r, d, *q = l
        fila = []
        for i in range(n):
            a = 2 * pi * i / n
            p = V(((q[0] if q else x) + r * sin(a), (q[1] if len(q) > 1 else y) - d * cos(a), z))
            fila.append(deforma(p, a, j) if deforma else p)
        filas.append(fila)
    return rejilla(filas, celda, w, True, tapas, coords, **o)


def tubo(celda, w, eje, r, n=8, ref=(0, 1, 0), razon=1, tapas=True, giro=1., **o):
    filas = []
    eje = list(map(V, eje))
    ref = V(ref)
    for i, p in enumerate(eje):
        t = (eje[min(i + 1, len(eje) - 1)] - eje[max(0, i - 1)]).normalized()
        if abs(t.dot(ref)) > .97:
            ref = V((1, 0, 0))
        u = t.cross(ref).normalized()
        v = t.cross(u)
        q = r[i] if isinstance(r, (list, tuple)) else r
        filas.append([p + q * (u * cos(j * 2 * pi / n) + v * razon * sin(j * 2 * pi / n)) for j in range(n)])
    return rejilla(filas, celda, w, True, tapas, **o)


def curva(ps, n):
    ps = list(map(V, ps))
    q = [2 * ps[0] - ps[1]] + ps + [2 * ps[-1] - ps[-2]]
    o = []
    for k in range(n):
        t = k / (n - 1) * (len(ps) - 1)
        i = min(int(t), len(ps) - 2)
        t -= i
        a, b, c, d = q[i:i + 4]
        o.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t))
    return o


def cadena(nombres, remate, antes='spine_05', r=4.5):
    """Peso suave segun el avance por la cadena de huesos con fisica."""
    ps = [pos(b) for b in nombres] + [V(remate)]
    acum = [0]
    for a, b in zip(ps, ps[1:]):
        acum.append(acum[-1] + (b - a).length)

    def w(p):
        mejor = (1e9, 0)
        for i, (a, b) in enumerate(zip(ps, ps[1:])):
            f = (p - a).dot(b - a) / (b - a).length_squared
            f = max(0 if i else -.5, f) if i == len(nombres) - 1 else max(0 if i else -.5, min(1, f))
            d = (p - a.lerp(b, f)).length
            if d < mejor[0]:
                mejor = (d, acum[i] + f * (acum[i + 1] - acum[i]))
        s = mejor[1]
        for i, b in enumerate(nombres):
            if s < acum[i] + r:
                return mezcla(antes if i == 0 else nombres[i - 1], b, (s - acum[i] + r) / (2 * r))
        return nombres[-1]
    return w


# ------------------------------------------------------------------------------------------------ volumen
def capsula(p, a, b, ra, rb):
    a, b = np.array(a, float), np.array(b, float)
    d = b - a
    t = np.clip(((p - a) @ d) / (d @ d), 0, 1)
    return np.linalg.norm(p - a - t[..., None] * d, axis=-1) - (ra + (rb - ra) * t)


def une(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b * (1 - h) + a * h - k * h * (1 - h)


PERFIL = [(39, 40, 27, .50), (45, 38, 26, .50), (54, 36, 24.5, .47), (63, 33, 23, .44), (75, 29, 21, .38), (86, 25, 18.5, .31), (96, 21, 16.2, .24), (106, 18, 14, .17)]
_z = np.array([q[0] for q in PERFIL], float)


def perfil(z):
    return [np.interp(z, _z, [q[k] for q in PERFIL]) for k in (1, 2, 3)]


HOM, COD, MAN = (np.array(pos(b)) for b in ('upperarm_l', 'lowerarm_l', 'hand_l'))


def cuerpo(p, faldon=False, k=7.):
    """Distancia a un cuerpo de volumenes fundidos. p: (..., 3)."""
    p = np.asarray(p, float)
    q = p.copy()
    q[..., 1] = (p[..., 1] + .5) / .66
    d = capsula(q, (0, 0, 100), (0, 0, 134), 17.6, 21) * .74
    s = p.copy()
    s[..., 0] = np.abs(p[..., 0])
    d = une(d, capsula(s, (0, 1.4, 144.5), (18.5, 2.4, 142.5), 7.6, 8.2), k)
    brazo = capsula(s, HOM, COD, 8.6, 8.4)
    brazo = une(brazo, capsula(s, COD, COD + (COD - HOM) * .45, 8.4, 8.8), 4)
    d = une(d, brazo, k)
    d = une(d, capsula(p, (0, 1, 146), (0, 0, 160), 7.6, 7.4), 5)
    if faldon:
        r, f, _ = perfil(p[..., 2])
        c = (np.hypot(p[..., 0] / r, (p[..., 1] - (106 - p[..., 2]) * .05) / f) - 1) * np.minimum(r, f) * .9
        d = une(d, np.maximum(c, p[..., 2] - 108), 8)
    return d


def grad(f, p, e=.25):
    g = np.stack([f(p + np.eye(3)[i] * e) - f(p - np.eye(3)[i] * e) for i in range(3)], -1)
    return g / (np.linalg.norm(g, axis=-1, keepdims=True) + 1e-9)


class Caida:
    """Tela que baja desde el cuello pegada al volumen. phi: 0 al frente, crece hacia la izquierda del personaje."""

    def __init__(s, phi, largo, sdf, holgura, vuelo=.16, pasos=52, suave=5):
        s.phi, s.largo = np.asarray(phi, float), np.asarray(largo, float)
        rad = np.stack([np.sin(s.phi), -np.cos(s.phi), 0 * s.phi], -1)
        p = np.stack([9.6 * np.sin(s.phi), 1.2 - 9.0 * np.cos(s.phi), 152 + 0 * s.phi], -1)
        ds = (s.largo / pasos)[:, None]
        pts = [p]
        for j in range(pasos):
            h = holgura(j / pasos)
            d = rad * np.reshape(vuelo, (-1, 1)) + np.array([0, 0, -1.])
            q = p + d / np.linalg.norm(d, axis=-1, keepdims=True) * ds
            for _ in range(5):
                for _ in range(2):
                    q = q + grad(sdf, q) * np.maximum(0, h - sdf(q))[:, None]
                v = q - p
                q = p + v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-9) * ds
            q = q + grad(sdf, q) * np.maximum(0, h - sdf(q))[:, None]
            pts.append(q)
            p = q
        G = np.stack(pts)                                    # pasos x phi x 3
        for _ in range(suave):
            G[2:, 1:-1] = .5 * G[2:, 1:-1] + .25 * (G[2:, 2:] + G[2:, :-2])
            G[1:-1] = .5 * G[1:-1] + .25 * (G[2:] + G[:-2])
        s.G = G
        # u uniforme a lo largo del bajo
        c = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(G[int(pasos * .8)], axis=0), axis=-1))])
        s.cu = c / c[-1]
        du, dv = np.gradient(G, axis=1), np.gradient(G, axis=0)
        n = np.cross(du, dv)
        n /= np.linalg.norm(n, axis=-1, keepdims=True) + 1e-9
        s.N = -n if (n[pasos // 2] * rad).sum() < 0 else n

    def __call__(s, u, t):
        a = np.interp(u, s.cu, np.arange(len(s.phi)))
        b = min(max(t, 0), 1) * (len(s.G) - 1)
        i, j = min(int(a), len(s.phi) - 2), min(int(b), len(s.G) - 2)
        a, b = a - i, b - j
        f = lambda K: (K[j, i] * (1 - a) + K[j, i + 1] * a) * (1 - b) + (K[j + 1, i] * (1 - a) + K[j + 1, i + 1] * a) * b
        return V(f(s.G)), V(f(s.N)).normalized(), float(np.interp(u, s.cu, s.phi))


def tela(nombre, lugar, filas, amp, w, grosor=.5, beta=.40, desde=0., tag=None, linea=1., celda=None, vv=None, forro=True, uu=None):
    """Prenda con pliegues de trazos.py, bajo roto y canto con grosor. lugar(u, t) -> punto, normal, extra."""
    T = TELAS[nombre]
    C = T.k * T.COL + (0 if T.cerrada else 1)
    ini = len(M.v)
    fuera, dentro, us = [], [], []
    vv = vv or (lambda t: t)
    borde = [float(T.borde(T.nodos[j])) for j in range(C)]
    for a in range(filas):
        r = a / (filas - 1)
        r = desde + (1 - desde) * (r * .75 + .25 * (1 - (1 - r) ** 2))         # algo mas denso abajo
        f1, f2, fu = [], [], []
        for j in range(C):
            t = r * borde[j]
            u = float(T.u(j, t))
            h, l, f, _ = T(min(u, 1 - 1e-9), t)
            i, c = divmod(j, T.COL)
            h = (0, .5, 1, 2 / 3, 1 / 3)[c] if i < T.k else 0                  # exacto en la columna
            p, n, ex = lugar(u, t)
            q = p + n * amp(t) * float(f) * (h - .55)
            tg = tag(u, t, ex) if tag else None
            f1.append(M.vert(q, w, n, beta, linea, tag=tg))
            f2.append((q - n * grosor, n, tg))
            fu.append((u, t))
        fuera.append(f1)
        us.append(fu)
        dentro.append(f2)
    N = C if T.cerrada else C - 1
    uu = uu or (lambda u: u)
    U = lambda a, i: (uu(us[a][i % C][0] if i < C else 1.), vv(us[a][i % C][1]))
    cel = celda or nombre
    for a in range(filas - 1):
        for i in range(N):
            k = (i + 1) % C
            M.cara([fuera[a][i], fuera[a][k], fuera[a + 1][k], fuera[a + 1][i]], [U(a, i), U(a, i + 1), U(a + 1, i + 1), U(a + 1, i)], cel)
    if not forro:
        return fuera
    d = [[M.vert(q, w, -n, beta, 0. if a < filas - 1 else linea * .6, 1., tag=tg) for q, n, tg in r] for a, r in enumerate(dentro)]
    for a in range(filas - 1):
        for i in range(N):
            k = (i + 1) % C
            M.cara([d[a][k], d[a][i], d[a + 1][i], d[a + 1][k]], [U(a, i + 1), U(a, i), U(a + 1, i), U(a + 1, i + 1)], cel)
    for i in range(N):                                                          # canto del bajo
        k = (i + 1) % C
        M.cara([fuera[-1][i], fuera[-1][k], d[-1][k], d[-1][i]], [U(-1, i), U(-1, i + 1), U(-1, i + 1), U(-1, i)], cel)
    if not T.cerrada:
        for a in range(filas - 1):
            M.cara([fuera[a][0], fuera[a + 1][0], d[a + 1][0], d[a][0]], [U(a, 0), U(a + 1, 0), U(a + 1, 0), U(a, 0)], cel)
            M.cara([fuera[a + 1][-1], fuera[a][-1], d[a][-1], d[a + 1][-1]], [U(a + 1, C - 1), U(a, C - 1), U(a, C - 1), U(a + 1, C - 1)], cel)
    return fuera


# ------------------------------------------------------------------------------------------------ piernas
parte = '01 Hakama'
for s, lado in [(1, '_l'), (-1, '_r')]:
    mu, pa, pi_ = 'thigh' + lado, 'calf' + lado, 'foot' + lado

    def pierna(p):
        if p.z > 83:
            return mezcla(mu, 'pelvis', (p.z - 83) / 14)
        return mezcla(pa, mu, (p.z - 42) / 17)
    NIV = [(24, 6.4, 6.4, 14, 1), (27, 8.4, 8.6, 14, .8), (31, 11.6, 11.8, 14, .4), (36, 13, 13.4, 14, 0), (44, 13.2, 14, 13.8, -1), (56, 13, 14, 13, -2), (67, 13, 14.6, 12, -2), (84, 11.7, 14, 11, -2), (98, 10, 12, 10, -2)]
    zs = [q[0] for q in NIV]

    def lugar(u, t):
        z = 98 - 74 * t
        r, d, x, y = (np.interp(z, zs, [q[k] for q in NIV]) for k in (1, 2, 3, 4))
        a = 2 * pi * u * s
        return V((s * x + r * sin(a), y - d * cos(a), z)), V((sin(a), -cos(a), -.5 * max(0, 1 - (z - 24) / 9))).normalized(), a
    tela('hakama', lugar, 15, lambda t: 3.0 * paso(0, .3, t) * (1 - .75 * paso(.88, 1, t)), pierna, forro=False)
    torno('cuero', pa, [(6, 5.0, 6.0), (13, 5.5, 6.0), (22, 6.8, 7), (27, 7.4, 7.8), (31, 6.8, 7)], 20, 14 * s, 1)
    for z, r in [(12, 5.9), (17, 6.4), (22, 7.0), (26.5, 7.7)]:
        oro_ = z in (12, 26.5)
        torno('oro' if oro_ else 'venda', pa, [(z - 1.5, r - .3, r + .1), (z - 1.0, r + .1, r + .5), (z + 1.0, r + .2, r + .6), (z + 1.5, r - .3, r + .1)], 20, 14 * s, 1, tapas=False, linea=.6)

    def zapato(p, a, j):
        p.x -= s * p.y * .11
        return p
    for m, ls in [('cuero', [(0, 6.0, 12.6), (.8, 6.7, 13.4), (2.6, 6.8, 13.4)]), ('oro', [(2.5, 6.9, 13.5), (3.2, 6.9, 13.5)]), ('cuero', [(3.1, 6.6, 13.1), (5.2, 6.5, 12.7), (7.4, 5.9, 11.0, 14 * s, -4.6), (10, 5.4, 8.0, 14 * s, -1.4), (14, 5.0, 5.8, 14 * s, 1)])]:
        torno(m, pi_, ls, 28, 14 * s, -6, zapato)

# ------------------------------------------------------------------------------------------------ torso
parte = '02 Kosode'
TOR = [(88, 12, 8.5), (97, 16, 11.2), (101, 17.6, 12.6), (110, 16, 11.6), (118, 17, 12.6), (126, 20, 13.8), (137, 22.4, 14.2), (144, 21, 12.4), (149, 15, 10), (153, 9, 9)]
torno('kosode', spine, TOR, 48, y=-1, beta=.6)


# ------------------------------------------------------------------------------------------------ faldones
parte = '03 Haori'


def peso_falda(p):
    f = max(0, min(1, (99 - p.z) / 44))
    return mezcla('pelvis', 'thigh_l' if p.x > 0 else 'thigh_r', f * min(.88, abs(p.x) / 11))


def faldon(bajo, sale, abre):
    def lugar(u, t):
        zb = bajo(u)
        z = 106.5 - (106.5 - zb) * t
        r, d, g = perfil(z)
        g += abre
        a = g + (2 * pi - 2 * g) * u
        r, d = r + sale, d + sale
        p = V((r * sin(a), -d * cos(a) + (106 - z) * .05, z + (106 - z) * .06 * cos(a)))
        return p, V((sin(a) / r, -cos(a) / d, .010)).normalized(), a
    return lugar


tela('falda', faldon(lambda u: 38.5, .2, 0), 16, lambda t: .9 + 6.0 * t ** 1.15, peso_falda)
tela('falda2', faldon(lambda u: 68 + 7 * cos(3 * pi * u + .6), 2.3, .30), 11, lambda t: .7 + 4.8 * t, peso_falda)

# ------------------------------------------------------------------------------------------------ faja
parte = '04 Obi'
filas, nor = [], []
for j in range(25):
    t = j / 24
    f, g = [], []
    for i in range(72):
        a = 2 * pi * i / 72
        h, _, _ = vueltas(np.array(i / 72), np.array(t), 3.0, 2, .74)
        z = 115 - 18.5 * t + 1.6 * sin(a + .8)
        e = 1 - .10 * abs(2 * t - 1) ** 3
        n = V((sin(a) / 20, -cos(a) / 15.6, 0)).normalized()
        f.append(V((20.4 * e * sin(a), -1 - 15.8 * e * cos(a), z)) + n * 1.7 * float(h))
        g.append(n)
    filas.append(f)
    nor.append(g)
rejilla(filas, 'obi', spine, True, False, lambda j, i: (i / 72, j / 24), nor, .45)
nudo = V((-14.5, -15.6, 104.3))


def fundir(piezas, voxel, suave, celda, w, cuv, reducir=1., beta=1., linea=1.):
    """Une varios volumenes en una sola piel, para que no se vean piezas pegadas."""
    global M
    guarda, M = M, Malla()
    for f in piezas:
        f()
    m = bpy.data.meshes.new('tmp')
    m.from_pydata(M.v, [], M.f)
    M = guarda
    o = bpy.data.objects.new('tmp', m)
    sc.collection.objects.link(o)
    b = bmesh.new()
    b.from_mesh(m)
    bmesh.ops.recalc_face_normals(b, faces=b.faces[:])
    b.to_mesh(m)
    b.free()
    r = o.modifiers.new('r', 'REMESH')
    r.mode, r.voxel_size = 'VOXEL', voxel
    q = o.modifiers.new('s', 'SMOOTH')
    q.iterations, q.factor = suave, .5
    if reducir < 1:
        o.modifiers.new('d', 'DECIMATE').ratio = reducir
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    ids = [M.vert(v.co, w, None, beta, linea) for v in e.vertices]
    for p in e.polygons:
        c = e.vertices
        cen = V(p.center)
        M.cara([ids[i] for i in p.vertices], [cuv(V(c[i].co), cen) for i in p.vertices], celda(cen) if callable(celda) else celda)
    bpy.data.objects.remove(o, do_unlink=True)


def lazo(ps, r, razon=.62):
    eje = curva([nudo + V(p) for p in ps], 22)
    return lambda: tubo('obi', 'pelvis', eje, [r * (.72 + .28 * sin(pi * k / 21)) for k in range(22)], 12, (-.6, -.75, .1), razon)


fundir([lazo([(6.5, -.2, 2.6), (2.6, -2.2, 3.2), (-1.6, -3.4, .6), (-2.6, -2.0, -3.0), (-.8, .6, -4.6)], 2.7),
        lazo([(-6.0, 3.4, 3.4), (-3.4, -.6, 3.8), (.6, -3.6, 1.2), (2.4, -2.6, -2.6), (1.2, .2, -4.8)], 2.6),
        lazo([(-4.4, 1.2, -1.2), (-1.4, -3.8, -.6), (2.0, -4.2, .8), (4.6, -1.2, 1.0)], 2.0, .8)],
       .55, 3, 'obi', 'pelvis', lambda p, c: ((p.x - nudo.x) / 34 + .5, (p.z - nudo.z) / 40 + .42), .5)


def punta_obi(p):
    return mezcla('pelvis', 'thigh_r', max(0, min(1, (100 - p.z) / 50)) * .55)


def tira(nombre, eje, ancho, fuera, filas, amp, w, tipo, comba=.35, celda=None, giro=0., uu=None):
    """Punta de tela suelta sobre una curva."""
    eje = curva(eje, 40)

    def lugar(u, t):
        k = min(max(t, 0), 1) * 39
        i = min(int(k), 38)
        p = eje[i].lerp(eje[i + 1], k - i)
        tg = (eje[min(i + 2, 39)] - eje[max(i - 1, 0)]).normalized()
        n = V(fuera)
        n = (n - tg * n.dot(tg)).normalized()
        ld = tg.cross(n)
        g = giro * sin(3.2 * t + .5)
        ld, n = ld * cos(g) + n * sin(g), n * cos(g) - ld * sin(g)
        a = ancho(t)
        return p + ld * a * (u - .5) - n * a * comba * (2 * abs(u - .5)) ** 2 * .5, n, t
    return tela(nombre, lugar, filas, amp, w, .35, .45, tag=lambda u, t, e: ('tira', t, tipo), celda=celda, uu=uu)


for ps, an in [([(-16, -14, 104), (-22, -15, 97), (-28, -14, 84), (-32, -11, 69), (-38, -6, 54), (-45, -2, 40)], (6, 19)),
               ([(-15, -15.5, 103), (-17.5, -19, 93), (-19.5, -22, 80), (-22.5, -23.5, 66), (-24, -23, 50)], (5.5, 15)),
               ([(-18, -12, 105), (-26, -8, 99), (-34, -1, 90), (-41, 5, 80), (-50, 9, 72)], (5, 14))]:
    tira('faja', ps, lambda t, an=an: an[0] + (an[1] - an[0]) * min(1, t * 1.6), (-.75, -.7, .12), 17, lambda t: 3.2 * min(1, t * 2.4), punta_obi, 'obi', giro=.35)

# ------------------------------------------------------------------------------------------------ brazos
parte = '05 Sode'
for s, lado in [(1, '_l'), (-1, '_r')]:
    bu, bl, bh = 'upperarm' + lado, 'lowerarm' + lado, 'hand' + lado
    a, b, c = map(pos, [bu, bl, bh])

    def brazo(p, a=a, b=b, bu=bu, bl=bl, lado=lado):
        f = (p - a).dot(b - a) / (b - a).length_squared
        if f < .10:
            return mezcla('clavicle' + lado, bu, (f + .12) / .22)
        return mezcla(bu, bl, (f - .82) / .39)

    def tramo(m, w, a, b, niveles, n=20, **o):
        tubo(m, w, [a.lerp(b, t) for t, r in niveles], [r for t, r in niveles], n, **o)
    tramo('negra', brazo, a, b, [(-.24, 4), (0, 7.6), (.5, 8.0), (.8, 7.8), (1, 7.4), (1.12, 6.6)])
    ej = (b - a).normalized()
    v = V((0, -1, 0))
    v = (v - ej * v.dot(ej)).normalized()
    q = ej.cross(v) * s

    def manga(nombre, t0, t1, r0, r1, cae):
        def lugar(u, t):
            f = 2 * pi * u * s
            vec = v * cos(f) + q * sin(f)
            tt = t0 + (t1 - t0) * t + cae * t * max(0, .5 - .5 * vec.y * -1 + .3 * -vec.z)
            p = a.lerp(b, tt) + vec * (r0 + (r1 - r0) * t ** .8)
            p.z -= max(0, -vec.z) * t * 6
            p -= ej * t * 3.2 * sin(f + .8)
            return p, (vec - ej * .15).normalized(), f
        tela(nombre, lugar, 9, lambda t: .4 + 2.4 * t, brazo, .4)
    manga('manga2', .80, 1.56, 7.9, 10.4, .10)
    manga('manga1', .62, 1.28, 8.3, 11.4, .12)
    tramo('venda', bl, b, c, [(-.02, 7.6), (.10, 7.8), (.3, 7.4), (.55, 6.3), (.8, 5.2), (1, 4.5)], 24)
    for t, r in [(.70, 6.0), (.88, 5.25)]:
        tramo('oro', bl, b, c, [(t - .046, r - .2), (t - .040, r + .45), (t - .02, r + .62), (t + .02, r + .55), (t + .040, r + .35), (t + .046, r - .3)], 28, tapas=False, linea=.7)
    # mano de una sola piel: palma y dedos fundidos
    dedos, segs = [], []
    for g in ['index', 'middle', 'ring', 'pinky', 'thumb']:
        nom = [g + '_0' + str(i) + lado for i in range(1, 4)]
        ps = list(map(pos, nom))
        fin = ps[2] + (ps[2] - ps[1]) * .85
        dedos.append((g, ps + [fin]))
        segs += [(nom[k], (ps + [fin])[k], (ps + [fin])[k + 1]) for k in range(3)]
    nud = sum((d[1][0] for d in dedos[:4]), V()) / 4
    piezas = [lambda c=c, nud=nud, s=s: tubo('guante', bh, [c.lerp(nud, t) for t in [-.25, .10, .45, .80, 1.12]], [4.0, 4.5, 5.0, 5.2, 4.3], 20, (s, -.6, .5), .50)]
    for g, ps in dedos:
        e = curva(([c.lerp(ps[0], .35)] if g == 'thumb' else [c.lerp(ps[0], .7)]) + ps, 15)
        gr = 1.12 if g == 'thumb' else (.92 if g == 'pinky' else 1.04)
        piezas.append(lambda e=e, gr=gr: tubo('piel', bh, e, [gr * (1.12 - .34 * (k / 14) ** 1.5) * (1 if k < 14 else .55) for k in range(15)], 10))

    def peso_mano(p, segs=segs, c=c, nud=nud):
        m = sorted((((p - a_.lerp(b_, max(0, min(1, (p - a_).dot(b_ - a_) / (b_ - a_).length_squared)))).length, n, (p - a_).dot(b_ - a_) / (b_ - a_).length) for n, a_, b_ in segs))[0]
        d, n, av = m
        if (p - c).dot(nud - c) / (nud - c).length_squared < .72 and d > .9:
            return bh
        ant = {'1': bh, '2': n.replace('_02', '_01'), '3': n.replace('_03', '_02')}[n.split('_0')[1][0]]
        return mezcla(ant, n, (av + .7) / 1.4)

    def zona(cen, segs=segs):
        k = min(segs, key=lambda q: (cen - q[1].lerp(q[2], max(0, min(1, (cen - q[1]).dot(q[2] - q[1]) / (q[2] - q[1]).length_squared)))).length)
        i = int(k[0].split('_0')[1][0])
        av = (cen - k[1]).dot(k[2] - k[1]) / (k[2] - k[1]).length_squared
        return 'piel' if i > 1 or av > .72 else 'guante'
    fundir(piezas, .40, 3, zona, peso_mano, lambda p, cen, c=c, z=zona: ((.12 + .02 * (p.y - c.y + 8), .5 + (p.z - c.z) / 60) if z(cen) == 'piel' else ((p.y - c.y) / 16 + .7, (p.z - c.z) / 16 + .7)), .42, linea=.6)
    for g, ps in dedos:                                   # remate del guante en cada dedo
        p, r = ps[0].lerp(ps[1], .72), (ps[1] - ps[0]).normalized()
        gr = 1.26 if g == 'thumb' else (1.06 if g == 'pinky' else 1.18)
        tubo('negra', g + '_01' + lado, [p - r * .32, p - r * .2, p + r * .2, p + r * .32], [gr * .9, gr, gr, gr * .9], 12, tapas=False, linea=.4)

# ------------------------------------------------------------------------------------------------ capa
parte = '06 Capa'


def peso_capa(p):
    """Hombros y brazos arrastran la capa poco a poco; el centro sigue a la columna."""
    ax = abs(p.x)
    b = paso(11, 27, ax + max(0, (p.z - 138)) * .15)
    b *= 1 - .62 * paso(3, 17, HOM[2] - max(0, ax - HOM[0]) * 1.42 - p.z)          # lo que cuelga bajo el brazo se queda con el cuerpo
    b *= 1 - .45 * paso(8, 16, abs(p.y - 2.3))
    s = '_l' if p.x > 0 else '_r'
    base = mezcla(spine(p), 'clavicle' + s, .55 * paso(6, 17, ax))
    return mezcla(base, 'upperarm' + s, b)


F0 = math.radians(5)
phi = np.linspace(F0, 2 * pi - F0, 121)
gr_ = np.degrees(phi)
larg = np.interp(gr_, [5, 30, 55, 80, 105, 140, 180, 220, 255, 280, 305, 330, 355], [31, 30, 36, 44, 50, 52, 55, 58, 53, 46, 40, 38, 34])
capa = Caida(phi, larg, lambda p: cuerpo(p), lambda t: 1.5 + 1.3 * t, .18 + .56 * np.abs(np.sin(phi)) ** 3)      # a los lados sigue la caida del brazo
atras = lambda ex: max(0., -cos(ex))
CAPA = len(M.f)
tela('capa', capa, 19, lambda t: .5 + 4.4 * t ** 1.2, peso_capa, .5, .45, tag=lambda u, t, ex: ('capa', t, .42 * atras(ex)))
CAPA_FIN = len(M.f)
phi = np.linspace(math.radians(112), math.radians(248), 61)
gr_ = np.degrees(phi)
larga = Caida(phi, np.interp(gr_, [112, 135, 165, 200, 230, 248], [78, 86, 92, 101, 90, 80]), lambda p: cuerpo(p, True), lambda t: 1.0 + 2.6 * t, .20)
tela('espalda', larga, 17, lambda t: .4 + 5.0 * t ** 1.2, lambda p: peso_capa(p) if p.z > 116 else spine(p), .5, .36, desde=.30, tag=lambda u, t, ex: ('capa', t, 1.), vv=lambda t: (t - .30) / .70)


def emblema(centro, dir_, r):
    """Disco que descansa sobre la capa: sigue sus pliegues a medias para verse bordado y no pegado."""
    d0 = V(dir_).normalized()
    a_ = d0.cross(V((0, 0, 1))).normalized()
    b_ = a_.cross(d0)
    puntos = [[V(centro) + (a_ * cos(2 * pi * i / 32) + b_ * sin(2 * pi * i / 32)) * r * (k / 5 + .001) for i in range(32)] for k in range(6)]
    toca = [[ARBOL.ray_cast(q + d0 * 14, -d0)[0] or q for q in f] for f in puntos]
    alto = [[(p - q).dot(d0) for p, q in zip(f, g)] for f, g in zip(toca, puntos)]
    plano = max(max(f) for f in alto)
    fil = [[q + d0 * (.55 * plano + .45 * h + .15) for q, h in zip(f, g)] for f, g in zip(puntos, alto)]
    nor = [[V(grad(cuerpo, np.array(p)[None])[0]) for p in f] for f in fil]
    rejilla(fil, 'emblema', peso_capa, True, False, lambda j, i: (.5 - .497 * j / 5 * cos(2 * pi * i / 32), .5 - .497 * j / 5 * sin(2 * pi * i / 32)), nor, .2, 0., tag=lambda j, i: ('capa', .55, .06))


from mathutils.bvhtree import BVHTree
ARBOL = BVHTree.FromPolygons(M.v, M.f[CAPA:CAPA_FIN])
for s in (1, -1):                                     # en lo alto del brazo, mirando hacia fuera y un poco atras
    emblema((s * 28.5, 4.5, 137.5), (s * .74, .42, .52), 5.2)

# Embozo: una sola tela enrollada en espiral que cae al pecho y se amontona en la nuca, como capucha.
T = TELAS['cuello']
S_ = [(0, 161.4, 8.9, 9.4, .2), (.16, 159.4, 10.0, 10.6, .3), (.40, 156.0, 12.6, 13.2, .5), (.68, 151.6, 15.6, 16.4, .8), (1, 145.6, 18.6, 19.0, .9)]
C = T.k * T.COL
ORDEN = sorted((float(u) + .5) % 1 for u in T.nodos[:C])                # u del lienzo: 0 y 1 en la nuca, 0,5 en el pecho

FR = min(range(C), key=lambda i: abs(ORDEN[i] - .5))                  # la columna que sigue el canto


def embozo(u, t):
    a = 2 * pi * u
    z, r, d, y = (float(np.interp(t, [q[0] for q in S_], [q[k] for q in S_])) for k in (1, 2, 3, 4))
    fr, at = max(0, cos(a)), max(0, -cos(a))
    z += -10.5 * t * fr ** 1.6 + 4.0 * (1 - t) ** 1.5 * at + 2.0 * t * abs(sin(a)) ** 3 - 6.5 * t * at ** 1.6 + 2.2 * t * sin(a)
    d += 3.6 * at * sin(pi * min(1, .12 + t)) + 1.2 * fr * t
    p = V((r * sin(a), y - d * cos(a), z))
    n = V((sin(a) / r, -cos(a) / d, .035)).normalized()
    return p, n


filas, nor, cel = [], [], []
for j in range(34):
    f, g, e = [], [], []
    for i in range(C):
        u0 = (ORDEN[i] + .5) % 1
        t = j / 33 * float(T.borde(u0))
        w0 = (u0 + .5) % 1 - .5                                         # las columnas siguen el canto que cruza
        u0 = (u0 + (float(canto(t)) + .0006) * max(0, 1 - abs(w0) / .36)) % 1
        p, n = embozo(u0, t)
        h, x, k = cruce(np.array(u0), np.array(t))
        p = p + n * (3.9 * float(h) - .9) * (.40 + .60 * paso(0, .45, t))
        q = np.array(p)[None]
        sdf = V(grad(cuerpo, q)[0])
        falta = 1.6 + 3.4 * paso(.3, .8, t) - cuerpo(q)[0]
        if falta > 0 and t > .3:
            p = p + sdf * falta
        n = n.lerp(sdf, .75 * paso(.15, .6, t)).normalized()
        f.append(p)
        g.append(n)
        e.append(((u0 + .5) % 1, t))
    # la capa de abajo entra justo por detras del canto que cruza, sin asomar por delante
    t = j / 33
    f[FR - 1] = f[FR].lerp(f[FR - 2], .15) - g[FR] * 2.4 * (.40 + .60 * paso(0, .45, t))
    filas.append(f)
    nor.append(g)
    cel.append(e)


def peso_embozo(p):
    r = hypot(p.x, p.y)
    if p.z > 152 and r < 15:
        return mezcla('spine_05', 'neck_01', (p.z - 152) / 5)
    return mezcla('spine_05', 'clavicle_l' if p.x > 0 else 'clavicle_r', .6 * paso(11, 22, abs(p.x)))


ids = rejilla(filas, 'cuello', peso_embozo, True, False, lambda j, i: (cel[j][i][0] if i < C else 1., cel[j][i % C][1]), nor, .55)
sub = [[M.vert(V(M.v[i]) - V(M.n[i][0]) * g + V((0, 0, z)), peso_embozo, -V(M.n[i][0]), .4, .5, 1.) for i in ids[-1]] for g, z in ((.6, 0), (3.2, 2.5))]
for a_, b_ in ((ids[-1], sub[0]), (sub[0], sub[1])):
    for i in range(C):
        k = (i + 1) % C
        M.cara([a_[i], a_[k], b_[k], b_[i]], [(.5, .5)] * 4, 'negra')

# Girones de la capa que vuelan con la fisica: nacen bajo el embozo, de la misma tela.
hue = ['bufanda_atras_0%d' % i for i in range(1, 4)]
fin = (-33, 41, 122)
for corre, largo, ancho in [((0, 0, 0), 1, 13), ((8, 1.8, -3.5), .78, 10)]:
    d = V(corre)
    eje = [V((-3.4, 15.4, 147)) + d * .3, pos(hue[0]) + V((-1.0, 9.6, 0)) + d * .3, pos(hue[1]) + V((-1, 4.4, .6)) + d * .6, pos(hue[2]) + d, V((-33, 40, 121)) + d * 1.2, V((-38, 46.5, 110)) + d * 1.4, V((-41, 51, 97)) + d * 1.5, V((-42.5, 54, 83)) + d * 1.5]
    eje = curva(eje, 44)
    eje = eje[:int(len(eje) * largo)]
    tira('giron', eje, lambda t: 6 + (ancho - 6) * min(1, t * 1.8), (-.62, .72, .55), 19, lambda t: 2.2 * min(1, t * 3), cadena(hue, fin), 'larga' if largo == 1 else 'corta', celda='espalda', giro=.25, uu=(lambda u: .02 + .30 * u) if largo == 1 else (lambda u: .52 + .28 * u))

# ------------------------------------------------------------------------------------------------ cabeza
parte = '07 Rostro'
H = 'head'
_cz = [154.5, 156.2, 158.5, 161, 163.5, 166, 169, 172.5, 176, 179, 181]
_cx = [2.0, 4.0, 6.3, 7.9, 8.8, 9.3, 9.55, 9.5, 8.7, 6.4, 3.0]          # medio ancho
_cf = [8.0, 9.6, 10.2, 10.4, 10.35, 10.0, 10.15, 9.9, 8.6, 6.4, 3.0]     # frente
_ca = [4.0, 5.0, 6.0, 7.4, 8.6, 9.6, 10.4, 10.7, 10.0, 7.6, 3.6]         # nuca


def cabeza(a, z, sale=0., nariz=0.):
    """Superficie de la cabeza. a=0 al frente. Mejillas planas y menton fino."""
    w, f, b = (float(np.interp(z, _cz, q)) for q in (_cx, _cf, _ca))
    c, s = cos(a), sin(a)
    e = 2 / (2.35 if c > 0 else 2.0)
    x = w * math.copysign(abs(s) ** e, s)
    y = -.6 - (f if c > 0 else b) * math.copysign(abs(c) ** e, c)
    k = max(0, c)
    y -= (1.0 + nariz) * exp(-(x / (1.15 + 2.5 * nariz)) ** 2) * exp(-((z - 163.6) / (2.6 if z > 163.6 else 1.1)) ** 2) * (k > 0)
    y += .42 * exp(-((abs(x) - 3.9) / 2.1) ** 2 - ((z - 167.0) / 1.5) ** 2) * (k > .2)
    p = V((x, y, z))
    n = V((x / w ** 2, (y + .6) / (f if c > 0 else b) ** 2, max(-.06, (z - 168) * .008))).normalized()
    return p + n * sale, n


def ovalo(p):
    """Normal de un huevo: la cara se sombrea como un solo plano suave."""
    return V((p.x / 100, (p.y + .6) / 128, (p.z - 166) / 260)).normalized()


filas, nor = [], []
NC = 72
for z in np.linspace(155, 180.5, 34):
    f = [cabeza(2 * pi * i / NC, z)[0] for i in range(NC)]
    filas.append(f)
    nor.append([ovalo(p) for p in f])
ids0 = len(M.f)
ln = lambda t: 0.
cz = lambda p: ((p.x - CARA_X[0]) / (CARA_X[1] - CARA_X[0]), (CARA_Z[1] - p.z) / (CARA_Z[1] - CARA_Z[0]))
rejilla(filas, 'cara', H, True, 'fin', lambda j, i: cz(filas[j][i % NC]) if filas[j][i % NC].y < 1 else (.02, .7), nor, .05, ln)

# mascara cenida a la misma cara: sube a la nariz y corre recta hasta la oreja
NM = 80
filas, nor = [], []


def tope(a):
    q = abs(a)
    return 164.9 - 1.25 * paso(.06, .34, q) + 1.5 * paso(.55, 1.5, q)


for j in range(15):
    t = j / 14
    f, g = [], []
    for i in range(NM):
        a = -pi + 2 * pi * i / NM
        zt = tope(a) if abs(a) < 1.9 else tope(1.9) - (abs(a) - 1.9) * 1.2
        z = zt - (zt - 154.6) * max(0, t - .06) / .94
        p, n = cabeza(a, z, .12 if j == 0 else .42, .22)
        k = max(0, cos(a))
        cu = 162.0 - 2.3 * paso(.85, 0, abs(a))                                 # doblez en pico
        p -= V((0, 1, 0)) * .30 * k * exp(-((z - cu - .5) / .7) ** 2)
        f.append(p)
        g.append((ovalo(p) * .75 + n * .25).normalized())
    filas.append(f)
    nor.append(g)
rejilla(filas, 'mascara', H, True, False, lambda j, i: (i / NM, j / 14), nor, .25, .8)
torno('negra', lambda p: mezcla('neck_01', H, (p.z - 156) / 4), [(147, 8.6, 8.6), (153, 7.2, 7.6), (157, 7.2, 8.2), (161, 7.6, 8.6), (164, 7.4, 8.2)], 32, y=.2, tapas=False, linea=0.)
# orejas
for s in (1, -1):
    c = V((9.35 * s, -.1, 166.4))
    ej1, ej2 = V((.42 * s, .90, .10)).normalized(), V((.10 * s, .16, 1)).normalized()
    nn = V((s * .9, -.42, 0)).normalized()
    fil, nor = [], []
    for r_ in (.02, .35, .62, .84, 1.0, 1.02):
        f = []
        for i in range(22):
            t = 2 * pi * i / 22
            x, y = 1.55 * cos(t), 2.75 * sin(t)
            x *= 1.12 if y > 0 else .86
            hondo = {.02: .15, .35: .1, .62: .25, .84: .75, 1.0: .55, 1.02: -.2}[r_]
            f.append(c + ej1 * (x * r_ + 1.0) + ej2 * y * r_ + nn * hondo)
        fil.append(f)
        nor.append([nn] * 22)
    rejilla(fil, 'piel', H, True, False, lambda j, i, fil=fil: (.5 + .5 * (.08 + .84 * (.5 + .44 * (.02, .35, .62, .84, 1., 1.)[j] * cos(2 * pi * i / 22))), .45 - .40 * (.02, .35, .62, .84, 1., 1.)[j] * sin(2 * pi * i / 22)), nor, .5, .5)

# ------------------------------------------------------------------------------------------------ pelo
CEN = V((0, -.4, 169))


def huevo(p):
    d = p - CEN
    return V((d.x / 110, d.y / 118, max(-.02, d.z / 200))).normalized()


filas = [[CEN + V((10.0 * cos(e) * sin(a), -10.6 * cos(e) * cos(a) + .6, 9.4 * sin(e))) for a in [2 * pi * i / 32 for i in range(32)]] for e in np.linspace(-.25, 1.5, 9)]
# el casquete deja libre la frente
for f in filas:
    for p in f:
        if p.y < -4 and p.z < 172.6:
            p.y += 3.4
rejilla(filas, 'pelo', H, True, 'fin', lambda j, i: (.14, .12), [[huevo(p) for p in f] for f in filas], .1, 0.)
pelo = ['pelo_centro_01', 'pelo_centro_02']
wn = cadena(pelo, (.4, 18.6, 122), H)
wl = {s: cadena(['pelo_%s_0%d' % (l, i) for i in (1, 2)], (9.7 * s, 13.8, 128), H) for s, l in [(1, 'izq'), (-1, 'der')]}
azar = random.Random(11)


def anillo(g, z, extra=0.):
    """Punto alrededor de la cabeza: g=0 al frente, crece hacia la izquierda."""
    k = paso(150, 170, z) * paso(181, 176, z) if z > 176 else 1
    r = 10.6 + extra
    return V((r * sin(g), -.2 - (11.3 + extra if cos(g) > 0 else 10.6 + extra) * cos(g), z)) if k else V((8 * sin(g), -8 * cos(g), z))


def mechon(ps, ancho, w=H, plano=.34, giro=0.):
    """Mechon en hoja: ancho al centro, punta afilada y una arista que parte luz y sombra."""
    eje = curva(ps, 12)
    n = len(eje)
    fil, nor = [], []
    for i, p in enumerate(eje):
        t = i / (n - 1)
        tg = (eje[min(i + 1, n - 1)] - eje[max(i - 1, 0)]).normalized()
        nm = V((p.x, p.y, 0)).normalized()
        nm = (nm - tg * nm.dot(tg)).normalized()
        l = tg.cross(nm)
        g = giro * t
        l, nm = l * cos(g) + nm * sin(g), nm * cos(g) - l * sin(g)
        r = ancho * .5 * (.80 + .45 * sin(pi * min(1, t * 1.35))) * max(0, 1 - t ** 2.2) ** .85 + .012
        fil.append([p + l * r * x + nm * r * plano * y for x, y in [(-1, 0), (-.5, .85), (.12, 1.35), (.55, .7), (1, 0), (.1, -.5)]])
        nor.append([huevo(q) for q in fil[-1]])
    c = azar.randrange(4)
    us = [.02, .28, .56, .78, .98, .30]
    rejilla(fil, 'pelo', w, True, False, lambda j, i: ((c + (us[i] if i < 6 else .02)) / 4, j / (n - 1)), nor, .28, lambda t: .75 * (1 - t) + .10)


# flequillo abierto al centro, como en la portada
for g0, g1, g2, z1, an, ex in [(.05, -.02, -.10, 169.4, 2.2, .3), (.20, .28, .33, 168.4, 3.2, .5), (-.20, -.28, -.36, 168.0, 3.2, .5),
                               (.44, .62, .74, 161.6, 4.4, 1.4), (-.42, -.64, -.78, 160.4, 4.6, 1.5), (.36, .48, .50, 165.4, 2.6, .9), (-.36, -.48, -.50, 164.8, 2.6, .9),
                               (.74, .92, 1.10, 157.6, 4.8, 2.4), (-.76, -.94, -1.12, 157.0, 4.8, 2.6), (.90, 1.10, 1.42, 161.6, 4.2, 5.2), (-.92, -1.12, -1.46, 161.0, 4.2, 5.4)]:
    mechon([anillo(g0 * .9, 177.5, -2.2), anillo((g0 + g1) / 2, 174.0, .5), anillo(g1, (172 + z1) / 2, .9 + ex * .3), anillo(g2, z1, ex)], an, H, giro=.25 * math.copysign(1, g2))
# tres pisos de puntas: arriba salen hacia los lados, abajo caen a la nuca
for piso, (n, g0, g1, z0, za, zb, sa, sb, an) in enumerate([(7, 2.05, 4.23, 173, 152.5, 155.5, 2.6, 5.0, 6.4), (9, 1.72, 4.56, 175, 156.5, 160.0, 4.0, 7.4, 6.6), (11, 1.22, 5.06, 178, 161.5, 165.5, 5.6, 9.8, 6.8)]):
    for k in range(n):
        g = g0 + (g1 - g0) * (k + .5) / n + azar.uniform(-.05, .05)
        z1, sale = azar.uniform(za, zb), azar.uniform(sa, sb)
        lado_ = math.copysign(1, pi - g)
        dv = azar.uniform(-.04, .26) * lado_ * -1
        w = H
        if piso == 0:
            w = wn if k % 2 else H
        elif piso == 1 and k in (1, 3, n - 2, n - 4):
            w = wl[1 if g < pi else -1]
        elif piso == 1 and abs(g - pi) < .45:
            w = wn
        mechon([anillo(g, z0 + 1.5, -2.4), anillo(g, z0 - 3.0, .6), anillo(g + dv * .3, (z0 + z1) / 2 - 1, 1.5), anillo(g + dv, z1, sale)], an * azar.uniform(.85, 1.15), w, giro=azar.uniform(-.3, .3))
for l, fin_ in [('a', (12.6, 25.6, 143)), ('b', (7.3, 24.6, 136))]:          # cintas de la mascara
    bn = ['cinta_%s_01' % l, 'cinta_%s_02' % l]
    tira('cinta', [(1.4, 12.6, 166.4), pos(bn[0]), pos(bn[1]), V(fin_)], lambda t: 1.7 + 1.5 * t, (.25, 1, .35), 12, lambda t: .4, cadena(bn, fin_, H), 'nudo', celda='negra')

# ------------------------------------------------------------------------------------------------ sombrero
parte = '08 Kasa'
KASA = [(172, 36.4), (173.2, 34), (177.4, 23.5), (182.3, 12), (185.6, 5.4), (188.2, .9)]


def ala(p, a=0, j=0):
    p = V(p)
    p.y -= 2
    p.z += p.y * .047 + 1.8 * max(0, 1 - (p.x * p.x + (p.y + 2) ** 2) ** .5 / 36)
    p.z += 2.9 - .020 * p.y
    return p


def alero(r):
    for (z, a), (q, b) in zip(KASA, KASA[1:]):
        if r >= b:
            return z + (q - z) * (a - r) / (a - b)
    return KASA[-1][0]


torno('negra', H, [(177, 9.2, 10.6), (178.5, 9.4, 10.8), (180.5, 8.6, 9.8), (182.5, 7, 8)], 40, tapas=False, linea=0.)
RR = [36.3, 33, 28, 22, 16, 10, 5.4, 1.2]
for bajo in (0, 1):
    fil = [[ala((r * sin(a), -r * cos(a), alero(r) - (.7 + .5 * (r < 20)) * bajo)) for a in [2 * pi * i / 96 for i in range(96)]] for r in RR]
    nor = [[V((sin(a) * .42, -cos(a) * .42, 1)).normalized() * (-1 if bajo else 1) for a in [2 * pi * i / 96 for i in range(96)]] for r in RR]
    ini = len(M.v)
    rejilla(fil, 'paja', H, True, 'fin', lambda j, i: (.5 + .4905 * RR[j] / 36.3 * sin(2 * pi * i / 96), .5 + .4905 * RR[j] / 36.3 * cos(2 * pi * i / 96)), nor, .15, 0. if bajo else (lambda t: 1.1 if t < .01 else 0.))
    if bajo:
        for i in range(ini, len(M.v)):
            M.dentro[i] = .55
tubo('bambu', H, [ala((36.3 * sin(a), -36.3 * cos(a), 171.7)) for a in [j * pi / 48 for j in range(97)]], .62, 8, (0, 0, 1), linea=.8)
for j in range(24):
    a = 2 * pi * (j / 24)
    tubo('bambu', H, [ala((r * sin(a), -r * cos(a), alero(r) + .10)) for r in (36.2, 30, 23.5, 17, 12, 8, 5.4, 1.2)], .34, 5, (0, 0, 1), linea=0.)
for k in range(1, 6):
    r = 36.3 * k / 6
    tubo('bambu', H, [ala((r * sin(a), -r * cos(a), alero(r) + .16)) for a in [j * pi / 40 for j in range(81)]], .32, 5, (0, 0, 1), linea=0.)
torno('bambu', H, [(188.9, 2.6, 2.6), (189.6, 2.2, 2.2), (190.8, 1.3, 1.3), (191.3, .3, .3)], 16, y=-2.0, linea=.6)


# ------------------------------------------------------------------------------------------------ armado
def morphs(i, p):
    """Caida, Vuelo, Sesgo y Onda: los mueve UKitFilo::MoverManto con la velocidad, igual que antes."""
    x, y, z = p
    t = M.tag.get(i)
    if i in haori and z < 101:
        f = min(1, (101 - z) / 58)
        g = f ** 1.45
        at = max(0, min(1, (y + 7) / 22))
        a = atan2(x, -y)
        al = 1 + .32 * sin(7 * a)
        return [(-x * .055 * g, -max(0, y) * .13 * g, -1.2 * g), (x * .10 * g * (1 - at * .6), (38 * at * al + 2) * g, 24 * at * g * g * al), (9 * g, 0, 2.2 * g * (1 if x > 0 else -1) * g), (x * .035 * g, 2.6 * g * at * sin(5 * a + z * .10), 1.8 * g * at * sin(6 * a + 1))]
    if not t:
        return None
    if t[0] == 'tira':
        s, k = t[1], t[2]
        g = s * s
        if k in ('larga', 'corta'):
            q = 1 if k == 'larga' else -.8
            return [(9 * g, -13 * g, -3 * g), (5 * g, 20 * g, 12 * g), (12 * g, 0, 0), (q * 4 * s * sin(7 * s), 2 * s * cos(6 * s), q * 5.5 * s * sin(6.5 * s + .6))]
        if k == 'obi':
            return [(5 * g, 2 * g, -2 * g), (-3 * g, 46 * g, 20 * g), (9 * g, 0, 0), (3.2 * s * sin(6 * s), 2.4 * s * cos(5 * s), 2.6 * s * sin(6 * s + .8))]
        return [(0, -1 * g, 0), (0, 6 * g, 7 * g), (3 * g, 0, 0), (1.8 * s * sin(8 * s), 0, 1.5 * s * cos(7 * s))]
    s, q = t[1], t[2]
    g = s * s
    return [(-x * .05 * g * q, -1.0 * g * q, 0), (x * .10 * g * q, (21 * q + 1) * g * (1 + .18 * sin(x * .33)) * min(1, q * 2.4), 4 * q * g * s), (7 * g * q, 0, 0), (0, 2.4 * q * g * sin(x * .22 + z * .09), 1.6 * q * g * sin(x * .28 + 1))]


haori = set(M.partes['03 Haori'])


def hornear(me, ob):
    """Oclusion por vertice."""
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 64
    sc.render.bake.target = 'VERTEX_COLORS'
    sc.world = bpy.data.worlds.new('Horno')
    sc.world.light_settings.distance = 22
    ao = me.color_attributes.new('AO', 'FLOAT_COLOR', 'POINT')
    me.color_attributes.active_color = ao
    h = bpy.data.materials.new('Horno')
    h.use_nodes = True
    me.materials.append(h)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.bake(type='AO')
    l = np.empty(len(me.vertices) * 4, np.float32)
    ao.data.foreach_get('color', l)
    l = l.reshape(-1, 4)[:, 0]
    e = np.empty(len(me.edges) * 2, np.int64)
    me.edges.foreach_get('vertices', e)
    e = e.reshape(-1, 2)
    for _ in range(2):
        s, c = np.zeros_like(l), np.zeros_like(l)
        for a, b in ((0, 1), (1, 0)):
            np.add.at(s, e[:, a], l[e[:, b]])
            np.add.at(c, e[:, a], 1)
        l = .5 * l + .5 * s / np.maximum(c, 1)
    return np.clip(l, 0, 1) ** .8


def armar(nombre, M, con_ao=True, con_morphs=True):
    me = bpy.data.meshes.new(nombre)
    me.from_pydata(M.v, [], M.f)
    ly = me.uv_layers.new()
    ly.data.foreach_set('uv', np.array(M.uv, np.float32).ravel())
    # orientacion: hacia la normal del volumen donde se conoce; el resto se calcula
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.verts.ensure_lookup_table()
    sueltas = [f for f in bm.faces if M.n[f.verts[0].index] is None]
    if sueltas:
        bmesh.ops.recalc_face_normals(bm, faces=sueltas)
    for f in bm.faces:
        ns = [M.n[v.index] for v in f.verts]
        if ns[0] is not None and f.normal.dot(sum((V(n[0]) for n in ns), V())) < 0:
            f.normal_flip()
    # En un escalon de la tela una cara queda del reves respecto a sus vecinas: ahi la segunda piel taparia el dibujo.
    bm.faces.index_update()
    raras = set()
    for e in bm.edges:
        if len(e.link_faces) == 2 and not e.is_contiguous:
            g = min((g for g in e.link_faces if M.n[g.verts[0].index]), key=lambda g: g.normal.dot(sum((V(M.n[v.index][0]) for v in g.verts), V())), default=None)
            if g is not None:
                raras.add(g.index)
    print('CARAS SIN LINEA', nombre, len(raras), flush=True)
    bm.to_mesh(me)
    bm.free()
    assert not me.validate(), nombre
    ob = bpy.data.objects.new(nombre, me)
    sc.collection.objects.link(ob)
    N = len(M.v)
    ao = hornear(me, ob) if con_ao else np.full(N, .95)
    bpy.data.objects.remove(ob, do_unlink=True)
    # normales finales
    ng = np.empty(N * 3, np.float32)
    me.vertices.foreach_get('normal', ng)
    ng = ng.reshape(-1, 3)
    nf = ng.copy()
    for i, q in enumerate(M.n):
        if q is not None:
            nf[i] = np.array(q[0]) * (1 - q[1]) + ng[i] * q[1]
    nf /= np.linalg.norm(nf, axis=1, keepdims=True) + 1e-9
    caras = [tuple(p.vertices) for p in me.polygons]
    uvs = np.empty(len(me.loops) * 2, np.float32)
    me.uv_layers[0].data.foreach_get('uv', uvs)
    uvs = uvs.reshape(-1, 2)
    ini = [p.loop_start for p in me.polygons]
    # segunda piel: solo donde hay linea
    lin = np.array(M.linea)
    din = np.array(M.dentro)
    llevan = [k for k, c in enumerate(caras) if k not in raras and any(lin[i] > 0 for i in c)]
    usa = sorted({i for k in llevan for i in caras[k]})
    mapa = {i: N + j for j, i in enumerate(usa)}
    v2 = M.v + [M.v[i] for i in usa]
    f2 = caras + [tuple(mapa[i] for i in reversed(caras[k])) for k in llevan]
    u2 = np.concatenate([uvs] + [uvs[ini[k]:ini[k] + len(caras[k])][::-1] for k in llevan])
    bpy.data.meshes.remove(me)
    me = bpy.data.meshes.new(nombre)
    me.from_pydata(v2, [], f2)
    me.uv_layers.new().data.foreach_set('uv', u2.astype(np.float32).ravel())
    n2 = np.concatenate([nf, ng[usa]])
    ob = bpy.data.objects.new(nombre, me)
    sc.collection.objects.link(ob)
    for m in ('Filo', 'Linea'):
        mt = bpy.data.materials.get(m) or bpy.data.materials.new(m)
        me.materials.append(mt)
    me.polygons.foreach_set('material_index', np.array([0] * len(caras) + [1] * len(llevan), np.int32))
    me.polygons.foreach_set('use_smooth', np.ones(len(f2), bool))
    co = me.color_attributes.new('AO', 'FLOAT_COLOR', 'POINT')
    me.color_attributes.active_color = co
    c = np.ones((len(v2), 4), np.float32)
    c[:, 0] = np.concatenate([ao, ao[usa]])
    c[:, 1] = np.concatenate([lin, lin[usa]])
    c[:, 2] = np.concatenate([din, din[usa]])
    co.data.foreach_set('color', c.ravel())
    if con_morphs:
        ob.shape_key_add(name='Basis')
        d = np.zeros((4, len(v2), 3), np.float32)
        for i, p in enumerate(M.v):
            m = morphs(i, p)
            if m:
                d[:, i] = m
        for i in usa:
            d[:, mapa[i]] = d[:, i]
        base = np.array(v2, np.float32)
        for k, q in enumerate(('Caida', 'Vuelo', 'Sesgo', 'Onda')):
            s = ob.shape_key_add(name=q, from_mix=False)
            s.value = 0
            s.data.foreach_set('co', (base + d[k]).ravel())
    ob.parent = A
    grupos = {}
    for i, w in enumerate(M.w):
        w = dict(sorted(w.items(), key=lambda q: -q[1])[:4])
        t = sum(w.values())
        for b, q in w.items():
            assert b in B, b
            grupos.setdefault((b, round(q / t, 3)), []).extend([i] + ([mapa[i]] if i in mapa else []))
    for (b, q), l in grupos.items():
        (ob.vertex_groups.get(b) or ob.vertex_groups.new(name=b)).add(l, q, 'REPLACE')
    ob.modifiers.new('Filo', 'ARMATURE').object = A
    me.normals_split_custom_set_from_vertices(n2.tolist())
    print('GEOMETRIA', nombre, len(M.v), 'vertices', sum(len(q) - 2 for q in caras), 'triangulos', sum(len(caras[k]) - 2 for k in llevan), 'de linea', [round(x, 1) for x in ob.dimensions], flush=True)
    return ob


def exporta(ob, f):
    bpy.ops.object.select_all(action='DESELECT')
    for o in (ob, A):
        o.select_set(True)
    bpy.context.view_layer.objects.active = A
    bpy.ops.export_scene.fbx(filepath=str(D / f), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False, mesh_smooth_type='FACE', use_mesh_modifiers=False, use_tspace=False, colors_type='LINEAR', prioritize_active_color=True)
    ob.select_set(False)


ob = armar('SKM_Filo_Cuerpo', M)
exporta(ob, 'SKM_Filo_Cuerpo.fbx')
cuerpo_partes = M.partes

# ------------------------------------------------------------------------------------------------ katana
# Mismo eje, largo y punta que la anterior: el juego mide la hoja desde la malla.
M = Malla()
parte = 'Katana'
MA = 'hand_r'
K0 = V((-45.95, -14.36, 105.97))
KE = V((-.3949, -.7145, -.5776)).normalized()
KU = V((.9187, -.3071, -.2482))
KW = V((0, -.6286, .7777))


def k(t, u, w):
    return K0 + KE * t + KU * u + KW * w


def eje_mango(t):
    return .8 * t / 25.5, -1.5 + .3 * t / 25.5


def aro(m, ls, n=32, linea=.7, tapas=True):
    fil = []
    for t, ru, rw in ls:
        cu, cw = eje_mango(t)
        fil.append([k(t, cu + ru * cos(2 * pi * i / n), cw + rw * sin(2 * pi * i / n)) for i in range(n)])
    rejilla(fil, m, MA, True, tapas, linea=linea)


aro('mango', [(1.4, 1.95, 1.45), (6, 1.85, 1.38), (12, 1.75, 1.30), (18, 1.85, 1.38), (24, 2.05, 1.55)], 24)
aro('oro', [(-1.4, 1.3, .9), (-1.1, 2.2, 1.65), (.4, 2.5, 1.95), (2.4, 2.45, 1.9), (2.7, 2.0, 1.5)], 24)
aro('oro', [(21.6, 2.1, 1.6), (21.9, 2.5, 2.0), (24.6, 2.55, 2.05), (25, 2.4, 1.9)], 24)
aro('oro', [(24.8, 3.0, 3.0), (24.9, 5.3, 5.3), (25.3, 5.9, 5.9), (26.4, 5.9, 5.9), (26.8, 5.3, 5.3), (26.9, 3, 3)], 40)
for lado, t in ((-1, 24.72), (1, 26.98)):                      # flor grabada en la guarda
    fil = [[k(t, .8 + r * cos(2 * pi * i / 32), -1.2 + r * sin(2 * pi * i / 32)) for i in range(32)] for r in (2.2, 5.15)]
    rejilla(fil, 'emblema', MA, True, False, lambda j, i: (.5 + (.18, .49)[j] * cos(2 * pi * i / 32), .5 + (.18, .49)[j] * sin(2 * pi * i / 32)), [[KE * lado] * 32] * 2, .2, 0.)
FILO = [(27, 3.1), (51, 3.15), (59, 3.0), (69, 2.7), (80, 2.2), (92, 1.4), (99, .75), (103, .25), (107.2, -.45)]
LOMO = [(27, -1.45), (38, -1.28), (48, -1.13), (67, -1.4), (83, -1.8), (92, -2.05), (100, -2.0), (107.2, -.55)]
tr = lambda t, q: float(np.interp(t, [a for a, b in q], [b for a, b in q]))
ts = [27 + 72 * j / 30 for j in range(31)] + [100.5, 102, 103.5, 105, 106.3, 107.2]
FS = [0, .03, .42, .72, 1]
for sg in (1, -1):
    fil = []
    for t in ts:
        a, b = tr(t, LOMO), tr(t, FILO)
        w0 = -1.05 + (t - 27) * .0187
        g = .62 * min(1, (107.6 - t) / 9) ** .6
        fil.append([k(t, a + (b - a) * f, w0 + sg * g * h) for f, h in zip(FS, (.55, .72, 1, .62, 0))])
    rejilla(fil, 'hoja', MA, False, False, lambda j, i: (FS[i], (ts[j] - 27) / 80.2), [[KW * sg] * 5] * len(ts), .45, .6)
rejilla([[k(t, tr(t, LOMO), -1.05 + (t - 27) * .0187 + sg * .62 * .55 * min(1, (107.6 - t) / 9) ** .6) for sg in (1, -1)] for t in ts], 'hoja', MA, False, False, lambda j, i: (.03, .5), linea=0.)
rejilla([[k(t, .85 + 2.75 * cos(q), -1.0 + 1.05 * sin(q)) for q in [2 * pi * i / 20 for i in range(20)]] for t in (26.6, 30.6)], 'oro', MA, True, True, linea=.6)
arma = armar('SKM_Arma_Katana', M, False, False)
exporta(arma, 'SKM_Arma_Katana.fbx')
print('KATANA', len(M.v), max((V(q) - pos(MA)).length for q in M.v), flush=True)

# ------------------------------------------------------------------------------------------------ .blend para editar
for nombre, ids in cuerpo_partes.items():
    ob.vertex_groups.new(name=nombre).add(ids, 1, 'REPLACE')
for nom, tinta in (('Filo', 1.), ('Linea', .16)):
    m = bpy.data.materials[nom]
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    im = nt.nodes.new('ShaderNodeTexImage')
    im.image = bpy.data.images.get('T_Ronin_Color.png') or bpy.data.images.load(str(D / 'T_Ronin_Color.png'))
    mz = nt.nodes.new('ShaderNodeMix')
    mz.data_type, mz.blend_type = 'RGBA', 'MULTIPLY'
    mz.inputs[0].default_value, mz.inputs[7].default_value = 1, (tinta, tinta, tinta, 1)
    em = nt.nodes.new('ShaderNodeEmission')
    sa = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(im.outputs[0], mz.inputs[6])
    nt.links.new(mz.outputs[2], em.inputs[0])
    nt.links.new(em.outputs[0], sa.inputs[0])
    m.use_backface_culling = nom == 'Linea'
    if im.image.packed_file is None:
        im.image.pack()
A.hide_set(True)
sc.world = bpy.data.worlds.new('Estudio')
sc.world.color = (.05, .055, .08)
sc.view_settings.view_transform = 'Standard'
sc.render.engine = 'BLENDER_EEVEE'
sc.render.resolution_x, sc.render.resolution_y = 960, 1200
bpy.ops.object.camera_add(location=(185, -490, 137))
cam = bpy.context.object
sc.camera = cam
cam.data.type, cam.data.ortho_scale = 'ORTHO', 213
cam.rotation_euler = (V((0, 0, 94)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
cam.hide_set(True)
sc.render.filepath = '//Ronin.png'
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(D / 'Ronin.blend'))
