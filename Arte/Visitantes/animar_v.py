"""blender -b --factory-startup --python-exit-code 1 -P Arte/Visitantes/animar_v.py -- [Nombre ...]
Clips de las visitas humanas (los mismos nombres que los clientes) y de las mascotas (Reposo y Caminar).
PASO (cm por ciclo de Caminar) se repite en VisitasJE.cpp."""
import sys, math
from pathlib import Path
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parent / 'Clientes'))
import animar as A
from animar import *
PASO = {'Rosa': 92, 'Ramon': 138, 'Pia': 136, 'Noa': 140, 'Perro': 44, 'Gato': 46, 'Pompon': 26, 'Globito': 60, 'Guijarro': 24}
A.ZANCADA.update(PASO)
CLIPS = {**A.CUADROS, 'Moto': 60}
CLIPS_M = {'Reposo': 90, 'Caminar': 20}


class Persona(Cliente):
    """Humano. alto, bot, brazo, cadera: su forma de andar."""
    AIRE = {'Rosa': dict(alto=7, bot=1.1, brazo=11, cadera=5, lado=2.6, enc=9), 'Ramon': dict(alto=10, bot=2.4, brazo=19, cadera=4, lado=3.6, enc=2), 'Pia': dict(alto=13, bot=2.4, brazo=20, cadera=7, lado=1.6, enc=0), 'Noa': dict(alto=13, bot=2.8, brazo=24, cadera=5, lado=1.4, enc=3)}
    def an(s): return s.b['ManoI'].x * .42
    def dim(s, k): return dict(frente=18 if s.n != 'Ramon' else 27, cruce=5, alto=s.b['Carga'].z + 3)[k]
    def lleva(s, p, w=0):
        c = s.b['Carga']
        for l in 'ID': s.brazo(p, l, (s.an(), c.y + 7, c.z - 5), (.9, .25, -.6), (-.35, -1, .10))
    def cosas(s, p, w, f=1):
        p.gira('Bolso', x=8 * sin(w) * f, y=4 * sin(w + 1) * f); p.gira('Camara', x=-3 + 3 * sin(w * 2) * f, z=4 * sin(w) * f); colgantes(p, w, 1.0 * f, 5 * f, 1)
    def Reposo(s, p, t):
        w = t * TAU; s.respira(p, w * 2); lado = sin(w); p.mueve('Cadera', 2.4 * lado, 0, -1.3 - .4 * cos(w * 2)); p.gira('Cadera', y=1.8 * lado, z=2 * lado); p.gira('Torso', y=-2.4 * lado, x=s.AIRE[s.n]['enc'] * .6); s.pies(p)
        mira = 20 * pulso(t, .16, .40, .06) - 24 * pulso(t, .56, .80, .06); p.gira('Cabeza', z=mira, x=2 * sin(w * 2 + 1) - s.AIRE[s.n]['enc'] * .4, y=.2 * mira)
        for l, q in (('I', 1), ('D', -1)): s.cuelga(p, l, 1.2 + .5 * sin(w * 2), -2 - 1.5 * sin(w + q), .7 * sin(w * 2 + .6))
        c = s.b['Carga']
        if s.n == 'Rosa': s.brazo(p, 'I', (9, -17, c.z - 2), (1, .3, -.6), (-1, -.3, .1)); s.brazo(p, 'D', (6, -19, c.z - 4), (1, .3, -.6), (-1, -.3, .1))
        if s.n == 'Ramon': s.brazo(p, 'I', (16, -20, s.b['Cadera'].z + 5), (1, .6, 0), (-.7, -.2, -.6)); s.brazo(p, 'D', (16, -20, s.b['Cadera'].z + 5), (1, .6, 0), (-.7, -.2, -.6))
        if s.n == 'Pia': f = pulso(t, .54, .84, .07); s.brazo(p, 'D', V(s.b['ManoI']).lerp(V((7, -27, s.b['Grito'].z + 6)), f), (1, .3, -.6), V((.05, -.2, -1)).lerp(V((-.5, -.4, .7)), f))
        if s.n == 'Noa': s.brazo(p, 'D', (21, 0, s.b['Cadera'].z + 9), (1, .7, 0), (-.8, -.2, -.5))
        rostro(p, .92, 0, 1, 0, parpadeo(t, .14, .47, .52, .88)); s.cosas(p, w, .6)
    def marcha(s, p, t, lleva=False):
        a = s.AIRE[s.n]; w = t * TAU; c = cos(w); s.paso(p, t, .5, a['alto'], -1.5, 12, 26, 18)
        p.mueve('Cadera', a['lado'] * sin(w - .1), 0, -4.5 - a['bot'] * cos(2 * w - .5)); p.gira('Cadera', z=-a['cadera'] * c, y=-2.6 * sin(w - .1), x=2 + a['enc'] * .4); p.gira('Torso', z=a['cadera'] * c, y=2 * sin(w), x=a['enc'] * .7); p.gira('Pecho', z=7 * cos(w - .2), x=1.5 + 1.2 * cos(2 * w)); p.gira('Cuello', z=-5 * c, x=-2 - a['enc'] * .5); p.gira('Cabeza', y=-1.6 * sin(w - .4), x=-1 - 1.4 * cos(2 * w + .6), z=-2 * c)
        if lleva: s.lleva(p)
        else:
            for l, q in (('I', 1), ('D', -1)):
                b = cos(w - .25) * q; k = a['brazo'] * (.35 if s.n == 'Rosa' and l == 'I' else 1); s.cuelga(p, l, 2.5, b * k - 4, abs(b) * k * .20 + (12 if s.n == 'Rosa' and l == 'I' else 0))
        rostro(p, .92, 0, 1); s.cosas(p, w, 1.3)
    def Impaciente(s, p, t):
        w = t * TAU; s.respira(p, w * 2, 1.4); g = max(0, sin(w * 6)) if (t % .5) < .36 else 0; mira = pulso(t, .50, .84, .07); c = s.b['Carga']
        p.mueve('Cadera', -4, 0, -2); p.gira('Cadera', y=-3); p.gira('Torso', y=5); s.pies(p, (0, 0, 0), (2, -3, 0), -19 * g, 0); p.gira('Cabeza', y=-5, z=-20 * pulso(t, .1, .4, .07) + 6 * mira, x=2 + 15 * mira)
        s.brazo(p, 'D', (12, 3, s.b['Cadera'].z + 8) if s.n != 'Ramon' else (22, -2, s.b['Cadera'].z + 8), (1, .7, 0), (-.8, -.2, -.5)); a = V((12, 0, s.b['Cadera'].z + 8)); s.brazo(p, 'I', a.lerp(V((3, -26, c.z + 9)), max(mira, .0)) if s.n != 'Noa' else (4, -24, c.z + 6 + 5 * mira), (1, .2, -.5), (-1, -.1, .15))
        rostro(p, .62, .3, -.4, 0, parpadeo(t, .3, .92)); s.cosas(p, w, .8)
    def Enojo(s, p, t):
        w = t * TAU; sac = sin(w * 8); pis = max(0, sin(w * 2)) ** 2; ho = s.b['BrazoI']
        p.mueve('Cadera', 0, 0, -4 + 2 * abs(sin(w * 2))); p.gira('Torso', x=7 + 2 * sac); p.gira('Pecho', z=5 * sin(w * 2)); p.gira('Cabeza', x=-2 - 4 * abs(sac), z=9 * sin(w * 2) + 2 * sac, y=2 * sac); s.pies(p, (0, 0, 0), (0, -2 * pis, 11 * pis))
        for l, q in (('I', 1), ('D', -1)): s.brazo(p, l, (ho.x * 1.9, -20, ho.z + 10 + 5 * sac * q), (1, .5, -.7), (.1, -.15, 1))
        rostro(p, .66, 1, -1, .55 + .35 * abs(sin(w * 3))); s.cosas(p, w, 2.5)
    def Feliz(s, p, t):
        prep = pulso(t, 0, .14, .09); k = max(0, min(1, (t - .20) / .34)); aire = 4 * k * (1 - k); cae = pulso(t, .54, .60, .08); arr = pulso(t, .16, .60, .12); z = {'Rosa': 7, 'Ramon': 11}.get(s.n, 24) * aire; ho = s.b['BrazoI']
        p.mueve('Raiz', 0, 0, z); p.mueve('Cadera', 0, 0, -2 - 10 * prep - 8 * cae); p.gira('Torso', x=9 * prep - 8 * arr + 6 * cae); p.gira('Cabeza', x=-11 * arr + 4 * cae, y=8 * sin(t * TAU * 2) * (1 - arr)); s.pies(p, (0, 4 * aire, z + 6 * aire), (0, -3 * aire, z + 3 * aire), 22 * aire, 22 * aire)
        c = s.b['Carga']; u = s01((t - .62) / .16)
        for l in 'ID':
            m = V(s.b['ManoI']).lerp(V((ho.x * 2.1, -10, ho.z + 40)), arr).lerp(V((s.an(), c.y + 7, c.z - 5)), u); d = (V((.1, -.3, -1)).lerp(V((.2, -.1, 1)), arr) + V((0, -4 * arr * (1 - arr), 0))).lerp(V((-.35, -1, .1)), u); s.brazo(p, l, m, (1, .5, -.5), d)
        rostro(p, 1 - .7 * arr, -.35 * arr, 1, .75 * arr); s.cosas(p, t * TAU, 2)
    def Comer(s, p, t):
        super().Comer(p, t); c = s.b['Mascara'].z / 157   # la mascara baja al cuello mientras come
        p.mueve('Mascara', 0, -2.5, -13.5 * c)
    def Beber(s, p, t):
        super().Beber(p, t); p.mueve('Mascara', 0, -2.5, -13.5 * s.b['Mascara'].z / 157)
    def Moto(s, p, t): s.Conducir(p, t, True)


class Mascota(Cliente):
    def __init__(s, nombre, arm):
        s.n, s.arm, s.B = nombre, arm, arm.data.bones; s.b = {k: s.B[k].head_local.copy() for k in s.B.keys()}
    def cola(s, p, w, amp, x=0):
        for j, l in enumerate('abc'): p.gira('Cola' + l, z=amp * sin(w - j * .8), x=x + (4 * sin(w * .5 - j) if s.n == 'Gato' else 0))
    def Reposo(s, p, t):
        w = t * TAU; mira = 24 * pulso(t, .12, .40, .06) - 28 * pulso(t, .56, .84, .06); ab = .9
        if s.n == 'Globito':
            p.mueve('Cadera', 3 * sin(w), 0, 4 * sin(w * 2)); p.gira('Cadera', y=5 * sin(w), z=.6 * mira); s.nada(p, w, 1); rostro(p, ab, 0, 1, 0, parpadeo(t, .3, .7)); return
        if s.n == 'Pompon':
            p.mueve('Cadera', 0, 0, -1 + 1.2 * sin(w * 3)); p.esc['Cabeza'] = (1 + .02 * sin(w * 3 + 3), 1 + .02 * sin(w * 3 + 3), 1 + .03 * sin(w * 3)); p.gira('Cabeza', z=.7 * mira, y=6 * sin(w)); s.antenas(p, w * 2, 8); rostro(p, ab, 0, 1, 0, parpadeo(t, .2, .24, .6)); return
        p.mueve('Cadera', 0, 0, -.5 + .3 * sin(w * 2)); p.gira('Pecho', x=-1.2 * sin(w * 2)); p.gira('Cuello', z=.4 * mira, x=1.5 * sin(w * 2 + .5)); p.gira('Cabeza', z=.6 * mira, y=.3 * mira if s.n == 'Perro' else .12 * mira)
        if s.n == 'Perro': s.cola(p, w * 9, 24); p.gira('Lengua', x=7 * sin(w * 9)); p.mueve('Pecho', 0, 0, .25 * sin(w * 9))
        elif s.n == 'Gato': s.cola(p, w * 2, 15)
        else: s.cola(p, w, 9)
        o = 14 * pulso(t, .46, .50, .03); p.gira('OrejaI', y=o, x=-.5 * o); p.gira('OrejaD', y=-6 * pulso(t, .86, .90, .03)); s.quieto(p); rostro(p, ab if s.n != 'Guijarro' else .7, 0, 1, 0, parpadeo(t, .22, .68))
    def quieto(s, p):
        for f in 'DT':
            for l in 'ID': n = f + l; p.ik.append(('Pata' + n, 'Cana' + n, 'Pie' + n, V(s.b['Pie' + n]), (0, 1 if f == 'T' else -1, 0), Q(), None))
    def nada(s, p, w, f):
        for j, l in enumerate('ab'): p.gira('Cola' + l, z=20 * f * sin(w * 4 - j * .9))
        for l, q in (('I', 1), ('D', -1)): p.gira('Aleta' + l, y=q * 22 * sin(w * 5), z=q * 8 * cos(w * 5))
        for j in range(4): p.gira('Cuerda%d' % j, x=3.5 * sin(w * 2 - j * .9) * f, y=3.5 * sin(w - j) * f)
    def antenas(s, p, w, a):
        for l, q in (('I', 1), ('D', -1)):
            for j, m in enumerate('ab'): p.gira('Antena%s%s' % (l, m), x=a * sin(w - j * .9 + q * .3), y=a * .5 * cos(w + j))
    def Caminar(s, p, t):
        w = t * TAU
        if s.n == 'Globito':
            p.mueve('Cadera', 0, 0, 4 * sin(w)); p.gira('Cadera', x=10 + 3 * sin(w), z=4 * sin(w)); s.nada(p, w, 1.2)
            for j in range(4): p.gira('Cuerda%d' % j, x=-9 + 3 * sin(w - j))
            rostro(p, .95); return
        if s.n == 'Pompon':
            p.mueve('Cadera', 0, 0, 1.2 + 1.6 * abs(sin(w))); p.gira('Cadera', y=5 * sin(w), x=4); s.antenas(p, w, 14)
            for k in range(3):
                for l, q in (('I', 1), ('D', -1)):
                    a = w + (0 if (k + (q > 0)) % 2 else PI); p.gira('Pata%d%s' % (k, l), x=27 * cos(a), y=-q * 22 * max(0, sin(a)))
            rostro(p, .95); return
        L = PASO[s.n]; ap = .56 if s.n != 'Guijarro' else .64; am = L * ap / 2; alto = {'Perro': 6, 'Gato': 5.5, 'Guijarro': 4.5}[s.n]
        for f in 'DT':
            for l in 'ID':
                fase = {'DI': 0, 'TD': .06, 'DD': .5, 'TI': .56}[f + l]; u = (t + fase) % 1; n = f + l
                if u < ap: y = -am + 2 * am * u / ap; z = 0; g = 22 * s01((u / ap - .75) / .25)
                else: k = (u - ap) / (1 - ap); y = am - 2 * am * s01(k); z = alto * sin(PI * k); g = 34 * (1 - k)
                p.ik.append(('Pata' + n, 'Cana' + n, 'Pie' + n, V(s.b['Pie' + n]) + V((0, y, z)), (0, 1 if f == 'T' else -1, 0), R(g), None))
        r = {'Perro': 1.3, 'Gato': .7, 'Guijarro': .5}[s.n]; p.mueve('Cadera', 0, 0, -1.4 + r * cos(2 * w)); p.gira('Cadera', z=5 * cos(w), y=3 * sin(w) * (2 if s.n == 'Guijarro' else 1)); p.gira('Pecho', z=-8 * cos(w), x=1.5 * sin(2 * w)); p.gira('Cuello', z=3 * cos(w), x=2 * sin(2 * w)); p.gira('Cabeza', x=-2 * sin(2 * w + .6))
        s.cola(p, w * (2 if s.n == 'Perro' else 1), 20 if s.n == 'Perro' else 10); p.gira('OrejaI', x=9 * sin(2 * w)); p.gira('OrejaD', x=9 * sin(2 * w + .4)); p.gira('Lengua', x=10 * sin(2 * w)); rostro(p, .92)


if __name__ == '__main__':
    X = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    for n in [a for a in X if not a.startswith('--')] or PASO:
        m = n in ('Perro', 'Gato', 'Pompon', 'Globito', 'Guijarro'); hornear(n, AQUI, Mascota if m else Persona, CLIPS_M if m else CLIPS, 'AN_Vis_', next((a[8:].split(',') for a in X if a.startswith('--clips=')), None))
