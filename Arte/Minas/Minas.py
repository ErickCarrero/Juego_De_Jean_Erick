# Veta-9, la mina: genera las texturas pintadas (atlas de 16 acabados) y todas las mallas de la cueva.
# blender -b -P Arte/Minas/Minas.py   ->  T_Minas_*.png, SM_M_*.fbx, Mallas.json y Minas.blend en esta carpeta.
# Las medidas son las de APlanetaMinas (cm, coordenadas de Unreal, origen en el piso de la plataforma de arriba).
import bpy, math, random, json
import numpy as np
from math import sin, cos, pi, sqrt
from mathutils import Vector as V, Matrix, noise
from pathlib import Path

D = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = 'METRIC'
sc.unit_settings.scale_length = .01
random.seed(9)

# ---------------------------------------------------------------- atlas pintado
# 0 basalto, 1 arenisca, 2 roca de la gruta, 3 pintura amarilla minera, 4 oxido, 5 acero, 6 madera, 7 lona naranja,
# 8 lona azul, 9 franjas de peligro, 10 cristal cian, 11 cristal violeta, 12 hongo/bio, 13 hueso/tallo, 14 luz calida, 15 luz roja
COLS = ['2b2624', '6e5a46', '1c3440', 'c8921c', '7a3818', '5d646c', '6b4526', 'b85a1c',
        '1f4a78', 'd6a41c', '3cf2dc', 'b24dff', '4dffb0', 'b9ad8c', 'ffcf86', 'ff2c12']
EMISIVOS = {10: 1.0, 11: 1.0, 12: .9, 14: 1.0, 15: 1.0}
RUG = [210, 200, 190, 150, 200, 95, 185, 225, 225, 160, 40, 40, 120, 170, 120, 120]
MET = [0, 0, 0, 30, 60, 200, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0]
N = 512
rng = np.random.default_rng(419)


P = 476  # cada acabado es un mosaico sin costuras de P px, con 18 px repetidos alrededor (UV .035 a .965)
PAD = (N - P) // 2
TAU = 2 * pi


def up(a, n=P):
    # Ruido periodico: la grilla se repite, asi el mosaico empalma con la cara de al lado.
    h, w = a.shape
    a = np.concatenate([a, a[:1]], 0); a = np.concatenate([a, a[:, :1]], 1)
    ys = np.linspace(0, h, n, endpoint=False); xs = np.linspace(0, w, n, endpoint=False)
    y0 = np.floor(ys).astype(int); x0 = np.floor(xs).astype(int)
    y1 = y0 + 1; x1 = x0 + 1
    fy = (ys - y0)[:, None]; fx = (xs - x0)[None, :]
    fy = fy * fy * (3 - 2 * fy); fx = fx * fx * (3 - 2 * fx)
    a00 = a[y0][:, x0]; a01 = a[y0][:, x1]; a10 = a[y1][:, x0]; a11 = a[y1][:, x1]
    return (a00 * (1 - fx) + a01 * fx) * (1 - fy) + (a10 * (1 - fx) + a11 * fx) * fy


def rnd(a, b):
    return up(rng.random((a, b))) - .5


yy, xx = np.mgrid[0:P, 0:P] / P
color = np.zeros((2048, 2048, 3)); orm = np.zeros((2048, 2048, 3)); nor = np.zeros((2048, 2048, 3)); luz = np.zeros((2048, 2048, 3))
for i, h in enumerate(COLS):
    rgb = np.array(list(bytes.fromhex(h)), dtype=float)
    g = rnd(6, 6) * .1 + rnd(40, 40) * .08 + rnd(P, P) * .05
    if i in (0, 1, 2):
        # Roca: grietas, estratos y manchas.
        g += np.abs(rnd(12, 12)) * -.5 + rnd(90, 90) * .1
        g += np.sin((yy + rnd(5, 5) * .2) * TAU * 10) * (.06 if i == 1 else .025)
        g -= (np.abs(rnd(24, 24)) < .02) * .35
    if i in (3, 4, 5):
        # Metal pintado o desnudo: rayones, bordes gastados y oxido.
        g += rnd(P // 2, 6) * .12 + (rnd(30, 30) > .3) * (-.25 if i == 3 else -.1)
    if i == 6:
        z = yy + np.sin(TAU * xx) * .01 + rnd(4, 4) * .04
        g += np.sin(z * TAU * 48) * .06 + np.cos(z * TAU * 14) * .08 + rnd(200, 8) * .18
    if i in (7, 8):
        g += np.cos(yy * TAU * 111) * np.sin(xx * TAU * 111) * .08 + rnd(8, 8) * .2
    if i == 9:
        franja = ((xx + yy) * 6) % 1 < .5
        rgb = np.where(franja[:, :, None], rgb, np.array([25., 22, 20]))
        g += rnd(60, 60) * .12 + (rnd(20, 20) > .32) * -.3
    if i in (10, 11):
        g += np.abs(np.sin((xx * 3 + yy) * pi * 4)) * .25 - .1
    if i in (12, 13):
        g += np.sin(yy * TAU * 14 + rnd(6, 6) * 4) * .08
    if i >= 14:
        g = g * .3 + (1 - np.abs(yy - .5) * 1.2) * .2
    hg = [(np.roll(g, -1, k) - np.roll(g, 1, k)) * .5 for k in (0, 1)]
    n = np.stack([-hg[1] * .7, hg[0] * .7, np.ones_like(xx)], -1)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    c = (rgb if np.ndim(rgb) == 3 else rgb[None, None, :]) * (1 + (g if np.ndim(g) == 2 else g)[:, :, None])
    o = np.zeros((P, P, 3)); o[:, :, 0] = 240 + g * 30; o[:, :, 1] = RUG[i] + g * 60; o[:, :, 2] = MET[i]
    r0 = (i // 4) * N; c0 = (i % 4) * N
    def pon(dst, a):
        dst[r0:r0 + N, c0:c0 + N] = np.pad(a, ((PAD, PAD), (PAD, PAD), (0, 0)), mode='wrap')
    pon(color, c); pon(orm, o); pon(nor, (n + 1) * 127.5)
    if i in EMISIVOS:
        pon(luz, c * EMISIVOS[i])


def guardar_png(arr, nombre, lineal):
    img = bpy.data.images.new(nombre, 2048, 2048, alpha=True)
    if lineal:
        img.colorspace_settings.name = 'Non-Color'
    px = np.ones((2048, 2048, 4), dtype=np.float32)
    px[:, :, :3] = np.clip(arr, 0, 255)[::-1] / 255.  # Blender guarda de abajo hacia arriba
    img.pixels.foreach_set(px.ravel())
    img.filepath_raw = str(D / (nombre + '.png')); img.file_format = 'PNG'; img.save()
    return img


imgs = {k: guardar_png(a, 'T_Minas_' + k, k in ('ORM', 'Normal')) for k, a in
        [('Color', color), ('ORM', orm), ('Normal', nor), ('Luz', luz)]}
print('ATLAS listo', flush=True)

mat = bpy.data.materials.new('M_Minas'); mat.use_nodes = True
nt = mat.node_tree; bs = nt.nodes.get('Principled BSDF')
t = nt.nodes.new('ShaderNodeTexImage'); t.image = imgs['Color']; nt.links.new(t.outputs[0], bs.inputs['Base Color'])
t = nt.nodes.new('ShaderNodeTexImage'); t.image = imgs['Luz']; nt.links.new(t.outputs[0], bs.inputs['Emission Color'])
bs.inputs['Emission Strength'].default_value = 2

# ---------------------------------------------------------------- geometria
verts = []; faces = []; uvs = []; assets = {}
M = Matrix.Identity(4)


def face(pts, c):
    pts = [M @ V(p) for p in pts]
    ids = tuple(range(len(verts), len(verts) + len(pts)))
    verts.extend((v[0], -v[1], v[2]) for v in pts); faces.append(ids[::-1])
    norm = (pts[1] - pts[0]).cross(pts[2] - pts[0])
    a, b = [i for i in range(3) if i != max(range(3), key=lambda j: abs(norm[j]))]

    def coord(j):
        l = [p[j] for p in pts]; lo = min(l); span = max(.0001, max(l) - lo)
        return [.035 + .93 * (q - lo) / span for q in l]
    uvs.extend([((c % 4 + u) / 4, 1 - (c // 4 + v) / 4) for u, v in zip(coord(a), coord(b))][::-1])


def loft(rings, c, cap=True):
    if cap:
        face(rings[0][::-1], c); face(rings[-1], c)
    for a, b in zip(rings, rings[1:]):
        for j in range(len(a)):
            face([a[j - 1], a[j], b[j], b[j - 1]], c)


def box(p, size, c, yaw=0):
    x, y, z = [q * .5 for q in size]; a = cos(yaw); b = sin(yaw)
    loft([[(p[0] + a * u - b * v, p[1] + b * u + a * v, p[2] + w) for u, v in [(-x, -y), (x, -y), (x, y), (-x, y)]] for w in (-z, z)], c)


def rod(p, q, r, c, n=8):
    p, q = V(p), V(q); a = (q - p).normalized(); u = a.orthogonal().normalized(); v = a.cross(u)
    loft([[o + r * (u * cos(i * 2 * pi / n) + v * sin(i * 2 * pi / n)) for i in range(n)] for o in [p, q]], c)


def lathe(p, rz, c, n=12, jit=0.):
    rings = []
    for r, z in rz:
        ring = []
        for i in range(n):
            a = 2 * pi * i / n; rr = r * (1 + random.uniform(-jit, jit))
            ring.append((p[0] + rr * cos(a), p[1] + rr * sin(a), p[2] + z))
        rings.append(ring)
    loft(rings, c)


def disc(p, r, h, c, n=16):
    lathe(p, [(r, -h / 2), (r, h / 2)], c, n)


def con(m):
    """Aplica una transformacion a lo que se arme dentro (with con(...):)."""
    class Ctx:
        def __enter__(s):
            global M
            s.prev = M; M = M @ m
        def __exit__(s, *a):
            global M
            M = s.prev
    return Ctx()


def T(p=(0, 0, 0), yaw=0., pitch=0., roll=0., s=1.):
    # Giros en grados como en Unreal (yaw sobre Z, pitch sobre Y, roll sobre X).
    r = Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Rotation(math.radians(-pitch), 4, 'Y') @ Matrix.Rotation(math.radians(roll), 4, 'X')
    return Matrix.Translation(p) @ r @ Matrix.Diagonal((s, s, s, 1))


def roca(p, r, c, aplast=1., n=8, rings=5):
    """Roca facetada: esfera baja con bultos al azar."""
    sem = random.random() * 100
    rs = []
    for k in range(rings + 1):
        th = pi * k / rings
        ring = []
        for i in range(n):
            ph = 2 * pi * i / n + (k % 2) * pi / n
            d = V((sin(th) * cos(ph), sin(th) * sin(ph), cos(th)))
            f = 1 + .35 * noise.noise(d * 1.7 + V((sem, 0, 0))) + random.uniform(-.08, .08)
            ring.append(V(p) + V((d.x * r * f, d.y * r * f * .9, d.z * r * f * aplast)))
        rs.append(ring)
    loft(rs[::-1], c, cap=False)


def pico(p, largo, ancho, c, abajo=True):
    s = -1 if abajo else 1
    pts = [(ancho, 0), (ancho * .8, .25 * largo), (ancho * .55, .5 * largo), (ancho * .3, .75 * largo), (ancho * .04, largo)]
    lathe(p, [(r, s * z) for r, z in pts], c, 6, .18)


def save(name, colision=True):
    # El portal de la colonia sustituye la cámara superior. Conservar la bajada
    # sin alterar la secuencia aleatoria que determina la gruta original.
    if name in ('Cueva', 'Industria'):
        indices = []
        polygons = []
        offset = 0
        for f in faces:
            limit = min if name == 'Industria' else max
            if limit(verts[j][0] for j in f) >= 2200:
                start = len(indices)
                indices.extend(range(offset, offset + len(f)))
                polygons.append(tuple(range(start, len(indices)))[::-1])
            offset += len(f)
        faces[:] = polygons
        verts[:] = [verts[j] for j in indices]
        uvs[:] = [uvs[j] for j in indices]
    name = 'SM_M_' + name
    m = bpy.data.meshes.new(name); m.from_pydata(verts, [], faces); m.update(); m.materials.append(mat)
    layer = m.uv_layers.new(name='UVMap'); layer.data.foreach_set('uv', [a for u in uvs for a in u])
    o = bpy.data.objects.new(name, m); sc.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.01); bpy.ops.object.mode_set(mode='OBJECT')
    m.calc_loop_triangles()
    bb = [o.matrix_world @ V(c) for c in o.bound_box]
    lo = [min(v[i] for v in bb) for i in range(3)]; hi = [max(v[i] for v in bb) for i in range(3)]
    assets[name] = dict(tris=len(m.loop_triangles), min=[lo[0], -hi[1], lo[2]], max=[hi[0], -lo[1], hi[2]], colision=colision)
    bpy.ops.export_scene.fbx(filepath=str(D / (name + '.fbx')), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z',
                             apply_unit_scale=True, add_leaf_bones=False, mesh_smooth_type='FACE', path_mode='STRIP', bake_space_transform=False)
    verts.clear(); faces.clear(); uvs.clear()
    print(name, assets[name], flush=True)


# ---------------------------------------------------------------- medidas (como en PlanetaMinas.cpp)
XFondo, XBajada, XGruta, XFin = -3250., 2200., 3600., 7450.
YArriba, YGruta, ZGruta, ZTecho, ZTapa = 2250., 2850., -700., 1800., 6250.
PozoX0, PozoX1, PozoY = -2950., -50., 1350.
Plataforma = V((-1500., 0., 0.))


def piso(x):
    if x <= XBajada: return 0.
    if x >= XGruta: return ZGruta
    return ZGruta * (x - XBajada) / (XGruta - XBajada)


def ancho(x):
    t = min(1., max(0., (x - 3450.) / 300.))
    t = t * t * (3 - 2 * t)
    return YArriba + (YGruta - YArriba) * t


def ruido(p, esc, amp, sem=0.):
    return noise.noise(V(p) / esc + V((sem, sem * .7, sem * 1.3))) * amp


def hundir(p, esc=700.):
    """Cuanto se mete la roca hacia adentro de la cueva (siempre >= 30)."""
    return 30. + abs(ruido(p, esc, 260., 3.)) + max(0., ruido(p, 170., 70., 9.)) + random.uniform(0, 18)


# ================================================================ SM_M_Cueva: piso, paredes, techo y pozo
PASO = 150.
xs = [XFondo + i * PASO for i in range(int((XFin - XFondo) / PASO) + 1)]
if xs[-1] < XFin: xs.append(XFin)

# Piso: casi plano donde se camina; sube en curva al llegar a las paredes.
NY = 34
pts = []
for x in xs:
    w = ancho(x); fila = []
    for j in range(NY + 1):
        y = -w + 2 * w * j / NY
        borde = max(0., abs(y) - (w - 420.)) / 420.
        z = piso(x) + max(0., ruido((x, y, 0), 260., 9.)) + 260. * borde * borde
        fila.append((x, y * (1 - .06 * borde), z))
    pts.append(fila)
for i in range(len(xs) - 1):
    for j in range(NY):
        cx = (xs[i] + xs[i + 1]) * .5
        cel = 2 if cx > XGruta - 150 else 1
        face([pts[i][j], pts[i + 1][j], pts[i + 1][j + 1], pts[i][j + 1]], cel)

# Paredes de los costados: roca que entra hacia la cueva, con estratos.
for s in (-1., 1.):
    filas = []
    for x in xs:
        z0 = piso(x) + 200.; w = ancho(x); fila = []
        nz = 13
        for k in range(nz + 1):
            z = z0 + (ZTecho + 40 - z0) * k / nz
            d = hundir((x, s * w, z))
            fila.append((x, s * (w - d), z))
        filas.append(fila)
    for i in range(len(xs) - 1):
        for k in range(len(filas[i]) - 1):
            cx = xs[i]; zc = filas[i][k][2]
            if cx > XGruta - 200:
                cel = 2
            else:
                cel = 1 if (int((zc + 3000) / 230) % 3 == 0) else 0
            face([filas[i][k], filas[i + 1][k], filas[i + 1][k + 1], filas[i][k + 1]], cel)

# Paredes de los extremos.
for xe, sgn in ((XFondo, 1.), (XFin, -1.)):
    w = ancho(xe); ny = 30; nz = 14; z0 = piso(xe) + 200.
    g = [[(xe + sgn * hundir((xe, -w + 2 * w * j / ny, z0 + (ZTecho + 40 - z0) * k / nz)), -w + 2 * w * j / ny, z0 + (ZTecho + 40 - z0) * k / nz)
          for k in range(nz + 1)] for j in range(ny + 1)]
    for j in range(ny):
        for k in range(nz):
            face([g[j][k], g[j + 1][k], g[j + 1][k + 1], g[j][k + 1]], 2 if xe > 0 else 0)

# Techo, con el hueco del pozo sobre la plataforma.
NYT = 30
tch = []
for x in xs:
    w = ancho(x); fila = []
    for j in range(NYT + 1):
        y = -w + 2 * w * j / NYT
        fila.append((x, y * .97, ZTecho + 40 - hundir((x, y, ZTecho), 500.) * .8))
    tch.append(fila)
for i in range(len(xs) - 1):
    for j in range(NYT):
        q = [tch[i][j], tch[i + 1][j], tch[i + 1][j + 1], tch[i][j + 1]]
        cx = sum(p[0] for p in q) / 4; cy = sum(p[1] for p in q) / 4
        if PozoX0 - 40 < cx < PozoX1 + 40 and abs(cy) < PozoY + 40:
            continue
        face(q[::-1], 2 if cx > XGruta else 0)

# Pozo: cuatro paredes de roca hasta el cielo.
def pared_pozo(a, b, normal):
    n = 18; m = 26
    g = []
    for i in range(n + 1):
        col = []
        for k in range(m + 1):
            p = V(a) + (V(b) - V(a)) * i / n
            z = ZTecho - 60 + (ZTapa + 60 - ZTecho) * k / m
            d = 20 + abs(ruido((p.x, p.y, z), 500., 220., 5.))
            col.append((p.x + normal[0] * d, p.y + normal[1] * d, z))
        g.append(col)
    for i in range(n):
        for k in range(m):
            face([g[i][k], g[i + 1][k], g[i + 1][k + 1], g[i][k + 1]], 0 if random.random() < .85 else 1)
pared_pozo((PozoX0, -PozoY, 0), (PozoX1, -PozoY, 0), (0, 1))
pared_pozo((PozoX0, PozoY, 0), (PozoX1, PozoY, 0), (0, -1))
pared_pozo((PozoX0, -PozoY, 0), (PozoX0, PozoY, 0), (1, 0))
pared_pozo((PozoX1, -PozoY, 0), (PozoX1, PozoY, 0), (-1, 0))

# Estalactitas, estalagmitas y rocas grandes al pie de las paredes.
for k in range(110):
    x = random.uniform(XFondo + 200, XFin - 200); w = ancho(x)
    y = random.uniform(-w + 250, w - 250)
    if PozoX0 - 200 < x < PozoX1 + 200 and abs(y) < PozoY + 200: continue
    largo = random.uniform(150, 750 if x > XGruta else 480)
    pico((x, y, ZTecho - 40), largo, largo * random.uniform(.16, .28), 2 if x > XGruta else 0)
for k in range(40):
    gruta = k % 2 == 0
    x = random.uniform(XGruta + 250, XFin - 250) if gruta else random.uniform(XFondo + 250, XBajada)
    w = ancho(x) - 350
    y = random.choice((-1, 1)) * random.uniform(w * .6, w)
    largo = random.uniform(120, 420)
    pico((x, y, piso(x) - 20), largo, largo * .3, 2 if gruta else 1, abajo=False)
for s in (-1., 1.):
    for k in range(26):
        x = random.uniform(XFondo + 150, XFin - 150); w = ancho(x)
        if PozoX0 < x < PozoX1 and False: pass
        r = random.uniform(130, 330)
        roca((x, s * (w - 260 - random.uniform(0, 140)), piso(x) + r * .35), r, 2 if x > XGruta else (0 if random.random() < .6 else 1), random.uniform(.55, .9))
for p in [(400, -1300, 0), (2000, 1500, 0), (-300, -1800, 0), (4300, 1900, ZGruta), (6100, -1700, ZGruta), (5000, 300, ZGruta)]:
    r = random.uniform(150, 230)
    roca((p[0], p[1], p[2] + r * .4), r, 2 if p[2] < 0 else 0, .75)
save('Cueva')

# ================================================================ SM_M_Industria: plataforma, maquinas y campamento
# Plataforma de aterrizaje: losa de acero con anillo de franjas de peligro y marcas.
with con(T(Plataforma)):
    lathe((0, 0, 0), [(1500, 0), (1500, 14), (1440, 18)], 5, 32)
    disc((0, 0, 17), 1440, 2, 5, 32)
    for i in range(32):
        a0 = 2 * pi * i / 32; a1 = 2 * pi * (i + 1) / 32
        face([(1330 * cos(a0), 1330 * sin(a0), 19), (1430 * cos(a0), 1430 * sin(a0), 19), (1430 * cos(a1), 1430 * sin(a1), 19), (1330 * cos(a1), 1330 * sin(a1), 19)], 9)
    for g in (45, 135):
        with con(T(yaw=g)):
            box((0, 0, 19), (900, 50, 2), 9)
    for i in range(16):
        a = 2 * pi * i / 16
        box((1380 * cos(a), 1380 * sin(a), 22), (36, 36, 10), 14)
    # Cuatro torres de luz.
    for sx, sy in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
        b = V((sx * 1322, sy * 1437, 0))
        box((b.x, b.y, 18), (150, 150, 36), 5)
        for dx, dy in ((-35, -35), (35, -35), (35, 35), (-35, 35)):
            rod((b.x + dx, b.y + dy, 30), (b.x + dx * .4, b.y + dy * .4, 700), 6, 5, 6)
        for z in range(100, 700, 120):
            rod((b.x - 30, b.y - 30, z), (b.x + 30, b.y + 30, z + 110), 3, 5, 4)
            rod((b.x + 30, b.y - 30, z), (b.x - 30, b.y + 30, z + 110), 3, 5, 4)
        haz = (-b).normalized()
        yaw = math.degrees(math.atan2(haz.y, haz.x))
        with con(T((b.x, b.y, 730), yaw=yaw, pitch=-25)):
            box((0, 0, 0), (110, 150, 70), 3)
            box((57, 0, 0), (6, 130, 52), 14)
            box((-60, 0, 0), (20, 60, 40), 5)

# Excavadora gigante, con la broca contra la pared izquierda.
with con(T((1000, -1500, 0))):
    for sx in (-1, 1):
        # Orugas: eslabones alrededor de ruedas.
        box((sx * 330, 0, 95), (170, 640, 130), 5)
        for k in range(-2, 3):
            with con(T((sx * 330, k * 140, 92), roll=90)):
                disc((0, 0, 0), 72, 180, 5, 10)
        for k in range(26):
            a = 2 * pi * k / 26
            box((sx * 330, 330 * cos(a), 95 + 95 * sin(a)), (186, 34, 14), 5)
    box((0, 0, 330), (760, 620, 280), 3)
    box((0, 0, 478), (740, 600, 20), 9)
    box((-250, 0, 530), (180, 420, 120), 4)
    for k in range(5):
        box((-250, -170 + k * 85, 600), (150, 12, 30), 5)
    # Cabina con ventanas.
    box((60, 180, 560), (420, 260, 190), 3)
    box((60, 312, 575), (360, 6, 110), 10)
    for dx in (-120, 0, 120):
        box((60 + dx, 316, 575), (14, 8, 120), 5)
    box((60, 180, 662), (440, 280, 16), 5)
    box((200, 312, 380), (300, 6, 110), 9)
    # Brazo y broca con espiral.
    with con(Matrix.Translation((0, -300, 380)) @ Matrix.Rotation(math.radians(90), 4, "X")):
        lathe((0, 0, 0), [(140, -20), (140, 340), (130, 360)], 3, 14)
    with con(Matrix.Translation((0, -660, 380)) @ Matrix.Rotation(math.radians(90), 4, 'X')):
        disc((0, 0, 0), 150, 40, 4, 16)
        lathe((0, 0, 20), [(130, 0), (100, 150), (60, 300), (6, 430)], 5, 12)
        for k in range(24):
            a = k * .9; zz = 40 + k * 15; rr = 130 - zz * .29
            box((rr * cos(a), rr * sin(a), zz), (40, 16, 14), 4, a)
    for z in (430, 520):
        rod((300, -150, z), (300, 150, z), 6, 5)

# Rieles con durmientes; siguen torcidos por la bajada.
def tramo(p, q, ys=650.):
    p = V(p); q = V(q); d = q - p; L = d.length; f = d.normalized()
    lado = V((-f.y, f.x, 0)).normalized()
    for s in (-70, 70):
        a = p + lado * s; b = q + lado * s
        box(((a + b) * .5).to_tuple(), (L, 10, 14), 5, math.atan2(f.y, f.x)) if abs(f.z) < .01 else rod(a + V((0, 0, 8)), b + V((0, 0, 8)), 7, 5, 6)
    nn = int(L / 90)
    for k in range(nn):
        c = p + d * (k + .5) / nn
        box((c.x, c.y, c.z + 3), (26, 200, 8), 6, math.atan2(f.y, f.x) + random.uniform(-.06, .06))
tramo((-100, 650, 8), (XBajada + 40, 650, 8))
tramo((XBajada + 40, 650, 0), (XGruta - 200, 850, ZGruta + 100))

def vagoneta(p, yaw=0., roll=0.):
    with con(T(p, yaw=yaw, roll=roll)):
        lathe((0, 0, 120), [(0, 0)], 4, 4) if False else None
        box((0, 0, 120), (260, 170, 20), 4)
        for s in (-1, 1):
            box((s * 125, 0, 180), (14, 170, 120), 4)
            box((0, s * 80, 180), (260, 14, 120), 4)
            box((0, s * 86, 236), (270, 8, 10), 5)
        for sx in (-1, 1):
            for sy in (-1, 1):
                with con(T((sx * 85, sy * 72, 55), roll=90)):
                    disc((0, 0, 0), 40, 14, 5, 10)
        box((-140, 0, 110), (20, 40, 20), 5)
        for k in range(5):
            roca((random.uniform(-80, 80), random.uniform(-40, 40), 215), random.uniform(35, 55), 1 if k % 2 else 0, .7, 6, 4)
vagoneta((300, 650, 10))
vagoneta((1500, 950, 40), 25, 80)

# Ascensor roto: torre hasta el techo y la jaula caida.
with con(T((1700, 1700, 0))):
    for sx in (-1, 1):
        for sy in (-1, 1):
            box((sx * 200, sy * 200, ZTecho * .5), (30, 30, ZTecho), 5)
    for z in range(0, int(ZTecho) - 200, 300):
        for s in (-1, 1):
            rod((-200, s * 200, z), (200, s * 200, z + 300), 6, 4, 4)
            rod((s * 200, -200, z + 300), (s * 200, 200, z), 6, 4, 4)
        box((0, 0, z + 2), (430, 430, 10), 4) if z else None
    box((0, 0, 30), (470, 470, 60), 9)
    rod((0, 0, ZTecho - 20), (30, 10, 700), 3, 5, 5)
    with con(T((-450, -200, 150), yaw=30, pitch=18, roll=-12)):
        for sx in (-1, 1):
            for sy in (-1, 1):
                box((sx * 140, sy * 140, 0), (16, 16, 300), 4)
            box((0, sx * 140, -150), (300, 16, 16), 4)
            box((0, sx * 140, 150), (300, 16, 16), 4)
            for k in range(-2, 3):
                box((k * 55, sx * 140, 0), (6, 6, 300), 4)
                box((sx * 140, k * 55, 0), (6, 6, 300), 4)
        box((0, 0, -150), (290, 290, 14), 5)
        box((0, 0, 152), (300, 300, 8), 4)

# Andamio con pasarela y rampa.
with con(T((-200, -1650, 0))):
    box((0, 0, 400), (1000, 300, 20), 5)
    for k in range(-24, 25):
        box((k * 20, 0, 411), (6, 290, 3), 5)
    for x in (-480, 0, 480):
        for s in (-1, 1):
            box((x, s * 140, 200), (16, 16, 400), 3)
            box((x, s * 140, 470), (10, 10, 120), 3)
        rod((x, -140, 20), (x, 140, 380), 4, 5, 4)
    for s in (-1, 1):
        rod((-500, s * 140, 520), (500, s * 140, 520), 4, 3, 6)
        rod((-500, s * 140, 470), (500, s * 140, 470), 3, 3, 6)
    p = V((500, 0, 400)); q = V((1300, 0, 0)); d = q - p
    with con(T(((p + q) * .5 + V((0, 0, -10))).to_tuple(), pitch=math.degrees(math.atan2(d.z, d.x)))):
        box((0, 0, 0), (d.length + 20, 260, 20), 5)
        for k in range(-8, 9):
            box((k * 50, 0, 12), (8, 250, 4), 9)
    box((-300, 30, 460), (110, 110, 100), 6); box((-170, -40, 450), (90, 90, 80), 6)

# Tubos por las paredes, con soportes.
for s in (-1., 1.):
    for z in (900., 1020.):
        rod((XFondo + 150, s * 1980, z), (XBajada + 500, s * 1980, z), 25, 4, 10)
    for x in range(int(XFondo) + 400, int(XBajada) + 400, 700):
        box((x, s * 2090, 960), (24, 240, 30), 5)
        box((x, s * 1980, 960), (60, 60, 200), 5)
rod((600, 1980, 900), (800, 1700, 150), 25, 4, 10)

# Lamparas de emergencia (rejilla roja) y lamparas de trabajo colgadas.
for i in range(8):
    x = XFondo + 500 + (XBajada + 600 - XFondo - 500) * i / 7
    s = 1 if i % 2 else -1
    box((x, s * 2060, 1250), (20, 220, 20), 5)
    with con(T((x, s * 1960, 1250))):
        lathe((0, 0, -30), [(18, 0), (22, 10), (22, 45), (16, 60)], 15, 8)
        for k in range(4):
            rod((22 * cos(k * pi / 2), 22 * sin(k * pi / 2), -30), (22 * cos(k * pi / 2), 22 * sin(k * pi / 2), 30), 2.5, 5, 4)
        disc((0, 0, -32), 26, 8, 5, 8)
for p in [(700, -500, 1300), (1600, 400, 1300), (300, 1200, 1300), (2100, -1200, 1300)]:
    with con(T(p)):
        lathe((0, 0, 0), [(10, 40), (45, 10), (60, -10), (55, -14)], 5, 10)
        disc((0, 0, -12), 50, 4, 14, 10)
        rod((0, 0, 40), (0, 0, ZTecho - p[2]), 2, 5, 4)

# Campamento de la expedicion anterior.
with con(T((-300, 1550, 0))):
    for s in (-1, 1):
        with con(T((0, s * 95, 115), roll=s * 42)):
            box((0, 0, 0), (320, 8, 260), 7)
    rod((-165, 0, 0), (-165, 0, 205), 3, 5, 5); rod((165, 0, 0), (165, 0, 205), 3, 5, 5); rod((-170, 0, 205), (170, 0, 205), 3, 5, 5)
    with con(T((500, -100, 10), yaw=20, roll=3)):
        box((0, 0, 0), (300, 260, 6), 8)
    rod((500, -100, 0), (470, -40, 120), 4, 5, 5)
    for (x, y, z, t, g) in [(-300, -260, 50, 100, 0), (-290, -250, 145, 90, 20), (-160, -360, 40, 80, -15), (-420, -120, 45, 90, 35), (60, -420, 35, 70, 10)]:
        with con(T((x, y, z), yaw=g)):
            box((0, 0, 0), (t * 1.15, t, t), 6)
            for s in (-1, 1):
                box((0, s * (t * .5 + 1), 0), (t * 1.17, 3, t * .15), 5)
    with con(T((260, -330, 0))):
        box((0, 0, 60), (160, 100, 120), 3); box((0, 51, 90), (80, 2, 40), 12); box((0, 0, 125), (120, 60, 10), 5)
        for s in (-1, 1): disc((s * 85, 0, 60), 30, 10, 5, 10)
    rod((-120, 200, 0), (-120, 200, 400), 4, 5, 6)
    box((-60, 200, 350), (110, 4, 80), 7)
    for k in range(3):
        with con(T((150 + k * 70, 250, 45), roll=90)):
            lathe((0, 0, 0), [(40, -50), (44, -45), (44, 45), (40, 50)], 4 if k else 3, 12)

# Barriles sueltos.
for (x, y) in [(1900, -300), (1950, -200), (-800, 1800), (800, 1900), (2300, -1900), (-2500, -1800)]:
    lathe((x, y, 0), [(40, 0), (44, 10), (44, 50), (46, 55), (44, 60), (44, 100), (40, 110)], 4 if random.random() < .5 else 3, 12)
save('Industria')

# ================================================================ SM_M_Gruta: hongos, cristales, costillas, nido y la repisa
def hongo(b, alto, cel):
    x, y, z = b
    tallo = alto * .16
    lathe((x, y, z), [(tallo * 1.4, 0), (tallo, alto * .2), (tallo * .9, alto * .7), (tallo * 1.2, alto * .95)], 13, 10, .1)
    a = alto * random.uniform(.8, 1.1)
    lathe((x, y, z + alto * .9), [(tallo * 1.2, 0), (a * .5, alto * .05), (a * .55, alto * .12), (a * .45, alto * .22), (a * .25, alto * .3), (a * .02, alto * .33)], cel, 14, .05)
    for k in range(6):
        ang = random.uniform(0, 2 * pi); rr = a * random.uniform(.15, .4)
        disc((x + rr * cos(ang), y + rr * sin(ang), z + alto * (.9 + .3 - rr / a * .2)), a * .05, 4, 14 if cel == 12 else 13, 6)

def cristales(b, tam, cel):
    for k in range(random.randint(3, 6)):
        L = tam * random.uniform(.5, 1.2)
        with con(T(b, yaw=random.uniform(0, 360), pitch=random.uniform(-35, 35), roll=random.uniform(-35, 35))):
            lathe((0, 0, -L * .1), [(L * .12, 0), (L * .12, L * .72), (L * .01, L)], cel, 6)

grandes = [(4200, -2200), (5200, 2200), (6800, -2100), (7000, 1900), (5900, -600)]
for i, (x, y) in enumerate(grandes):
    hongo((x, y, ZGruta), random.uniform(550, 900), 12 if i % 2 == 0 else 11)
    for k in range(5):
        hongo((x + random.uniform(-500, 500), y + random.uniform(-500, 500), ZGruta), random.uniform(70, 190), 12 if random.random() < .6 else 11)
for k in range(16):
    x = random.uniform(XGruta + 200, XFin - 300); y = random.choice((-1, 1)) * random.uniform(1200, YGruta - 250)
    cristales((x, y, ZGruta), random.uniform(160, 380), 10 if random.random() < .6 else 11)
for k in range(6):
    t = random.random()
    cristales((XBajada + (XGruta - XBajada) * t, random.choice((-1, 1)) * random.uniform(1500, 1950), ZGruta * t), random.uniform(120, 220), 10)
# Costillas de algo enorme que vivia aqui.
for i in range(5):
    x = 4600 + i * 450; R = 1500 - i * 80; seg = 10
    pts = [(x + 20 * sin(k), R * cos(pi * k / seg), ZGruta + R * .9 * sin(pi * k / seg)) for k in range(seg + 1)]
    for k in range(seg):
        rod(pts[k], pts[k + 1], 48 - abs(k - seg / 2) * 3, 13, 8)
    for e in (pts[0], pts[-1]):
        roca((e[0], e[1], ZGruta + 40), 90, 13, .6, 6, 4)
# Nido con huevos.
lathe((6900, -900, ZGruta), [(380, 0), (330, 50), (260, 70), (200, 40)], 13, 16, .15)
for k in range(9):
    a = 2 * pi * k / 9; t = random.uniform(70, 120)
    lathe((6900 + 180 * cos(a), -900 + 180 * sin(a), ZGruta + 30), [(t * .3, 0), (t * .4, t * .2), (t * .42, t * .55), (t * .3, t * .85), (t * .05, t)], 11, 10)
# Repisa del fondo: roca que sube, a la que se llega por las plataformas que se caen.
with con(T((7000, 0, ZGruta))):
    pts = []
    for k in range(18):
        a = 2 * pi * k / 18
        r = V((410 * cos(a), 660 * sin(a), 0))
        pts.append(r * (1 + random.uniform(-.06, .06)))
    loft([[(p.x * f, p.y * f, z) for p in pts] for f, z in [(1.25, 0), (1.12, 260), (1.03, 500), (1., 520)]], 2)
save('Gruta')

# ================================================================ SM_M_Brillo: lianas, musgo y el charco (sin colision)
for k in range(55):
    x = random.uniform(XGruta - 400, XFin - 150); y = random.uniform(-YGruta + 200, YGruta - 200)
    L = random.uniform(500, 1500); p = V((x, y, ZTecho - 60))
    q = p + V((random.uniform(-80, 80), random.uniform(-80, 80), -L))
    rod(p, q, random.uniform(4, 9), 12, 5)
    disc((q.x, q.y, q.z), 14, 14, 12, 6)
for k in range(30):
    x = random.uniform(XGruta + 100, XFin - 200); y = random.uniform(-YGruta + 300, YGruta - 300)
    for j in range(random.randint(4, 9)):
        r = random.uniform(8, 22)
        lathe((x + random.uniform(-90, 90), y + random.uniform(-90, 90), ZGruta), [(r * .4, 0), (r * .3, r * 1.2), (r, r * 1.4), (r * .05, r * 1.9)], 12, 6)
disc((6100, 1300, ZGruta + 3), 550, 4, 10, 24)
save('Brillo', colision=False)

# Plataforma inestable (losa de roca agrietada con vetas de magma), 240 x 240 x 30, centrada.
box((0, 0, 0), (240, 240, 30), 4)
for k in range(6):
    a = random.uniform(0, pi)
    box((0, 0, 16), (220, 6, 2), 15, a)
for k in range(4):
    roca((random.uniform(-90, 90), random.uniform(-90, 90), -25), 40, 0, .6, 6, 4)
save('Losa')

exec(compile((D / 'Colonia.py').read_text(encoding='utf8'), 'Colonia.py', 'exec'))
exec(compile((D / 'Pozo.py').read_text(encoding='utf8'), 'Pozo.py', 'exec'))

(D / 'Mallas.json').write_text(json.dumps(assets, indent=1))
bpy.ops.wm.save_as_mainfile(filepath=str(D / 'Minas.blend'))
print('MINAS_OK', len(assets), flush=True)
