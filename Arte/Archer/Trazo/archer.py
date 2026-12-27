"""Archer en Blender con el mismo acabado que Filo: tela dibujada, normales limpias y linea de tinta.

    blender -b --factory-startup --python-exit-code 1 -P Arte/Archer/Trazo/archer.py

Usa los ayudantes de Arte/Ronin/ronin.py (malla, telas, segunda piel) con el atlas de atlas_archer.py. El esqueleto sale
de Arte/Archer/Tormenta/SKM_EclipseViento.fbx, con los huesos de fisica de la capa (manto_*) y de las cintas (lazo_*).
Escribe SKM_EclipseViento.fbx y Archer.blend en esta carpeta.
"""
import sys
from pathlib import Path
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI))
import trazos_archer
SRC = (trazos_archer.RONIN / 'ronin.py').read_text(encoding='utf-8')


def trozo(a, b, *cambios):
    """Parte de ronin.py entre dos marcas, con los cambios de Archer."""
    s = SRC[SRC.index(a) if a else 0:SRC.index(b, SRC.index(a) if a else 0)]
    for x, y in cambios:
        assert x in s, x
        s = s.replace(x, y)
    return compile(s, 'ronin:' + (a or 'inicio')[:24], 'exec')


__file__ = str(trazos_archer.RONIN / 'ronin.py')
RAYA = '# ' + '-' * 96 + ' '
exec(trozo('', RAYA + 'piernas', ("D.parent / 'Filo/Equipo/SKM_Filo_Cuerpo.fbx'", "D.parent / 'Archer/Tormenta/SKM_EclipseViento.fbx'")))
D = AQUI
exec(trozo('def fundir(', 'def lazo('))
exec(trozo('def tira(', 'for ps, an in [([(-16'))
PERFIL = [(39, 29.5, 22.5, .66), (45, 28.5, 22, .66), (54, 27, 21.2, .62), (63, 25.6, 20.4, .58), (75, 23.8, 18.8, .52), (86, 21.8, 17.2, .45), (96, 19.8, 15.4, .36), (106, 17.4, 13.6, .26)]
_z = np.array([q[0] for q in PERFIL], float)


def placa(celda, w, lugar, nu, nv, grosor=.7, beta=.35, linea=1., aro=True):
    """Chapa con canto. lugar(u, v) -> punto, normal; u de lado a lado y v de arriba abajo."""
    pts = [[lugar(i / (nu - 1), j / (nv - 1)) for i in range(nu)] for j in range(nv)]
    ids = rejilla([[p for p, n in f] for f in pts], celda, w, False, False, lambda j, i: (i / (nu - 1), j / (nv - 1)), [[n for p, n in f] for f in pts], beta, linea)
    vu = [(0, i) for i in range(nu)] + [(j, nu - 1) for j in range(1, nv)] + [(nv - 1, i) for i in range(nu - 2, -1, -1)] + [(j, 0) for j in range(nv - 2, 0, -1)]
    cen = sum((pts[j][i][0] for j, i in vu), V()) / len(vu)
    dentro = []
    for j, i in vu:
        p, n = pts[j][i]
        fuera = (p - cen)
        fuera = (fuera - n * fuera.dot(n)).normalized()
        dentro.append(M.vert(p - n * grosor, w, fuera, .3, linea * .6, .3))
    for a in range(len(vu)):
        b = (a + 1) % len(vu)
        M.cara([ids[vu[a][0]][vu[a][1]], dentro[a], dentro[b], ids[vu[b][0]][vu[b][1]]], [(.01, .3), (.01, .3), (.01, .34), (.01, .34)], celda)
    return ids


# ------------------------------------------------------------------------------------------------ piernas
parte = '01 Piernas'
for s, lado in [(1, '_l'), (-1, '_r')]:
    mu, pa, pi_ = 'thigh' + lado, 'calf' + lado, 'foot' + lado

    def pierna(p, mu=mu, pa=pa):
        if p.z > 84:
            return mezcla(mu, 'pelvis', (p.z - 84) / 13)
        return mezcla(pa, mu, (p.z - 43) / 14)

    def canilla(p, pa=pa, pi_=pi_):
        return mezcla(pi_, pa, (p.z - 7) / 6)

    def canilla_pie(p, pa=pa, pi_=pi_):
        return mezcla(pi_, pa, (p.z - 8) / 7)

    # calza cenida al muslo que se embolsa un poco sobre la cana de la bota
    NIV = [(40, 6.6, 7.0, 12.6, -.8), (42.5, 8.6, 9.0, 12.5, -1.2), (45.5, 9.5, 10.0, 12.4, -1.8), (50, 9.2, 9.7, 12.2, -2.4), (56, 8.8, 9.3, 12, -2.5), (66, 9.4, 10.2, 11.4, -2.3), (78, 10.3, 11.4, 10.8, -2.0), (90, 10.4, 11.6, 10.2, -1.8), (98, 9.4, 11, 9.8, -1.6)]

    def lugar(u, t, s=s):
        z = 98 - 58 * t
        r, d, x, y = (np.interp(z, [q[0] for q in NIV], [q[k] for q in NIV]) for k in (1, 2, 3, 4))
        a = 2 * pi * u * s
        return V((s * x + r * sin(a), y - d * cos(a), z)), V((sin(a), -cos(a), 0)).normalized(), a
    tela('calza', lugar, 19, lambda t: 1.5 * paso(0, .3, t) * (1 - .5 * paso(.86, 1, t)), pierna, forro=False)

    # bota: pantorrilla con forma, tobillo estrecho y vuelta de cuero arriba
    CANA = [(6, 4.9, 5.9, 14.2, .9), (10, 4.7, 5.5, 14.1, 1.0), (14, 4.75, 5.5, 13.95, 1.1), (20, 5.5, 6.3, 13.6, 1.2), (27, 6.5, 7.4, 13.2, 1.2), (33, 7.0, 7.9, 12.9, .7), (39, 7.3, 7.9, 12.6, -.3), (45, 8.0, 8.5, 12.4, -1.4), (47, 8.4, 8.9, 12.35, -1.7), (60, 9.4, 10.4, 12.0, -2.4)]

    def cana(a, z, sale=0., s=s):
        r, d, x, y = (float(np.interp(z, [q[0] for q in CANA], [q[k] for q in CANA])) for k in (1, 2, 3, 4))
        n = V((sin(a) / (r + sale), -cos(a) / (d + sale), 0)).normalized()
        return V((s * x + (r + sale) * sin(a), y - (d + sale) * cos(a), z)), n
    zs = [6, 9, 11, 13, 15.5, 18, 21, 25, 29, 33, 37, 41, 45, 46.4]
    pl = [[cana(2 * pi * i / 28, z, .22 * sin(z * 2.1 + 3 * sin(2 * pi * i / 28)) * paso(20, 12, z)) for i in range(28)] for z in zs]
    rejilla([[p for p, n in f] for f in pl], 'bota', canilla, True, False, lambda j, i: (i / 28, 1 - (zs[j] - 6) / 40.4), [[n for p, n in f] for f in pl], .35)
    # vuelta de la bota, abierta en pico por detras
    def vuelta(u, v, cana=cana):
        a = 2 * pi * u
        baja = 5.2 + 2.6 * max(0, -cos(a)) ** 3 + .7 * cos(3 * a)
        z = 47.6 - baja * v
        p, n = cana(a, z, 1.05 + .55 * sin(pi * min(1, v * 1.1)) + .5 * v)
        return p, n
    vu = [[vuelta(i / 32, v) for i in range(32)] for v in (0, .12, .4, .7, .93, 1)]
    rejilla([[p for p, n in f] for f in vu], 'cuero', canilla, True, False, lambda j, i: (i / 16 % 1.0001, j / 5), [[n for p, n in f] for f in vu], .4)
    for v0 in (.93,):
        fil = [[vuelta(i / 32, v0 + dv)[0] + vuelta(i / 32, v0)[1] * h for i in range(32)] for dv, h in ((-.10, -.1), (-.08, .35), (.06, .42), (.10, -.3))]
        rejilla(fil, 'plata', canilla, True, False, linea=.5)
    ent = [[cana(2 * pi * i / 32, 47.6, g)[0] + V((0, 0, h)) for i in range(32)] for g, h in ((1.05, 0), (.6, .5), (-.6, .2), (-1.0, -2))]
    rejilla(ent, 'cuero', canilla, True, False, linea=.5)

    # espinillera en punta, con nervio y amatista
    def greba(u, v, cana=cana, s=s):
        x = 2 * u - 1
        a = x * 1.12
        arriba, abajo = 43.0 - 3.4 * abs(x) ** 1.6, 12.6 + 5.6 * abs(x) ** 1.5
        z = arriba + (abajo - arriba) * v
        p, n = cana(a, z, .75 + .95 * max(0, 1 - abs(x) * 1.5) ** 1.3 + .5 * v ** 6 + .35 * (1 - v) ** 6)
        n = (n + V((cos(a), sin(a), 0)) * .55 * (1 if x > 0 else -1 if x < 0 else 0) * max(0, 1 - abs(x))).normalized()
        return p, n
    placa('greba', canilla, greba, 15, 14, .8, .45)

    # rodillera de dos puntas: gira a medias con el muslo
    def rodilla(u, v, s=s):
        x = 2 * u - 1
        a = x * 1.0
        arriba, abajo = 59.5 - 5.2 * abs(x) ** 1.4, 42.6 + 4.2 * abs(x) ** 1.5
        z = arriba + (abajo - arriba) * v
        c = sin(pi * min(1, max(0, v)))
        r = 1.0 + 1.6 * c * max(0, 1 - abs(x) * .9) + .5 * max(0, 1 - 2 * abs(x))
        p = V((s * 12.2 + (9.3 + r) * sin(a), -2.2 - (9.9 + r) * cos(a), z))
        return p, (V((sin(a), -cos(a), (.5 - v) * .5)) + V((cos(a), sin(a), 0)) * .5 * x).normalized()
    placa('rodilla', {mu: .45, pa: .55}, rodilla, 13, 10, .8, .5)

    # correas con hebilla
    for z, caida in ((15.6, .0), (24.5, .5), (33.5, .8)):
        fil = [[cana(2 * pi * i / 32, z + dz + caida * cos(2 * pi * i / 32 + 1), h)[0] for i in range(32)] for dz, h in ((-1.15, .1), (-.95, .55), (.95, .6), (1.15, .1))]
        rejilla(fil, 'cuero', canilla, True, False, lambda j, i: (i / 16 % 1.0001, j / 3), linea=.7)
        a0 = 1.75 * s
        h, n = cana(a0, z + caida * cos(a0 + 1), 1.0)
        lt = V((0, 0, 1)).cross(n)
        tubo('plata', canilla, [h + lt * x * 1.35 + V((0, 0, y * 1.45)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1.02))], .32, 6, tapas=False, linea=.5)
        tubo('plata', canilla, [h + n * .15 - lt * 1.2, h + n * .3 + lt * 1.3], .2, 6, linea=.3)

    # pie: suela fina, empeine alto y puntera de acero afilada
    def horma(p, a, j, s=s):
        f = max(0, min(1, (-p.y - 6) / 15))
        p.x = s * 14.4 + (p.x - s * 14.4) * (1 - .34 * f ** 1.6)
        p.x -= s * p.y * .11
        return p
    for m, ls in [('negra', [(0, 5.5, 13.0), (.7, 6.1, 13.9), (2.1, 6.1, 13.9), (2.5, 5.7, 13.5)]), ('plata', [(2.1, 6.0, 13.8), (2.35, 6.3, 14.05), (2.75, 6.25, 14.0), (3.0, 5.8, 13.4)]),
                  ('bota', [(2.7, 5.9, 13.4), (4.6, 5.85, 12.8, 14.4 * s, -5.4), (6.8, 5.5, 11.0, 14.3 * s, -3.8), (9.2, 5.15, 8.2, 14.2 * s, -1.4), (12, 4.9, 6.0, 14.1 * s, .7), (14.5, 4.7, 5.45, 13.95 * s, 1.1), (17, 4.2, 4.9, 13.8 * s, 1.2)])]:
        torno(m, canilla_pie if m == 'bota' else pi_, ls, 30, 14.4 * s, -6, horma, coords=(lambda j, i: (i / 30, .75 + .1 * j / 6)) if m == 'bota' else None)
    EMP = [(2.9, 5.9, 13.5, -6), (4.6, 5.85, 12.8, -5.4), (6.8, 5.5, 11.0, -3.8), (9.2, 5.15, 8.2, -1.4), (12, 4.95, 6.2, .6)]

    def empeine(a, z, sale, s=s, horma=horma):
        r, d, y = (float(np.interp(z, [q[0] for q in EMP], [q[k] for q in EMP])) for k in (1, 2, 3))
        return horma(V((s * 14.4 + (r + sale) * sin(a), y - (d + sale) * cos(a), z)), 0, 0)

    def puntera(u, v, empeine=empeine):
        x = 2 * u - 1
        a = x * 1.28
        z = 7.0 - 1.3 * abs(x) ** 2 + (3.1 - 7.0 + 1.3 * abs(x) ** 2) * v
        return empeine(a, z, .55 + .35 * max(0, 1 - 2 * abs(x)) + .3 * v), V((sin(a), -cos(a), .75 * (1 - v) + .1)).normalized()
    placa('rodilla', pi_, puntera, 13, 7, .5, .5)
    for z0, z1 in ((8.6, 3.6), (11.4, 4.4)):                                   # correas cruzadas del empeine
        def cinta_(a, z0=z0, z1=z1):
            return z1 + (z0 - z1) * max(0, cos(a * .92))
        fil = [[empeine(a, cinta_(a) + dz, h) for a in np.linspace(-1.75, 1.75, 21)] for dz, h in ((-.95, .1), (-.75, .5), (.75, .5), (.95, .1))]
        rejilla(fil, 'cuero', pi_, False, False, lambda j, i: (i / 20, j / 3), linea=.7)

    # correaje del muslo
    for z in ((71.5, 65.0) if s < 0 else (68.5,)):
        r_, d_, x_, y_ = (float(np.interp(z, [q[0] for q in NIV], [q[k] for q in NIV])) for k in (1, 2, 3, 4))
        torno('cuero', mu, [(z - 1.5, r_ + .5, d_ + .5), (z - 1.2, r_ + 1.5, d_ + 1.5), (z + 1.2, r_ + 1.5, d_ + 1.5), (z + 1.5, r_ + .5, d_ + .5)], 30, s * x_, y_, lambda p, a, j, s=s: V((p.x, p.y, p.z + s * .9 * sin(a))), tapas=False, linea=.8)
        a0 = .55 * s
        h = V((s * x_ + (r_ + 1.8) * sin(a0), y_ - (d_ + 1.8) * cos(a0), z + s * .9 * sin(a0)))
        n = V((sin(a0), -cos(a0), 0))
        lt = V((0, 0, 1)).cross(n)
        tubo('plata', mu, [h + lt * x * 1.5 + V((0, 0, y * 1.8)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1.02))], .36, 6, tapas=False, linea=.5)

# ------------------------------------------------------------------------------------------------ torso
parte = '02 Coraza'
TOR = [(88, 12, 8.5), (97, 16, 11.2), (101, 17.2, 12.4), (110, 15.6, 11.4), (118, 16.8, 12.4), (126, 19.6, 13.6), (137, 22.0, 14.0), (144, 21, 12.4), (149, 15, 10), (153, 9, 9)]
torno('tunica', spine, TOR, 48, y=-1, beta=.6)
_t = [q[0] for q in TOR]
tor = lambda z: [float(np.interp(z, _t, [q[k] for q in TOR])) for k in (1, 2)]
for k in range(4):                                                             # cuatro laminas de cuero que montan una sobre otra
    z1 = 141.5 - 7.6 * k
    fil, nor = [], []
    for v, h in ((0, .5), (.12, .9), (.5, 1.25), (.85, 1.75), (.93, 2.1), (1, 1.9), (1.0, .6)):
        f, g = [], []
        for i in range(56):
            a = 2 * pi * i / 56
            z = z1 - 9.4 * v - 1.5 * max(0, cos(a)) ** 2 * v
            r, d = tor(z)
            f.append(V(((r + h) * sin(a), -1 - (d + h + .9 * max(0, cos(a)) ** 4 * paso(108, 128, z)) * cos(a), z)))
            g.append(V((sin(a) / r, -cos(a) / d, .004)).normalized())
        fil.append(f)
        nor.append(g)
    rejilla(fil, 'coraza', spine, True, False, lambda j, i: (i / 56, (0, .12, .5, .85, .93, 1, 1)[j]), nor, .35)

# faldones de la tunica, abiertos delante para ver las piernas
parte = '03 Faldones'


def peso_falda(p):
    f = max(0, min(1, (99 - p.z) / 44))
    return mezcla('pelvis', 'thigh_l' if p.x > 0 else 'thigh_r', f * min(.88, abs(p.x) / 11))


def faldon(bajo, sale, abre):
    def lugar(u, t):
        zb = bajo(u)
        z = 106.0 - (106.0 - zb) * t
        r, d, g = perfil(z)
        g += abre
        a = g + (2 * pi - 2 * g) * u
        r, d = r + sale, d + sale
        return V((r * sin(a), -d * cos(a) + (106 - z) * .05, z + (106 - z) * .05 * cos(a))), V((sin(a) / r, -cos(a) / d, .010)).normalized(), a
    return lugar


tela('falda', faldon(lambda u: 49 - 9 * sin(pi * u), .1, 0), 16, lambda t: .8 + 5.0 * t ** 1.15, peso_falda, tag=lambda u, t, a: ('falda', t, a))
tela('falda2', faldon(lambda u: 74 + 6 * cos(3 * pi * u + .6), 2.0, .30), 11, lambda t: .6 + 4.2 * t, peso_falda, tag=lambda u, t, a: ('falda', t * .7, a))

# faja de seda y cinturon caido con la hebilla de amatista
parte = '04 Faja'
filas, nor = [], []
for j in range(21):
    t = j / 20
    f, g = [], []
    for i in range(72):
        a = 2 * pi * i / 72
        h, _, _ = vueltas(np.array(i / 72), np.array(t), 3.0, 2, .74)
        z = 112.5 - 13 * t + 1.2 * sin(a + .8)
        n = V((sin(a) / 20, -cos(a) / 15.6, 0)).normalized()
        e = 1 - .08 * abs(2 * t - 1) ** 3
        f.append(V((19.0 * e * sin(a), -1 - 14.6 * e * cos(a), z)) + n * 1.4 * float(h))
        g.append(n)
    filas.append(f)
    nor.append(g)
rejilla(filas, 'obi', spine, True, False, lambda j, i: (i / 72, j / 20), nor, .45)


def cinto(a, dz, h):
    return V(((20.2 + h) * sin(a), -1 - (15.9 + h) * cos(a), 99.0 - 2.4 * sin(a + .35) + dz))


rejilla([[cinto(2 * pi * i / 64, dz, h) for i in range(64)] for dz, h in ((-2.6, -.6), (-2.3, .35), (2.3, .35), (2.6, -.6))], 'cuero', 'pelvis', True, False, lambda j, i: (i / 16 % 1.0001, j / 3))
for dz in (-2.0, 2.0):
    rejilla([[cinto(2 * pi * i / 64, dz + q, h) for i in range(64)] for q, h in ((-.35, .2), (-.2, .62), (.2, .62), (.35, .2))], 'plata', 'pelvis', True, False, lambda j, i: (i / 16 % 1.0001, j / 3), linea=.3)


def disco(centro, dir_, r, w, gira=0.):
    """Broche redondo de plata con amatista."""
    d0 = V(dir_).normalized()
    a_ = d0.cross(V((0, 0, 1))).normalized()
    b_ = a_.cross(d0)
    a_, b_ = a_ * cos(gira) + b_ * sin(gira), b_ * cos(gira) - a_ * sin(gira)
    PR = [(.001, 1.5), (.25, 1.1), (.40, .7), (.62, .45), (.72, .95), (.92, .95), (1, .5), (1.0, -.5)]
    fil = [[V(centro) + (a_ * cos(2 * pi * i / 32) + b_ * sin(2 * pi * i / 32)) * r * k + d0 * h for i in range(32)] for k, h in PR]
    rejilla(fil, 'gema', w, True, False, lambda j, i: (.5 - .497 * PR[j][0] * cos(2 * pi * i / 32), .5 - .497 * PR[j][0] * sin(2 * pi * i / 32)), [[d0] * 32] * 8, .6, lambda t: 1. if t > .8 else 0.)


disco(cinto(.10, 0, 1.0), (.10, -1, 0), 4.7, 'pelvis')

# cintas de seda que cuelgan de la hebilla
for x0, x1, zb, an, dy in ((.6, -2.6, 48, 5.2, 0), (3.2, 4.6, 57, 4.6, .8), (-1.8, -6.4, 64, 4.4, 1.2)):
    ps = [(x0, -17.6 + dy, 97), (x0 + (x1 - x0) * .25, -19.8 + dy, 88), (x0 + (x1 - x0) * .6, -20.0 + dy, 74), (x1, -20.6 + dy, zb)]
    tira('cinta', ps, lambda t, an=an: 2.6 + (an - 2.6) * min(1, t * 2), (.05, -1, .1), 14, lambda t: 1.1 * min(1, t * 3), lambda p, k=.5 + x1 / 14: mezcla('pelvis', mezcla('thigh_r', 'thigh_l', max(0., min(1., k))), .75 * max(0, min(1, (95 - p.z) / 45))), 'faja', giro=.18)

# bolsas al costado derecho
for a, z in ((-.62, 92.6), (-1.02, 93.0)):
    c = cinto(a, 0, 2.4)
    n = V((sin(a), -cos(a), 0)).normalized()
    lt = V((0, 0, 1)).cross(n)
    fil = []
    for dz, k in ((-5.4, .74), (-4.6, 1), (3.2, 1.02), (4.2, .8)):
        fil.append([V((c.x, c.y, z + dz)) + lt * 3.7 * k * math.copysign(abs(cos(q)) ** .5, cos(q)) + n * 2.6 * k * math.copysign(abs(sin(q)) ** .5, sin(q)) for q in [2 * pi * i / 20 for i in range(20)]])
    rejilla(fil, 'cuero', 'pelvis', True, True)
    placa('bota', 'pelvis', lambda u, v, c=c, n=n, lt=lt, z=z: (V((c.x, c.y, z + 4.7 - (5.4 + 1.6 * (1 - abs(2 * u - 1))) * v)) + lt * 4.0 * (2 * u - 1) + n * (3.1 + .5 * v - 2.4 * (1 - min(1, v * 5)) - .5 * abs(2 * u - 1) ** 3), (n + V((0, 0, .5 * (1 - v)))).normalized()), 9, 6, .4, .5)
    b = V((c.x, c.y, z - 1.0)) + n * 3.9
    tubo('plata', 'pelvis', [b, b + n * .5], [.8, .6], 12, linea=.5)

# ------------------------------------------------------------------------------------------------ brazos
exec(trozo(RAYA + 'brazos', RAYA + 'capa', ("'piel'", "'guante'"), ("'oro'", "'plata'"), ("'venda', bl", "'cuero', bl"), ("    manga('manga2', .80, 1.56, 7.9, 10.4, .10)\n", ''),
           (".62, 1.28, 8.3, 11.4, .12", ".48, 1.10, 8.4, 10.2, .06"), ("[(.70, 6.0), (.88, 5.25)]", "[(.93, 5.0)]")))
parte = '06 Armadura del brazo'
for s, lado in [(1, '_l'), (-1, '_r')]:
    bu, bl = 'upperarm' + lado, 'lowerarm' + lado
    a, b, c = map(pos, [bu, bl, 'hand' + lado])
    ej = (b - a).normalized()
    ar = V((s * .55, 0, 1))
    ar = (ar - ej * ar.dot(ej)).normalized()                                  # hacia arriba y afuera del hombro
    de = V((0, -1, 0))
    de = (de - ej * de.dot(ej) - ar * de.dot(ar)).normalized()

    def hombro(p, a=a, ej=ej, bu=bu, lado=lado):
        return mezcla('clavicle' + lado, bu, .45 + (p - a).dot(ej) / 16)
    for k in (2, 1, 0):                                                        # tres laminas; la de arriba tapa a las otras
        def lamina(u, v, k=k, a=a, ej=ej, ar=ar, de=de):
            x = 2 * u - 1
            q = x * (1.62 - .10 * k)
            largo = 10.8 - .6 * k
            av = -7.5 + 6.2 * k + (largo + 1.8 * max(0, 1 - 1.6 * abs(x)) - 2.4 * abs(x) ** 2.5) * v
            r = 9.9 + .35 * k + 2.4 * (sin(min(1, .25 + v * .75) * pi / 2)) + .9 * v ** 4
            if k == 0:
                r -= 5.6 * (1 - v) ** 2.2
            d = ar * cos(q) + de * sin(q)
            n = (d * 1.0 - ej * (.75 * (1 - v) ** 1.5 if k == 0 else .12)).normalized()
            return a + ej * av + d * r, n
        placa('hombrera', hombro, lamina, 19, 8, .7, .3)
    # avambrazo: tres laminas de acero que montan hacia la mano y una guarda con amatista
    eb = (c - b).normalized()
    fu = V((s * .8, .15, .75))
    fu = (fu - eb * fu.dot(eb)).normalized()
    lt = eb.cross(fu).normalized()
    L_ = (c - b).length
    for k in range(3):
        t0 = .10 + .25 * k
        fil, nor = [], []
        for v, h in ((0, .1), (.10, .7), (.55, 1.0), (.90, 1.45), (1, 1.2), (1.0, .2)):
            f, g = [], []
            for i in range(28):
                q = 2 * pi * i / 28
                d = fu * cos(q) + lt * sin(q)
                tt = t0 + (.29 + .07 * max(0, cos(q)) ** 2) * v
                r = float(np.interp(tt, [0, .10, .3, .55, .8, 1], [7.7, 7.8, 7.4, 6.4, 5.3, 4.6]))
                f.append(b + eb * L_ * tt + d * (r + h))
                g.append(d)
            fil.append(f)
            nor.append(g)
        rejilla(fil, 'acero', bl, True, False, lambda j, i: (i / 28, j / 5), nor, .4)
        rejilla([[p + (n * .05 - eb * q) for p, n in zip(fil[3], nor[3])] for q in (.55,)] + [[p + n * .38 - eb * .35 for p, n in zip(fil[3], nor[3])], [p + n * .38 + eb * .25 for p, n in zip(fil[3], nor[3])], [p - n * .2 + eb * .5 for p, n in zip(fil[3], nor[3])]], 'plata', bl, True, False, lambda j, i: (i / 14 % 1.0001, j / 3), linea=.5)

    def guarda(u, v, b=b, eb=eb, fu=fu, lt=lt, L_=L_):
        x = 2 * u - 1
        q = x * .62
        tt = .06 + .80 * v + .05 * abs(x) * (1 - 2 * v)
        r = float(np.interp(tt, [0, .3, .55, .8, 1], [8.6, 8.9, 7.9, 6.7, 5.6])) + .9 * max(0, 1 - 1.4 * abs(x))
        d = fu * cos(q) + lt * sin(q)
        return b + eb * L_ * tt + d * r, (d + (lt * cos(q) - fu * sin(q)) * .45 * x).normalized()
    placa('greba', bl, guarda, 9, 12, .7, .45)

# ------------------------------------------------------------------------------------------------ capa
parte = '07 Capa'
CAD = {n: [pos('manto_%s_0%d' % (n, k)) for k in range(1, 5)] for n in ('der', 'medio', 'izq')}


def tramos(s):
    s = max(0., min(3.999, s))
    k, f = int(s), s - int(s)
    if f < .35 and k > 0:
        w = .5 + .5 * paso(0, 1, f / .35)
        return {k: w, k - 1: 1 - w}
    if f > .65 and k < 3:
        w = 1 - .5 * paso(0, 1, (f - .65) / .35)
        return {k: w, k + 1: 1 - w}
    return {k: 1.}


Z_ = [137, 111, 84, 57, 30]


def peso_capa(p):
    """Del hombro a los huesos con fisica: tres cadenas de derecha a izquierda."""
    base = mezcla(spine(p), 'clavicle_l' if p.x > 0 else 'clavicle_r', .5 * paso(6, 17, abs(p.x)))
    w = paso(138, 118, p.z) * paso(-1, 9, p.y)
    if w < .01:
        return base
    s = next((k + (Z_[k] - p.z) / (Z_[k] - Z_[k + 1]) for k in range(4) if p.z > Z_[k + 1]), 4.) if p.z < Z_[0] else 0.
    c = max(0., min(1.999, p.x / 20 + 1))
    k0, f = int(c), paso(0, 1, c - int(c))
    o = {}
    for col_, q in ((k0, 1 - f), (k0 + 1, f)):
        for k, r in tramos(s).items():
            if q * r > .01:
                o['manto_%s_0%d' % (('der', 'medio', 'izq')[col_], k + 1)] = q * r
    return mezcla(base, o, w)


def cae(p):
    """Volumen que aparta la capa: cuerpo, faldones y una joroba suave entre los hombros."""
    return cuerpo(p, True)


phi = np.linspace(math.radians(100), math.radians(260), 97)
gr_ = np.degrees(phi)
larg = np.interp(gr_, [100, 112, 130, 152, 180, 210, 234, 250, 260], [86, 106, 122, 128, 134, 130, 120, 102, 84])
lienzo = Caida(phi, larg, cae, lambda t: 1.6 + 3.4 * t, .16 + .22 * np.abs(np.cos(phi)))
tela('capa', lienzo, 25, lambda t: .4 + 5.4 * t ** 1.1, peso_capa, .5, .40, tag=lambda u, t, ex: ('capa', t, 1.), desde=.05)
phi = np.linspace(math.radians(110), math.radians(250), 81)
gr_ = np.degrees(phi)
sobre = Caida(phi, np.interp(gr_, [110, 125, 145, 180, 215, 235, 250], [44, 54, 60, 68, 62, 52, 40]), lambda p: cuerpo(p, False), lambda t: 3.2 + 4.2 * t, .24 + .40 * np.abs(np.sin(phi)) ** 3)
tela('esclavina', sobre, 15, lambda t: .4 + 4.0 * t ** 1.2, peso_capa, .5, .40, tag=lambda u, t, ex: ('capa', t * .5, .8))

# embozo cruzado, igual de construido que el de Filo pero mas cerrado bajo la capucha
exec(trozo('# Embozo:', '# Girones de la capa', ("(0, 161.4, 8.9, 9.4, .2), (.16, 159.4, 10.0, 10.6, .3)", "(0, 159.6, 9.6, 10.2, .4), (.16, 158.0, 10.8, 11.4, .5)")))
disco((13.2, -17.2, 143.2), (.46, -.86, .18), 3.9, 'spine_05', .2)

# cintas largas de la nuca
for l, an, mo in (('lazo_a', 9.5, 'larga'), ('lazo_b', 7.5, 'corta')):
    hue = [l + '_0%d' % i for i in range(1, 5)]
    fin = B[hue[-1]].tail_local.copy()
    eje = [pos(hue[0]) + V((3.5, -4.5, 1.0))] + [pos(h) for h in hue[1:]] + [fin]
    eje = [eje[0], pos(hue[0])] + eje[1:]
    tira('lazo', eje, lambda t, an=an: 3.4 + (an - 3.4) * min(1, t * 1.6), (.55, -.62, .60), 20, lambda t: 1.6 * min(1, t * 3), cadena(hue, fin), mo, celda='cinta', giro=.35)

# ------------------------------------------------------------------------------------------------ cabeza
parte = '08 Rostro'
H = 'head'
exec(trozo('_cz = [', '# orejas', ('[2.0, 4.0, 6.3, 7.9, 8.8, 9.3, 9.55, 9.5, 8.7, 6.4, 3.0]', '[2.0, 4.0, 6.3, 7.9, 8.7, 9.0, 8.9, 8.0, 5.6, 2.4, .4]'),
           ('np.linspace(155, 180.5, 34)', 'np.linspace(155, 176.5, 30)'), ('10.0, 10.15, 9.9, 8.6, 6.4, 3.0]', '9.9, 9.4, 7.8, 5.2, 2.4, .4]'), ('9.6, 10.4, 10.7, 10.0, 7.6, 3.6]', '9.2, 9.0, 7.8, 5.2, 2.4, .4]')))      # craneo chico: no asoma por la capucha
parte = '09 Capucha'
TH = math.radians(150)


def capucha(u, t):
    """u rodea la cara de lado a lado; t va del borde delantero a la nuca."""
    q = (2 * u - 1) * TH
    m = abs(q)
    baja = max(0, m - pi / 2) / (TH - pi / 2)
    a = min(1, t) * pi / 2
    k = cos(a) ** .62 if t < 1 else 0.
    ancho, alto = 10.9 + 2.6 * paso(0, .45, t), 8.6 + 6.2 * paso(0, .42, t)     # la boca es mas estrecha que el fondo
    if m <= pi / 2:
        x, z = ancho * math.copysign(abs(sin(q)) ** .86, q), alto * cos(q)
    else:
        x, z = math.copysign(ancho * (1 - .20 * baja), q), -13.5 * baja
    z += 1.5 * exp(-(q / .30) ** 2) * (1 - .4 * t)                               # arista que remata en pico
    yb = -14.6 - 5.4 * exp(-(q / .62) ** 2) + 3.8 * baja
    cen = V((0, 0, 167.5 - 1.5 * t))
    y = yb + (16.4 - 3.5 * baja - yb) * sin(a) ** 1.05
    p = V((x * k, y, cen.z + z * k - 2.4 * sin(a) ** 6))
    n = V((x * k / 130, (y - 1) / 260 * paso(0, .6, t), max(z, -2) * k / 150 + .0006)).normalized()
    return p, n, q


def peso_capucha(p):
    return mezcla('spine_05', H, (p.z - 151) / 8)


tela('capucha', lambda u, t: capucha(u, t), 22, lambda t: .3 + 2.1 * paso(.06, .4, t) * (1 - .8 * paso(.75, 1, t)), peso_capucha, .7, .30, tag=None)
# ribete enrollado del borde y sombra interior
bor = [capucha(i / 60, 0)[0] for i in range(61)]
tubo('cinta', peso_capucha, bor, .62, 8, (0, 1, 0), linea=.8)

# ------------------------------------------------------------------------------------------------ carcaj
parte = '10 Carcaj'
SP = 'spine_04'
P, Q = V((13.5, 29.5, 96)), V((-22.5, 21.5, 150))
E = (Q - P).normalized()
X = E.cross(V((0, 1, 0))).normalized()
Y = E.cross(X).normalized()
if Y.y < 0:
    X, Y = -X, -Y


def tubo_carcaj(t, a, sale=0.):
    return P.lerp(Q, t) + (Y * cos(a) + X * sin(a)) * (4.9 + 1.6 * t + sale)


PR = [(-.02, -4.0), (-.02, -.6), (0, .15), (.03, .5), (.085, .5), (.10, 0), (.28, 0), (.285, .45), (.325, .45), (.33, 0), (.68, 0), (.685, .45), (.725, .45), (.73, 0), (.90, .05), (.91, .6), (.98, .7), (1, .3), (1.0, -.9), (.93, -1.2), (.93, -6.4)]
rejilla([[tubo_carcaj(t, 2 * pi * i / 30, h) for i in range(30)] for t, h in PR], 'carcaj', SP, True, False, lambda j, i: (i / 30, 1 - max(0, min(1, PR[j][0]))))
for j in range(8):
    a = j * 2.4
    v = X * cos(a) + Y * sin(a)
    m = Q + v * (4.0 if j < 5 else 1.8)
    z = (E + v * .10).normalized()
    fin = m + z * (13.5 + (j * 7) % 8)
    tubo('acero', SP, [m - z * 6, fin], .34, 6, linea=.5)
    tubo('plata', SP, [fin - z * .3, fin + z * 1.1], [.55, .42], 8, linea=.5)
    for k in range(3):
        q = a + k * 2 * pi / 3
        d = X * sin(q) + Y * cos(q)
        l = z.cross(d) * .12
        fil = [[fin - z * (1.0 + 8.6 * u + g * 1.5) + d * (.25 + g * (1.9 - .5 * u)) for g in (0, .5, 1)] for u in (0, .25, .5, .75, 1)]
        for sg in (1, -1):
            rejilla([[p + l * sg for p in f] for f in fil], 'pluma', SP, False, False, lambda j_, i_: (i_ / 2, j_ / 4), [[l.normalized() * sg] * 3] * 5, .1, .7)
# bandolera: del hombro derecho a la cadera izquierda, apoyada en la coraza
for sale, m, an in ((0, 'cuero', 2.1), (.32, 'plata', .28)):
    for dx in ((0,) if m == 'cuero' else (-1.6, 1.6)):
        eje, fuera = [], []
        for i in range(31):
            t = i / 30
            a = -.98 + 1.92 * t
            z = 143.5 - 37 * t
            r, d = tor(z)
            eje.append(V(((r + 2.7 + sale) * sin(a), -1 - (d + 3.2 + sale) * cos(a), z)))
            fuera.append(V((sin(a) / r, -cos(a) / d, 0)).normalized())
        fil = []
        for i, (p, n) in enumerate(zip(eje, fuera)):
            tg = (eje[min(i + 1, 30)] - eje[max(i - 1, 0)]).normalized()
            ld = tg.cross(n).normalized()
            fil.append([p + ld * (dx + an * x) + n * h for x, h in ((-1, -.5), (-.95, .3), (.95, .3), (1, -.5))])
        rejilla(fil, m, spine, False, False, lambda j, i: (i / 3, (j / 8) % 1.0001), [[n] * 4 for n in fuera], .3, .8 if m == 'cuero' else .3)


# ------------------------------------------------------------------------------------------------ armado
def morphs(i, p):
    """Caida, Vuelo, Sesgo y Onda: los mueve UKitFilo::MoverManto. La fisica de los huesos se suma encima."""
    x, y, z = p
    t = M.tag.get(i)
    if not t:
        return None
    if t[0] == 'tira':
        s, k = t[1], t[2]
        g = s * s
        if k in ('larga', 'corta'):                                            # las cintas de la nuca dependen solo de la fisica
            return None
        return [(0, 0, 0), (1.5 * g, 9 * g, 4 * g), (5 * g, 0, 0), (2.4 * s * sin(6 * s), 1.4 * s * cos(5 * s), 1.2 * s * sin(6 * s + .8))]
    if t[0] == 'falda':
        g = t[1] ** 1.45
        a = t[2]
        at = max(0, -cos(a))
        al = 1 + .32 * sin(7 * a)
        return [(-x * .05 * g, -max(0, y) * .10 * g, -.8 * g), (x * .10 * g * (1 - at * .6), (26 * at * al + 2) * g, 15 * at * g * g * al), (8 * g, 0, 1.6 * g * g * (1 if x > 0 else -1)), (x * .035 * g, 2.2 * g * at * sin(5 * a + z * .10), 1.4 * g * at * sin(6 * a + 1))]
    g = max(0, min(1, (142 - z) / 115)) ** 1.7 * t[2] * max(0, min(1, (y + 3) / 12))
    al = 1 + .16 * sin(x * .30)
    return [(-x * .03 * g, -1.2 * g, -1.0 * g), (x * .06 * g, 27 * g * al, 19 * g * al), (17 * g, 3 * g * sin(x * .08), .10 * x * g), (5 * g * sin(z * .09 + x * .035), 5 * g * cos(z * .09 + x * .07), 3.4 * g * sin(x * .1))]


exec(trozo('def hornear(', "ob = armar('SKM_Filo_Cuerpo'", ("('Filo', 'Linea')", "('Amatista', 'Linea')"), ("modifiers.new('Filo'", "modifiers.new('Archer'")))
ob = armar('SKM_EclipseViento', M)
cuerpo_partes = M.partes
bpy.ops.object.select_all(action='DESELECT')
for q in A.pose.bones:
    q.matrix_basis.identity()
exporta(ob, 'SKM_EclipseViento.fbx')
for nombre, ids in cuerpo_partes.items():
    ob.vertex_groups.new(name=nombre).add(ids, 1, 'REPLACE')
fin_ = SRC[SRC.index("for nom, tinta in (('Filo', 1.)"):].replace("'Filo'", "'Amatista'").replace('T_Ronin_Color', 'T_Archer_Color').replace('//Ronin.png', '//Archer.png').replace("'Ronin.blend'", "'Archer.blend'")
exec(compile(fin_, 'ronin:fin', 'exec'))
print('ARCHER_OK')
