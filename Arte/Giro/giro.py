"""Giro en Blender: una tormenta unida por bobinas de cobre y armadura de templo, sobre el esqueleto de Filo, Archer y Vado.

    python Arte/Giro/giro.py        (con el paquete bpy; o blender -b --factory-startup --python-exit-code 1 -P)

Cifras en metros: X a su izquierda, -Y hacia delante, Z arriba. Las herramientas de modelado salen de Arte/Vado/vado.py y,
a traves de el, la oclusion, la tinta y la exportacion de Arte/Ronin/ronin.py. Comparar siempre con Giro_lamina.jpg.

Escribe SKM_Giro.fbx, Daga/SM_Dagger.fbx, SM_GiroTambor.fbx, las tres texturas y Giro.blend.
"""
import random, sys
from pathlib import Path
AQUI = Path(__file__).resolve().parent
RONIN = AQUI.parent / 'Ronin'
sys.path.insert(0, str(AQUI))
sys.dont_write_bytecode = True
SRC = (RONIN / 'ronin.py').read_text(encoding='utf-8')
VSRC = (AQUI.parent / 'Vado' / 'vado.py').read_text(encoding='utf-8')


def trozo(s, a, b, *cambios):
    """Parte de un archivo entre dos marcas, con los cambios de Giro."""
    i = s.index(a) if a else 0
    s = s[i:s.index(b, i)]
    for x, y in cambios:
        assert x in s, x
        s = s.replace(x, y)
    return compile(s, a or 'inicio', 'exec')


__file__ = str(RONIN / 'ronin.py')
exec(trozo(SRC, '', 'def rejilla(', ("D.parent / 'Filo/Equipo/SKM_Filo_Cuerpo.fbx'", "D.parent / 'Archer/Tormenta/SKM_EclipseViento.fbx'")))
D = AQUI
exec(trozo(SRC, 'def hornear(', "ob = armar('SKM_Filo_Cuerpo'",
           ("('Filo', 'Linea')", "('Giro', 'Linea', 'Niebla', 'Rayo')"),
           ("[0] * len(caras) + [1]", "list(M.niebla) + [1]"),
           ("modifiers.new('Filo'", "modifiers.new('Giro'")))
exec(trozo(VSRC, 'from mathutils import Matrix, noise', '# ------------------------------------------------------------------------------------------------ torso'))
exec(trozo(VSRC, 'def bola(', 'for s, lado in'))

# ------------------------------------------------------------------------------------------------ formas propias
AX, AZ = .93, 1.04                                                              # de la lamina al esqueleto
SEC = [(.84, .135, .110), (.90, .165, .130), (.97, .150, .118), (1.03, .105, .085), (1.12, .10, .08), (1.15, .120, .095), (1.24, .185, .130), (1.34, .235, .150), (1.42, .215, .140), (1.48, .13, .10), (1.51, .09, .08)]


def torso(a, z, sale=0.):
    """a en grados (270 = frente), z en las cifras de la lamina."""
    for i in range(len(SEC) - 1):
        if z <= SEC[i + 1][0] or i == len(SEC) - 2:
            f = paso(SEC[i][0], SEC[i + 1][0], z)
            rx, ry = (SEC[i][k] * (1 - f) + SEC[i + 1][k] * f + sale for k in (1, 2))
            break
    a = math.radians(a)
    c, s, e = cos(a), sin(a), .82
    return V((rx * math.copysign(abs(c) ** e, c) * AX, ry * math.copysign(abs(s) ** e, s) * AX - .012, z * AZ))


exec(trozo(VSRC, 'def chapa(', 'parte_(spine)', ('torso(math.radians(a0 + (a1 - a0) * u)', 'torso((a0 + (a1 - a0) * u)')))


def tronco(z0, z1, k, m, n=36):
    vs = [torso(360 * j / n, z0 + (z1 - z0) * i / k) for i in range(k + 1) for j in range(n)]
    obj(vs, [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(k) for j in range(n)] + [tuple(range(n))[::-1], tuple(range(k * n, k * n + n))], m)


def zigzag(ps, r, m, ref=(0, 1, 0), linea=.7):
    """Cuerno de cantos vivos, como un rayo."""
    ps, q = [V(p) for p in ps], []
    for i, p in enumerate(ps):
        if 0 < i < len(ps) - 1:
            q += [p - (p - ps[i - 1]).normalized() * r * .5, p + (ps[i + 1] - p).normalized() * r * .5]
        else:
            q.append(p)
    tubo_(q, [r * (1 - .93 * (i / (len(q) - 1)) ** 1.6) for i in range(len(q))], m, 10, .55, ref, 1, linea=linea)


def rayito(F, h, m):
    p = [(.10, 1), (-.62, -.10), (-.08, -.10), (-.22, -1), (.62, .20), (.08, .20), (.42, 1)]
    vs = [F @ V((x * h, y * h, z)) for z in (0, .0015) for x, y in p]
    # tres piezas convexas por cara y el canto
    c = [(0, 1, 2, 5), (2, 3, 4, 5), (0, 5, 6)]
    obj(vs, [f[::-1] for f in c] + [tuple(i + 7 for i in f) for f in c] + [(i, (i + 1) % 7, (i + 1) % 7 + 7, i + 7) for i in range(7)], m, 0)


def rayo(eje, w, semilla, jag, n=None, ramas=1, peso='root', morfo=None):
    """Relampago quebrado. Va en la ranura Rayo: rojo de vertice 1 en el nucleo y 0 en el halo."""
    parte_(peso, morfo, 'Rayo')
    rnd = random.Random(semilla)
    ps = curva_(eje, 8) if len(eje) > 2 else [V(p) for p in eje]
    lar = [0]
    for a, b in zip(ps, ps[1:]):
        lar.append(lar[-1] + (b - a).length)
    n = n or max(4, int(lar[-1] / .10))
    q = []
    for i in range(n + 1):
        d = lar[-1] * max(0, min(1, i / n + (rnd.uniform(-.3, .3) / n if 0 < i < n else 0)))
        k = next(j for j in range(len(ps) - 1) if d <= lar[j + 1] + 1e-6)
        p = ps[k].lerp(ps[k + 1], (d - lar[k]) / max(1e-6, lar[k + 1] - lar[k]))
        q.append(p + V([rnd.uniform(-1, 1) for _ in range(3)]) * jag * min(1, 4 * min(i, n - i) / n))
    r = [w * .4] + [w] * (n - 1) + [w * .15]
    tubo_(q, r, 'rayo', 5, dens=1, linea=0, opaco=1.)
    tubo_(q, [x * 2.7 for x in r], 'rayo', 6, dens=1, linea=0, opaco=0.)
    for k in range(ramas):
        i = rnd.randrange(1, n)
        d = (q[i + 1] - q[i - 1]).normalized() * lar[-1] * rnd.uniform(.10, .20)
        o = V([rnd.uniform(-1, 1) for _ in range(3)]) * jag * 2
        rayo([q[i], q[i] + d * .5 + o * .7, q[i] + d + o * 1.3], w * .55, semilla * 7 + k + 1, jag * .5, 4, 0, peso, morfo)


def chispa(a, b, r, semilla, w, vueltas_, peso):
    """Descarga que se enrosca en un miembro."""
    rnd = random.Random(semilla)
    a, b = V(a), V(b)
    u = (b - a).normalized()
    x = u.orthogonal().normalized()
    y, f, t0, t1 = u.cross(x), rnd.uniform(0, 6.28), rnd.uniform(0, .2), rnd.uniform(.8, 1)
    q = [a.lerp(b, t0 + (t1 - t0) * i / 9) + (x * cos(f + vueltas_ * 6.28 * i / 9) + y * sin(f + vueltas_ * 6.28 * i / 9)) * r * rnd.uniform(1., 1.4) for i in range(10)]
    parte_(peso, None, 'Rayo')
    for k, al in ((1, 1.), (2.7, 0.)):
        tubo_(q, [w * .3 * k] + [w * k] * 8 + [w * .2 * k], 'rayo', 5, dens=1, linea=0, opaco=al)


def tambor(F, n):
    """El parche mira a +Z de F. n: 1 a 6, el orden en que se enciende."""
    torno_([(.080, -.062), (.100, -.052), (.112, -.02), (.112, .02), (.100, .052), (.080, .062)], F, 'amarillo', 26)
    for z in (-1, 1):
        aro_(F @ T(0, 0, z * .052), .099, .011, 'cobre', 26, 6, linea=.6)
        torno_([(.094, z * .058), (.080, z * .0665), (.080, z * .070), (.094, z * .068)], F, 'cuerda', 26, True, linea=0)
        torno_([(.001, z * .062), (.0805, z * .062), (.0805, z * .0665), (.001, z * .0672)], F, 'par%d' % n, 26, linea=0)
        rayito(F @ T(0, 0, z * .0672) @ (giro(pi, 'Y') if z < 0 else T()), .060, 'mar%d' % n)
    for i in range(8):
        torno_([(.001, .010), (.009, .007), (.011, 0)], F @ giro(i * pi / 4) @ T(.112) @ giro(pi / 2, 'Y'), 'grafito', 6, linea=.3)


from mathutils.bvhtree import BVHTree

# Aspecto del 29 de diciembre de 2026, segun la imagen de Fred (Giro_lamina.jpg): cuerpo organico, armadura de oro con picos y garras.
pintura.PALETA.update(marfil=('a08c78', 'e6dac2', 'f6eedd', 'fffdf6'), piel=('1d1838', '38306a', '4a4185', '8078c4'), amarillo=('cc7d12', 'f6ae1c', 'ffc227', 'ffeb9a'))
pintura.LUCES.update(luz='8df0ff', oscuro='07101c')
pintura.DESGASTE.update(amarillo=(.615, '6d5560'))
pintura.DESGASTE.pop('grafito', None)

_tubo, _obj, ESC = tubo_, obj, [None]


class Rayo(float):
    """1 en el nucleo, 0 en el halo; ademas recuerda la semilla de su rayo."""
    semilla = 0.


def tubo_(ps, rs, m, *a, **k):
    if m == 'rayo':                                                            # anillos de sobra: en el juego el rayo ondula sin parar
        ps = [V(p) for p in ps]
        if k.get('opaco') == 0.:                                               # halo fino: el resplandor lo pone el bloom
            rs = [r * .56 for r in rs]
        c = max(2, min(5, round(sum((q - p).length for p, q in zip(ps, ps[1:])) / (len(ps) - 1) / .008)))
        ps, rs = ([a_ + (b_ - a_) * (i / c) for a_, b_ in zip(l, l[1:]) for i in range(c)] + [l[-1]] for l in (ps, rs))
        a = (5,) + tuple(a[1:])
        k['opaco'] = Rayo(k.get('opaco', 1.))
        k['opaco'].semilla = (ps[0].x * 7.31 + ps[0].y * 3.77 + ps[-1].z * 5.13) % 1
    return _tubo(ps, rs, m, *a, **k)


def obj(vs, fs, m, *a, **k):
    return _obj([ESC[0](V(v)) for v in vs] if ESC[0] else vs, fs, m, *a, **k)


# ------------------------------------------------------------------------------------------------ formas
SEC = [(.84, .070, .070), (.89, .112, .092), (.95, .128, .096), (1.01, .108, .082), (1.08, .080, .068), (1.14, .078, .068), (1.22, .112, .090),
       (1.31, .152, .112), (1.39, .172, .118), (1.45, .150, .098), (1.50, .080, .066), (1.54, .052, .052)]
AX = AZ = 1.


def fusion(tubos, m='piel', voxel=.0065, suave=6, bolas=(), caras=5000):
    """Une tubos y bolas en una sola carne lisa, con surcos entre los musculos."""
    bm = bmesh.new()
    for eje, radios, *resto in tubos:
        plano, ref = (resto + [1., (0, 1, 0)][len(resto):]) if len(resto) < 2 else resto[:2]
        ps, u, anillos = curva_(eje, 7), V(ref), []
        L = len(ps)
        for i, p in enumerate(ps):
            t = (ps[min(i + 1, L - 1)] - ps[max(i - 1, 0)]).normalized()
            u = (u - t * u.dot(t)).normalized()
            w, r = t.cross(u), max(.0015, entre(radios, i / (L - 1)))
            anillos.append([bm.verts.new(p + u * cos(2 * pi * j / 14) * r * plano + w * sin(2 * pi * j / 14) * r) for j in range(14)])
        for x, y in zip(anillos, anillos[1:]):
            for j in range(14):
                bm.faces.new((x[j], x[(j + 1) % 14], y[(j + 1) % 14], y[j]))
        bm.faces.new(anillos[0][::-1])
        bm.faces.new(anillos[-1])
    for c, r in bolas:
        r = V(r) if hasattr(r, '__len__') else V((r, r, r))
        bmesh.ops.create_uvsphere(bm, u_segments=20, v_segments=12, radius=1, matrix=Mt.Translation(V(c)) @ Mt.Diagonal((*r, 1)))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new('f')
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new('f', me)
    sc.collection.objects.link(o)
    q = o.modifiers.new('r', 'REMESH')
    q.mode, q.voxel_size = 'VOXEL', voxel
    q = o.modifiers.new('s', 'SMOOTH')
    q.factor, q.iterations = .5, suave
    q = o.modifiers.new('d', 'DECIMATE')                                       # sin esto el cuerpo pasa de 200 000 triangulos
    q.ratio = 1.
    bpy.context.view_layer.update()
    n_ = len(o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.polygons) * 2
    q.ratio = min(1, caras / n_)
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o)
    bm = bmesh.new()                                                           # la reduccion deja alguna cara repetida o plegada
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.dissolve_degenerate(bm, dist=1e-5, edges=bm.edges)
    vistas_, sobra = set(), []
    for f in bm.faces:
        k = frozenset(v.index for v in f.verts)
        sobra += [f] if k in vistas_ or len(k) < 3 else []
        vistas_.add(k)
    bmesh.ops.delete(bm, geom=sobra, context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(me)
    bm.free()
    me.validate()
    vs, fs = [v.co.copy() for v in me.vertices], [tuple(p.vertices) for p in me.polygons]
    obj(vs, fs, m, linea=.8)
    return BVHTree.FromPolygons(vs, fs)


def vena(piel, ps, r, sale=.0015, m='luz', dens=6):
    """Tira que corre pegada a la carne, afilada en las puntas."""
    q = []
    for p in curva_(ps, dens):
        a, n, _, _ = piel.find_nearest(p)
        q.append(a + n * sale)
    L = len(q)
    tubo_(q, [r * max(.08, sin(pi * (i / (L - 1)) ** .8)) for i in range(L)], m, 5, dens=1, linea=0 if m == 'luz' else .5)


def fibra(piel, ps, r=.0085, sale=-.0022):
    """Tendon en relieve: un cordon medio hundido en la carne, con su tinta."""
    vena(piel, ps, r, sale, 'piel', 4)


def hoja(eje, anchos, fuera, m='amarillo', comba=.45, grueso=.013, cresta=.10, dens=6, n=6, linea=1., gira=0.):
    """Placa curva y afilada: sigue el eje, se cierra en punta donde el ancho llega a cero y se comba hacia la carne."""
    C = curva_(eje, dens)
    F = [V(f) for f in fuera] if hasattr(fuera[0], '__len__') else [V(fuera)] * 2
    L, vs = len(C), []
    for capa in (1, 0):
        for i, p in enumerate(C):
            t = i / (L - 1)
            d = (C[min(i + 1, L - 1)] - C[max(i - 1, 0)]).normalized()
            nn = entre(F, t)
            nn = (nn - d * nn.dot(d)).normalized()
            b = d.cross(nn)
            w = max(.0012, entre(anchos, t))
            for j in range(n + 1):
                u = 2 * j / n - 1
                g = grueso * (1 - abs(u) ** 3) * min(1, w / .02)
                vs.append(p + b * w * u + nn * (-w * comba * u * u + cresta * w * (1 - abs(u)) + (g / 2 if capa else -g / 2)))
    N = L * (n + 1)
    q = lambda c, i, j: c * N + i * (n + 1) + j
    fs = []
    for i in range(L - 1):
        for j in range(n):
            fs += [(q(0, i, j), q(0, i, j + 1), q(0, i + 1, j + 1), q(0, i + 1, j)), (q(1, i, j), q(1, i + 1, j), q(1, i + 1, j + 1), q(1, i, j + 1))]
        fs += [(q(0, i, j), q(0, i + 1, j), q(1, i + 1, j), q(1, i, j)) for j in (0, n)]
    for j in range(n):
        fs += [(q(0, i, j), q(1, i, j), q(1, i, j + 1), q(0, i, j + 1)) for i in (0, L - 1)]
    return obj(vs, fs, m, linea=linea)


def perfil(tabla):
    """Borde de una coraza: nudos (u, t, hundido). Entre nudo y nudo el borde se hunde en arco y los nudos quedan en pico."""
    def f(u):
        for (a, x, h), (b, y, _) in zip(tabla, tabla[1:]):
            if u <= b or b == tabla[-1][0]:
                k = max(0, min(1, (u - a) / (b - a)))
                return x + (y - x) * k + h * sin(pi * k)
    return f


def coraza(a, b, radio, ref, a0, a1, bajo, alto, m='amarillo', sale=.008, grueso=.012, abre=.0, na=26, nt=8, linea=1.):
    """Placa que abraza un miembro del punto a (t=0) al b (t=1), entre dos angulos medidos desde ref y dos bordes con picos."""
    a, b = V(a), V(b)
    d = (b - a).normalized()
    x = (V(ref) - d * V(ref).dot(d)).normalized()
    y = d.cross(x)
    bajo, alto = perfil(bajo), perfil(alto)
    vs = []
    for capa in (1, 0):
        for i in range(nt + 1):
            for j in range(na + 1):
                u, k = j / na, i / nt
                t = bajo(u) + (alto(u) - bajo(u)) * k
                g = math.radians(a0 + (a1 - a0) * u)
                borde = min(1, 4 * min(k, 1 - k) + .25) * min(1, 6 * min(u, 1 - u) + .25)
                r = radio(t) + sale + capa * grueso * borde + abre * abs(2 * k - 1) ** 3 + .006 * (1 - abs(2 * u - 1)) * capa
                vs.append(a.lerp(b, t) + (x * cos(g) + y * sin(g)) * r)
    N = (na + 1) * (nt + 1)
    q = lambda c, i, j: c * N + i * (na + 1) + j
    fs = []
    for i in range(nt):
        for j in range(na):
            fs += [(q(0, i, j), q(0, i, j + 1), q(0, i + 1, j + 1), q(0, i + 1, j)), (q(1, i, j), q(1, i + 1, j), q(1, i + 1, j + 1), q(1, i, j + 1))]
        fs += [(q(0, i, j), q(0, i + 1, j), q(1, i + 1, j), q(1, i, j)) for j in (0, na)]
    for j in range(na):
        fs += [(q(0, i, j), q(1, i, j), q(1, i, j + 1), q(0, i, j + 1)) for i in (0, nt)]
    return obj(vs, fs, m, linea=linea)


def curva_r(*ps):
    return lambda t: entre(list(ps), max(0, min(1, t)))


# ------------------------------------------------------------------------------------------------ torso
def lomo(p):
    return mezcla('pelvis', spine(p), paso(90, 102, p.z)) if p.z < 102 else spine(p)


pecho = lambda p: mezcla('spine_04', 'spine_05', paso(124, 146, p.z))
cuello = lambda p: mezcla(pecho(p), mezcla('neck_01', 'head', paso(156, 166, p.z)), paso(148, 156, p.z))
torsoL = [torso(0, z) for z, _, _ in SEC]
tubos = []
nucleo = [(V((0, -.012, z)), (rx, ry)) for z, rx, ry in SEC]
for s in (-1, 1):
    tubos += [([(s * .045, -.030, 1.47), (s * .085, -.088, 1.40), (s * .070, -.098, 1.33), (s * .030, -.085, 1.27)], [.030, .050, .042, .012], .7),         # pectoral
              ([(s * .150, .010, 1.42), (s * .142, .012, 1.32), (s * .098, .010, 1.20), (s * .066, .000, 1.08), (s * .070, -.010, .99)], [.040, .048, .034, .024, .018]),   # dorsal
              ([(s * .060, .070, 1.46), (s * .070, .088, 1.36), (s * .040, .066, 1.18), (s * .030, .050, 1.04), (s * .040, .060, .93)], [.034, .042, .028, .024, .034]),
              ([(s * .014, -.030, 1.49), (s * .090, -.034, 1.475), (s * .165, .000, 1.455)], [.020, .024, .034])]
    for i in range(4):                                                         # fibras del vientre, en V hacia el centro
        tubos.append(([(s * (.030 + .026 * i), -.098 + .012 * i, 1.28 - .01 * i), (s * (.022 + .018 * i), -.080 + .008 * i, 1.14), (s * (.018 + .022 * i), -.086 + .009 * i, 1.01), (s * (.010 + .012 * i), -.078, .88)],
                      [.013, .015, .016, .008]))
    for i in range(3):                                                         # tendones del cuello
        tubos.append(([(s * (.052 - .016 * i), -.030 + .040 * i, 1.45), (s * (.030 - .004 * i), -.022 + .026 * i, 1.55), (s * (.024 - .004 * i), -.030 + .026 * i, 1.700)], [.020, .012, .013]))
tubos.append(([(0, -.005, 1.44), (0, .004, 1.53), (0, -.014, 1.61), (0, -.022, 1.715)], [.056, .032, .029, .036]))
tubos.append(([(0, .055, .86), (0, -.01, .845), (0, -.055, .885)], [.036, .040, .030]))
anillo = []
for i in range(len(SEC) * 3 - 2):
    z = SEC[i // 3][0] + (SEC[min(i // 3 + 1, len(SEC) - 1)][0] - SEC[i // 3][0]) * (i % 3) / 3
    anillo.append(z)
# el nucleo se arma con bolas aplastadas: siguen SEC sin costuras
bolas = [((0, -.010, z), (max(.03, torso(0, z).x * .86), max(.03, (torso(90, z).y + .012) * .86), .040)) for z in anillo]
parte_(lambda p: cuello(p) if p.z > 146 else lomo(p))
carne = fusion(tubos, bolas=bolas, suave=3, voxel=.0055, caras=14000)
for s in (-1, 1):
    vena(carne, [(s * .050, -.10, 1.485), (s * .035, -.14, 1.44), (s * .012, -.15, 1.41)], .0055)
    vena(carne, [(s * .040, -.05, 1.62), (s * .046, -.06, 1.55), (s * .060, -.09, 1.49)], .0048)
    vena(carne, [(s * .115, -.10, 1.20), (s * .085, -.10, 1.10), (s * .090, -.10, 1.01)], .0045)
    vena(carne, [(s * .06, .13, 1.44), (s * .075, .14, 1.32), (s * .03, .12, 1.14), (s * .02, .10, .98)], .0060)

for s in (-1, 1):
    for i in range(4):                                                         # vientre en V
        fibra(carne, [(s * (.040 + .022 * i), -.16, 1.25 - .012 * i), (s * (.026 + .017 * i), -.16, 1.12), (s * (.020 + .020 * i), -.16, 1.00), (s * (.010 + .010 * i), -.16, .89)], .0085)
    for i in range(3):                                                         # pecho y dorsal
        fibra(carne, [(s * .030, -.2, 1.44 - .030 * i), (s * .085, -.2, 1.435 - .024 * i), (s * .165, -.12, 1.42 - .010 * i)], .0080)
        fibra(carne, [(s * .2, .02 + .035 * i, 1.38), (s * .16, .02 + .035 * i, 1.22), (s * .11, .01 + .03 * i, 1.08), (s * .12, .02 + .03 * i, .98)], .0085)
        fibra(carne, [(s * (.030 + .035 * i), .2, 1.42), (s * (.035 + .03 * i), .2, 1.28), (s * (.025 + .018 * i), .2, 1.12), (s * (.03 + .02 * i), .2, .96)], .0085)
    for i in range(3):
        fibra(carne, [(s * .08, -.08 + .05 * i, 1.65), (s * .07, -.06 + .05 * i, 1.57), (s * .08, -.05 + .05 * i, 1.49)], .0062)

# cristal del pecho
parte_(pecho)
c, vs = V((0, -.148, 1.385)), []
for x, z in ((0, .100), (.022, .030), (.056, .010), (.022, -.028), (0, -.150), (-.022, -.028), (-.056, .010), (-.022, .030)):
    vs.append(c + V((x, .016 + abs(z) * .16, z)))
obj(vs + [c + V((0, -.020, 0)), c + V((0, .05, 0))], [(i, (i + 1) % 8, 8) for i in range(8)] + [((i + 1) % 8, i, 9) for i in range(8)], 'luz', linea=.5)
# costillas de oro: nacen en punta junto al cristal, bajan y rodean el costado
for s in (-1, 1):
    for i in range(5):
        z, q = 1.345 - .050 * i, []
        for k in range(9):
            f = k / 8
            a = 270 + s * (11 + 2 * i + f * (102 - 12 * i))
            q.append(torso(a, z - .035 + .062 * min(1, f / .55) ** .6 - .050 * max(0, f - .55) ** 1.3, .017))
        parte_(lomo if z < 1.2 else pecho)
        hoja(q, [.0012, .012, .0165, .0165, .014, .009, .0012], [(p - V((0, -.012, p.z))) for p in q], comba=.25, grueso=.011, cresta=.35, dens=2, n=4, linea=.8)
    parte_(lomo)
    for i in range(3):                                                         # tiras que bajan de la cintura a la ingle
        q = [torso(270 + s * (74 - 13 * i), 1.10 - .035 * i, .010), torso(270 + s * (62 - 13 * i), 1.03 - .02 * i, .014), torso(270 + s * (42 - 10 * i), .955 - .01 * i, .014), torso(270 + s * (22 - 6 * i), .885, .012)]
        hoja(q, [.0012, .010, .011, .0012], [(p - V((0, -.012, p.z))) for p in q], comba=.25, grueso=.010, cresta=.35, dens=5, n=6, linea=.8)
    # clavicula
    parte_(pecho)
    hoja([(s * .020, -.060, 1.500), (s * .070, -.098, 1.485), (s * .125, -.098, 1.470), (s * .175, -.060, 1.475)], [.0012, .018, .020, .0012], (s * .2, -1, .9), comba=.3, cresta=.25)
    hoja([(s * .035, -.115, 1.440), (s * .085, -.128, 1.425), (s * .135, -.110, 1.405), (s * .160, -.075, 1.36)], [.0012, .020, .017, .0012], (s * .3, -1, .5), comba=.3, cresta=.25)
    hoja([(s * .028, .030, 1.560), (s * .055, .058, 1.51), (s * .110, .080, 1.475), (s * .160, .060, 1.485)], [.0012, .020, .022, .0012], (s * .2, .8, .9), comba=.3, cresta=.25)
for i in range(6):                                                             # espinazo
    z = 1.44 - .066 * i
    parte_(lomo if z < 1.2 else pecho)
    y = torso(90, z).y
    hoja([(0, y + .006, z + .034), (0, y + .024, z + .005), (0, y + .040 - .003 * i, z - .034)], [.010, .030 - .003 * i, .0012], (0, 1, .3), comba=.6, cresta=.3)

# ------------------------------------------------------------------------------------------------ piernas: talon alto y dos garras
for s, lado in ((1, '_l'), (-1, '_r')):
    mu, pa, pi_, bo = 'thigh' + lado, 'calf' + lado, 'foot' + lado, 'ball' + lado
    h, k, a = P(mu), P(pa), P(pi_)
    fw = P(bo) - a
    fw = V((fw.x, fw.y, 0)).normalized()
    z1, sd = V((0, 0, 1)), V((0, 0, 1)).cross(fw).normalized() * s            # sd: hacia fuera
    if sd.x * s < 0:
        sd = -sd
    kk = k + V((0, -.030, .010))                                               # rodilla adelantada
    ta = V((a.x, .092, .262))                                                  # corvejon
    ba = V((a.x, a.y, 0)) + fw * .105 + z1 * .050                              # base de los dedos

    def pierna(p, mu=mu, pa=pa, pi_=pi_, s=s):
        if p.z > 80:
            return mezcla(mu, 'pelvis', (p.z - 82) / 16)
        if p.z > 40:
            return mezcla(pa, mu, (p.z - 44) / 12)
        return mezcla(pi_, pa, (p.z - 7) / 13)

    def dedo_(p, pi_=pi_, bo=bo, b=V((a.x, a.y, 0)) * 100, fw=fw):
        return mezcla(pi_, bo, ((p - b).dot(fw) - 11) / 8)
    tb = [([h + V((-s * .005, .005, .05)), h.lerp(kk, .30) + V((s * .012, -.002, 0)), h.lerp(kk, .72), kk], [.066, .068, .047, .038]),
          ([h + V((s * .045, -.020, .04)), h.lerp(kk, .30) + V((s * .056, -.030, 0)), h.lerp(kk, .72) + V((s * .030, -.034, 0)), kk + V((s * .012, -.018, .02))], [.030, .038, .029, .013]),
          ([h + V((-s * .030, -.045, .00)), h.lerp(kk, .35) + V((-s * .022, -.052, 0)), h.lerp(kk, .78) + V((-s * .014, -.032, 0)), kk + V((-s * .010, -.020, .02))], [.026, .032, .026, .011]),
          ([h + V((s * .010, .065, .03)), h.lerp(kk, .35) + V((s * .012, .062, 0)), h.lerp(kk, .80) + V((s * .004, .034, 0)), kk + V((0, .034, -.03))], [.042, .038, .024, .011]),
          ([kk + V((0, .002, .02)), kk.lerp(ta, .30) + V((0, -.012, 0)), kk.lerp(ta, .70) + V((0, -.008, 0)), ta], [.036, .036, .024, .022]),
          ([kk + V((s * .016, .030, -.01)), kk.lerp(ta, .28) + V((s * .018, .050, 0)), kk.lerp(ta, .62) + V((s * .006, .030, 0)), ta + V((0, .020, .01))], [.016, .036, .018, .010]),
          ([kk + V((-s * .016, .030, -.01)), kk.lerp(ta, .30) + V((-s * .020, .044, 0)), kk.lerp(ta, .62) + V((-s * .006, .028, 0)), ta + V((0, .016, .01))], [.016, .032, .016, .010]),
          ([ta + V((0, .006, .02)), ta + V((0, .004, -.02)), ta.lerp(ba, .50) + V((0, .004, 0)), ba + V((0, 0, .008))], [.026, .030, .025, .034])]
    for q in (-1, 1):
        d = (fw + sd * q * .20).normalized()
        o = ba + sd * q * .030
        tb.append(([ba + sd * q * .010 + z1 * .012, o + d * .050 + z1 * .004, o + d * .115 - z1 * .014], [.030, .029, .020]))
        tb.append(([ta + sd * q * .012 + V((0, -.012, -.01)), ta.lerp(ba, .5) + sd * q * .016 + V((0, -.016, 0)), o + d * .04 + z1 * .016], [.010, .011, .012]))
    parte_(lambda p, f=pierna, g=dedo_: f(p) if p.z > 13 else mezcla(g(p), f(p), (p.z - 9) / 4))
    piel = fusion(tb, suave=5, caras=8000)
    vena(piel, [h.lerp(kk, .10) + V((-s * .10, -.05, 0)), h.lerp(kk, .4) + V((-s * .09, -.05, 0)), h.lerp(kk, .8) + V((-s * .06, -.05, 0))], .0060)
    vena(piel, [h.lerp(kk, .55) + V((s * .02, -.12, 0)), h.lerp(kk, .8) + V((s * .03, -.10, 0)), kk + V((s * .03, -.08, .02))], .0050)
    vena(piel, [h.lerp(kk, .15) + V((s * .04, .14, 0)), h.lerp(kk, .5) + V((s * .05, .12, 0)), h.lerp(kk, .9) + V((s * .03, .10, 0))], .0060)
    vena(piel, [kk.lerp(ta, .15) + V((s * .08, .05, 0)), kk.lerp(ta, .5) + V((s * .07, .07, 0)), ta + V((s * .05, .03, 0)), ta.lerp(ba, .5) + V((s * .06, 0, 0))], .0052)
    vena(piel, [kk.lerp(ta, .25) + V((-s * .08, .0, 0)), kk.lerp(ta, .6) + V((-s * .06, .02, 0)), ta + V((-s * .05, 0, 0))], .0048)

    lat = lambda q, t, g, r_=.2: q[0].lerp(q[1], t) + (sd * sin(g) + V((0, -1, 0)) * cos(g)) * r_
    for g in range(9):
        w0 = g * 2 * pi / 9 + .2
        fibra(piel, [lat((h, kk), t, w0 + .35 * s * t, .16) for t in (.12, .38, .66, .92)], .0098)
    for g in range(8):
        w0 = g * 2 * pi / 8
        fibra(piel, [lat((kk, ta), t, w0 - .3 * s * t, .12) for t in (.10, .36, .66, .94)], .0075)
    for g in (-1.6, -.5, .5, 1.6):
        fibra(piel, [lat((ta, ba), t, g, .07) for t in (.08, .45, .80)], .0062)

    # cadera: dos hojas en creciente con pico arriba
    parte_(lambda p, mu=mu: mezcla(mu, 'pelvis', .62))
    hoja([(s * .140, -.085, 1.120), (s * .175, -.075, 1.075), (s * .232, -.052, 1.005), (s * .272, -.030, .925), (s * .284, -.004, .815)], [.0012, .046, .070, .054, .0012],
         [(s * .5, -.8, .7), (s * .7, -.6, .6), (s, -.45, .35), (s, -.3, .05)], comba=.6, cresta=.16, grueso=.016)
    hoja([(s * .170, -.070, 1.000), (s * .205, -.066, .960), (s * .228, -.052, .890), (s * .222, -.036, .800)], [.0012, .036, .036, .0012], [(s * .7, -.7, .4), (s, -.5, .1)], comba=.55, cresta=.16)
    hoja([(s * .140, .060, 1.060), (s * .185, .070, .990), (s * .215, .072, .90), (s * .205, .070, .800)], [.0012, .046, .046, .0012], [(s * .8, .5, .4), (s, .6, .2), (s, .6, 0)], comba=.55, cresta=.16)
    hoja([(s * .098, -.128, 1.030), (s * .125, -.128, .985), (s * .150, -.120, .925), (s * .150, -.112, .860)], [.0012, .026, .026, .0012], [(s * .3, -1, .3), (s * .6, -1, .1)], comba=.5, cresta=.2)

    # muslo
    parte_(mu)
    rm = curva_r(.094, .100, .097, .086, .068, .055)
    fuera = V((s * .72, -.72, 0))
    sg = -s
    coraza(h, kk, rm, fuera, sg * -84, sg * 88, [(0, .10, .07), (.55, .27, .01), (1, .30, 0)], [(0, .60, -.17), (.52, .56, .0), (.56, .56, -.10), (1, .90, 0)], sale=.012, grueso=.018, abre=.020, na=30, nt=8)

    # espinilla: pico hacia la rodilla, filo hacia abajo y aleta en la pantorrilla
    parte_(pa)
    re = curva_r(.047, .053, .052, .044, .036, .031)
    fr = V((s * .25, -1, .1))
    coraza(kk, ta, re, fr, sg * -76, sg * 86, [(0, -.02, .14), (.45, .22, .20), (1, -.28, 0)], [(0, .12, -.05), (.45, .98, -.05), (1, .12, 0)], sale=.014, grueso=.016, abre=.022, na=30, nt=8)
    e = kk.lerp(ta, .22)
    hoja([e + V((s * .040, .012, -.05)), e + V((s * .058, .045, .02)), e + V((s * .066, .085, .10))], [.030, .034, .0012], [(s, .1, .1), (s, .1, .1)], comba=.35, cresta=.2)
    hoja([kk.lerp(ta, .50) + V((s * .050, -.030, 0)), kk.lerp(ta, .75) + V((s * .044, -.036, 0)), ta + V((s * .034, -.034, -.01)), ta + V((s * .034, -.018, -.09))], [.0012, .020, .018, .0012], [(s, -.6, 0), (s, -.5, 0)], comba=.35, cresta=.25)
    # corvejon con espolon
    hoja([ta + V((0, .030, -.055)), ta + V((0, .046, -.005)), ta + V((0, .058, .05)), ta + V((0, .098, .115))], [.014, .034, .026, .0012], [(0, 1, 0), (0, 1, -.3)], comba=.75, cresta=.2)
    parte_(pierna)
    hoja([ta + V((s * .036, .012, .01)), ta.lerp(ba, .30) + V((s * .038, .002, 0)), ta.lerp(ba, .72) + V((s * .040, .000, 0))], [.0012, .020, .0012], (s, -.2, 0), comba=.3, cresta=.25)
    # garras: oro arriba, filo encendido debajo
    parte_(dedo_)
    for q in (-1, 1):
        d = (fw + sd * q * .20).normalized()
        o = ba + sd * q * .030
        up = [(z1 + d * .15), (z1 + d * .55)]
        hoja([o - d * .005 + z1 * .050, o + d * .085 + z1 * .038, o + d * .180 + z1 * .006, o + d * .285 - z1 * .044], [.0012, .038, .028, .0012], up, comba=.95, cresta=.22, grueso=.014)
        hoja([o + d * .070 - z1 * .034, o + d * .170 - z1 * .034, o + d * .305 - z1 * .047], [.010, .024, .0012], (0, 0, 1), 'luz', comba=.1, cresta=0, grueso=.012, linea=0)
    hoja([ba + fw * -.055 + z1 * .058, ba + fw * -.01 + z1 * .046, ba + fw * .045 + z1 * .040], [.0012, .030, .0012], (z1 * .8 + fw * .4), comba=.7, cresta=.3)
    w = lambda p, mu=mu, pa=pa: mezcla(pa, mu, (p.z - 44) / 12)
    for i in range(1):
        chispa(kk + V((0, 0, .11)), kk + V((0, .010, -.03)), .056, i * 5 + s + 31, .0045, .45, w)
    rayo([kk + V((s * .045, -.070, .17)), kk + V((s * .03, -.085, .09)), kk + V((0, -.080, .03)), kk + V((-s * .055, -.04, .01))], .0068, s + 71, .020, 8, 2, w)
    rayo([kk + V((-s * .06, -.03, .09)), kk + V((s * .01, -.085, .05)), kk + V((s * .065, -.02, .0)), kk + V((s * .07, .0, -.06))], .0058, s + 75, .020, 7, 1, w)
    cd = lambda p, mu=mu: mezcla(mu, 'pelvis', .5)
    rayo([(s * .06, -.112, 1.010), (s * .12, -.125, .975), (s * .165, -.095, .955)], .0062, s + 81, .035, 6, 2, cd)
    rayo([(s * .07, -.105, .985), (s * .13, -.118, .930), (s * .18, -.085, .930)], .0050, s + 85, .035, 6, 1, cd)

# ------------------------------------------------------------------------------------------------ brazos
VARAS = {}
for s, lado in ((1, '_l'), (-1, '_r')):
    bu, bl, bh = 'upperarm' + lado, 'lowerarm' + lado, 'hand' + lado
    sh, e, c = P(bu), P(bl), P(bh)
    ej, an = (e - sh).normalized(), (c - e).normalized()

    def brazo(p, a=sh * 100, b=e * 100, bu=bu, lado=lado):
        f = (p - a).dot(b - a) / (b - a).length_squared
        return mezcla('clavicle' + lado, bu, (f + .12) / .22)

    def codo(p, a=sh * 100, b=e * 100, c=c * 100, bu=bu, bl=bl):
        d = ((c - b).normalized() + (b - a).normalized()).normalized()
        return mezcla(bu, bl, ((p - b).dot(d) + 5) / 10)

    def todo(p, a=sh * 100, b=e * 100, brazo=brazo, codo=codo):
        return brazo(p) if (p - a).dot(b - a) / (b - a).length_squared < .5 else codo(p)
    x_ = ej.cross(V((0, 1, 0))).normalized()                                   # hacia fuera y arriba
    x_ = x_ if x_.x * s > 0 else -x_
    parte_(todo)
    dl = V((0, -1, 0))
    piel = fusion([([sh - ej * .05, sh + ej * .02, sh.lerp(e, .5), e], [.050, .052, .040, .030]),
                   ([sh + x_ * .012 - ej * .03, sh.lerp(e, .28) + x_ * .026, sh.lerp(e, .60) + x_ * .010], [.036, .034, .010]),
                   ([sh.lerp(e, .15) + dl * .020, sh.lerp(e, .50) + dl * .024, sh.lerp(e, .92) + dl * .012], [.022, .030, .010]),
                   ([sh.lerp(e, .12) - dl * .022, sh.lerp(e, .45) - dl * .026, sh.lerp(e, .95) - dl * .012], [.024, .032, .012]),
                   ([e, e.lerp(c, .28), e.lerp(c, .70), c], [.032, .036, .026, .022]),
                   ([e + x_ * .010, e.lerp(c, .25) + x_ * .018, e.lerp(c, .75) + x_ * .004], [.014, .024, .010]),
                   ([e - x_ * .010, e.lerp(c, .28) - x_ * .016, e.lerp(c, .75) - x_ * .004], [.014, .024, .010])], voxel=.0055, suave=4)
    vena(piel, [sh.lerp(e, .30) + dl * .06 + x_ * .02, sh.lerp(e, .60) + dl * .06, sh.lerp(e, .85) + dl * .05], .0052)
    vena(piel, [sh.lerp(e, .30) - dl * .06, sh.lerp(e, .65) - dl * .06 - x_ * .01, sh.lerp(e, .9) - dl * .05], .0050)
    vena(piel, [e.lerp(c, .50) + dl * .05, e.lerp(c, .75) + dl * .04, c + dl * .04], .0044)
    for i in range(1):
        chispa(sh.lerp(e, .70), e.lerp(c, .10), .044, i * 7 + s + 20, .0042, .45, codo)
    rayo([sh.lerp(e, .50) + x_ * .040 + dl * .03, sh.lerp(e, .78) + dl * .055, e + dl * .055, e.lerp(c, .10) - x_ * .045], .0060, s + 91, .018, 7, 2, codo)
    rayo([sh.lerp(e, .70) - x_ * .040, e - dl * .050, e.lerp(c, .18) + x_ * .035], .0056, s + 95, .032, 6, 1, codo)

    parte_(todo)
    y_ = ej.cross(x_)
    for g in range(7):
        k_ = lambda t, w0=g * 2 * pi / 7: sh.lerp(e, t) + (x_ * cos(w0 + .4 * t) + y_ * sin(w0 + .4 * t)) * .1
        fibra(piel, [k_(.22), k_(.55), k_(.92)], .0075)
        k_ = lambda t, w0=g * 2 * pi / 7: e.lerp(c, t) + (x_ * cos(w0) + y_ * sin(w0)) * .1
        fibra(piel, [k_(.05), k_(.4), k_(.95)], .0060)

    # hombrera: ala grande que barre hacia fuera y abajo, otra detras y dos laminas
    parte_(lambda p, bu=bu, lado=lado: mezcla('clavicle' + lado, bu, .55), 'Hombro' + lado)
    hoja([(s * .205, .000, 1.665), (s * .205, -.020, 1.590), (s * .262, -.030, 1.545), (s * .365, -.020, 1.520), (s * .455, -.004, 1.440), (s * .520, .010, 1.285)], [.0012, .040, .080, .092, .060, .0012],
         [(s * .30, -.75, .4), (s * .10, -.65, 1), (s * .35, -.62, 1), (s * .8, -.55, .7), (s, -.45, .30)], comba=.50, cresta=.20, grueso=.018, n=8)
    hoja([(s * .120, .055, 1.560), (s * .200, .085, 1.555), (s * .290, .080, 1.500), (s * .350, .070, 1.390)], [.0012, .062, .070, .0012], [(0, .7, 1), (s * .5, .9, .8), (s, .8, .3)], comba=.5, cresta=.15)
    parte_(bu)
    hoja([sh.lerp(e, .02) + x_ * .090 + dl * .03, sh.lerp(e, .22) + x_ * .108 + dl * .03, sh.lerp(e, .42) + x_ * .100 + dl * .02, sh.lerp(e, .62) + x_ * .104], [.030, .062, .044, .0012], [x_ + dl * .7, x_ + dl * .4], comba=.75, cresta=.14, grueso=.014)
    hoja([sh.lerp(e, .12) + dl * .070 + x_ * .012, sh.lerp(e, .28) + dl * .076, sh.lerp(e, .48) + dl * .066 + x_ * .02], [.018, .034, .0012], [dl, dl], comba=.7, cresta=.14)
    parte_(lambda p, bu=bu, lado=lado: mezcla('clavicle' + lado, bu, .55))
    G = marco((s * .205, -.112, 1.462), (s * .22, -1, .12))
    torno_([(.034, -.036), (.056, -.018), (.058, .004), (.048, .017), (.036, .010)], G, 'amarillo', 26)
    torno_([(.001, .004), (.037, .004), (.036, .010), (.020, .017), (.001, .019)], G, 'luz', 22, linea=.3)

    # antebrazo: codal con cuernos, dos argollas y puno en pico
    parte_(bl)
    rb = curva_r(.044, .048, .046, .040, .034, .030)
    coraza(e, c, rb, x_, -104, 104, [(0, .10, .10), (.5, -.46, .10), (1, .10, 0)], [(0, .40, -.14), (.5, .66, -.14), (1, .40, 0)], sale=.010, grueso=.014, abre=.034, na=30, nt=8)
    hoja([e.lerp(c, .05) + x_ * .072, e + x_ * .095 - an * .030, e + x_ * .125 - an * .105], [.030, .022, .0012], [x_, x_], comba=.6, cresta=.2)
    coraza(e, c, rb, x_, -150, 150, [(0, .60, .0), (.5, .60, 0), (1, .60, 0)], [(0, .66, 0), (.5, .74, 0), (1, .66, 0)], sale=.007, grueso=.012, na=34, nt=4)
    coraza(e, c, rb, x_, -140, 140, [(0, .78, .0), (.5, .77, 0), (1, .78, 0)], [(0, .84, .02), (.5, 1.02, .02), (1, .84, 0)], sale=.007, grueso=.012, abre=.016, na=34, nt=6)

    # mano: los mismos dedos de siempre
    ded = {g: [P(g + '_0' + str(i) + lado) for i in (1, 2, 3)] for g in ('index', 'middle', 'ring', 'pinky', 'thumb')}
    nud = sum((ded[g][0] for g in ('index', 'middle', 'ring', 'pinky')), V()) / 4
    d = (nud - c).normalized()
    trans = (ded['index'][0] - ded['pinky'][0]).normalized()
    norm = d.cross(trans).normalized()
    dorso = norm if norm.dot(V((s, 0, 0))) > 0 else -norm
    parte_(bh)
    tubo_([c - an * .045, c - an * .005, c + d * .02], [.026, .031, .036], 'piel', 18, .88, dorso)
    caja(marco(c.lerp(nud, .55), d, trans), (.086, .040, (nud - c).length * 1.02), 'piel', .015)
    hoja([c + dorso * .030 - an * .01, c.lerp(nud, .5) + dorso * .034, nud + dorso * .024], [.020, .034, .0012], [dorso, dorso], comba=.4, cresta=.2)
    exec(compile('if 1:\n' + VSRC[VSRC.index('    for g, ps in ded.items():'):VSRC.index('    # hombrera')].replace("'goma'", "'piel'"), 'dedos', 'exec'))
    medio = sum((ded[g][1] for g in ('index', 'middle', 'ring', 'pinky')), V()) / 4
    VARAS[bh] = marco(nud.lerp(medio, .35) - dorso * .030, trans, dorso)

# ------------------------------------------------------------------------------------------------ cabeza
ESC[0] = lambda p: V((0, -.02, 1.700)) + (p - V((0, -.02, 1.655))) * 1.06
parte_('head')
cr = fusion([([(0, -.085, 1.700), (0, -.020, 1.735), (0, .080, 1.785), (0, .220, 1.812), (0, .400, 1.760)], [.056, .068, .058, .040, .0015], 1.05, (0, 0, 1)),
             ([(0, -.020, 1.655), (0, .010, 1.700), (0, .060, 1.760)], [.036, .046, .040]),
             ([(-.030, .02, 1.760), (-.024, .12, 1.795), (0, .32, 1.795)], [.024, .024, .004]), ([(.030, .02, 1.760), (.024, .12, 1.795), (0, .32, 1.795)], [.024, .024, .004])],
            bolas=[((0, -.085, 1.695), (.056, .075, .052))], voxel=.0055, suave=5)
for s in (-1, 1):
    vena(cr, [(s * .06, .03, 1.70), (s * .05, .10, 1.735), (s * .03, .22, 1.755)], .0045)


def cara_(a, b, sale=0.):
    """Mascara en cuna: a azimut desde el frente (mas, a su izquierda), b elevacion."""
    x, y, z = sin(a) * cos(b), -cos(a) * cos(b), sin(b)
    pico = max(0, cos(a)) ** 3
    p = V((x * .074, y * (.100 + .040 * pico * cos(b)) - .070, z * (.072 if z > 0 else .066) - .020 * pico * (1 if b < .5 else .4)))
    p.z += .030 * max(0, -cos(a)) + .018 * abs(sin(a)) ** 2
    return V((0, 0, 1.706)) + p + V((x / .074, y / .12, z / .07)).normalized() * sale


def parche(a0, a1, forma, sale, grueso, m, na=30, nb=8, **k):
    vs = []
    for o in (sale, sale + grueso):
        for i in range(nb + 1):
            for j in range(na + 1):
                b0, b1 = forma(j / na)
                f = min(1, 5 * min(i / nb, 1 - i / nb) + .3)
                vs.append(cara_(a0 + (a1 - a0) * j / na, b0 + (b1 - b0) * i / nb, sale + (o - sale) * f))
    N = (na + 1) * (nb + 1)
    q = lambda l, i, j: l * N + i * (na + 1) + j
    fs = []
    for i in range(nb):
        for j in range(na):
            fs += [(q(0, i, j), q(0, i + 1, j), q(0, i + 1, j + 1), q(0, i, j + 1)), (q(1, i, j), q(1, i, j + 1), q(1, i + 1, j + 1), q(1, i + 1, j))]
        fs += [(q(0, i, 0), q(1, i, 0), q(1, i + 1, 0), q(0, i + 1, 0)), (q(0, i, na), q(0, i + 1, na), q(1, i + 1, na), q(1, i, na))]
    for j in range(na):
        fs += [(q(0, 0, j), q(0, 0, j + 1), q(1, 0, j + 1), q(1, 0, j)), (q(0, nb, j), q(1, nb, j), q(1, nb, j + 1), q(0, nb, j + 1))]
    obj(vs, fs, m, **k)


parte_('head')
parche(-1.45, 1.45, lambda u: (-.50, .42), .002, .006, 'oscuro', 34, 6, linea=0)
ang = lambda u: abs(2 * u - 1)
parche(-1.75, 1.75, lambda u: (.17 + .30 * ang(u) ** 1.2, 1.42 - .45 * ang(u) ** 2), .008, .016, 'amarillo', 40, 10)
parche(-1.42, 1.42, lambda u: (-1.10 + .75 * ang(u) ** 1.3, -.34 + .36 * ang(u) ** 1.2), .008, .014, 'amarillo', 36, 6)
q = []
for i, a in enumerate((-1.30, -1.05, -.90, -.68, -.52, -.32, -.14, .14, .32, .52, .68, .90, 1.05, 1.30)):
    m_ = -.075 + .30 * (abs(a) / 1.45) ** 1.25
    q.append(cara_(a, m_ + (.15 if i % 2 else -.13) * (0 if i in (0, 13) else 1), .015))
tubo_(q, [.003] + [.0085] * 12 + [.003], 'luz', 7, dens=1, linea=0)
parte_('head', None, 'Rayo')
tubo_(q, [.006] + [.019] * 12 + [.006], 'rayo', 7, dens=1, linea=0, opaco=0.)
parte_('head')
hoja([(0, -.196, 1.728), (0, -.150, 1.775), (0, -.070, 1.800), (0, .020, 1.835)], [.0012, .020, .026, .0012], [(0, -1, .8), (0, 0, 1)], comba=.55, cresta=.5)   # quilla de la frente
for s in (-1, 1):
    hoja([(s * .060, -.115, 1.752), (s * .080, -.050, 1.765), (s * .080, .030, 1.795), (s * .060, .120, 1.850)], [.012, .024, .018, .0012], [(s, -.3, .5), (s, 0, .5)], comba=.45, cresta=.25)   # ceja que sale hacia atras
    hoja([(s * .066, -.080, 1.690), (s * .078, -.020, 1.700), (s * .070, .050, 1.735)], [.018, .020, .0012], [(s, -.2, 0), (s, 0, 0)], comba=.4, cresta=.2)
    # cuerno en rayo: chapa de cantos vivos que sale de la frente, quiebra y sigue largo hacia atras
    pl = [(-.110, .050, .0), (-.010, .098, .30), (.092, .140, .8), (.058, .182, .9), (.150, .216, 1.05), (.315, .284, 1.45),      # borde de arriba
          (.160, .194, 1.05), (.096, .170, .9), (.130, .138, .8), (.012, .078, .30), (-.075, .032, .0)]
    pt = lambda y, z, k: V((s * (.058 + .056 * k), y, 1.735 + z))
    n_, vs = len(pl), []
    for w in (-1, 1):
        vs += [pt(*q) + V((w * .013 * (1 if i != 5 else .1), 0, 0)) for i, q in enumerate(pl)]
    ca = [(0, 1, 9, 10), (1, 2, 8, 9), (2, 3, 7, 8), (3, 4, 6, 7), (4, 5, 6)]
    cr_ = []                                                                   # lomo central: da la arista del rayo
    for f in ca:
        m0 = sum((vs[i] for i in f), V()) / len(f)
        for w in (-1, 1):
            vs.append(m0 + V((w * .021, 0, 0)))
            k0 = len(vs) - 1
            cr_ += [tuple((i + (n_ if w > 0 else 0)) for i in (f[j], f[(j + 1) % len(f)])) + (k0,) for j in range(len(f))]
    parte_('head', 'Cuerno')
    obj(vs, cr_ + [(i, (i + 1) % n_, (i + 1) % n_ + n_, i + n_) for i in range(n_)], 'amarillo', linea=.8)
    parte_('head')
ESC[0] = None

# ------------------------------------------------------------------------------------------------ vara: mango corto con anillos y punta de energia
# Daga de energia, con las medidas de Fred: 50 cm, 15 de empunadura y 35 de hoja; origen en el centro del agarre y punta a +Z.
def silueta(puntos, grueso, bisel, m, y=0., **k):
    """Silueta en XZ con canto y bisel de dos segmentos."""
    n = len(puntos)
    bm = bmesh.new()
    a = [bm.verts.new((x, y - grueso / 2, z)) for x, z in puntos]
    b = [bm.verts.new((x, y + grueso / 2, z)) for x, z in puntos]
    caras = [bm.faces.new(a), bm.faces.new(b[::-1])] + [bm.faces.new((a[i], b[i], b[(i + 1) % n], a[(i + 1) % n])) for i in range(n)]
    bmesh.ops.triangulate(bm, faces=caras[:2])
    bm.verts.index_update()
    vs, fs = [v.co.copy() for v in bm.verts], [tuple(v.index for v in f.verts) for f in bm.faces]
    bm.free()
    return obj(vs, fs, m, bisel=bisel, **k)


def oval(perfil_, m, n=12, bisel=.0022, **k):
    """Torno ovalado de caras anchas: (radio, z)."""
    vs = [(r * cos(2 * pi * (j + .5) / n), .82 * r * sin(2 * pi * (j + .5) / n), z) for r, z in perfil_ for j in range(n)]
    L = len(perfil_)
    fs = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(L - 1) for j in range(n)]
    return obj(vs, fs + [tuple(range(n))[::-1], tuple(range((L - 1) * n, L * n))], m, bisel=bisel, **k)


parte_('root', None, 'Vara')
oval([(.0175, -.047), (.0168, -.036), (.0132, -.018), (.0125, 0), (.0132, .018), (.0168, .036), (.0175, .047)], 'amarillo', linea=.7)
for z, r_ in ((-.026, .0166), (-.009, .0148), (.009, .0148), (.026, .0166)):            # anillos de marfil del agarre
    oval([(r_, z - .0042), (r_, z + .0042)], 'marfil', bisel=.0014, linea=.4)
oval([(.0200, .044), (.0225, .049), (.0215, .057), (.0165, .061)], 'amarillo', bisel=.002, linea=.6)
oval([(.0165, -.052), (.0200, -.049), (.0190, -.043)], 'marfil', bisel=.0018, linea=.5)
# pomo: anillo abierto que acaba en aleta barrida hacia atras
silueta([(.008, -.046), (.018, -.050), (.020, -.058), (.013, -.068), (-.004, -.074), (-.030, -.075), (-.050, -.064), (-.030, -.066), (-.014, -.064), (.001, -.063),
         (.008, -.059), (.007, -.054), (-.004, -.053), (-.010, -.058), (-.018, -.055), (-.014, -.047)], .017, .0026, 'amarillo', linea=.7)
# guarda: dos cuernos hacia delante, 11 cm de punta a punta, con el hueco del emisor en medio
for s in (-1, 1):
    silueta([(s * x, z) for x, z in ((.004, .050), (.022, .046), (.040, .052), (.052, .066), (.055, .084), (.049, .126), (.043, .096), (.036, .080), (.027, .071), (.021, .073), (.019, .062), (.004, .060))],
            .020, .0032, 'amarillo', linea=.8)
    for y in (-1, 1):
        silueta([(s * x, z) for x, z in ((.026, .055), (.037, .058), (.046, .069), (.049, .086), (.0475, .101), (.043, .082), (.036, .070), (.027, .064))], .004, .0012, 'marfil', y=y * .0102, linea=.35)

# El tambor suelto ya no se usa en el juego (pedido de Fred); se conserva la pieza.
parte_('root', None, 'Tambor')                                                  # flotan seis alrededor del cuerpo: los mueve FEstadoGiro::Orbitar
tambor(T(), 1)

# ------------------------------------------------------------------------------------------------ armado
EVAL = pintura.reunir(PIEZAS, D)


FLUJO = {}


def malla_de(grupos):
    global M, parte
    M = Malla()
    M.niebla, M.morfo = [], {}
    for g, pz in EVAL:
        if g not in grupos:
            continue
        parte, ini = g, len(M.v)
        for p, n in zip(pz['v'], pz['n']):
            i = M.vert(V(p) * 100, pz['peso'], n, 0., pz['linea'])
            if pz['morfo']:
                M.morfo[i] = pz['morfo']
        M.f += [tuple(ini + i for i in f) for f in pz['f']]
        M.uv += pz['uv']
        k = {'Niebla': 2, 'Rayo': 3}.get(g, 0)
        M.niebla += [k] * len(pz['f'])
        if k:
            for i in range(ini, len(M.v)):
                M.dentro[i] = pz['opaco']
            if g == 'Rayo':
                n_ = (len(M.v) - ini) // 5 - 1                                 # anillos de cinco lados
                assert (len(M.v) - ini) % 5 == 0
                for i in range(ini, len(M.v)):
                    FLUJO[i] = ((i - ini) // 5 / n_, pz['opaco'].semilla)
    return M


def morphs(i, p):
    """Giro no lleva tela: Caida, Vuelo, Sesgo y Onda quedan vacias. Las placas van en inercia()."""


# Hombreras y cuernos no tienen hueso propio: cada forma gira la pieza INERCIA grados desde donde se une al cuerpo y
# FEstadoGiro::MoverPlacas (Giro.inl) la mueve con un resorte. 1 = afuera hacia arriba, puntas atras o puntas hacia la izquierda.
INERCIA = 14


def inercia(ob):
    from mathutils.kdtree import KDTree
    kd = KDTree(len(M.v))
    for i, p in enumerate(M.v):
        kd.insert(V(p), i)
    kd.balance()
    base = [v.co.copy() for v in ob.data.vertices]
    de = [M.morfo.get(kd.find(p)[1]) for p in base]                             # el contorno repite los vertices de la pieza
    for nombre, pieza, eje in [(q + l, 'Hombro' + l, e) for l, s in (('_l', 1), ('_r', -1)) for q, e in (('HombroAlto', (0, -s, 0)), ('HombroAtras', (0, 0, s)))] + [('CuernoAtras', 'Cuerno', (-1, 0, 0)), ('CuernoLado', 'Cuerno', (0, 1, 0))]:
        k, lejos = ob.shape_key_add(name=nombre, from_mix=False), 0
        k.value = 0
        giro_ = Matrix.Rotation(math.radians(INERCIA), 3, V(eje))
        for i, p in enumerate(base):
            if de[i] != pieza:
                continue
            s = 1 if p.x > 0 else -1
            c = V((s * 5.8, -4, 176.5 + SUBE)) if pieza == 'Cuerno' else V((s * 19.5, 1, 160 + SUBE))
            d = p - c
            q = max(0, min(1, (d.length - 3) / 11))
            q = q * q * (3 - 2 * q)
            k.data[i].co = p + (giro_ @ d - d) * q
            lejos = max(lejos, (k.data[i].co - p).length)
        print('INERCIA', nombre, sum(x == pieza for x in de), 'vertices, punta %.1f cm' % lejos, flush=True)


# Piernas mas largas (Fred, 29 dic): del tobillo a la cadera un 28 % mas, y todo lo de arriba sube entero. El esqueleto comun no
# cambia: Unreal lleva las animaciones a los huesos de esta malla.
LARGO = 1.28
Z0, Z1 = P('foot_l').z * 100, P('thigh_l').z * 100
SUBE = (Z1 - Z0) * (LARGO - 1)


def estira(z):
    return z if z < Z0 else z + SUBE if z > Z1 else Z0 + (z - Z0) * LARGO


FLUJO.clear()
CUERPO = malla_de(('Cuerpo', 'Niebla', 'Rayo'))
BRAZO = ('upperarm', 'lowerarm', 'hand', 'index', 'middle', 'ring', 'pinky', 'thumb', 'clavicle')
for i_, p_ in enumerate(M.v):
    alto_ = sum(k for b_, k in M.w[i_].items() if b_.startswith(BRAZO))
    M.v[i_] = (p_[0], p_[1], p_[2] + (SUBE if alto_ > .5 else estira(p_[2]) - p_[2]))
bpy.ops.object.select_all(action='DESELECT')
A.hide_set(False)
A.select_set(True)
bpy.context.view_layer.objects.active = A
bpy.ops.object.mode_set(mode='EDIT')
nuevas = {}
for b_ in A.data.edit_bones:
    q_ = b_.matrix.copy()
    q_.translation.z = q_.translation.z + SUBE if b_.name.startswith(BRAZO) else estira(q_.translation.z)
    nuevas[b_.name] = q_
for b_ in A.data.edit_bones:
    b_.use_connect = False
for b_ in A.data.edit_bones:
    l_ = b_.length
    b_.matrix = nuevas[b_.name]
    b_.length = l_
bpy.ops.object.mode_set(mode='OBJECT')
for w_ in VARAS.values():
    w_.translation.z += SUBE / 100
print('PIERNAS sube %.2f cm' % SUBE)
ob = armar('SKM_Giro', CUERPO)
inercia(ob)
# niebla y rayo no se oscurecen por contacto: su rojo de vertice es opacidad o nucleo
c = ob.data.color_attributes['AO']
for i in {v for f, z in zip(M.f, M.niebla) if z for v in f}:
    c.data[i].color = (M.dentro[i], *FLUJO.get(i, (0, 0)), 1)                  # rayos: G recorrido, B semilla
exporta(ob, 'SKM_Giro.fbx')
SUELTAS = {}
for g in ('Vara', 'Tambor'):
    o = SUELTAS[g] = armar('SM_Giro' + g, malla_de((g,)), con_morphs=False)
    o.parent = None
    o.modifiers.clear()
    o.vertex_groups.clear()
    for k in range(len(o.data.materials) - 1, -1, -1):
        if not any(p.material_index == k for p in o.data.polygons):
            o.data.materials.pop(index=k)
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    if g == 'Tambor':                                                          # la empunadura sale en Daga/SM_Dagger.fbx
        bpy.ops.export_scene.fbx(filepath=str(D / (o.name + '.fbx')), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=False, bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
for h, w in VARAS.items():
    print('VARA', h, [[round(x, 4) for x in r] for r in w])
# ------------------------------------------------------------------------------------------------ daga: hoja, aura y exportacion
# z, centro, media anchura y medio grueso en metros. Dos quiebres bruscos, como un relampago.
HOJA = [(.075, .000, .0030, .0030), (.101, .000, .0060, .0050), (.120, .002, .0215, .0125), (.196, .017, .0180, .0120), (.210, -.011, .0225, .0125), (.292, .007, .0155, .0105), (.305, -.013, .0185, .0105), (.425, .004, .0004, .0004)]
NUCLEO = V((0, 0, .086))


def loza(nombre, vs, fs, uvs, rojo, mat, color):
    me = bpy.data.meshes.new(nombre)
    me.from_pydata([V(v) * 100 for v in vs], [], fs)
    ly = me.uv_layers.new(name='UVMap')
    k = 0
    for f in uvs:
        for q in f:
            ly.data[k].uv = q
            k += 1
    at = me.color_attributes.new('Centro', 'FLOAT_COLOR', 'POINT')
    for i, x in enumerate(rojo):
        at.data[i].color = (x, 0, 0, 1)
    t = bpy.data.materials.new(mat)
    t.use_nodes = True
    n = t.node_tree.nodes
    n.clear()
    e, o = n.new('ShaderNodeEmission'), n.new('ShaderNodeOutputMaterial')
    v, x = n.new('ShaderNodeVertexColor'), n.new('ShaderNodeMix')
    x.data_type = 'RGBA'
    v.layer_name = 'Centro'
    x.inputs[6].default_value, x.inputs[7].default_value = color, (1, 1, 1, 1) if mat == 'Dagger_Energy' else color
    pot = n.new('ShaderNodeMath')
    pot.operation = 'POWER'
    pot.inputs[1].default_value = 1.6
    L = t.node_tree.links.new
    L(v.outputs[0], pot.inputs[0])
    L(pot.outputs[0], x.inputs[0])
    L(x.outputs[2], e.inputs[0])
    if mat == 'Dagger_Aura':
        tr, mz = n.new('ShaderNodeBsdfTransparent'), n.new('ShaderNodeMixShader')
        mz.inputs[0].default_value = .13
        L(tr.outputs[0], mz.inputs[1])
        L(e.outputs[0], mz.inputs[2])
        L(mz.outputs[0], o.inputs[0])
    else:
        L(e.outputs[0], o.inputs[0])
    me.materials.append(t)
    ob_ = bpy.data.objects.new(nombre, me)
    sc.collection.objects.link(ob_)
    return ob_


def secciones(extra):
    s_ = []
    for a_, b_ in zip(HOJA, HOJA[1:]):
        m_ = max(1, round((b_[0] - a_[0]) / .006))
        s_ += [[a_[k] + (b_[k] - a_[k]) * i / m_ for k in range(4)] for i in range(m_)]
    s_.append(list(HOJA[-1]))
    vs, fs, uvs, rojo = [], [], [], []
    for i, (z, x, w, t) in enumerate(s_):
        e_ = (max(.0022, .15 * w) if i < len(s_) - 1 else 0.) if extra else 0.
        z += (-.0025 if i == 0 else .012 if i == len(s_) - 1 else 0) if extra else 0
        for j in range(4):                                                     # filo +X, lomo -Y, filo -X, lomo +Y
            c_, d_ = ((1, 0), (0, -1), (-1, 0), (0, 1))[j]
            vs.append((x + c_ * (w + e_), d_ * (t + e_), z))
            rojo.append(j % 2)
    v_ = lambda i: (s_[i][0] - HOJA[0][0]) / (HOJA[-1][0] - HOJA[0][0])
    for i in range(len(s_) - 1):
        for j in range(4):
            fs.append((i * 4 + j, i * 4 + (j + 1) % 4, i * 4 + 4 + (j + 1) % 4, i * 4 + 4 + j))
            uvs.append([(j / 4, v_(i)), ((j + 1) / 4, v_(i)), ((j + 1) / 4, v_(i + 1)), (j / 4, v_(i + 1))])
    n_ = len(s_) - 1
    fs += [(3, 2, 1, 0), tuple(n_ * 4 + j for j in range(4))]
    uvs += [[(.875, 0), (.625, 0), (.375, 0), (.125, 0)], [(.125, 1), (.375, 1), (.625, 1), (.875, 1)]]
    return vs, fs, uvs, rojo


vs, fs, uvs, rojo = secciones(False)
k0 = len(vs)                                                                   # nucleo: cristal suelto en el hueco de la guarda
vs += [NUCLEO + V((0, 0, -.022))] + [NUCLEO + V((.0185 * cos(i * pi / 3), .0185 * sin(i * pi / 3), 0)) for i in range(6)] + [NUCLEO + V((0, 0, .022))]
rojo += [.35] + [1.] * 6 + [.35]
for i in range(6):
    a_, b_ = k0 + 1 + i, k0 + 1 + (i + 1) % 6
    fs += [(k0, b_, a_), (k0 + 7, a_, b_)]
    uvs += [[(i / 6 + 1 / 12, 0), ((i + 1) / 6, .05), (i / 6, .05)], [(i / 6 + 1 / 12, .1), (i / 6, .05), ((i + 1) / 6, .05)]]
AZUL = (0, .65, 1, 1)
energia = loza('SM_Dagger_Energy', vs, fs, uvs, rojo, 'Dagger_Energy', AZUL)
aura = loza('SM_Dagger_Aura', *secciones(True), 'Dagger_Aura', AZUL)
(D / 'Daga').mkdir(exist_ok=True)
puno = SUELTAS['Vara'].copy()
puno.data = puno.data.copy()
puno.name = puno.data.name = 'SM_Dagger_Hilt'
sc.collection.objects.link(puno)
for i in range(len(puno.data.materials)):
    puno.data.materials[i] = puno.data.materials[i].copy()
    puno.data.materials[i].name = 'Dagger_Outline' if puno.data.materials[i].name.startswith('Linea') else 'Dagger_Hilt'
raiz = bpy.data.objects.new('Dagger', None)
sc.collection.objects.link(raiz)
marcas = [raiz]
for n_, p_ in (('Socket_TrailBase', NUCLEO), ('Socket_TrailTip', V((HOJA[-1][1], 0, HOJA[-1][0])))):
    e_ = bpy.data.objects.new(n_, None)
    sc.collection.objects.link(e_)
    e_.location = p_ * 100
    marcas.append(e_)
    print('SOCKET', n_, [round(q * 100, 3) for q in p_])
bpy.ops.object.select_all(action='DESELECT')
for o in [puno, energia, aura] + marcas:
    if o is not raiz:
        o.parent = raiz
    o.select_set(True)
bpy.context.view_layer.objects.active = raiz
bpy.ops.export_scene.fbx(filepath=str(D / 'Daga/SM_Dagger.fbx'), use_selection=True, object_types={'MESH', 'EMPTY'}, mesh_smooth_type='FACE', use_mesh_modifiers=False, bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
for o in (puno, energia, aura):
    q = [o.matrix_world @ v.co for v in o.data.vertices]
    print('DAGA', o.name, [m_.name for m_ in o.data.materials], len(o.data.polygons), [[round(min(v[k] for v in q), 2), round(max(v[k] for v in q), 2)] for k in range(3)])
bpy.data.objects.remove(puno)
for o in marcas:
    bpy.data.objects.remove(o)
pintura.estudio(D, A, ob, SUELTAS, VARAS)
for h_ in ('SM_GiroVara', 'SM_GiroVara_izq'):                                  # la hoja acompana a cada empunadura en Giro.blend
    for o in (energia, aura):
        c = o.copy()
        sc.collection.objects.link(c)
        c.parent, c.matrix_parent_inverse, c.matrix_basis = bpy.data.objects[h_], Matrix(), Matrix()
        c.name = o.name + ('_izq' if h_.endswith('izq') else '')
for o in (energia, aura):
    bpy.data.objects.remove(o)
bpy.ops.wm.save_as_mainfile(filepath=str(D / 'Giro.blend'))
print('GIRO_OK')
