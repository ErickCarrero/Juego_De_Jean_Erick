"""Giro en Blender: una tormenta unida por bobinas de cobre y armadura de templo, sobre el esqueleto de Filo, Archer y Vado.

    python Arte/Giro/giro.py        (con el paquete bpy; o blender -b --factory-startup --python-exit-code 1 -P)

Cifras en metros: X a su izquierda, -Y hacia delante, Z arriba. Las herramientas de modelado salen de Arte/Vado/vado.py y,
a traves de el, la oclusion, la tinta y la exportacion de Arte/Ronin/ronin.py. Comparar siempre con Giro_lamina.jpg.

Escribe SKM_Giro.fbx, SM_GiroVara.fbx, SM_GiroTambor.fbx, las tres texturas y Giro.blend.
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


# ------------------------------------------------------------------------------------------------ torso y cintura abierta
pecho = lambda p: mezcla('spine_04', 'spine_05', paso(124, 146, p.z))
parte_(pecho)
tronco(1.155, 1.51, 14, 'grafito')
parte_('pelvis')
tronco(.84, 1.0, 6, 'azul')
parte_(spine)
tubo_([(0, -.012, 1.02), (0, -.012, 1.12), (0, -.012, 1.23)], [.037] * 3, 'luz', 14, dens=3, linea=0)
for i in range(4):
    aro_(T(0, -.012, 1.052 + i * .045), .062 - .004 * (i in (1, 2)), .013, 'cobre', 28, linea=.6)
for i in range(5):
    a = i * 1.257 + .5
    rayo([(.121 * cos(a), .093 * sin(a) - .012, 1.024), (.107 * cos(a + .5), .088 * sin(a + .5) - .012, 1.112), (.116 * cos(a + .9), .093 * sin(a + .9) - .012, 1.217)], .0048, i + 90, .028, 5, 0, spine)
parte_(pecho)
chapa(196, 344, 1.20, 1.455, .010, .022, 'amarillo', 30, 9, .055)
chapa(20, 160, 1.17, 1.46, .010, .022, 'amarillo', 26, 9, .05)
chapa(186, 354, 1.163, 1.195, .010, .016, 'cobre', 30, 2)
chapa(6, 174, 1.140, 1.17, .010, .016, 'cobre', 30, 2)
zz = [(243, 1.455), (262, 1.365), (252, 1.352), (283, 1.262), (272, 1.250), (292, 1.185)]
for w, sale, m in ((.024, .031, 'grafito'), (.0118, .040, 'luz')):
    p = [torso(a, z, sale) for a, z in zz]
    q = [p[0].lerp(p[1], t / 4) for t in range(4)] + [p[1], p[2]] + [p[2].lerp(p[3], t / 4) for t in range(1, 4)] + [p[3], p[4]] + [p[4].lerp(p[5], t / 3) for t in range(1, 4)]
    tubo_(q, [w * (.9 if i < len(q) - 2 else .5) for i in range(len(q))], m, 8, .5 if m == 'grafito' else .8, dens=1, linea=.5 if m == 'grafito' else 0)
for a, z in ((206, 1.42), (334, 1.42), (212, 1.235), (328, 1.235)):
    q = torso(a, z, .032)
    torno_([(.001, .012), (.010, .009), (.013, 0)], marco(q, (q.x, q.y * 1.3, 0)), 'cobre', 10, linea=.4)
parte_('spine_05')
torno_([(.088, 1.52), (.140, 1.54), (.153, 1.585), (.140, 1.62), (.119, 1.615), (.107, 1.55)], Mt.Diagonal((1, .95, 1, 1)), 'cuerda', 36)
parte_(lambda p: mezcla('spine_05', 'head', paso(156, 166, p.z)))
tubo_([(0, 0, 1.54), (0, -.005, 1.60), (0, -.01, 1.67)], [.066, .062, .058], 'grafito', 16, dens=3)
F = marco((0, .150, 1.415), (0, 1, 0))
parte_(pecho)
torno_([(.056, -.02), (.080, 0), (.070, .04), (.038, .055), (.001, .055)], F, 'cobre', 24)
torno_([(.001, .055), (.036, .055), (.030, .060), (.001, .061)], F, 'luz', 20, linea=0)

# soga trenzada, cintas en zigzag
parte_('pelvis')
for k in (0, 1):
    q = []
    for i in range(41):
        a, f = 2 * pi * i / 40, i * pi * 14 / 40 + k * pi
        q.append(torso(math.degrees(a), .945, .030) + V((0, 0, .021 * sin(f))) + V((cos(a), sin(a), 0)) * .014 * cos(f))
    tubo_(q, [.024] * 3, 'cuerda', 9, dens=2)


def falda(p):
    """La tela de la cadera acompana a los muslos sin partirse en el centro."""
    f = paso(96, 60, p.z) * .55
    d = paso(-9, 9, p.x)
    return mezcla('pelvis', mezcla('thigh_r', 'thigh_l', d), f)


def morfo_falda(p):
    g = paso(96, 32, p.z) ** 1.4
    s = 1 if p.y > 0 else -.35
    ond = 1 + .3 * sin(p.x * .3)
    return [(0, -.8 * g * s, -1.2 * g), (0, 20 * g * max(s, -.1) * ond, (12 if s > 0 else 3) * g * g * ond), (6 * g, 0, .8 * g), (1.2 * g * sin(p.x * .3 + p.z * .1), 1.8 * g * sin(p.x * .25 + p.z * .12), 0)]


for a in (222, 250, 290, 318):
    q = torso(a, .93, .062)
    o = V((q.x, q.y, 0)).normalized()
    t, s = V((-o.y, o.x, 0)), .75 if a in (222, 318) else 1
    for i in range(3):
        parte_(falda, morfo_falda)
        caja(marco(q + t * .028 * i - V((0, 0, (.026 + .058 * i) * s)) + o * (.004 + .002 * i), o, t), (.034, .064 * s, .005), 'cuerda', 0, linea=.4)


def pano(eje, w0, w1, semilla, abre=0.):
    """Pano con dobleces, franja encendida y borde quemado en picos."""
    C = curva_(eje, 6)
    n, K, rnd = len(C), 14, random.Random(semilla)
    pico = [rnd.uniform(-.02, .03) - (.055 if j % 3 == 1 else 0) for j in range(K + 1)]
    vs = []
    for capa in (0, .007):
        for i, c in enumerate(C):
            t = i / (n - 1)
            d = (C[min(i + 1, n - 1)] - C[max(i - 1, 0)]).normalized()
            nn = d.cross(V((1, 0, 0))).normalized()
            for j in range(K + 1):
                u = j / K - .5
                vs.append(c + V((u * (w0 + (w1 - w0) * t), 0, 0)) + nn * (.030 * t * sin(u * 17 + semilla + t * 2.5) + capa) + d * pico[j] * max(0, (t - .72) / .28))
    N = (K + 1) * n
    q = lambda l, i, j: l * N + i * (K + 1) + j
    fs, luz_ = [], set()
    for i in range(n - 1):
        if i in (n - 7, n - 6) or i >= n - 4:
            luz_ |= set(range(len(fs), len(fs) + 2 * K + 2))
        for j in range(K):
            fs += [(q(0, i, j), q(0, i + 1, j), q(0, i + 1, j + 1), q(0, i, j + 1)), (q(1, i, j), q(1, i, j + 1), q(1, i + 1, j + 1), q(1, i + 1, j))]
        fs += [(q(0, i, j), q(1, i, j), q(1, i + 1, j), q(0, i + 1, j)) for j in (0, K)]
    for j in range(K):
        fs += [(q(0, i, j), q(0, i, j + 1), q(1, i, j + 1), q(1, i, j)) for i in (0, n - 1)]
    parte_(falda, morfo_falda)
    o = obj(vs, fs, 'azul')
    o.data.materials.append(pintura.material('luz'))
    for i in luz_:
        o.data.polygons[i].material_index = 1


pano([(0, -.150, .97), (0, -.185, .81), (0, -.190, .62), (0, -.170, .43)], .19, .215, 2)
for s in (-1, 1):
    pano([(s * (.080 + .045 * i), y + (.018 * i if s > 0 else 0), z + (.03 * i if s > 0 else 0)) for i, (y, z) in enumerate(((.115, .98), (.168, .81), (.225, .57), (.31, .32)))], .178, .197, 6 + s)

# ------------------------------------------------------------------------------------------------ piernas
for s, lado in ((1, '_l'), (-1, '_r')):
    mu, pa, pi_, bo = 'thigh' + lado, 'calf' + lado, 'foot' + lado, 'ball' + lado
    h, k, a = P(mu), P(pa), P(pi_)
    fw = P(bo) - a
    fw = V((fw.x, fw.y, 0)).normalized()
    a = V((a.x, a.y, .13))
    ax, sh_ = (k - h).normalized(), (a - k).normalized()

    def pierna(p, mu=mu, pa=pa):
        if p.z > 82:
            return mezcla(mu, 'pelvis', (p.z - 82) / 16)
        return mezcla(pa, mu, (p.z - 44) / 12)
    parte_(pierna)
    tubo_([h + V((-s * .010, .012, .03)), h * .65 + k * .35 + V((s * .012, .006, 0)), h * .25 + k * .75 + V((s * .008, 0, 0)), k - ax * .035, k], [.100, .119, .116, .082, .056], 'azul', 24, pliegue=.045, semilla=s * 3, dens=6)
    aro_(marco(k - ax * .028, ax), .080, .012, 'cuerda', 26, 6, linea=.6)
    parte_(lambda p, mu=mu, pa=pa: mezcla(mu, pa, .5))
    fr = (V((0, -1, 0)) - sh_ * V((0, -1, 0)).dot(sh_)).normalized()
    torno_([(.043, -.02), (.057, -.012), (.053, .018), (.028, .032), (.001, .034)], marco(k + fr * .050, fr + V((0, 0, .1))), 'cobre', 22)
    parte_(pa)
    tubo_([k + sh_ * .01, k * .5 + a * .5, a], [.050, .046, .044], 'grafito', 14, dens=3)
    G = marco(k * .42 + a * .58 + V((0, .004, 0)), -sh_, fr)
    torno_([(.049, -.150), (.062, -.140), (.064, -.09), (.085, .0), (.089, .06), (.085, .108), (.077, .124), (.058, .127)], G, 'amarillo', 28)
    aro_(G @ T(0, 0, -.137), .062, .0105, 'cobre', 26, 6, linea=.6)
    aro_(G @ T(0, 0, .110), .086, .0115, 'cobre', 28, 6, linea=.6)
    rayito(marco(G @ V((.0875, 0, 0)), G.to_3x3() @ V((1, 0, -.10)), G.to_3x3() @ V((0, 1, 0))), .052, 'luz')
    zigzag([G @ V(q) for q in ((-.070, 0, -.06), (-.143, 0, 0), (-.125, 0, .045), (-.205, 0, .15))], .024, 'amarillo', G.to_3x3() @ V((0, 1, 0)))
    b = V((a.x, a.y, 0))
    punta = lambda p, pi_=pi_, bo=bo, b=b * 100, fw=fw: mezcla(pi_, bo, ((p - b).dot(fw) - 10) / 8)
    parte_(lambda p, pa=pa, pi_=pi_: mezcla(pi_, pa, (p.z - 10) / 7))
    torno_([(.052, -.07), (.066, -.04), (.064, .0), (.054, .03), (.044, .045)], T(a.x, a.y, .13), 'grafito', 20)
    parte_(punta)
    z = V((0, 0, 1))
    tubo_([b - fw * .092 + z * .070, b - fw * .04 + z * .080, b + fw * .07 + z * .072, b + fw * .15 + z * .060, b + fw * .205 + z * .046], [.048, .074, .073, .070, .032], 'grafito', 18, .80, (0, 0, 1), 5)
    tubo_([b + fw * .09 + z * .073, b + fw * .155 + z * .066, b + fw * .225 + z * .048], [.079, .079, .034], 'amarillo', 18, .78, (0, 0, 1))
    sd = z.cross(fw).normalized()
    for f, l in ((-.022, .16), (.135, .165)):                                   # suela en dos tramos para que doble la punta
        caja(marco(b + fw * f + z * .015, z, sd), (.140, l, .030), 'cuerda', .010)
        caja(marco(b + fw * f + z * .018, z, sd), (.145, l * .62, .009), 'luz', 0, linea=0)
    w = lambda p, mu=mu, pa=pa: mezcla(pa, mu, (p.z - 44) / 12)
    chispa(h, k, .122, s + 11, .0045, .8, w)
    chispa(k, a, .094, s + 16, .0045, .8, pa)

# ------------------------------------------------------------------------------------------------ brazos: codo de puro rayo y guantelete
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
    m, q = sh.lerp(e, .70), e.lerp(c, .26)
    parte_(brazo)
    tubo_([sh - ej * .06, sh, m], [.068, .073, .057], 'grafito', 22)
    parte_(bu)
    torno_([(.050, -.03), (.068, -.024), (.068, .016), (.053, .024), (.03, .014)], marco(m, ej), 'cobre', 24)
    parte_(codo)
    tubo_([m, e, q], [.034, .038, .034], 'luz', 14, linea=0, dens=5)
    parte_(codo, None, 'Rayo')
    tubo_([m, e, q], [.050, .057, .050], 'rayo', 14, linea=0, dens=5, opaco=0.)
    for i in range(4):
        chispa(m, q, .049, i * 7 + s + 20, .0042, 1., codo)
    parte_(bl)
    G = marco(e.lerp(c, .60), an)
    torno_([(.048, -.092), (.085, -.080), (.087, -.055), (.073, .045), (.060, .058), (.04, .052)], G, 'amarillo', 28)
    for i in range(4):
        aro_(G @ T(0, 0, -.045 + i * .026), .087 - .0055 * i, .0098, 'cobre', 26, 6, linea=.5)
    aro_(G @ T(0, 0, -.081), .079, .0095, 'cuerda', 26, 6, linea=.5)
    # guante sobre los huesos de los dedos
    ded = {g: [P(g + '_0' + str(i) + lado) for i in (1, 2, 3)] for g in ('index', 'middle', 'ring', 'pinky', 'thumb')}
    nud = sum((ded[g][0] for g in ('index', 'middle', 'ring', 'pinky')), V()) / 4
    d = (nud - c).normalized()
    trans = (ded['index'][0] - ded['pinky'][0]).normalized()
    norm = d.cross(trans).normalized()
    dorso = norm if norm.dot(V((s, 0, 0))) > 0 else -norm
    parte_(bh)
    tubo_([c - an * .045, c - an * .005, c + d * .02], [.044, .048, .041], 'cobre', 18, .88, dorso)
    caja(marco(c.lerp(nud, .55), d, trans), (.092, .046, (nud - c).length * 1.02), 'grafito', .016)
    caja(marco(c.lerp(nud, .58) + dorso * .025, d, trans), (.070, .018, .056), 'amarillo', .006)
    exec(compile('if 1:\n' + VSRC[VSRC.index('    for g, ps in ded.items():'):VSRC.index('    # hombrera')].replace("'goma'", "'grafito'"), 'dedos', 'exec'))
    medio = sum((ded[g][1] for g in ('index', 'middle', 'ring', 'pinky')), V()) / 4
    VARAS[bh] = marco(nud.lerp(medio, .35) - dorso * .030, trans, dorso)
    # hombreras: domo con bobina a la derecha, tres laminas a la izquierda
    parte_(lambda p, bu=bu, lado=lado: mezcla('clavicle' + lado, bu, .55))
    C = marco(sh + V((s * .040, -.006, .028)), (s * .85, 0, .62), (0, 1, 0))
    if s < 0:
        torno_([(.120, -.080), (.132, -.066), (.123, -.01), (.093, .043), (.048, .068), (.001, .076)], C, 'amarillo', 34)
        aro_(C @ T(0, 0, -.070), .129, .012, 'cobre', 34, linea=.7)
        aro_(C @ T(0, 0, .038), .095, .0095, 'cobre', 30, linea=.6)
        torno_([(.048, .062), (.043, .085), (.001, .089)], C, 'luz', 20, linea=.5)
    else:
        for i in range(3):
            torno_([(.106 - .012 * i, -.080 + .043 * i), (.116 - .012 * i, -.070 + .043 * i), (.095 - .012 * i, -.018 + .043 * i), (.066 - .010 * i, -.009 + .043 * i)], C, ('grafito', 'amarillo', 'grafito')[i], 30)
        torno_([(.071, .048), (.048, .071), (.001, .080)], C, 'cobre', 24)

# ------------------------------------------------------------------------------------------------ yelmo
CAB = T(0, -.022, 1.735)
gs = lambda x, s: exp(-(x / s) ** 2)


def yel(a, b, sale=0.):
    """Gota afilada con quilla. a: azimut desde el frente; b: elevacion."""
    x, y, z = sin(a) * cos(b), -cos(a) * cos(b), sin(b)
    p = V((x * .118, y * (.135 if y < 0 else .165), z * (.150 if z > 0 else .165)))
    if z < 0:
        p.x *= 1 - .48 * (-z) ** 1.3
        p.y *= 1 - (.06 if y < 0 else .40) * (-z) ** 1.3
    if cos(a) > 0:
        p.y -= .040 * gs(a, .42) * cos(b) + .018 * gs(a, .10) * cos(b)
    if y > 0:
        p.z += .09 * y * y
    return CAB @ (p + V((x / .118, y / .15, z / .15)).normalized() * sale)


def parche(a0, a1, forma, sale, grueso, m, na=24, nb=8, **k):
    vs = []
    for o in (sale, sale + grueso):
        for i in range(nb + 1):
            for j in range(na + 1):
                b0, b1 = forma(j / na) if callable(forma) else forma
                vs.append(yel(a0 + (a1 - a0) * j / na, b0 + (b1 - b0) * i / nb, o))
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
n, k = 40, 22
vs = [yel(2 * pi * j / n, -pi / 2 + pi * i / k) for i in range(1, k) for j in range(n)] + [yel(0, -pi / 2), yel(0, pi / 2)]
obj(vs, [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(k - 2) for j in range(n)]
    + [((k - 1) * n, (j + 1) % n, j) for j in range(n)] + [((k - 1) * n + 1, (k - 2) * n + j, (k - 2) * n + (j + 1) % n) for j in range(n)], 'grafito')
boca = lambda u: (-.52 + .42 * abs(2 * u - 1) ** 1.2, .10 + .26 * abs(2 * u - 1) ** 1.3)
parche(-1.12, 1.12, boca, .004, .004, 'oscuro', 32, 5, linea=0)
cara = []
for a, y in ((-1.0, 0), (-.70, 0), (-.56, -.35), (-.42, 1), (-.28, -.55), (-.17, 0), (.17, 0), (.28, -.55), (.42, 1), (.56, -.35), (.70, 0), (1.0, 0)):
    cara.append(yel(a, sum(boca((a + 1.12) / 2.24)) / 2 + .01 + .11 * y, .017))
tubo_(cara, [.004] + [.0105] * 10 + [.004], 'luz', 7, dens=1, linea=0)
parte_('head', None, 'Rayo')
tubo_(cara, [.008] + [.020] * 10 + [.008], 'rayo', 7, dens=1, linea=0, opaco=0.)
parte_('head')
parche(-1.25, 1.25, lambda u: (.13 + .29 * abs(2 * u - 1) ** 1.25, 1.50), .002, .016, 'amarillo', 36, 10)
for s in (-1, 1):
    parche(s * .16, s * 1.30, lambda u: (-1.02 + .42 * u, -.56 + .44 * (u * .87 + .14) ** 1.2), .002, .016, 'amarillo', 16, 6)
parche(-.14, .14, (.17, 1.45), .018, .014, 'cuerda', 6, 12)
parche(-.11, .11, (-1.05, -.60), .002, .024, 'grafito', 5, 5)
for s in (-1, 1):
    c = CAB @ V((s * .112, .01, .03))
    F = marco(c, (s, 0, .05))
    torno_([(.050, -.02), (.056, 0), (.050, .022), (.03, .028), (.001, .028)], F, 'cobre', 24)
    torno_([(.001, .031), (.026, .030), (.030, .022)], F, 'luz', 18, linea=.3)
    zigzag([c + V(q) for q in ((s * .01, 0, .02), (s * .115, .04, .10), (s * .085, .07, .17), (s * .20, .13, .285), (s * .17, .16, .34), (s * .235, .22, .47))], .029, 'amarillo', (0, 1, .3), 1.)
ESTELA = [CAB @ V(p) for p in ((0, .07, .10), (0, .17, .15), (0, .30, .20), (.02, .42, .27), (0, .52, .40))]


def morfo_estela(p):
    g = max(0, min(1, (p - ESTELA[0] * 100).length / 58)) ** 1.3
    return [(0, -10 * g, 8 * g), (0, 26 * g, -24 * g), (12 * g, 0, 0), (5 * g * sin(p.z * .12), 0, 5 * g * sin(p.y * .13))]


jiron(ESTELA, .100, .118, 36, 4, .6, (1, .5), 'head', morfo_estela)
ACTUAL['morfo'] = None
for i in range(3):
    rayo([ESTELA[0] + V((0, 0, .03 * i)), ESTELA[2] + V((.05 * (i - 1), 0, .05)), ESTELA[4] + V((.09 * (i - 1), .03, .05 * i))], .0060, i + 50, .05, 7, 1, 'head', morfo_estela)

# ------------------------------------------------------------------------------------------------ arco con los seis tambores
parte_('spine_04')
C, R = marco((0, .285, 1.456), (0, 1, .06)), .565
en = lambda g, r=R: C @ V((r * sin(math.radians(g)), r * cos(math.radians(g)), 0))
DE_TAMBOR = []
for s in (-1, 1):
    tubo_([C @ V((0, -.09, -.05)), C @ V((s * .19, -.17, -.02)), en(s * 118, .47)], [.019, .016, .014], 'grafito', 12, linea=.7)
    tubo_([en(s * g, .46) for g in range(24, 124, 8)], [.0125] * 3, 'grafito', 10, dens=2, linea=.7)
    for i, g in enumerate((112, 72, 32)):
        p = en(s * g)
        u = p - en(s * g, .4)
        tubo_([en(s * g, .45), en(s * g, .49)], [.017] * 2, 'cobre', 10, dens=2, linea=.6)
        F = marco(p, V((0, -1, 0)) + u * .6)
        DE_TAMBOR.append(F)
        tambor(F, i * 2 + (1 if s < 0 else 2))
for s in (-1, 1):
    for a, b in ((112, 72), (72, 32)):
        rayo([en(s * a, .625), en(s * (a + b) / 2, .68), en(s * b, .625)], .0052, a + s + 60, .042, 6, 1, 'spine_04')
rayo([en(-32, .605), en(-10, .68), en(10, .68), en(32, .605)], .0052, 77, .045, 8, 1, 'spine_04')

# ------------------------------------------------------------------------------------------------ vara y tambor sueltos
parte_('root', None, 'Vara')                                                    # pararrayos corto, punta a +Z, origen en el puno
tubo_([(0, 0, -.19), (0, 0, 0), (0, 0, .285)], [.0165, .0155, .0145], 'grafito', 14)
for z in (-.07, -.035, 0, .035, .07):
    aro_(T(0, 0, z), .0165, .005, 'cuerda', 14, 6, linea=.4)
torno_([(.001, -.224), (.017, -.214), (.025, -.195), (.017, -.176), (.001, -.17)], T(), 'cobre', 16)
for i in range(6):
    aro_(T(0, 0, .143 + i * .021), .023 + .0019 * i, .0086, 'cobre', 18, 6, linea=.5)
torno_([(.019, .271), (.048, .281), (.053, .295), (.048, .309), (.019, .318)], T(), 'amarillo', 22)
torno_([(.021, .314), (.029, .342), (.019, .447), (.001, .570)], T(), 'luz', 4, linea=.7)
for a in (0, pi):
    zigzag([giro(a) @ V(q) for q in ((.029, 0, .295), (.081, 0, .342), (.062, 0, .38), (.095, 0, .466))], .0125, 'amarillo', (0, 1, 0), .6)
parte_('root', None, 'Tambor')                                                  # para lanzarlo o rodear al enemigo
tambor(T(), 1)

# ------------------------------------------------------------------------------------------------ armado
EVAL = pintura.reunir(PIEZAS, D)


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
    return M


def morphs(i, p):
    """Caida, Vuelo, Sesgo y Onda: los mueve UKitFilo::MoverManto, igual que en los demas."""
    return M.morfo[i](V(p)) if i in M.morfo else None


ob = armar('SKM_Giro', malla_de(('Cuerpo', 'Niebla', 'Rayo')))
# niebla y rayo no se oscurecen por contacto: su rojo de vertice es opacidad o nucleo
c = ob.data.color_attributes['AO']
for i in {v for f, z in zip(M.f, M.niebla) if z for v in f}:
    c.data[i].color = (M.dentro[i], 0, 0, 1)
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
    bpy.ops.export_scene.fbx(filepath=str(D / (o.name + '.fbx')), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=False, bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
for h, w in VARAS.items():
    print('VARA', h, [[round(x, 4) for x in r] for r in w])
for i, w in enumerate(DE_TAMBOR):
    print('TAMBOR', i, [[round(x, 4) for x in r] for r in w])
pintura.estudio(D, A, ob, SUELTAS, VARAS)
print('GIRO_OK')
