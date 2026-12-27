"""Taller comun de clientes y comida: volumenes suaves, atlas y color de vertice. Se usa dentro de Blender 5.3.

Cada pieza es una funcion de distancia con su celda del atlas y su hueso. isla() las funde, saca la malla y
reparte pesos y materiales segun la pieza mas cercana. Medidas en centimetros, frente hacia -Y."""
import bpy, bmesh, math, struct, zlib
import numpy as np
import openvdb
from pathlib import Path

COL = FIL = 8
V3 = lambda *a: np.array(a, np.float32)


# ---------------------------------------------------------------- volumenes
def giro(rx=0, ry=0, rz=0):
    a, b, c = map(math.radians, (rx, ry, rz))
    X = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
    Y = np.array([[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]])
    Z = np.array([[math.cos(c), -math.sin(c), 0], [math.sin(c), math.cos(c), 0], [0, 0, 1]])
    return (Z @ Y @ X).astype(np.float32)


class P:
    """Pieza: d(puntos), caja, celda, hueso (nombre o dict de pesos o funcion), k de union."""
    def __init__(s, d, lo, hi, m, w, k=2.0, resta=False):
        s.d, s.lo, s.hi, s.m, s.w, s.k, s.resta = d, V3(*lo), V3(*hi), m, w, k, resta


def cap(a, b, r, r2=None, m=0, w='Raiz', k=2.0, plano=1.0, **q):
    a, b = V3(*a), V3(*b)
    r2 = r if r2 is None else r2
    R = max(r, r2)
    L = max(1e-4, float((b - a) @ (b - a)))
    def d(p):
        t = np.clip((p - a) @ (b - a) / L, 0, 1)
        return np.linalg.norm(p - a - t[:, None] * (b - a), axis=1) - (r + (r2 - r) * t)
    return P(d, np.minimum(a, b) - R, np.maximum(a, b) + R, m, w, k, **q)


def cadena(ps, rs, m, ws, k=2.0):
    """Tubo por puntos. ws: un hueso, o uno por tramo."""
    n = len(ps) - 1
    return [cap(ps[i], ps[i + 1], rs[i], rs[i + 1], m, ws if isinstance(ws, (str, dict)) or callable(ws) else ws[min(i, len(ws) - 1)], k) for i in range(n)]


def eli(c, r, m=0, w='Raiz', k=2.0, g=None, **q):
    c, r = V3(*c), V3(*((r,) * 3 if np.isscalar(r) else r))
    M = giro(*g) if g else None
    def d(p):
        x = p - c
        if M is not None: x = x @ M
        l = np.linalg.norm(x / r, axis=1)
        g2 = np.linalg.norm(x / (r * r), axis=1)
        return l * (l - 1) / np.maximum(g2, 1e-5)
    e = float(r.max())
    return P(d, c - e, c + e, m, w, k, **q)


def caja(c, h, red=.8, m=0, w='Raiz', k=.6, g=None, **q):
    c, h = V3(*c), V3(*h) / 2
    M = giro(*g) if g else None
    def d(p):
        x = p - c
        if M is not None: x = x @ M
        x = np.abs(x) - h + red
        return np.linalg.norm(np.maximum(x, 0), axis=1) + np.minimum(x.max(1), 0) - red
    e = float(np.linalg.norm(h))
    return P(d, c - e, c + e, m, w, k, **q)


def cil(c, r, h, red=.6, m=0, w='Raiz', k=.6, g=None, r2=None, **q):
    """Cilindro vertical (o cono si r2), con canto redondo."""
    c = V3(*c)
    M = giro(*g) if g else None
    r2 = r if r2 is None else r2
    def d(p):
        x = p - c
        if M is not None: x = x @ M
        t = np.clip(x[:, 2] / h + .5, 0, 1)
        a = np.linalg.norm(x[:, :2], axis=1) - (r + (r2 - r) * t) + red
        b = np.abs(x[:, 2]) - h / 2 + red
        return np.hypot(np.maximum(a, 0), np.maximum(b, 0)) + np.minimum(np.maximum(a, b), 0) - red
    e = math.hypot(max(r, r2), h / 2)
    return P(d, c - e, c + e, m, w, k, **q)


def toro(c, R, r, m=0, w='Raiz', k=.6, g=None, plano=1.0, **q):
    c = V3(*c)
    M = giro(*g) if g else None
    def d(p):
        x = p - c
        if M is not None: x = x @ M
        a = np.linalg.norm(x[:, :2], axis=1) - R
        return np.hypot(a, x[:, 2] / plano) - r
    e = R + r * max(1, plano)
    return P(d, c - e, c + e, m, w, k, **q)


def libre(f, lo, hi, m=0, w='Raiz', k=2.0, **q):
    return P(f, lo, hi, m, w, k, **q)


def torno(perfil, m, w, grosor=0, ox=0, oy=0, sy=1.0, k=1.0, onda=None, **q):
    """Superficie de revolucion por perfil (z, radio). grosor>0: cascara abierta."""
    z = np.array([a[0] for a in perfil], np.float32)
    r = np.array([a[1] for a in perfil], np.float32)
    def d(p):
        x, y = p[:, 0] - ox, (p[:, 1] - oy) / sy
        rr = np.hypot(x, y)
        R = np.interp(p[:, 2], z, r)
        if onda is not None: R = R + onda(np.arctan2(x, -y), p[:, 2])
        pend = np.interp(p[:, 2], (z[1:] + z[:-1]) / 2, np.diff(r) / np.maximum(np.diff(z), .01))
        a = (rr - R) / np.sqrt(1 + pend * pend) * min(1, sy)
        if grosor: a = np.abs(a + grosor / 2) - grosor / 2
        b = np.maximum(z[0] - p[:, 2], p[:, 2] - z[-1])
        return np.hypot(np.maximum(a + .3, 0), np.maximum(b + .3, 0)) + np.minimum(np.maximum(a + .3, b + .3), 0) - .3
    R = float(r.max()) + 4
    return P(d, (ox - R, oy - R * sy, z[0] - 1), (ox + R, oy + R * sy, z[-1] + 1), m, w, k, **q)


# ---------------------------------------------------------------- mallas
VERTS, CARAS, UVS, PESOS, SUPER = [], [], [], [], []


def limpiar():
    for l in (VERTS, CARAS, UVS, PESOS, SUPER): l.clear()


def _peso(w, p):
    if callable(w): w = w(p)
    return {w: 1.0} if isinstance(w, str) else w


def isla(piezas, h=1.0, tris=2000, suave=2, lados=7.0, difuso=2.2, ranura=0, relieve=None, pesos=None):
    """Funde las piezas y agrega la malla al personaje."""
    ps = []
    for q in piezas: ps.extend(q if isinstance(q, (list, tuple)) else [q])
    lo = np.min([q.lo for q in ps if not q.resta], 0) - 3 * h
    hi = np.max([q.hi for q in ps if not q.resta], 0) + 3 * h
    n = np.ceil((hi - lo) / h).astype(int) + 1
    ejes = [lo[i] + h * np.arange(n[i], dtype=np.float32) for i in range(3)]
    D = np.full(n, 1e3, np.float32)
    def zona(q, margen):
        a = np.clip(np.floor((q.lo - margen - lo) / h).astype(int), 0, n)
        b = np.clip(np.ceil((q.hi + margen - lo) / h).astype(int) + 1, 0, n)
        s = tuple(slice(a[i], b[i]) for i in range(3))
        g = np.stack(np.meshgrid(*[ejes[i][s[i]] for i in range(3)], indexing='ij'), -1).reshape(-1, 3)
        return s, g
    for q in ps:
        s, g = zona(q, q.k * 1.5 + 4 * h)
        if not len(g): continue
        A = D[s]
        d = q.d(g).astype(np.float32).reshape(A.shape)
        if q.resta:
            k = q.k
            t = np.clip(.5 - .5 * (A + d) / k, 0, 1)
            D[s] = A * (1 - t) - d * t + k * t * (1 - t)
        else:
            k = max(q.k, .01)
            t = np.clip(.5 + .5 * (A - d) / k, 0, 1)
            D[s] = np.where(A > 500, d, A * (1 - t) + d * t - k * t * (1 - t))
    if relieve is not None:
        g = np.stack(np.meshgrid(*ejes, indexing='ij'), -1).reshape(-1, 3)
        c = np.abs(D.reshape(-1)) < 5
        r = np.zeros(len(g), np.float32); r[c] = relieve(g[c])
        D = D + r.reshape(D.shape)
    G = openvdb.FloatGrid(4 * h)
    G.copyFromArray(np.clip(D, -4 * h, 4 * h))
    p, c = G.convertToQuads()
    me = bpy.data.meshes.new('tmp')
    me.from_pydata((p * h + lo).tolist(), [], c.tolist())
    ob = bpy.data.objects.new('tmp', me); bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    if suave:
        mo = ob.modifiers.new('s', 'CORRECTIVE_SMOOTH' if False else 'SMOOTH'); mo.factor = .5; mo.iterations = suave
        bpy.ops.object.modifier_apply(modifier='s')
    total = 2 * len(me.polygons)
    if total > tris:
        mo = ob.modifiers.new('d', 'DECIMATE'); mo.ratio = tris / total
        bpy.ops.object.modifier_apply(modifier='d')
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=bm.faces); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free()
    X = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', X); X = X.reshape(-1, 3)
    F = np.array([list(f.vertices) for f in me.polygons])
    N = np.array([f.normal[:] for f in me.polygons])
    bpy.data.objects.remove(ob, do_unlink=True); bpy.data.meshes.remove(me)
    sol = [q for q in ps if not q.resta]
    Dm = np.stack([q.d(X) for q in sol], 1)
    ini = len(VERTS)
    VERTS.extend(map(tuple, X.tolist()))
    # Pesos: mezcla de las piezas cercanas.
    E = np.exp(-(Dm - Dm.min(1, keepdims=True)) / difuso * 2)
    for i in range(len(X)):
        o = {}
        if pesos is not None:
            PESOS.append(pesos(X[i])); continue
        for j in np.nonzero(E[i] > .04)[0]:
            for b, v in _peso(sol[j].w, X[i]).items(): o[b] = o.get(b, 0) + v * float(E[i, j])
        o = dict(sorted(o.items(), key=lambda t: -t[1])[:4]); s = sum(o.values())
        PESOS.append({b: v / s for b, v in o.items()})
    # Material por cara y UV de caja plegada dentro de la celda.
    C = X[F].mean(1)
    Dc = np.stack([q.d(C) for q in sol], 1)
    for i, f in enumerate(F):
        q = sol[int(Dc[i].argmin())]
        m = q.m(C[i], N[i]) if callable(q.m) else q.m
        ej = int(np.abs(N[i]).argmax())
        ab = [(1, 2), (0, 2), (0, 1)][ej]
        base = C[i][list(ab)] / lados
        piso = np.floor(base)
        for v in f:
            t = X[v][list(ab)] / lados - piso
            t = np.clip(t, -.2, 1.2) * .7 + .15
            UVS.append(((m % COL + float(t[0])) / COL, 1 - (m // COL + 1 - float(t[1])) / FIL))
        CARAS.append(tuple(int(ini + v) for v in f)); SUPER.append(ranura)
    return ini, len(VERTS)


# ---------------------------------------------------------------- objeto final
def objeto(nombre, ranuras, arm=None, alto=190, ao=24, angulo=48):
    me = bpy.data.meshes.new(nombre)
    me.from_pydata(VERTS, [], CARAS)
    me.uv_layers.new().data.foreach_set('uv', [f for p in UVS for f in p])
    me.polygons.foreach_set('material_index', SUPER)
    me.polygons.foreach_set('use_smooth', [True] * len(CARAS))
    ob = bpy.data.objects.new(nombre, me); bpy.context.scene.collection.objects.link(ob)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 48; sc.render.bake.target = 'VERTEX_COLORS'
    sc.world = sc.world or bpy.data.worlds.new('Horno'); sc.world.light_settings.distance = ao
    c = me.color_attributes.new('AO', 'FLOAT_COLOR', 'POINT'); me.color_attributes.active_color = c
    hm = bpy.data.materials.new('Horno'); hm.use_nodes = True
    for _ in ranuras: me.materials.append(hm)
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.object.bake(type='AO')
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
    luz = [d.color[0] for d in c.data]; viva = []
    for v in bm.verts:
        a = [e.calc_face_angle_signed(0) for e in v.link_edges if len(e.link_faces) == 2]
        viva.append(max(0, min(1, (sum(a) / len(a) if a else 0) * 1.6)))
    for _ in range(2):
        luz = [.5 * luz[v.index] + .5 * sum(luz[e.other_vert(v).index] for e in v.link_edges) / max(1, len(v.link_edges)) for v in bm.verts]
    bm.free()
    for i, p in enumerate(VERTS): c.data[i].color = (max(0, min(1, luz[i])) ** .8, viva[i], max(0, min(1, p[2] / alto)), 1)
    me.materials.clear()
    for r in ranuras: me.materials.append(r)
    me.polygons.foreach_set('material_index', SUPER)
    if arm:
        ob.parent = arm
        for i, d in enumerate(PESOS):
            for b, w in d.items():
                assert b in arm.data.bones, b
                (ob.vertex_groups.get(b) or ob.vertex_groups.new(name=b)).add([i], w, 'REPLACE')
        ob.modifiers.new('Rig', 'ARMATURE').object = arm
    print('MALLA', nombre, len(VERTS), len(CARAS), [round(x, 1) for x in ob.dimensions], 'ao %.2f' % (sum(luz) / len(luz)), flush=True)
    return ob


def material(nombre, carpeta, sufijo='A', brillo=None, juego='T_Puerto'):
    mat = bpy.data.materials.new(nombre); mat.use_nodes = True
    nt = mat.node_tree; bs = nt.nodes['Principled BSDF']
    def nd(t, x, y):
        o = nt.nodes.new('ShaderNode' + t); o.location = (x, y); return o
    def img(f, dato):
        o = nd('TexImage', -900, 0); o.image = bpy.data.images.load(str(carpeta / f), check_existing=True)
        if dato: o.image.colorspace_settings.name = 'Non-Color'
        return o.outputs[0]
    mz = nd('Mix', -300, 300); mz.data_type = 'RGBA'; mz.blend_type = 'MULTIPLY'; mz.inputs[0].default_value = .75
    nt.links.new(img('%s_Color%s.png' % (juego, sufijo), 0), mz.inputs[6])
    va = nd('VertexColor', -900, 500); va.layer_name = 'AO'; se = nd('SeparateColor', -600, 500)
    nt.links.new(va.outputs[0], se.inputs[0]); nt.links.new(se.outputs[0], mz.inputs[7]); nt.links.new(mz.outputs[2], bs.inputs[0])
    sp = nd('SeparateColor', -500, 0); nt.links.new(img(juego + '_ORM.png', 1), sp.inputs[0])
    nt.links.new(sp.outputs[1], bs.inputs['Roughness']); nt.links.new(sp.outputs[2], bs.inputs['Metallic'])
    nm = nd('NormalMap', -500, -300); nt.links.new(img(juego + '_Normal.png', 1), nm.inputs['Color']); nt.links.new(nm.outputs[0], bs.inputs['Normal'])
    nt.links.new(img(juego + '_Luz.png', 0), bs.inputs['Emission Color']); bs.inputs['Emission Strength'].default_value = 1.6
    if brillo:
        bs.inputs['Emission Color'].default_value = (*brillo, 1)
    return mat


def cristal(nombre, color=(.6, .9, 1), alfa=.22):
    mat = bpy.data.materials.new(nombre); mat.use_nodes = True
    bs = mat.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value = (*color, 1); bs.inputs['Alpha'].default_value = alfa; bs.inputs['Roughness'].default_value = .08
    return mat


def png(ruta, img):
    img = np.asarray(img, np.uint8); al, an, _ = img.shape
    crudo = b''.join(b'\0' + f.tobytes() for f in img)
    t = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    Path(ruta).write_bytes(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>IIBBBBB', an, al, 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(crudo, 6)) + t(b'IEND', b''))
