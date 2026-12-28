"""Vado en Blender: traje de carga, niebla y el Aro, sobre el esqueleto que comparten Filo y Archer.

    blender -b --factory-startup --python-exit-code 1 -P Arte/Vado/vado.py

Tambien funciona con `python Arte/Vado/vado.py` si esta instalado el paquete bpy. Las cifras de las formas van en metros
y en el sistema del personaje: X a su izquierda, -Y hacia delante, Z arriba. Se pasan a centimetros al armar la malla.
La armadura, la oclusion por vertice, la linea de tinta y la exportacion salen de Arte/Ronin/ronin.py.

Escribe SKM_Vado.fbx, SM_VadoAro.fbx, SM_VadoAroMitad.fbx, SM_VadoPortal.fbx, SM_VadoAguja.fbx, las tres texturas y Vado.blend.
"""
import random, sys
from pathlib import Path
AQUI = Path(__file__).resolve().parent
RONIN = AQUI.parent / 'Ronin'
sys.path.insert(0, str(AQUI))
SRC = (RONIN / 'ronin.py').read_text(encoding='utf-8')


def trozo(a, b, *cambios):
    """Parte de ronin.py entre dos marcas, con los cambios de Vado."""
    s = SRC[SRC.index(a) if a else 0:SRC.index(b, SRC.index(a) if a else 0)]
    for x, y in cambios:
        assert x in s, x
        s = s.replace(x, y)
    return compile(s, 'ronin:' + (a or 'inicio')[:24], 'exec')


__file__ = str(RONIN / 'ronin.py')
exec(trozo('', 'def rejilla(', ("D.parent / 'Filo/Equipo/SKM_Filo_Cuerpo.fbx'", "D.parent / 'Archer/Tormenta/SKM_EclipseViento.fbx'")))
D = AQUI
exec(trozo('def hornear(', "ob = armar('SKM_Filo_Cuerpo'",
           ("('Filo', 'Linea')", "('Vado', 'Linea', 'Niebla')"),
           ("[0] * len(caras) + [1]", "[2 * n for n in M.niebla] + [1]"),
           ("modifiers.new('Filo'", "modifiers.new('Vado'")))
from mathutils import Matrix, noise
import pintura
Mt = Matrix


def P(b):
    """Posicion de un hueso en metros."""
    return pos(b) / 100


# ------------------------------------------------------------------------------------------------ constructores
PIEZAS = []        # (objeto temporal, material, pesos, linea, morfo)
ACTUAL = dict(peso='root', morfo=None, grupo='Cuerpo')


def parte_(peso, morfo=None, grupo='Cuerpo'):
    ACTUAL.update(peso=peso, morfo=morfo, grupo=grupo)


def obj(vs, fs, m, linea=1., bisel=0, opaco=1.):
    me = bpy.data.meshes.new('p')
    me.from_pydata([tuple(v) for v in vs], [], fs)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(pintura.material(m))
    me.shade_smooth()
    o = bpy.data.objects.new('p', me)
    sc.collection.objects.link(o)
    if bisel:
        q = o.modifiers.new('b', 'BEVEL')
        q.width, q.segments, q.limit_method = bisel, 2, 'ANGLE'
    PIEZAS.append((o, m, dict(ACTUAL), linea, opaco))
    return o


def curva_(ps, n=6):
    ps = [V(x) for x in ps]
    q = [ps[0] * 2 - ps[1]] + ps + [ps[-1] * 2 - ps[-2]]
    r = []
    for i in range(1, len(q) - 2):
        a, b, c, d = q[i - 1:i + 3]
        for k in range(n):
            t = k / n
            r.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return r + [ps[-1]]


def entre(l, t):
    x = t * (len(l) - 1)
    i = min(int(x), len(l) - 2)
    return l[i] * (1 - x + i) + l[i + 1] * (x - i)


def tubo_(eje, radios, m, n=20, plano=1, ref=(0, 1, 0), dens=6, pliegue=0, semilla=0, **k):
    ps = curva_(eje, dens)
    L, vs, fs, u = len(ps), [], [], None
    for i, p in enumerate(ps):
        t = (ps[min(i + 1, L - 1)] - ps[max(i - 1, 0)]).normalized()
        u = V(ref) if u is None else u
        u = (u - t * u.dot(t)).normalized()
        w = t.cross(u)
        r = entre(radios, i / (L - 1))
        for j in range(n):
            a = 2 * pi * j / n
            q = u * cos(a) * r * plano + w * sin(a) * r
            if pliegue:
                q *= 1 + pliegue * (noise.noise(V((cos(a) * 1.2, sin(a) * 1.2 + semilla, i / L * 9))) + .6 * sin(i * 1.35 + 2 * sin(a + semilla)))
            vs.append(p + q)
    for i in range(L - 1):
        fs += [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for j in range(n)]
    return obj(vs, fs + [tuple(range(n))[::-1], tuple(range((L - 1) * n, L * n))], m, **k)


def marco(o, z, x=(1, 0, 0)):
    """Ejes con Z hacia z y X lo mas cerca posible de x."""
    z, x = V(z).normalized(), V(x)
    x = x - z * x.dot(z)
    x = x.normalized() if x.length > 1e-4 else z.orthogonal().normalized()
    y = z.cross(x)
    f = Mt.Identity(4)
    for i in range(3):
        f[i][0], f[i][1], f[i][2], f[i][3] = x[i], y[i], z[i], V(o)[i]
    return f


def torno_(perfil, F, m, n=40, cerrado=False, **k):
    vs = [F @ V((r * cos(2 * pi * j / n), r * sin(2 * pi * j / n), z)) for r, z in perfil for j in range(n)]
    c = len(perfil)
    fs = [(i * n + j, i * n + (j + 1) % n, ((i + 1) % c) * n + (j + 1) % n, ((i + 1) % c) * n + j) for i in range(c if cerrado else c - 1) for j in range(n)]
    if not cerrado:
        fs += [tuple(range(n))[::-1], tuple(range((c - 1) * n, c * n))]
    return obj(vs, fs, m, **k)


def aro_(F, R, r, m, n=40, k=8, alto=1., **o):
    return torno_([(R + r * cos(2 * pi * i / k), r * alto * sin(2 * pi * i / k)) for i in range(k)], F, m, n, True, **o)


def caja(F, s, m, bisel=.01, **k):
    x, y, z = (q / 2 for q in s)
    vs = [F @ V((a * x, b * y, c * z)) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)]
    return obj(vs, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], m, bisel=bisel, **k)


def T(x=0, y=0, z=0):
    return Mt.Translation((x, y, z))


def giro(a, e='Z'):
    return Mt.Rotation(a, 4, e)


# ------------------------------------------------------------------------------------------------ torso
SEC = [(.86, .165, .14), (.93, .215, .172), (1.02, .215, .168), (1.12, .23, .18), (1.24, .280, .210), (1.35, .306, .228), (1.44, .288, .218), (1.51, .222, .185), (1.56, .165, .152)]


def torso(a, z, sale=0.):
    for i in range(len(SEC) - 1):
        if z <= SEC[i + 1][0] or i == len(SEC) - 2:
            f = paso(SEC[i][0], SEC[i + 1][0], z)
            rx, ry = (SEC[i][k] * (1 - f) + SEC[i + 1][k] * f + sale for k in (1, 2))
            break
    c, s, e = cos(a), sin(a), .82
    return V((rx * math.copysign(abs(c) ** e, c), ry * math.copysign(abs(s) ** e, s) - .008, z))


def chapa(a0, a1, z0, z1, sale, grueso, m, na=22, nz=7, corte=0., **k):
    """Placa que sigue el torso entre dos angulos y dos alturas."""
    vs = []
    vuelta = a1 - a0 >= 359
    for capa in (sale, sale + grueso):
        for i in range(nz + 1):
            for j in range(na + 1):
                u, t = j / na, i / nz
                e = corte * max(0, abs(2 * u - 1) - .7) / .3
                vs.append(torso(math.radians(a0 + (a1 - a0) * u), z0 + (z1 - z0) * t + (e if t < .5 else -e) * abs(2 * t - 1), capa))
    N = (na + 1) * (nz + 1)
    q = lambda l, i, j: l * N + i * (na + 1) + (j % na if vuelta else j)
    fs = []
    for i in range(nz):
        for j in range(na):
            fs += [(q(0, i, j), q(0, i + 1, j), q(0, i + 1, j + 1), q(0, i, j + 1)), (q(1, i, j), q(1, i, j + 1), q(1, i + 1, j + 1), q(1, i + 1, j))]
        if not vuelta:
            fs += [(q(0, i, 0), q(1, i, 0), q(1, i + 1, 0), q(0, i + 1, 0)), (q(0, i, na), q(0, i + 1, na), q(1, i + 1, na), q(1, i, na))]
    for j in range(na):
        fs += [(q(0, 0, j), q(0, 0, j + 1), q(1, 0, j + 1), q(1, 0, j)), (q(0, nz, j), q(1, nz, j), q(1, nz, j + 1), q(0, nz, j + 1))]
    return obj(vs, fs, m, bisel=.004, **k)


parte_(spine)
zs, n = [.86 + i * .70 / 30 for i in range(31)], 40
vs = [torso(2 * pi * j / n, z) for z in zs for j in range(n)]
for v in vs:
    f = 1 + .018 * noise.noise(V((v.x * 9, v.y * 9, v.z * 16))) + (.012 * sin(v.z * 95 + 12 * v.x) if v.z < 1.24 else 0)
    v.x, v.y = v.x * f, v.y * f
obj(vs, [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(30) for j in range(n)] + [tuple(range(n))[::-1], tuple(range(30 * n, 31 * n))], 'tela')
chapa(210, 330, 1.19, 1.44, .008, .022, 'oxido', corte=.05)
chapa(224, 316, 1.225, 1.285, .031, .008, 'metal', nz=3)
chapa(30, 150, 1.10, 1.47, .008, .03, 'metal', corte=.05)
F = marco(torso(math.radians(299), 1.375, .031), (.25, -1, .05))
torno_([(.001, 0), (.043, 0), (.043, .014), (.034, .016), (.034, .010), (.001, .010)], F, 'laton', 28)
torno_([(.001, .011), (.033, .011)], F, 'teal', 28, linea=0)
caja(F @ T(.006, .008, .014) @ giro(-.7), (.006, .045, .004), 'oscuro', 0, linea=0)
pintura.numero(obj, marco(torso(math.radians(244), 1.37, .0315), (-.33, -1, .1)), .085)
for a, z in ((214, 1.41), (326, 1.41), (216, 1.21), (324, 1.21)):
    q = torso(math.radians(a), z, .028)
    torno_([(.001, .01), (.008, .008), (.012, 0)], marco(q, (q.x, q.y * 1.3, 0)), 'laton', 10, linea=.4)

parte_('pelvis')
chapa(0, 360, .985, 1.045, .010, .016, 'goma', na=48, nz=2)
caja(marco(torso(math.radians(270), 1.015, .033), (0, -1, 0)), (.10, .07, .02), 'laton', .008)
caja(marco(torso(math.radians(270), 1.015, .045), (0, -1, 0)), (.05, .03, .012), 'oscuro', .004)
for a, s, m in ((305, (.095, .12, .06), 'tela'), (333, (.085, .10, .055), 'tela'), (200, (.10, .14, .07), 'oxido')):
    q = torso(math.radians(a), .965, .045)
    G = marco(q, (q.x, q.y * 1.4, 0), (-q.y, q.x, 0))
    caja(G, s, m, .014)
    caja(G @ T(0, s[1] * .28, .008), (s[0] * 1.06, s[1] * .5, s[2] * 1.02), 'goma', .010)
    torno_([(.001, .008), (.009, .006), (.011, 0)], G @ T(0, s[1] * .1, s[2] * .52), 'laton', 10, linea=.4)

# mochila con dos tanques y el enganche del Aro
parte_('spine_04')
caja(marco((0, .285, 1.28), (0, 1, 0)), (.29, .34, .10), 'oxido', .025)
caja(marco((0, .338, 1.39), (0, 1, 0)), (.23, .07, .03), 'metal', .008)
for x in (-.18, .18):
    torno_([(.03, -.17), (.052, -.15), (.055, -.02), (.055, .14), (.045, .17), (.02, .185), (.02, .21), (.03, .215), (.03, .23)], T(x, .262, 1.24), 'laton', 22)
    for z in (1.17, 1.33):
        aro_(T(x, .262, z), .056, .008, 'oscuro', 22, 6, linea=.5)
ENGANCHE = V((0, .335, 1.22))
torno_([(.001, 0), (.075, 0), (.085, .02), (.06, .045), (.001, .05)], marco(ENGANCHE, (0, 1, 0)), 'laton', 28)
aro_(marco(ENGANCHE + V((0, .033, 0)), (0, 1, 0)), .05, .008, 'teal', 28, 6, linea=.4)

# ------------------------------------------------------------------------------------------------ piernas
for s, lado in ((1, '_l'), (-1, '_r')):
    mu, pa, pi_, bo = 'thigh' + lado, 'calf' + lado, 'foot' + lado, 'ball' + lado
    h, k, a = P(mu), P(pa), P(pi_)
    fw = P(bo) - a
    fw = V((fw.x, fw.y, 0)).normalized()
    a = V((a.x, a.y, .13))

    def pierna(p, mu=mu, pa=pa):
        if p.z > 82:
            return mezcla(mu, 'pelvis', (p.z - 82) / 16)
        return mezcla(pa, mu, (p.z - 43) / 14)
    parte_(pierna)
    tubo_([h + V((0, .02, .02)), (h + k) / 2 + V((s * .015, .01, 0)), k, (k + a) / 2 + V((0, .02, 0)), a + V((0, 0, .06))], [.118, .124, .108, .097, .107, .10, .085], 'tela', 22, pliegue=.035, semilla=s * 3, dens=8)
    for f in (.40, .52):
        aro_(marco(h + (k - h) * f + V((s * .010, .008, 0)), k - h), .125 - .004 * (f > .45), .011, 'goma', 28, 6, 1.6, linea=.5)
    parte_(mu)
    if s > 0:                                                                  # cartuchera del muslo izquierdo
        for f, m, t in ((.46, 'oxido', (.13, .17, .05)), (.36, 'goma', (.14, .06, .055))):
            caja(marco(h + (k - h) * f + V((.128 if f > .4 else .135, -.02, 0)), (1, -.15, .1), (0, 1, 0)), t, m, .012)
    parte_(lambda p, mu=mu, pa=pa: mezcla(mu, pa, .5))
    F = marco(k + fw * .078, fw + V((0, 0, .12)))
    caja(F, (.14, .17, .055), 'metal', .024)
    caja(F @ T(0, 0, .03), (.075, .10, .02), 'oxido', .008)
    parte_(lambda p, pa=pa, pi_=pi_: mezcla(pi_, pa, (p.z - 9) / 8))
    G = marco(a - V((0, 0, .03)), (k - a) * .35 + V((0, 0, .4)), fw)
    torno_([(.098, -.02), (.108, 0), (.112, .09), (.118, .16), (.122, .17), (.122, .20), (.108, .205)], G, 'goma', 26)
    aro_(marco(a + V((0, 0, .155)), (k - a) * .35 + V((0, 0, .4))), .121, .013, 'laton', 30, linea=.5)
    b = V((a.x, a.y, 0))
    punta = lambda p, pi_=pi_, bo=bo, b=b * 100, fw=fw: mezcla(pi_, bo, ((p - b).dot(fw) - 10) / 8)
    parte_(punta)
    tubo_([b - fw * .105 + V((0, 0, .075)), b - fw * .05 + V((0, 0, .083)), b + fw * .07 + V((0, 0, .078)), b + fw * .15 + V((0, 0, .076)), b + fw * .205 + V((0, 0, .052))], [.055, .085, .088, .088, .045], 'goma', 20, .82, (0, 0, 1), 5)
    tubo_([b + fw * .10 + V((0, 0, .080)), b + fw * .16 + V((0, 0, .074)), b + fw * .222 + V((0, 0, .056))], [.093, .095, .05], 'oxido', 20, .74, (0, 0, 1))
    sd = V((0, 0, 1)).cross(fw).normalized()
    for f, l in ((-.030, .16), (.139, .17)):                                   # suela en dos tramos para que doble la punta
        caja(marco(b + fw * f + V((0, 0, .018)), (0, 0, 1), sd), (.19, l, .036), 'oscuro', .012)

# ------------------------------------------------------------------------------------------------ brazos y guantes
def bola(c, r, al, semilla, peso, morfo=None):
    """Jiron de niebla. La opacidad viaja en el color de vertice (rojo) y la usa el material Niebla."""
    parte_(peso, morfo, 'Niebla')
    n, k, vs = 14, 9, []
    for i in range(1, k):
        th = pi * i / k
        for j in range(n):
            d = V((sin(th) * cos(2 * pi * j / n), sin(th) * sin(2 * pi * j / n), cos(th)))
            vs.append((d, i))
    f = lambda d: r * (1 + .30 * (.6 - 2 * abs(noise.noise(d * 1.5 + V((semilla * 3.7, 0, 0))))) + .10 * noise.noise(d * 4 + V((0, semilla, 0))))
    vs = [V(c) + d * f(d) for d, i in vs] + [V(c) + V((0, 0, z)) * f(V((0, 0, z))) for z in (1, -1)]
    fs = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(k - 2) for j in range(n)]
    A_, B_ = len(vs) - 2, len(vs) - 1
    fs += [(A_, (j + 1) % n, j) for j in range(n)] + [(B_, (k - 2) * n + j, (k - 2) * n + (j + 1) % n) for j in range(n)]
    obj(vs, fs, 'niebla', 0, opaco=al)


def jiron(eje, r0, r1, n, semilla, jit, al, peso, morfo=None):
    rnd = random.Random(semilla)
    ps = curva_(eje, 12)
    for i in range(n):
        t = i / (n - 1)
        r = r0 * (1 - t) + r1 * t
        d = V([rnd.gauss(0, 1) for _ in range(3)]).normalized()
        bola(ps[int(t * (len(ps) - 1))] + d * r * jit * rnd.uniform(.4, 1.3), r * rnd.uniform(.66, 1.05), (al[0] * (1 - t) + al[1] * t) * rnd.uniform(.8, 1), rnd.uniform(0, 99), peso, morfo)


for s, lado in ((1, '_l'), (-1, '_r')):
    bu, bl, bh = 'upperarm' + lado, 'lowerarm' + lado, 'hand' + lado
    sh, e, c = P(bu), P(bl), P(bh)
    ej, an = (e - sh).normalized(), (c - e).normalized()

    def brazo(p, a=sh * 100, b=e * 100, bu=bu, bl=bl, lado=lado):
        f = (p - a).dot(b - a) / (b - a).length_squared
        if f < .10:
            return mezcla('clavicle' + lado, bu, (f + .12) / .22)
        return mezcla(bu, bl, (f - .82) / .39)

    def ante(p, a=e * 100, b=c * 100, bu=bu, bl=bl, bh=bh):
        f = (p - a).dot(b - a) / (b - a).length_squared
        return mezcla(mezcla(bu, bl, .5 + f * 2.6), bh, (f - .86) / .2)
    parte_(brazo)
    if s < 0:
        tubo_([sh - ej * .05, sh + ej * .09, sh + ej * .20, e + an * .01], [.086, .098, .094, .086], 'tela', 22, pliegue=.035, semilla=5, dens=8)
        parte_(ante)
        tubo_([e - an * .015, e + an * .07, e + an * .16, c - an * .035], [.085, .086, .080, .058], 'tela', 22, pliegue=.03, semilla=7)
        parte_(bl)
        G = marco(e + an * .125, an)
        torno_([(.080, -.055), (.095, -.050), (.088, .05), (.074, .055)], G, 'metal', 28)
        for z, r in ((-.052, .092), (.053, .080)):
            aro_(G @ T(0, 0, z), r, .009, 'laton', 28, linea=.5)
    else:
        tubo_([sh - ej * .05, sh + ej * .09, sh + ej * .19], [.086, .098, .090, .082], 'tela', 22, pliegue=.035, semilla=9, dens=8)
        parte_(bu)
        G = marco(sh + ej * .19, ej)
        torno_([(.082, -.03), (.096, -.026), (.096, .018), (.080, .024), (.064, 0)], G, 'laton', 28)
        for i in range(5):
            caja(G @ giro(i * 1.26) @ T(.097, 0, -.004), (.014, .022, .03), 'oscuro', .004, linea=.4)
        jiron([sh + ej * .19, e + an * .02, e + an * .12, c - an * .01], .066, .052, 22, 4, .32, (1, 1), ante)
        rnd = random.Random(6)
        for i in range(5):                                                      # voluta que se escapa por el codo
            t = i / 4
            bola(e + V((s * (.02 + .05 * t), .06 + .15 * t, .02 + .09 * t * t)), .036 - .008 * t, .75 * (1 - t) + .15, rnd.uniform(0, 99), bl)
        parte_(bh)
        aro_(marco(c - an * .012, an), .056, .011, 'laton', 26, linea=.5)
    # guante: palma y dedos gruesos sobre los huesos de los dedos
    ded = {g: [P(g + '_0' + str(i) + lado) for i in (1, 2, 3)] for g in ('index', 'middle', 'ring', 'pinky', 'thumb')}
    nud = sum((ded[g][0] for g in ('index', 'middle', 'ring', 'pinky')), V()) / 4
    d = (nud - c).normalized()
    trans = (ded['index'][0] - ded['pinky'][0]).normalized()
    norm = d.cross(trans).normalized()
    dorso = norm if norm.dot(V((s, 0, 0))) > 0 else -norm
    parte_(bh)
    tubo_([c - an * .045, c - an * .005, c + d * .02], [.047, .051, .044], 'oxido', 22, .88, dorso)
    caja(marco(c.lerp(nud, .55), d, trans), (.098, .050, (nud - c).length * 1.02), 'goma', .017)
    caja(marco(c.lerp(nud, .58) + dorso * .027, d, trans), (.074, .018, .058), 'metal', .006)
    for g, ps in ded.items():
        fin = ps[2] + (ps[2] - ps[1]) * .9
        r = .0165 if g == 'thumb' else .0135 if g == 'pinky' else .015
        base = c.lerp(ps[0], .45 if g == 'thumb' else .72)

        def dedo(p, ps=[q * 100 for q in ps], g=g, bh=bh, lado=lado):
            ant = bh
            for i, (x, y) in enumerate(zip(ps, ps[1:] + [None])):
                eje = ((y - x) if y is not None else (x - ps[i - 1])).normalized()
                f = (p - x).dot(eje)
                hueso = g + '_0%d' % (i + 1) + lado
                if f < .7:
                    return mezcla(ant, hueso, (f + .7) / 1.4)
                ant = hueso
            return ant
        parte_(dedo)
        tubo_([base, ps[0], ps[1], ps[2], fin], [r * 1.02, r * 1.1, r * 1.06, r * .98, r * .72], 'goma', 12, dens=5, linea=.6)
    # hombrera
    parte_(lambda p, bu=bu, lado=lado: mezcla('clavicle' + lado, bu, .55))
    F = marco(sh + V((s * .070, 0, .016)), V((s * .80, 0, .70)), (0, 1, 0))
    if s < 0:
        torno_([(.140, -.080), (.149, -.066), (.141, -.01), (.112, .050), (.060, .084), (.001, .093)], F, 'oxido', 34)
        aro_(F @ T(0, 0, -.068), .147, .011, 'metal', 34, linea=.5)
        torno_([(.001, .016), (.02, .014), (.026, 0)], F @ T(0, 0, .088), 'laton', 14, linea=.5)
    else:
        torno_([(.112, -.07), (.117, -.06), (.108, -.01), (.082, .035), (.001, .06)], F, 'metal', 30)

# ------------------------------------------------------------------------------------------------ capa del hombro izquierdo
na, nt = 44, 22
rnd = random.Random(8)
borde = [rnd.uniform(-.03, .05) for _ in range(na + 1)]
vs = []
for capa in (0, .008):
    for i in range(nt + 1):
        for j in range(na + 1):
            t, u = i / nt, j / na
            a = math.radians(-60 + 140 * u)
            lado_ = max(0, cos(a)) ** 2
            largo = .60 - .15 * lado_ + borde[j] * max(0, (t - .75) * 4)
            cae, tope = t * largo, .205 + .03 * cos(a)
            if cae < tope:
                r, z = .165 + cae * .96, 1.555 - .030 * (cae / tope) - .085 * (cae / tope) ** 2.2
            else:
                r, z = .165 + tope * .96 + (cae - tope) * (.12 + .05 * sin(a * 2)), 1.44 - (cae - tope) * .985
            r += max(0, t - .25) * .055 * sin(u * 31 + 1.5 * sin(t * 3)) + capa + .095 * lado_ * min(1, t * 2)
            vs.append(V((r * cos(a) * 1.02, r * sin(a) * .95 + .015, z + capa)))
N = (na + 1) * (nt + 1)
q = lambda l, i, j: l * N + i * (na + 1) + j
fs, franja = [], set()
for i in range(nt):
    for j in range(na):
        if i == 17:
            franja |= {len(fs), len(fs) + 1}
        fs += [(q(0, i, j), q(0, i, j + 1), q(0, i + 1, j + 1), q(0, i + 1, j)), (q(1, i, j), q(1, i + 1, j), q(1, i + 1, j + 1), q(1, i, j + 1))]
    for j in (0, na):
        fs.append((q(0, i, j), q(1, i, j), q(1, i + 1, j), q(0, i + 1, j)))
for j in range(na):
    for i in (0, nt):
        fs.append((q(0, i, j), q(0, i, j + 1), q(1, i, j + 1), q(1, i, j)))


def capa_datos(p):
    """Angulo y caida (0 arriba, 1 en el borde) de un punto de la capa, en centimetros."""
    return atan2((p.y - 1.5) / .95, p.x / 1.02), paso(146, 98, p.z)


def peso_capa(p):
    a, f = capa_datos(p)
    brazo_ = max(0, cos(a)) ** 1.5 * paso(12, 24, p.x) * .62
    w = mezcla('spine_05', mezcla('clavicle_l', 'upperarm_l', .72), brazo_)
    if a > .35:                                                                # la espalda cuelga de la cadena con fisica
        w = mezcla(w, mezcla('manto_izq_01', 'manto_izq_02', paso(118, 104, p.z)), paso(.35, 1.0, a) * f * .55)
    return w


def morfo_capa(p):
    a, f = capa_datos(p)
    g, atras = f ** 1.4, max(0, sin(a))
    ond = 1 + .3 * sin(7 * a)
    return [(-p.x * .02 * g, -.5 * g, -.6 * g), (1.5 * g, (3 + 13 * atras) * g * ond, (2 + 9 * atras) * g * g * ond), (4 * g, 0, .8 * g), (1.0 * g * sin(5 * a), 1.4 * g * sin(5 * a + p.z * .1), 1.1 * g * sin(6 * a + 1))]


parte_(peso_capa, morfo_capa, 'Capa')
o = obj(vs, fs, 'lona')
o.data.materials.append(pintura.material('hueso'))
for i in franja:
    o.data.polygons[i].material_index = 1

# ------------------------------------------------------------------------------------------------ cuello y casco
parte_('spine_05')
torno_([(.16, 1.505), (.198, 1.52), (.205, 1.552), (.194, 1.58), (.17, 1.588), (.158, 1.578), (.158, 1.545)], T(), 'laton', 44)
torno_([(.157, 1.50), (.157, 1.522), (.001, 1.524)], T(), 'oscuro', 32, linea=0)
for i in range(5):                                                              # al agachar la cabeza asoma niebla, no un hueco
    bola((.055 * cos(i * 1.26), .055 * sin(i * 1.26), 1.565), .062, .9, i * 7, lambda p: mezcla('spine_05', 'head', .5))
parte_('spine_05')
for i in range(8):
    a = i * pi / 4 + .39
    caja(T(.201 * cos(a), .201 * sin(a), 1.549) @ giro(a), (.018, .034, .04), 'oscuro', .005, linea=.4)
parte_('head')
CASCO = T(0, 0, 1.585)
torno_([(.15, -.01), (.175, 0), (.198, .03), (.212, .09), (.214, .17), (.205, .235), (.178, .285), (.13, .315), (.06, .328), (.001, .33)], CASCO @ Mt.Diagonal((1, 1.02, 1, 1)), 'metal', 52)
aro_(CASCO @ T(0, 0, .055), .208, .012, 'laton', 52, linea=.5)
aro_(CASCO @ T(0, 0, .268), .193, .010, 'laton', 52, linea=.5)
VISOR = CASCO @ marco((-.012, -.175, .165), (-.06, -1, .03))
torno_([(.128, -.03), (.146, 0), (.148, .040), (.136, .058), (.120, .058), (.113, .044), (.113, 0)], VISOR, 'laton', 44)
torno_([(.114, .028), (.105, .034), (.07, .046), (.03, .052), (.001, .053)], VISOR, 'cristal', 40, linea=0)
for i in range(8):
    torno_([(.001, .012), (.008, .010), (.011, 0)], VISOR @ giro(i * pi / 4 + .2) @ T(.136, 0, .054), 'oscuro', 6, linea=.3)
for i in range(12):
    caja(VISOR @ T(0, 0, .047) @ giro(i * pi / 6) @ T(.099), (.014 if i % 3 else .022, .005, .004), 'teal', 0, linea=0)
for ps in (((.03, .10), (.045, .062), (.036, .045), (.062, .02)), ((.045, .062), (.072, .055), (.088, .066)), ((.036, .045), (.016, .040))):
    tubo_([VISOR @ V((x, y, .049 - (x * x + y * y) * .9)) for x, y in ps], [.0022, .002, .0006], 'hueso', 5, dens=1, linea=0)
for s in (1, -1):
    torno_([(.052, -.03), (.055, 0), (.05, .03), (.03, .036)], CASCO @ marco((s * .212, 0, .155), (s, 0, 0)), 'oxido', 24)
tubo_([CASCO @ V(p) for p in ((-.19, .06, .20), (-.235, .07, .26), (-.235, .08, .38), (-.262, .09, .45))], [.007, .006, .005, .004], 'oscuro', 8, dens=5, linea=.6)
torno_([(.001, -.016), (.012, -.01), (.016, 0), (.012, .01), (.001, .016)], CASCO @ T(-.264, .09, .462), 'ambar', 14, linea=.5)
F = CASCO @ marco((.075, .10, .285), (.35, .55, .8))
torno_([(.075, -.02), (.088, 0), (.082, .02), (.066, .022), (.06, 0)], F, 'oscuro', 11)
ESTELA = [CASCO @ V(p) for p in ((.066, .105, .305), (.05, .24, .42), (.10, .36, .47), (.17, .50, .57), (.29, .62, .63))]


def morfo_estela(p):
    g = max(0, min(1, (p - ESTELA[0] * 100).length / 62)) ** 1.3
    return [(-6 * g, -12 * g, 7 * g), (-9 * g, 20 * g, -20 * g), (12 * g, 0, 0), (5 * g * sin(p.z * .12), 0, 5 * g * sin(p.y * .13))]


jiron(ESTELA, .074, .150, 32, 2, .55, (1, .10), 'head', morfo_estela)

# ------------------------------------------------------------------------------------------------ el Aro, el portal y la aguja
def mitad(z):
    """Un anillo de un metro. Los dos encajan espalda con espalda y cerrados forman el Aro."""
    R, G = .5, T(0, 0, z)
    torno_([(R - .062, -.013), (R - .022, -.0155), (R - .008, -.009), (R + .032, 0), (R - .008, .009), (R - .022, .0155), (R - .062, .013)], G, 'metal', 72, True)
    torno_([(R - .007, -.0082), (R + .033, 0), (R - .007, .0082)], G, 'filo', 72, True, linea=0)
    aro_(G, R - .062, .010, 'laton', 72, 8, 1.7, linea=.4)
    for i in range(4):
        caja(G @ giro(pi / 4 + i * pi / 2) @ T(R - .045), (.06, .10, .046), 'oxido', .008)
    for i in range(12):
        if i % 3 != 1:
            caja(G @ giro(i * pi / 6 + pi / 12) @ T(R - .042), (.016, .045, .036), 'teal', .004, linea=.4)
    for a in (pi / 2, -pi / 2):
        F, w = G @ giro(a), .34
        fuera = [F @ V(((R - .055) * cos(t), (R - .055) * sin(t), 0)) for t in (-w, w)]
        tubo_([fuera[0]] + [F @ V((R - .125, y, 0)) for y in (-.095, 0, .095)] + [fuera[1]], [.0145] * 4, 'oscuro', 12, linea=.6)
        tubo_([F @ V((R - .125, y, 0)) for y in (-.075, 0, .075)], [.0155 if z else .02] * 2, 'oxido', 14, pliegue=.03, linea=.6)


parte_('root', None, 'AroMitad')
mitad(0)
parte_('root', None, 'Aro')
mitad(.0165)
mitad(-.0165)
parte_('root', None, 'Aguja')                                                   # apunta a +Y y gira sobre su Z
for pts, m in (([(-.021, 0), (.021, 0), (0, .082)], 'hueso'), ([(-.021, 0), (0, -.074), (.021, 0)], 'teal')):
    obj([V((x, y, z)) for z in (0, .004) for x, y in pts], [(2, 1, 0), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], m, 0)
torno_([(.001, .012), (.012, .009), (.015, 0)], T(), 'oscuro', 16, linea=0)

# ------------------------------------------------------------------------------------------------ armado
EVAL = pintura.reunir(PIEZAS, D)


def malla_de(grupos):
    global M, parte
    M = Malla()
    M.niebla = []
    M.morfo = {}
    for g, pz in EVAL:
        if g not in grupos:
            continue
        parte = g
        ini = len(M.v)
        for p, n in zip(pz['v'], pz['n']):
            i = M.vert(V(p) * 100, pz['peso'], n, 0., pz['linea'])
            if pz['morfo']:
                M.morfo[i] = pz['morfo']
        M.f += [tuple(ini + i for i in f) for f in pz['f']]
        M.uv += pz['uv']
        M.niebla += [int(g == 'Niebla')] * len(pz['f'])
        if g == 'Niebla':
            for i in range(ini, len(M.v)):
                M.dentro[i] = pz['opaco']
    return M


def morphs(i, p):
    """Caida, Vuelo, Sesgo y Onda: los mueve UKitFilo::MoverManto, igual que en Filo y Archer."""
    return M.morfo[i](V(p)) if i in M.morfo else None


ob = armar('SKM_Vado', malla_de(('Cuerpo', 'Capa', 'Niebla')))
# la niebla no se oscurece por contacto: su rojo de vertice es la opacidad
c = ob.data.color_attributes['AO']
nb = {v for f, z in zip(M.f, M.niebla) if z for v in f}
for i in nb:
    c.data[i].color = (M.dentro[i], 0, 0, 1)
bpy.ops.object.select_all(action='DESELECT')
exporta(ob, 'SKM_Vado.fbx')
SUELTAS = {}
for g, nombre in (('Aro', 'SM_VadoAro'), ('AroMitad', 'SM_VadoAroMitad'), ('Aguja', 'SM_VadoAguja')):
    o = armar(nombre, malla_de((g,)), con_ao=g != 'Aguja', con_morphs=False)
    SUELTAS[g] = o
M = Malla()
parte = 'Portal'
for i in range(64):
    M.vert((44.0 * cos(2 * pi * i / 64), 44.0 * sin(2 * pi * i / 64), 0), 'root', (0, 0, 1), 0., 0.)
M.f, M.niebla = [tuple(range(64))], [0]
M.uv = [(.5 + .5 * cos(2 * pi * i / 64), .5 + .5 * sin(2 * pi * i / 64)) for i in range(64)]
SUELTAS['Portal'] = armar('SM_VadoPortal', M, con_ao=False, con_morphs=False)
for o in SUELTAS.values():
    o.parent = None
    o.modifiers.clear()
    o.vertex_groups.clear()
    for k in range(len(o.data.materials) - 1, -1, -1):                          # solo las ranuras que usa
        if not any(p.material_index == k for p in o.data.polygons):
            o.data.materials.pop(index=k)
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=str(D / (o.name + '.fbx')), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=False, bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
print('VISOR', [[round(x, 4) for x in r] for r in VISOR @ T(0, 0, .057)])
pintura.estudio(D, A, ob, SUELTAS, VISOR @ T(0, 0, .057), ENGANCHE)
print('VADO_OK')
