"""blender -b --python-exit-code 1 -P Arte/Clientes/animar.py [-- Nombre ...]
Ocho clips por cliente a 30 cuadros (--clips=Comer,Conducir hornea solo esos). Los pies y las manos se resuelven con dos segmentos, sin deslizar en el apoyo.
Zancada (cm por ciclo de Caminar y Llevar): la misma tabla esta en ClienteNave.cpp."""
import sys, math
from pathlib import Path
D = Path(__file__).resolve().parent
import bpy
from mathutils import Matrix, Quaternion as Q, Vector as V

PI, TAU = math.pi, math.tau
sin, cos, rad = math.sin, math.cos, math.radians
ZANCADA = {'Lumbrea': 190, 'Bruk': 150, 'Vexi': 140, 'Glorp': 112}
CUADROS = {'Reposo': 120, 'Caminar': 24, 'Llevar': 24, 'Impaciente': 90, 'Enojo': 60, 'Feliz': 42, 'Comer': 120, 'Beber': 120, 'Conducir': 60}


def s01(x): x = max(0, min(1, x)); return x * x * (3 - 2 * x)
def pulso(t, a, b, e=.12): return s01((t - a) / e) * (1 - s01((t - b) / e))
def R(x=0, y=0, z=0): return Q((0, 0, 1), rad(z)) @ Q((0, 1, 0), rad(y)) @ Q((1, 0, 0), rad(x))


class Pose:
    def __init__(s, arm):
        s.B = arm.data.bones; s.loc, s.rot, s.esc, s.glob = {}, {}, {}, {}
        s.ik = []
    def gira(s, b, x=0, y=0, z=0):
        if b in s.B: s.rot[b] = R(x, y, z) @ s.rot.get(b, Q())
    def mueve(s, b, x=0, y=0, z=0): s.loc[b] = s.loc.get(b, V()) + V((x, y, z))
    def resuelve(s):
        """Devuelve {hueso: (giro local en ejes de malla, desplazamiento, escala)}."""
        G, H, out = {}, {}, {}
        ik = {}
        for a, b, c, meta, polo, final, rel in s.ik: ik[a] = (b, c, meta, polo, final, rel)
        puesto = {}
        for b in s.B:   # padres antes que hijos
            n = b.name; p = b.parent
            gp = G[p.name] if p else Q()
            h = (H[p.name] + gp @ (b.head_local - p.head_local)) if p else b.head_local.copy()
            h = h + gp @ s.loc.get(n, V())
            if n in puesto: g = puesto[n]
            elif n in ik:
                m, f, meta, polo, final, rel = ik[n]
                bm, bf = s.B[m], s.B[f]
                if rel: meta = H[rel] + G[rel] @ (V(meta) - s.B[rel].head_local); polo = G[rel] @ V(polo)
                meta = V(meta); u = bm.head_local - b.head_local; v = bf.head_local - bm.head_local
                A, C = u.length, v.length; d = meta - h; L = max(abs(A - C) + .5, min(A + C - .3, d.length)); d = d.normalized()
                q = V(polo); q = (q - d * q.dot(d)).normalized(); x = (A * A - C * C + L * L) / (2 * L)
                k = h + d * x + q * math.sqrt(max(0, A * A - x * x)); e = h + d * L
                g = u.rotation_difference(k - h); g2 = v.rotation_difference(e - k)
                puesto[m] = g2; puesto[f] = final if final is not None else g2
                if rel and final is not None: puesto[f] = G[rel] @ final
                s.glob[f] = e
            else: g = gp @ s.rot.get(n, Q())
            G[n], H[n] = g, h
            out[n] = (gp.inverted() @ g, s.loc.get(n, V()), s.esc.get(n, (1, 1, 1)))
        return out


def rostro(p, abre=.8, enojo=0, boca=1, grito=0, guino=0):
    """abre 0..1, enojo -1 triste a 1 furioso, boca -1..1, grito 0..1."""
    for s, l in ((1, 'I'), (-1, 'D')):
        a = abre * (1 - guino)
        p.gira('Parpado' + l, y=-20 * s * enojo)
        p.gira('Parpado' + l, x=62 - 128 * a)
    p.esc['Boca'] = (1 + .15 * abs(boca), 1, (boca if abs(boca) > .12 else .12) * (1 - .9 * s01(grito * 1.6)) + .001)
    g = max(.001, grito); p.esc['Grito'] = (.35 + .65 * g if grito > .02 else .001, max(.001, min(1, grito * 2)), g)


def parpadeo(t, *veces): return max([0] + [1 - min(1, abs(t - v) / .022) for v in veces])


def colgantes(p, w, f=1, atras=0, n=1):
    """Tentaculos, pelo y manto: onda que baja por la cadena."""
    for i, (b, q) in enumerate((('Velo0', 1), ('Velo1', 1), ('Velo2', -1), ('Velo3', -1), ('BigoteI', 1), ('BigoteD', -1), ('PeloI', 1), ('PeloD', -1))):
        for j, l in enumerate('ab'):
            a = w * n - j * 1.1 + i * .8
            k = .6 if b.startswith('Bigote') else 1
            p.gira(b + l, x=(3.5 * sin(a) * f + atras * (1 if j else .8)) * k, y=3.0 * cos(a) * q * f * k)
    p.gira('Manto', x=4 * sin(w * n - .6) * f + atras * .25)
    p.gira('ColaPez', z=26 * sin(w * min(6, n * 3)) * max(.6, min(1.1, f))); p.gira('BranquiaI', z=9 * sin(w * n * 2), y=6 * sin(w * n)); p.gira('BranquiaD', z=-9 * sin(w * n * 2), y=-6 * sin(w * n))
    p.gira('Reloj', x=7 * sin(w * n + .5) * f)


class Cliente:
    def __init__(s, nombre, arm):
        s.n, s.arm, s.B = nombre, arm, arm.data.bones
        s.b = {k: s.B[k].head_local.copy() for k in s.B.keys()}
        s.pierna = s.b['MusloI'].z
    # -- piezas comunes
    def pies(s, p, de=(0, 0, 0), di=(0, 0, 0), gi=0, gd=0):
        for l, d, g in (('I', di, gi), ('D', de, gd)):
            m = s.b['Pie' + l] + V(d)
            # Girar sobre la punta al levantar el talon.
            if g > 0:
                t = s.B['Pie' + l].tail_local - s.B['Pie' + l].head_local; m = m + t - R(g) @ t
            p.ik.append(('Muslo' + l, 'Pierna' + l, 'Pie' + l, m, (.12 * (1 if l == 'I' else -1), -1, 0), R(g), None))
    def brazo(s, p, l, meta, polo=(.6, .7, -.3), dedos=None, bajo=False):
        """meta y polo se dan para el lado izquierdo, en el espacio del pecho en reposo."""
        q = 1 if l == 'I' else -1; pre = 'Bajo' if bajo else ''
        m = pre + 'Mano' + l; final = None
        if dedos is not None:
            t = s.B[m].tail_local - s.B[m].head_local
            final = t.rotation_difference(V((dedos[0] * q, dedos[1], dedos[2])))
        p.ik.append((pre + 'Brazo' + l, pre + 'Ante' + l, m, (meta[0] * q, meta[1], meta[2]), (polo[0] * q, polo[1], polo[2]), final, 'Pecho'))
    def cuelga(s, p, l, x=0, y=0, z=0, bajo=False):
        m = ('BajoMano' if bajo else 'Mano') + 'I'; a = s.b[m]
        s.brazo(p, l, (a.x + x, a.y + y, a.z + z), (.7, .75, -.2), None, bajo)
    def respira(s, p, w, f=1):
        p.gira('Pecho', x=-1.6 * sin(w) * f); p.gira('Torso', x=.7 * sin(w - .4) * f); p.gira('Cuello', x=1.0 * sin(w - .5) * f)
    def agua(s, p, w, fuerza):
        if 'Pez' not in s.B: return
        p.mueve('Pez', 1.0 * sin(w), 0, 1.3 * sin(w * 2 + .5)); p.gira('Aguja', y=-105 + 200 * fuerza + (5 * sin(w * 9) if fuerza > .5 else 1.5 * sin(w * 2)))
        for i in range(4):
            u = (w / TAU * (3 if fuerza > .5 else 1) + i * .27) % 1; q = sin(PI * u) ** .6 * (.45 + .9 * fuerza)
            p.mueve('Burbuja%d' % i, 2 * sin(u * 9 + i), 0, 40 * u); p.esc['Burbuja%d' % i] = (max(.01, q),) * 3
    def lleva(s, p, w=0):
        c = s.b['Carga']; an = {'Lumbrea': 12, 'Bruk': 22, 'Vexi': 12, 'Glorp': 15}[s.n]
        for l in 'ID': s.brazo(p, l, (an, c.y + 7, c.z - 5), (.9, .25, -.6), (-.35, -1, .10))
    def cruza(s, p, w=0):
        """Brazos cruzados sobre el pecho."""
        c = s.b['Carga']; f = -s.dim('frente')
        s.brazo(p, 'I', (-s.dim('cruce'), f - 2, s.dim('alto') + 2), (1, -.2, -.5), (-1, .05, .35)); s.brazo(p, 'D', (-s.dim('cruce') * .8, f + 2, s.dim('alto') - 4), (1, -.2, -.5), (-1, .1, -.1))
    def dim(s, k): return {'Lumbrea': dict(frente=19, cruce=5, alto=119), 'Bruk': dict(frente=44, cruce=6, alto=112), 'Vexi': dict(frente=19, cruce=6, alto=121), 'Glorp': dict(frente=36, cruce=-9, alto=80)}[s.n][k]

    # -- clips
    def Reposo(s, p, t):
        w = t * TAU; s.respira(p, w * 2); lado = sin(w)
        p.mueve('Cadera', 2.2 * lado, 0, -1.4 - .5 * cos(w * 2) - (2 if s.n == 'Bruk' else 0)); p.gira('Cadera', y=1.6 * lado); p.gira('Torso', y=-2 * lado); s.pies(p)
        mira = 16 * pulso(t, .18, .42, .07) - 20 * pulso(t, .56, .82, .07); p.gira('Cabeza', z=mira, x=2 * sin(w * 2 + 1), y=.25 * mira)
        for l, q in (('I', 1), ('D', -1)): s.cuelga(p, l, 1 + .6 * sin(w * 2), -1 - 1.5 * sin(w + q), .8 * sin(w * 2 + .6))
        if s.n == 'Vexi':
            s.brazo(p, 'I', (4, -19, 112), (1, .1, -.6), (-1, -.15, -.1), True); s.brazo(p, 'D', (3, -21, 110), (1, .1, -.6), (-1, -.15, -.1), True)
        if s.n == 'Lumbrea': s.brazo(p, 'D', (15, -13, 112 + sin(w * 2)), (.8, .6, -.5), (-.5, -.5, .5))
        if s.n == 'Bruk': p.gira('Mandibula', x=1.5 + 1.5 * sin(w * 2)); p.gira('Cabeza', y=4 * sin(w))
        rostro(p, .86, 0, .8, 0, parpadeo(t, .16, .5, .54, .9)); colgantes(p, w, 1, 0, 1); s.agua(p, w, .12)
    def paso(s, p, t, apoyo, alto, ancho, talon, punta, rodilla):
        """Pisada de talon a punta. ancho acerca (-) o separa (+) los pies; en el apoyo el pie va a la velocidad de ZANCADA."""
        am = ZANCADA[s.n] * apoyo / 2; pie = []
        for f0, l in ((0, 1), (.5, -1)):
            u = (t + f0) % 1
            if u < apoyo:
                k = u / apoyo; y = -am + 2 * am * k; z = 0; g = -talon * (1 - s01(k * 5)) + punta * s01((k - .68) / .32)
            else:
                k = (u - apoyo) / (1 - apoyo); y = am - 2 * am * s01(k); z = alto * sin(PI * k ** .8) ** 1.3
                g = (punta + rodilla * sin(PI * min(1, k * 1.8))) * (1 - s01(k * 1.35)) - talon * s01(k * 1.6 - .6)
            pie.append(((ancho * l, y, z), g))
        s.pies(p, pie[1][0], pie[0][0], pie[0][1], pie[1][1])
    def marcha_bruk(s, p, t, lleva):
        """Mole: cae sobre cada pie, el peso pasa de lado a lado y los brazos llegan tarde."""
        w = t * TAU; c, l = cos(w), sin(w - .15); f = (2 * t) % 1
        golpe = s01(f / .16) * (1 - s01((f - .16) / .62))   # hundida corta tras cada pisada
        s.paso(p, t, .56, 9, 3.5, 11, 20, 14)
        p.mueve('Cadera', 6.5 * l, 1.2 * golpe, -9 - 5.5 * golpe); p.gira('Cadera', z=-8 * c, y=5.5 * l, x=5)
        p.gira('Torso', z=5 * c, y=-3 * sin(w - .5), x=2 + 2.5 * golpe); p.gira('Pecho', z=9 * cos(w - .35), y=-1.5 * sin(w - .7), x=3 + 2 * golpe)
        p.gira('Cuello', z=-6 * cos(w - .3), x=-4); p.gira('Cabeza', y=-3.5 * sin(w - 1.), x=-4 + 4.5 * pulso((f - .1) % 1, 0, .3, .2)); p.gira('Mandibula', x=1.5 + 5 * golpe)
        if lleva: s.lleva(p)
        else:
            for m, q in (('I', 1), ('D', -1)): a = cos(w - .45) * q; s.cuelga(p, m, 6, a * 25 - 6, abs(a) * 5 - 2.5 * golpe)
    def marcha_vexi(s, p, t, lleva):
        """Pasarela: pisa casi en linea, cadera marcada, torso alto y cabeza quieta."""
        w = t * TAU; c, l = cos(w), sin(w - .1)
        s.paso(p, t, .52, 13, -5.5, 8, 30, 20)
        p.mueve('Cadera', 2.6 * l, 0, -6.5 - 1.3 * cos(2 * w - .5)); p.gira('Cadera', z=-11 * c, y=-6 * l, x=1)
        p.gira('Torso', z=9 * c, y=6.5 * l, x=-2); p.gira('Pecho', z=8 * cos(w - .25), y=2 * l, x=-1 + 1. * cos(2 * w)); p.gira('Cuello', z=-5 * c, y=-1.5 * l, x=1); p.gira('Cabeza', z=-1.5 * c, y=-2.5 * sin(w - .5), x=-1 - 1. * cos(2 * w + .6))
        for m, q in (('I', 1), ('D', -1)):
            a = cos(w - .3) * q
            if lleva: s.cuelga(p, m, 0, 9 * a, 0, True)
            else: s.cuelga(p, m, 5, a * 16 - 1, abs(a) * 3.5); s.brazo(p, m, (4 + q, -20, 112 + q + .8 * cos(2 * w)), (1, .1, -.6), (-1, -.15, -.1), True)
        if lleva: s.lleva(p)
    def marcha(s, p, t, lleva=False):
        if s.n in ('Bruk', 'Vexi'):
            w = t * TAU; (s.marcha_bruk if s.n == 'Bruk' else s.marcha_vexi)(p, t, lleva)
            rostro(p, .82 if s.n == 'Bruk' else .74, 0, 1 if lleva else .7); colgantes(p, w, 1.5, 16, 1); s.agua(p, w, .2); return
        w = t * TAU; L = ZANCADA[s.n]; apoyo = .44; am = L * apoyo / 2; alto = {'Lumbrea': 17, 'Bruk': 12, 'Vexi': 15, 'Glorp': 14}[s.n]; pie = []
        for f0 in (0, .5):
            u = (t + f0) % 1
            if u < apoyo:
                k = u / apoyo; y = -am + 2 * am * k; z = 0; g = -14 * (1 - s01(k * 5)) + 26 * s01((k - .70) / .30)
            else:
                k = (u - apoyo) / (1 - apoyo); y = am - 2 * am * s01(k) + 0; z = alto * sin(PI * min(1, k * 1.06)) ** 1.2 if k < .94 else 0; g = 26 + 22 * sin(PI * min(1, k * 1.7)) * (1 - k) - 40 * s01(k * 1.1)
            pie.append(((0, y, z), g))
        s.pies(p, pie[1][0], pie[0][0], pie[0][1], pie[1][1])
        baja = {'Lumbrea': 7, 'Bruk': 7, 'Vexi': 8, 'Glorp': 4}[s.n]; bot = {'Lumbrea': 2.6, 'Bruk': 3.2, 'Vexi': 1.6, 'Glorp': 3.2}[s.n]
        c = cos(w); p.mueve('Cadera', (3.4 if s.n in ('Bruk', 'Glorp') else 1.6) * sin(w + .5), 0, -baja - bot * cos(2 * w - .5)); p.gira('Cadera', z=-7 * c, y=(7 if s.n == 'Glorp' else 5 if s.n == 'Bruk' else 2.5) * sin(w + .5), x=4)
        p.gira('Torso', z=6 * c, y=-2 * sin(w + .5)); p.gira('Pecho', z=8 * c, x=3 + 1.4 * cos(2 * w)); p.gira('Cuello', z=-6 * c, x=-4); p.gira('Cabeza', y=-2 * sin(w), x=-2 - 1.6 * cos(2 * w + .6))
        if lleva:
            s.lleva(p)
            if s.n == 'Vexi':
                for l, q in (('I', 1), ('D', -1)): s.cuelga(p, l, 0, 8 * c * q, 0, True)
        else:
            for l, q in (('I', 1), ('D', -1)):
                a = c * q; z = {'Lumbrea': 24, 'Bruk': 20, 'Vexi': 9, 'Glorp': 15}[s.n]
                s.cuelga(p, l, 2, a * z - 3, abs(a) * z * .22)
                if s.n == 'Vexi': s.brazo(p, l, (4 + q, -20, 112 + q), (1, .1, -.6), (-1, -.15, -.1), True)
        rostro(p, .9, 0, 1 if lleva else .7); colgantes(p, w, 1.5, 16, 1); s.agua(p, w, .2)
        if s.n == 'Bruk': p.gira('Mandibula', x=2 + 2 * cos(2 * w))
    def Caminar(s, p, t): s.marcha(p, t)
    def Llevar(s, p, t): s.marcha(p, t, True)
    def Impaciente(s, p, t):
        w = t * TAU; s.respira(p, w * 2, 1.4); golpe = max(0, sin(w * 6)) if (t % .5) < .36 else 0
        p.mueve('Cadera', -4, 0, -2); p.gira('Cadera', y=-3); p.gira('Torso', y=5); s.pies(p, (0, 0, 0), (2, -3, 0), -19 * golpe, 0)
        mira = pulso(t, .52, .86, .07)
        p.gira('Cabeza', y=-5, z=-18 * pulso(t, .1, .4, .07), x=3 + 13 * mira)
        if s.n == 'Vexi':
            s.cruza(p); s.brazo(p, 'I', (9 - 2 * mira, -27, 112 + 14 * mira), (1, .2, -.7), (-.4, -1, .1), True); s.brazo(p, 'D', (20, -6, 98), (1, .5, -.2), (-.6, -.5, -.5), True)
        elif s.n == 'Lumbrea': s.brazo(p, 'I', (14, 6, 101), (1, .8, 0), (-.6, .1, -.6)); s.brazo(p, 'D', (9 + 2 * golpe, -22, 128 + 1.5 * sin(w * 6)), (1, .3, -.6), (-.3, -.7, .6))
        elif s.n == 'Bruk': s.cruza(p); p.gira('Mandibula', x=3 * golpe)
        else: s.brazo(p, 'I', (28, 0, 60), (1, .8, .2), (-.8, -.3, -.4)); s.brazo(p, 'D', (13, -34, 82 + 2.5 * max(0, sin(w * 9)) * mira), (1, .1, -.5), (-.7, -.6, .1))
        rostro(p, .56, .25, -.35, 0, parpadeo(t, .3, .92)); colgantes(p, w, 1.2, 0, 2); s.agua(p, w, .55)
    def Enojo(s, p, t):
        w = t * TAU; sac = sin(w * 8); pis = max(0, sin(w * 2)) ** 2
        p.mueve('Cadera', 0, 0, -4 + 2 * abs(sin(w * 2))); p.gira('Torso', x=7 + 2 * sac); p.gira('Pecho', z=5 * sin(w * 2)); p.gira('Cabeza', x=2 - 4 * abs(sac), z=9 * sin(w * 2) + 2 * sac, y=2 * sac)
        s.pies(p, (0, 0, 0), (0, -2 * pis, 13 * pis), 0, 0)
        a = 5 * sac
        if s.n == 'Bruk':
            g = abs(sin(w * 2)); s.brazo(p, 'I', (15 + 20 * g, -52, 118), (1, 0, .1), (-1, -.2, 0)); s.brazo(p, 'D', (15 + 20 * g, -52, 118), (1, 0, .1), (-1, -.2, 0)); p.gira('Mandibula', x=17 + 5 * sac)
        else:
            h = {'Lumbrea': (30, -22, 143), 'Vexi': (34, -18, 146), 'Glorp': (47, -20, 96)}[s.n]
            for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (h[0], h[1], h[2] + a * q), (1, .5, -.7), (.1, -.15, 1))
            if s.n == 'Vexi':
                for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (27, -20, 108 - a * q), (1, .6, -.3), (.2, -.6, .8), True)
        rostro(p, .62, 1, -1, .55 + .35 * abs(sin(w * 3))); colgantes(p, w, 3, 6, 4); s.agua(p, w, 1)
    def Feliz(s, p, t):
        """Salta con los brazos arriba y termina ofreciendo las manos para recibir el plato."""
        prep = pulso(t, 0, .14, .09); k = max(0, min(1, (t - .20) / .34)); aire = 4 * k * (1 - k); cae = pulso(t, .54, .60, .08); arr = pulso(t, .16, .60, .12)
        alto = {'Lumbrea': 26, 'Bruk': 13, 'Vexi': 18, 'Glorp': 30}[s.n]; z = alto * aire
        p.mueve('Raiz', 0, 0, z); p.mueve('Cadera', 0, 0, -1.5 - 11 * prep - 9 * cae); p.gira('Torso', x=9 * prep - 9 * arr + 6 * cae); p.gira('Cabeza', x=-12 * arr + 4 * cae, y=8 * sin(t * TAU * 2) * (1 - arr))
        s.pies(p, (0, 4 * aire, z + 7 * aire), (0, -3 * aire, z + 4 * aire), 24 * aire, 24 * aire)
        c = s.b['Carga']; an = {'Lumbrea': 12, 'Bruk': 22, 'Vexi': 12, 'Glorp': 15}[s.n]; ha = {'Lumbrea': (45, -12, 158), 'Bruk': (62, -14, 176), 'Vexi': (46, -10, 170), 'Glorp': (52, -6, 122)}[s.n]
        for l in 'ID':
            r = V(s.b['ManoI']); m = r.lerp(V(ha), arr); m = m.lerp(V((an, c.y + 7, c.z - 5)), s01((t - .62) / .16)); d = (V((.1, -.3, -1)).lerp(V((.2, -.1, 1)), arr) + V((0, -4 * arr * (1 - arr), 0))).lerp(V((-.35, -1, .1)), s01((t - .62) / .16))
            s.brazo(p, l, m, (1, .5, -.5), d)
            if s.n == 'Vexi': s.brazo(p, l, V(s.b['BajoManoI']).lerp(V((34, -16, 122)), arr), (1, .5, -.4), (.2, -.3, .3 + arr), True)
        rostro(p, 1 - .72 * arr, -.35 * arr, 1, .75 * arr); colgantes(p, t * TAU, 2, -22 * aire, 2); s.agua(p, t * TAU, .1)
        if s.n == 'Bruk': p.gira('Mandibula', x=12 * arr)

    # -- sentados: el origen queda en el piso y el asiento a 53 cm
    ASIENTO, MESA = 53, 77.5
    def sienta(s, p, sube=0):
        """Baja la cadera al asiento y dobla las piernas hacia delante. Devuelve cuanto bajo el cuerpo."""
        grueso = {'Lumbrea': 10, 'Bruk': 16, 'Vexi': 11, 'Glorp': 13}.get(s.n, 9.5); h = s.b['MusloI']; r = s.b['PiernaI']; t = s.b['PieI']
        dz = s.ASIENTO + grueso - h.z; alto = h.z + dz; L1, L2 = (r - h).length, (t - r).length; p.mueve('Cadera', 0, 0, dz + sube)
        z = max(t.z, alto - L2 * .97); y = -L1 * .93 - (L2 * .25 if z > t.z + 1 else 0)
        s.pies(p, (0, y - t.y + h.y, z - t.z), (0, y - t.y + h.y, z - t.z)); return dz
    def Comer(s, p, t):
        """Dos bocados por vuelta: la mano va del plato a la boca, mastica y mira alrededor."""
        w = t * TAU; dz = s.sienta(p, .4 * sin(w * 4)); m = s.MESA - dz; c = s.b['Carga']; g = s.b['Grito']; boca = V((4, -31, 122)) if s.n == 'Glorp' else V((2.5, g.y - 6, g.z - 4)); an = {'Bruk': 24, 'Glorp': 17}.get(s.n, 12)
        sube = max(pulso(t, .10, .20, .09), pulso(t, .56, .66, .09)); muerde = max(pulso(t, .17, .20, .05), pulso(t, .63, .66, .05)); mastica = max(pulso(t, .27, .45, .05), pulso(t, .73, .90, .05))
        s.respira(p, w * 2); p.gira('Torso', x=5 + 3 * sube); p.gira('Cabeza', x=5 + 7 * muerde - 3 * sube, z=20 * pulso(t, .30, .46, .06) - 17 * pulso(t, .76, .92, .06), y=1.5 * sin(w * 10) * mastica)
        plato = V((-an * .45, c.y + 2, m + 7)); s.brazo(p, 'D', (-1 * (plato.lerp(V((-boca.x, boca.y, boca.z)), sube)).x, plato.lerp(boca, sube).y, plato.lerp(boca, sube).z), (.9, .5, -.7), V((-.25, -1, .05)).lerp(V((-.5, .3, .8)), sube))
        s.brazo(p, 'I', (an + 3, c.y + 5, m + 5 + .5 * sin(w * 2)), (.9, .5, -.6), (-.5, -1, -.05))
        if s.n == 'Vexi':
            for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (12 + q, -27, m + 4), (1, .3, -.4), (-.6, -1, 0), True)
        if s.n == 'Bruk': p.gira('Mandibula', x=15 * muerde + 4 * abs(sin(w * 10)) * mastica)
        rostro(p, .84 - .25 * mastica, 0, .9 - .5 * mastica * abs(sin(w * 10)), .6 * muerde + .12 * mastica * abs(sin(w * 10)), parpadeo(t, .04, .5, .97)); colgantes(p, w, .8, 4, 2); s.agua(p, w, .12)
    def Beber(s, p, t):
        """Un trago largo por vuelta. La mano nunca suelta el vaso: ClienteNave.cpp lo mueve con ella."""
        w = t * TAU; dz = s.sienta(p, .3 * sin(w * 4)); m = s.MESA - dz; c = s.b['Carga']; g = V((0, -25, 126)) if s.n == 'Glorp' else V(s.b['Grito'])
        sube = pulso(t, .16, .56, .13); traga = pulso(t, .32, .54, .05); gusto = pulso(t, .72, .92, .06)
        s.respira(p, w * 2); p.gira('Torso', x=4 - 3 * sube); p.gira('Cabeza', x=5 * (1 - sube) - 7 * traga + 1.2 * sin(w * 14) * traga, z=17 * gusto, y=5 * gusto)
        vaso = V((10, -37, m + 9)); s.brazo(p, 'D', vaso.lerp(V((10, g.y, g.z - 17)), sube), (.9, .5, -.7), (-.45, -1, .1))
        s.brazo(p, 'I', ({'Bruk': 24, 'Glorp': 17}.get(s.n, 12) + 3, c.y + 5, m + 5 + .5 * sin(w * 2)), (.9, .5, -.6), (-.5, -1, -.05))
        if s.n == 'Vexi':
            for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (12 + q, -27, m + 4), (1, .3, -.4), (-.6, -1, 0), True)
        rostro(p, .84 - .5 * traga - .3 * gusto, 0, .9, .25 * traga, parpadeo(t, .06, .64, .97)); colgantes(p, w, .8, 4, 2); s.agua(p, w, .12)
    def Conducir(s, p, t, moto=False):
        w = t * TAU; dz = s.sienta(p, .3 * sin(w * 2)); vira = sin(w); m = 86 - dz; an = {'Bruk': 18, 'Glorp': 14}.get(s.n, 11); y = {'Bruk': -64, 'Glorp': -50}.get(s.n, -46)
        if moto: an, y = 31, -58
        s.respira(p, w); p.gira('Torso', x=13 if moto else 1, y=1.5 * vira); p.gira('Pecho', x=5 if moto else 0); p.gira('Cabeza', x=-13 if moto else -1, z=5 * sin(w - .5), y=2 * vira)
        for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (an, y - (3 * q * vira if moto else 0), m + (0 if moto else 3 * vira * q)), (.9, .4, -.7), (-.15, -1, .25))
        if s.n == 'Vexi':
            for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (6 + q, -21, m - 14), (1, .1, -.6), (-1, -.15, -.1), True)
        rostro(p, .88, 0, .9, 0, parpadeo(t, .3)); colgantes(p, w, .8, 9 if moto else 4, 1); s.agua(p, w, .15)


def hornear(nombre, D=D, clase=Cliente, CUADROS=CUADROS, prefijo='AN_Cli_', solo=None):
    bpy.ops.wm.open_mainfile(filepath=str(D / (nombre + '.blend')))
    sc = bpy.context.scene; sc.render.fps = 30; sc.frame_start = 1
    a = next(o for o in sc.objects if o.type == 'ARMATURE'); a.name = 'Armature'
    for x in list(bpy.data.actions):
        if not solo or x.name.rsplit('_', 1)[-1] in solo: bpy.data.actions.remove(x)
    bpy.ops.object.select_all(action='DESELECT'); a.select_set(True); bpy.context.view_layer.objects.active = a
    c = clase(nombre, a); (D / 'Acciones').mkdir(exist_ok=True)
    rest = {b.name: b.matrix_local.to_quaternion() for b in a.data.bones}
    for clip, N in CUADROS.items():
        if solo and clip not in solo: continue
        a.animation_data_clear(); sc.frame_end = N + 1; previo = {}
        for i in range(N + 1):
            p = Pose(a); getattr(c, clip)(p, i / N if clip in ('Feliz',) or i < N else 0.0)
            for n, (q, l, e) in p.resuelve().items():
                pb = a.pose.bones[n]; r = rest[n]; pb.rotation_mode = 'QUATERNION'
                q = r.inverted() @ q @ r
                if n in previo and previo[n].dot(q) < 0: q.negate()
                previo[n] = q.copy()
                pb.rotation_quaternion = q; pb.location = r.inverted() @ l; pb.scale = e
                for ch in ('location', 'rotation_quaternion', 'scale'): pb.keyframe_insert(ch, frame=i + 1)
        act = a.animation_data.action; act.name = '%s%s_%s' % (prefijo, nombre, clip); act.use_fake_user = True; sc.frame_set(1)
        bpy.ops.export_scene.fbx(filepath=str(D / 'Acciones' / (act.name + '.fbx')), object_types={'ARMATURE'}, use_selection=True, add_leaf_bones=False, bake_anim=True, bake_anim_use_nla_strips=False,
                                 bake_anim_use_all_actions=False, bake_anim_simplify_factor=0)
        a.animation_data_clear()
        for pb in a.pose.bones: pb.matrix_basis = Matrix.Identity(4)
    bpy.ops.wm.save_as_mainfile(filepath=str(D / (nombre + '.blend')), compress=True)
    print('ACCIONES_OK', nombre, len(bpy.data.actions), flush=True)


if __name__ == '__main__':
    A = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    solo = next((a[8:].split(',') for a in A if a.startswith('--clips=')), None)
    for n in [a for a in A if not a.startswith('--')] or ZANCADA: hornear(n, solo=solo)
