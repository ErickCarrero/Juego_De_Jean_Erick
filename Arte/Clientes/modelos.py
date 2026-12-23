"""Clientes de Puerto Madera: Lumbrea, Bruk, Vexi y Glorp. Frente hacia -Y, izquierda en +X."""
from taller import *
from atlas import ID
M = lambda n: ID[n]


def huesos(cadera, torso, pecho, cuello, cabeza, tope, hombro, codo, muneca, mano, muslo, rodilla, tobillo, punta, extra=(), y=0):
    """Esqueleto comun. Devuelve {hueso: (cabeza, cola, padre)}."""
    o = {'Raiz': ((0, 0, 0), (0, 0, 12), None), 'Cadera': ((0, y, cadera), (0, y, torso), 'Raiz'), 'Torso': ((0, y, torso), (0, y, pecho), 'Cadera'),
         'Pecho': ((0, y, pecho), (0, y, cuello[2]), 'Torso'), 'Cuello': (cuello, cabeza, 'Pecho'), 'Cabeza': (cabeza, tope, 'Cuello')}
    for s, l in ((1, 'I'), (-1, 'D')):
        m = lambda p: (p[0] * s, p[1], p[2])
        o['Brazo' + l] = (m(hombro), m(codo), 'Pecho'); o['Ante' + l] = (m(codo), m(muneca), 'Brazo' + l); o['Mano' + l] = (m(muneca), m(mano), 'Ante' + l)
        o['Muslo' + l] = (m(muslo), m(rodilla), 'Cadera'); o['Pierna' + l] = (m(rodilla), m(tobillo), 'Muslo' + l); o['Pie' + l] = (m(tobillo), m(punta), 'Pierna' + l)
    for n, a, b, p in extra: o[n] = (a, b, p)
    return o


def mano(w, a, d, t, m, s, dedos=3, abre=.55):
    """Palma y dedos cortos hacia d. s: lado."""
    a, d = V3(*a), V3(*d); d = d / np.linalg.norm(d)
    lado = np.cross(d, V3(s, 0, 0)); lado = lado / max(1e-4, np.linalg.norm(lado))
    o = [eli(a + d * t * .55, t * .72, m, w, 1.5)]
    for i in range(dedos):
        f = i - (dedos - 1) / 2
        b = a + d * t * .9 + lado * f * t * abre
        e = b + d * t * .95 + lado * f * t * .10 - V3(s, 0, 0) * t * .12
        o.append(cap(b, e, t * .30, t * .24, m, w, .8))
    b = a + d * t * .35 - V3(s, 0, 0) * t * .35 + lado * t * .35 * (1 if lado[1] < 0 else -1)
    o.append(cap(b, b + d * t * .75 - V3(s, 0, 0) * t * .42, t * .30, t * .24, m, w, .8))
    return o


def ojo(c, r, lado, iris=None, pupila='pupila', parpado='parpado', ri=.62, horizontal=False, brillo=True, w='Cabeza', tris=420, ranura=0):
    """Globo, iris, pupila y parpado movil. El parpado se modela a media altura; los clips lo abren."""
    c = V3(*c); l = 'I' if lado > 0 else 'D'
    fr = V3(.10 * lado, -1, .02); fr = fr / np.linalg.norm(fr)
    isla([eli(c, r, M('blanco_ojo' if iris else 'ojo_negro'), w)], r / 9, tris, 1)
    if iris:
        isla([eli(c + fr * r * .46, (r * ri, r * .62, r * ri), M(iris), w)], r / 11, 260, 1)
        q = (r * .50, r * .34, r * .20) if horizontal else (r * .33, r * .34, r * .38)
        isla([eli(c + fr * r * .82, q, M(pupila), w)], r / 14, 200, 1)
    if brillo: isla([eli(c + fr * r * .93 + V3(-.30 * r, 0, .36 * r), (r * .17, r * .10, r * .20), M('punto_luz'), w)], r / 18, 90, 1)
    R = r * 1.09
    def tapa(p):
        x = p - c; q = np.linalg.norm(x, axis=1)
        d = np.maximum(np.abs(q - R) - r * .05, -x[:, 2])
        return np.maximum(d, x[:, 1] - r * .25)
    isla([libre(tapa, c - R * 1.2, c + R * 1.2, M(parpado), 'Parpado' + l)], r / 11, 520, 1, ranura=ranura)


def sonrisa(c, an, r=.9, alto=.32, m='boca', w='Boca', n=9, prof=.12):
    """Arco. El hueso Boca lo voltea para el enojo."""
    c = V3(*c)
    ps = [c + V3(an * t, prof * an * t * t, alto * an * (t * t - .5)) for t in np.linspace(-1, 1, n)]
    isla([cadena(ps, [r * (.6 + .4 * math.sin(math.pi * i / (n - 1))) for i in range(n)], M(m), w)], .45, 300, 1)


def grito(c, r):
    c = V3(*c)
    isla([eli(c, r, M('boca'), 'Grito'), eli(c + V3(0, -r[1] * .45, -r[2] * .45), (r[0] * .6, r[1] * .7, r[2] * .4), M('lengua'), 'Grito', .3)], .5, 320, 1)


def cara(ojos, r, boca, grito_c):
    e = []
    for s, l in ((1, 'I'), (-1, 'D')):
        c = (ojos[0] * s, ojos[1], ojos[2]); e.append(('Parpado' + l, c, (c[0], c[1] - r, c[2]), 'Cabeza'))
    e.append(('Boca', boca, (boca[0], boca[1] - 4, boca[2]), 'Cabeza')); e.append(('Grito', grito_c, (grito_c[0], grito_c[1] - 4, grito_c[2]), 'Cabeza'))
    return e


def falda(z0, z1, alto='Cadera', tope=.85, ancho=9.0):
    """Tela que sigue a los muslos segun baja."""
    def w(p):
        f = max(0, min(1, (z1 - p[2]) / (z1 - z0))) * tope
        i = max(0, min(1, .5 + p[0] / (2 * ancho)))
        return {alto: 1 - f, 'MusloI': f * i, 'MusloD': f * (1 - i)}
    return w


def colgante(cab, a, b, z1, z2, r1=10, r2=16):
    """Pesos de una tira que cuelga: cabeza, primer hueso y segundo."""
    def w(p):
        f = max(0, min(1, (p[2] - z1) / r1))
        if f > 0: return {cab: f, a: 1 - f}
        h = max(0, min(1, (p[2] - z2 + r2 / 2) / r2))
        return {a: h, b: 1 - h}
    return w


def suelo(e): return libre(lambda p: p[:, 2], (-e, -e, -9), (e, e, 1), resta=True, k=.5)


# ---------------------------------------------------------------- Lumbrea
def lumbrea():
    E = huesos(88, 102, 118, (0, 0, 143), (0, 0, 154), (0, 0, 200), (15, 0, 135), (23, 2, 109), (28, -3, 85), (30, -5, 72), (8, 0, 88), (9, -1, 48), (9, 2, 9), (9, -14, 2),
               cara((11.5, -20.5, 176), 8, (0, -28.5, 164.5), (0, -28, 164)) + [('Carga', (0, -37, 112), (0, -37, 118), 'Pecho')])
    velos = {}
    for i, a in enumerate((58, 100, 140, 180, 220, 260, 302)):
        t = math.radians(a)
        velos[i] = (math.sin(t), -math.cos(t), 'Velo%d' % (0 if a < 90 else 3 if a > 270 else 1 if a < 180 else 2))
    for g, a in (('Velo0', 60), ('Velo1', 140), ('Velo2', 220), ('Velo3', 300)):
        t = math.radians(a); x, y = math.sin(t) * 19, -math.cos(t) * 19 + 2
        E[g + 'a'] = ((x, y, 163), (x * 1.05, y * 1.05, 138), 'Cabeza'); E[g + 'b'] = ((x * 1.05, y * 1.05, 138), (x, y, 110), g + 'a')
    # Campana: cupula hueca con el borde en ondas.
    c = V3(0, 2, 170)
    def campana(p):
        x = p - c; a = np.arctan2(x[:, 0], -x[:, 1])
        r = np.hypot(x[:, 0], x[:, 1]); z = x[:, 2]
        R = 31 + 1.6 * np.cos(a * 9) * np.clip(1 - z / 10, 0, 1) + 3.5 * np.clip(-z / 9, 0, 1) ** 2
        fuera = (np.sqrt((r / R) ** 2 + (np.maximum(z, 0) / 30) ** 2) - 1) * 28
        borde = -(z + 9 + 1.5 * np.cos(a * 9))
        hueco = np.sqrt((r / (R - 3)) ** 2 + (np.maximum(z + 4, 0) / 18) ** 2) - 1
        return np.maximum(np.maximum(fuera, borde), -hueco * 22)
    isla([libre(campana, (-38, -36, 158), (38, 40, 203), lambda p, n: M('velo_borde') if p[2] < 164.5 else M('velo'), 'Cabeza')], 1.1, 5200, 4, lados=16, ranura=1)
    for k in range(17):   # lunares de luz
        a = 2.4 * k; z = 169 + 26 * ((k * .618) % 1); r = 31 * math.sqrt(max(0, 1 - ((z - 170) / 30) ** 2))
        x, y = math.sin(a) * r, -math.cos(a) * r + 2
        if y < -14 and abs(x) < 23: continue
        isla([eli((x, y, z), 1.2 + (k % 3) * .5, M('velo_borde'), 'Cabeza')], .5, 80, 1)
    isla([cap((0, 1, 144), (0, 1, 172), 6.5, 11, M('cuello_medusa'), 'Cuello'), eli((0, 1, 169), (17, 16, 7), M('cuello_medusa'), 'Cabeza')], 1.2, 900)
    for s in (1, -1):
        ojo((11.5 * s, -20.5, 176), 8, s, parpado='velo', ranura=1)
        isla([eli((18.5 * s, -23.2, 166.5), (3.6, 1.6, 2.1), M('mejilla'), 'Cabeza', g=(0, 0, 38 * s))], .55, 110, 1)
    sonrisa((0, -30.2, 165), 4.6, .75); grito((0, -28.6, 164), (3.6, 2.2, 3.6))
    for i, (x, y, g) in velos.items():
        o = []; n = 12
        for j in range(n):
            t = j / (n - 1); r = 17 + 4 * math.sin(t * 2.6) + 1.6 * math.sin(i * 2 + t * 7)
            o.append((x * r + 1.4 * math.sin(i + t * 9), y * r + 2, 165 - (50 + 9 * (i % 3)) * t))
        isla([cadena(o, [3.4 - 2.5 * (j / (n - 1)) + .7 * math.sin(j * 2.2) for j in range(n)], M('velo_borde' if i % 2 else 'cuello_medusa'), 'Cabeza')], .8, 620, 1, pesos=colgante('Cabeza', g + 'a', g + 'b', 156, 138))
    # Gabardina
    def pliegue(a, z): return np.clip((100 - z) / 45, 0, 1) * (1.5 * np.sin(a * 7 + .6) + .8 * np.sin(a * 12))
    f = falda(52, 98, tope=.92)
    def w(p): return f(p) if p[2] < 99 else ('Torso' if p[2] < 113 else 'Pecho')
    abrigo = torno([(50, 27), (62, 24.5), (78, 20.5), (92, 16.5), (100, 15), (110, 16), (124, 17.5), (134, 17), (141, 12.5), (146, 9)], M('gabardina'), w, 0, sy=.78, onda=pliegue)
    hueco = torno([(46, 25), (62, 22.5), (78, 18.5), (90, 14)], 0, w, 0, sy=.78, onda=pliegue, resta=True, k=.6)
    corte = libre(lambda p: np.maximum(np.maximum(np.abs(p[:, 0] - 1.5) - 1.1 - np.clip((92 - p[:, 2]) / 45, 0, 1) * 4.5, p[:, 1] + 4), p[:, 2] - 95), (-12, -40, 40), (14, -4, 96), resta=True, k=.8)
    isla([abrigo, hueco, corte], 1.0, 3600, 2, lados=11)
    for s, l in ((1, 'I'), (-1, 'D')):
        isla([cap((13.5 * s, 0, 134), (23 * s, 2, 109), 7.4, 6.6, M('gabardina'), 'Brazo' + l), cap((23 * s, 2, 109), (27.4 * s, -2.4, 89), 6.6, 7.2, M('gabardina'), 'Ante' + l)], .9, 900)
        isla([toro((27.3 * s, -2.3, 89.5), 6.2, 1.5, M('forro'), 'Ante' + l, g=(12, -14 * s, 0), plano=1.7)], .7, 260)
        isla(mano('Mano' + l, (28 * s, -3, 86), (.16 * s, -.14, -1), 6.4, M('cuello_medusa'), s), .55, 900, 1)
        isla([cap((8 * s, 0, 84), (9 * s, -1, 48), 7, 5.6, M('cuello_medusa'), 'Muslo' + l), cap((9 * s, -1, 48), (9 * s, 2, 22), 5.6, 5, M('cuello_medusa'), 'Pierna' + l)], 1, 520)
        isla([cap((9 * s, 1, 31), (9 * s, 2, 10), 6.6, 6.2, M('bota_goma'), 'Pierna' + l), eli((9 * s, -5, 5.6), (7.2, 12.5, 6), M('bota_goma'), 'Pie' + l, 3), suelo(40)], .8, 760)
        isla([toro((9 * s, 1, 32), 6.6, 1.3, M('gabardina'), 'Pierna' + l, plano=1.4)], .7, 200)
    isla([torno([(98, 16.6), (103.5, 16.6)], M('forro'), 'Torso', 0, sy=.8)], .8, 420)
    isla([caja((0, -13.6, 100.7), (7, 2.4, 6.4), .8, M('dorado'), 'Torso')], .5, 160, 1)
    isla([torno([(138, 15.5), (143, 14.5), (149, 11.5)], M('forro'), 'Pecho', 2.2, sy=.86)], .8, 700)
    for z in (108, 117, 126): isla([eli((4, -14.2 + (z - 108) * .012, z), (1.7, .9, 1.7), M('dorado'), 'Pecho' if z > 113 else 'Torso')], .4, 90, 1)
    # Bolso de correo con su correa
    isla([caja((-23, 0, 84), (9, 24, 19), 2.2, M('correa'), 'Cadera')], .8, 420); isla([caja((-26.6, 0, 88), (4.4, 25, 13), 1.5, M('forro'), 'Cadera')], .7, 260)
    isla([caja((-29, 0, 83.5), (1.6, 5, 4), .6, M('dorado'), 'Cadera')], .45, 90, 1)
    isla([cadena([(-21, -3, 92), (-13, -13.6, 108), (2, -15, 122), (12, -11, 138), (13, 2, 144), (4, 12, 130), (-12, 12, 108), (-21, 4, 92)], [1.5] * 8, M('correa'), ['Torso', 'Torso', 'Pecho', 'Pecho', 'Pecho', 'Torso', 'Torso'])], .7, 700, 1)
    return E, 205


# ---------------------------------------------------------------- Bruk
def bruk():
    E = huesos(62, 78, 102, (0, -14, 134), (0, -20, 140), (0, -22, 172), (47, 2, 134), (62, 5, 97), (64, -5, 62), (64, -8, 42), (19, 0, 62), (20, -3, 36), (20, 2, 11), (20, -20, 3),
               cara((9.5, -37.5, 151), 5.6, (0, -52, 133), (0, -49.5, 135)) + [('Mandibula', (0, -24, 140), (0, -46, 130), 'Cabeza'), ('Carga', (0, -64, 108), (0, -64, 114), 'Pecho')])
    roca = lambda p, n: M('basalto_claro') if (n[1] < -.35 and abs(p[0]) < 24 and p[2] < 128) else M('basalto')
    placas = lambda p: 1.0 * np.sin(p[:, 0] * .31 + 2) * np.sin(p[:, 1] * .27) * np.sin(p[:, 2] * .24 + 1)
    cuerpo = [eli((0, 2, 100), (43, 34, 40), roca, 'Torso', 8), eli((0, 5, 124), (46, 31, 27), roca, 'Pecho', 10), eli((0, 0, 72), (34, 28, 20), roca, 'Cadera', 8)]
    for s, l in ((1, 'I'), (-1, 'D')):
        cuerpo += [eli((44 * s, 3, 134), (22, 21, 20), roca, 'Brazo' + l, 7), cap((47 * s, 2, 130), (61 * s, 5, 99), 15, 13, roca, 'Brazo' + l, 6),
                   cap((62 * s, 5, 97), (64 * s, -4, 64), 13, 17, roca, 'Ante' + l, 5)]
    isla(cuerpo, 1.7, 6800, 3, lados=22, difuso=5, relieve=placas)
    isla([eli((0, -21, 151), (21, 19, 17), M('basalto'), 'Cabeza', 5), cap((-13, -37, 157.5), (13, -37, 157.5), 5.2, 5.2, M('basalto'), 'Cabeza', 4), eli((0, -41, 146), (5, 5, 4.4), M('basalto_claro'), 'Cabeza', 3),
          eli((22, -18, 150), (4, 5, 6), M('basalto'), 'Cabeza', 2), eli((-22, -18, 150), (4, 5, 6), M('basalto'), 'Cabeza', 2)], .95, 1900, 2, lados=14, relieve=lambda p: .5 * placas(p * 2))
    isla([eli((0, -30, 133), (24, 21, 11), M('basalto_claro'), 'Mandibula', 5), cap((-14, -45, 138), (14, -45, 138), 3.4, 3.4, M('basalto_claro'), 'Mandibula', 3)], 1, 1300, 2, lados=14)
    for s in (1, -1):
        isla([cadena([(13 * s, -46, 136), (17.5 * s, -50, 140), (20 * s, -50, 146), (20 * s, -48, 151)], [3.3, 2.9, 2, .5], M('colmillo'), 'Mandibula')], .6, 320, 1)
        ojo((9.5 * s, -37.5, 151), 5.6, s, iris='iris', parpado='basalto', ri=.55)
    sonrisa((0, -51.2, 133.5), 7, .8, .22); grito((0, -46.5, 139), (9, 3.4, 4))
    for s, l in ((1, 'I'), (-1, 'D')):
        isla(mano('Mano' + l, (64 * s, -5, 63), (0, -.12, -1), 13.5, M('basalto'), s, 3, .62), 1.1, 1300, 1, lados=16)
        isla([cap((19 * s, 0, 66), (20 * s, -3, 38), 16.5, 14.5, M('peto'), 'Muslo' + l, 4), cap((20 * s, -3, 38), (20 * s, 1, 18), 14.5, 13, M('peto'), 'Pierna' + l, 4)], 1.3, 900, 2, lados=16)
        isla([toro((20 * s, 1, 17), 12.6, 2.4, M('correa'), 'Pierna' + l, plano=1.3)], 1, 260)
        isla([eli((20 * s, -5, 8.5), (15, 20, 10.5), M('basalto'), 'Pie' + l, 3)] + [eli(((20 + 8.5 * q) * s, -22, 5), (5, 6, 5), M('basalto_claro'), 'Pie' + l, 1) for q in (-1, 0, 1)] + [suelo(60)], 1, 900, 1, lados=14)
        # Tirantes
        isla([cadena([(15 * s, -31.5, 112), (22 * s, -29, 126), (27 * s, -17, 143), (28 * s, 4, 151), (24 * s, 24, 142), (14 * s, 35, 112), (9 * s, 35, 92)], [2.6] * 7, M('correa'), ['Pecho', 'Pecho', 'Pecho', 'Pecho', 'Pecho', 'Torso'])], 1, 700, 1)
        isla([cil((15.5 * s, -33.4, 111), 3.4, 2.4, .8, M('dorado'), 'Pecho', g=(82, 0, 0))], .6, 160, 1)
    # Peto: cascara sobre la panza, con pechera
    def peto(p):
        x = (p - V3(0, 2, 100)) / V3(45.2, 36.2, 42.2); a = (np.linalg.norm(x, axis=1) - 1) * 37
        y = (p - V3(0, 0, 72)) / V3(36.4, 30.4, 22.4); b = (np.linalg.norm(y, axis=1) - 1) * 26
        d = np.abs(np.minimum(a, b) + 1.4) - 1.5
        arriba = np.where((np.abs(p[:, 0]) < 19) & (p[:, 1] < 0), 113, 88 + 1.0 * np.sin(np.arctan2(p[:, 0], -p[:, 1]) * 5))
        return np.maximum(d, p[:, 2] - arriba)
    wp = lambda p: 'Cadera' if p[2] < 74 else ({'Cadera': .5, 'Torso': .5} if p[2] < 84 else 'Torso')
    isla([libre(peto, (-49, -38, 48), (49, 42, 115), M('peto'), wp)], 1.2, 3000, 2, lados=16)
    isla([caja((0, -35.2, 97), (20, 3, 13), 1.4, M('peto'), 'Torso')], .8, 260); isla([caja((0, -36.6, 103), (21, 2, 2.4), .8, M('correa'), 'Torso')], .7, 120)
    isla([cap((6, -37, 99), (7.4, -38, 112), 1.5, 1.2, M('acero'), 'Torso'), toro((7.6, -38, 114.5), 2.6, .9, M('acero'), 'Torso', g=(90, 0, 0))], .5, 300, 1)
    isla([torno([(80, 45.5), (87, 46.5)], M('correa'), 'Torso', 0, sy=.8, oy=1)], 1.1, 520); isla([caja((0, -37.5, 83.5), (13, 3.4, 9), 1.2, M('dorado'), 'Torso')], .7, 200)
    # Jardin en el hombro
    isla([eli((40, 8, 150), (21, 20, 8), M('musgo'), 'Pecho', 5), eli((22, 22, 146), (17, 14, 9), M('musgo'), 'Pecho', 6), eli((54, 4, 141), (12, 15, 9), M('musgo'), 'BrazoI', 5), eli((-42, 12, 150), (13, 12, 6), M('musgo'), 'Pecho', 4)],
         1.1, 1700, 1, lados=14, relieve=lambda p: 1.4 * np.sin(p[:, 0] * .9) * np.sin(p[:, 1] * .8 + 1) * np.sin(p[:, 2] * .9))
    for x, y, z, a, r in ((38, 4, 156, 15, 8.5), (49, 10, 151, 9, 5.8), (30, 14, 154, 8, 5)):
        isla([cap((x, y, z - 3), (x + 2, y, z + a), r * .28, r * .22, M('tallo'), 'Pecho'), cap((x + 2, y, z + a), (x + 2.6, y, z + a + r * .7), r, r * .35, M('hongo'), 'Pecho', 1)], .6, 460, 1)
    # Casco diminuto con lampara
    isla([eli((0, -21, 165), (16, 17, 12), M('casco'), 'Cabeza'), cil((0, -23, 164), 19, 2.2, 1, M('casco'), 'Cabeza', 1), cap((0, -6, 172), (0, -36, 172), 2, 2, M('casco'), 'Cabeza', 2),
          libre(lambda p: p[:, 2] - 163, (-24, -46, 145), (24, 4, 163), resta=True, k=.6)], .8, 1100, 1)
    isla([cil((0, -39, 169), 5, 5, 1, M('grafito'), 'Cabeza', g=(90, 0, 0))], .6, 240, 1); isla([eli((0, -41.4, 169), (4, 1.8, 4), M('lampara'), 'Cabeza')], .5, 140, 1)
    return E, 180


# ---------------------------------------------------------------- Vexi
def vexi():
    ex = cara((7.6, -10.6, 170), 5.5, (0, -15.6, 158.5), (0, -14.6, 158.5))
    for s, l in ((1, 'I'), (-1, 'D')):
        ex += [('BajoBrazo' + l, (14 * s, 0, 121), (27 * s, 7, 103), 'Pecho'), ('BajoAnte' + l, (27 * s, 7, 103), (25 * s, -10, 90), 'BajoBrazo' + l), ('BajoMano' + l, (25 * s, -10, 90), (23 * s, -20, 85), 'BajoAnte' + l),
               ('Bigote' + l + 'a', (11.5 * s, -4, 163), (17 * s, -8, 143), 'Cabeza'), ('Bigote' + l + 'b', (17 * s, -8, 143), (17 * s, -12, 122), 'Bigote' + l + 'a'),
               ('Pelo' + l + 'a', (7 * s, 12, 166), (9 * s, 20, 144), 'Cabeza'), ('Pelo' + l + 'b', (9 * s, 20, 144), (9 * s, 21, 116), 'Pelo' + l + 'a')]
    ex += [('Carga', (0, -36, 113), (0, -36, 119), 'Pecho'), ('Manto', (0, 12, 186), (0, 42, 204), 'Cabeza'), ('Reloj', (22, -21, 84), (22, -21, 78), 'BajoManoI')]
    E = huesos(92, 106, 120, (0, 0, 146), (0, 0, 156), (0, 6, 196), (18, 0, 139), (32, 4, 117), (35, -7, 97), (36, -11, 85), (8, 0, 92), (8.5, -1, 50), (8.5, 2, 9), (8.5, -13, 2), ex)
    luna = lambda p, n: M('piel_vexi_claro') if (n[1] < -.25 and p[2] < 176 and p[1] < 0) else M('piel_vexi')
    man = lambda p: {'Cabeza': 1 - (f := max(0, min(1, (p[1] - 8) / 18))), 'Manto': f}
    isla([eli((0, -1, 168), (13.4, 14.5, 14.5), luna, 'Cabeza', 5), eli((0, -7, 159), (8.5, 8.5, 7), luna, 'Cabeza', 5), cap((0, 3, 178), (0, 16, 193), 14, 12.5, M('piel_vexi'), man, 6),
          cap((0, 16, 193), (0, 32, 203), 12.5, 8, M('piel_vexi'), man, 5), cap((0, 32, 203), (0, 47, 203), 8, 1.6, M('piel_vexi'), man, 4),
          cap((-7, -12, 177.5), (-2, -15, 175), 2.2, 1.6, M('piel_vexi'), 'Cabeza', 2.5), cap((7, -12, 177.5), (2, -15, 175), 2.2, 1.6, M('piel_vexi'), 'Cabeza', 2.5)], .9, 4300, 3, lados=13)
    for s, l in ((1, 'I'), (-1, 'D')):
        def aleta(p, s=s):   # aleta lateral ondulada del manto
            x = p - V3(13 * s, 22, 196); t = x[:, 0] * s
            b = np.hypot(t / 15, (x[:, 1] - t * .25) / 14) - 1
            return np.maximum(np.abs(x[:, 2] - t * .35 - 1.3 * np.sin(x[:, 1] * .45)) - 1.0 + t * .03, b * 12)
        isla([libre(aleta, (min(4 * s, 30 * s), 4, 186), (max(4 * s, 30 * s), 42, 212), M('piel_vexi_claro'), 'Manto')], .7, 560, 1)
        ojo((7.6 * s, -10.6, 170), 5.5, s, iris='iris', parpado='piel_vexi', ri=.72, horizontal=True)
        for k, (dx, dy, lar, pre, r0) in enumerate(((0, 0, 1, 'Bigote', 3.0), (-4, 0, 1, 'Pelo', 3.6), (3, -3, .86, 'Pelo', 3.2))):
            q = [V3(*x) for x in (((11.5, -4, 164), (17, -8, 143), (17, -12, 120)) if pre == 'Bigote' else ((7, 11, 168), (9.5, 20, 144), (9, 22, 114)))]
            ps = []
            for t in np.linspace(0, 1, 13):
                x = (1 - t) ** 2 * q[0] + 2 * t * (1 - t) * (2 * q[1] - (q[0] + q[2]) / 2) + t * t * q[2]; x = q[0] + (x - q[0]) * lar
                f = max(0, t - .8)
                ps.append(((x[0] + dx * min(1, t * 3)) * s, x[1] + dy * t + (17 if pre == 'Pelo' else -11) * f, x[2] + 17 * f))
            isla([cadena(ps, [r0 * (1 - .82 * (j / 12) ** 1.4) for j in range(13)], M('piel_vexi' if k else 'piel_vexi_claro'), 'Cabeza')], .65, 700, 1, pesos=colgante('Cabeza', pre + l + 'a', pre + l + 'b', 156, 143))
    sonrisa((0, -15.8, 159), 3.6, .55, .3); grito((0, -14.8, 158.5), (2.8, 1.8, 3))
    isla([cap((0, 0, 143), (0, 0, 160), 5.6, 6.4, M('piel_vexi'), 'Cuello')], .9, 260)
    # Tunica entallada con panel y ribetes
    def ond(a, z): return np.clip((88 - z) / 60, 0, 1) * (1.5 * np.sin(a * 6) + .8 * np.sin(a * 11 + 1))
    f = falda(10, 90, tope=.62, ancho=16)
    w = lambda p: f(p) if p[2] < 96 else ('Torso' if p[2] < 114 else 'Pecho')
    perfil = [(7, 27), (20, 25), (45, 21), (70, 18.5), (88, 17), (100, 12.5), (108, 12), (120, 15.5), (131, 17.5), (139, 15), (146, 8)]
    def panel(p, n): return M('tunica_panel') if (abs(p[0]) < 5.5 + max(0, 90 - p[2]) * .045 and p[1] < 0 and p[2] < 126) else M('dorado') if p[2] < 10.5 else M('tunica')
    isla([torno(perfil, panel, w, 0, sy=.8, onda=ond), torno([(3, 25), (20, 22.5), (45, 18)], 0, w, 0, sy=.8, onda=ond, resta=True, k=.6)], .95, 4000, 2, lados=11)
    an = lambda z: 5.7 + max(0, 90 - z) * .045
    for s in (1, -1):
        isla([cadena([(an(z) * s, -.8 * math.sqrt(max(1, r * r - an(z) ** 2)) - .7, z) for z, r in perfil[:9]], [.75] * 9, M('dorado'), w)], .5, 420, 1)
    isla([torno([(98, 13.6), (108, 13.2)], M('faja'), 'Torso', 0, sy=.86)], .8, 460); isla([eli((0, -12, 103), (4.2, 2.2, 4.2), M('dorado'), 'Torso'), eli((0, -13.8, 103), (2.2, 1.4, 2.2), M('hongo'), 'Torso', .2)], .5, 260, 1)
    def cuello(p):
        a = np.arctan2(p[:, 0], -p[:, 1]); r = np.hypot(p[:, 0], p[:, 1] - 1); t = (p[:, 2] - 142) / 22
        R = 9.5 + 12 * np.clip(t, 0, 1.2) ** 1.4; tope = 163 - 13 * np.clip(np.cos(a), 0, 1) ** 1.5
        return np.maximum(np.maximum(np.maximum(np.abs(r - R) - .9, p[:, 2] - tope), 142 - p[:, 2]), (.55 - np.abs(a)) * 9)
    isla([libre(cuello, (-24, -24, 141), (24, 26, 165), lambda p, n: M('tunica_panel') if n[0] * p[0] + n[1] * p[1] < 0 else M('tunica'), 'Pecho')], .75, 1500, 1)
    isla([eli((0, 1, 143), (18, 13.5, 4.6), M('tunica_panel'), 'Pecho'), toro((0, 1, 141.5), 16.4, 1.1, M('dorado'), 'Pecho', 1)], .8, 800, 1)
    for s, l in ((1, 'I'), (-1, 'D')):
        isla([cap((16 * s, 0, 138), (32 * s, 4, 117), 6.6, 5.4, M('tunica'), 'Brazo' + l), cap((32 * s, 4, 117), (34.6 * s, -5.4, 100), 5.4, 9, M('tunica'), 'Ante' + l)], .85, 900)
        isla([toro((34.7 * s, -5.8, 99), 8, 1.1, M('dorado'), 'Ante' + l, g=(28, -8 * s, 0))], .6, 260)
        isla([cap((34 * s, -4, 103), (35 * s, -7, 95), 3.6, 3.2, M('piel_vexi'), 'Ante' + l)] + mano('Mano' + l, (35 * s, -7, 97), (.08 * s, -.32, -1), 5.6, M('piel_vexi'), s, 3, .5), .5, 900, 1)
        isla([cap((12 * s, 0, 121), (27 * s, 7, 103), 5, 4.2, M('tunica_panel'), 'BajoBrazo' + l), cap((27 * s, 7, 103), (25.4 * s, -7, 92.4), 4.2, 5, M('tunica_panel'), 'BajoAnte' + l)], .75, 620)
        isla([cap((25.6 * s, -5, 94), (25 * s, -10, 90), 3, 2.8, M('piel_vexi'), 'BajoAnte' + l)] + mano('BajoMano' + l, (25 * s, -10, 90), (-.12 * s, -1, -.42), 4.7, M('piel_vexi'), s, 3, .5), .45, 760, 1)
        isla([cap((8.5 * s, 0, 30), (8.5 * s, 2, 10), 4.4, 4, M('tunica'), 'Pierna' + l)], 1, 400)
        isla([eli((8.5 * s, -4.5, 5), (5.4, 11, 5), M('piel_vexi'), 'Pie' + l, 2), cap((8.5 * s, 2, 12), (8.5 * s, 2, 6), 4.6, 5, M('dorado'), 'Pie' + l, 1), suelo(30)], .7, 520, 1)
    isla([cil((22, -22, 78), 5, 2.2, .8, M('dorado'), 'Reloj', g=(68, 0, 0)), cap((22, -21, 83), (22, -20, 88), .7, .7, M('dorado'), 'Reloj', .3)], .45, 340, 1); isla([cil((22, -23.1, 78.5), 3.9, .8, .3, M('esfera_reloj'), 'Reloj', g=(68, 0, 0))], .4, 120, 1)
    return E, 207


# ---------------------------------------------------------------- Glorp
def glorp():
    pez = [('Pez', (0, 2, 122), (0, -14, 124), 'Cabeza'), ('ColaPez', (0, 12, 126), (0, 24, 130), 'Pez')]
    cr = [(n, a, b, 'Pez') for n, a, b, _ in cara((9.6, -14, 130), 6.4, (0, -19.4, 119.5), (0, -18.8, 119.5))]
    ex = pez + cr + [('Burbuja%d' % i, (x, y, 107), (x, y, 110), 'Cabeza') for i, (x, y) in enumerate(((13, -6), (-15, -3), (8, 13), (-7, 15)))]
    ex += [('Carga', (0, -46, 84), (0, -46, 90), 'Pecho'), ('Aguja', (0, -28.4, 78), (0, -28.4, 84), 'Torso'), ('BranquiaI', (12, 3, 128), (22, 5, 132), 'Pez'), ('BranquiaD', (-12, 3, 128), (-22, 5, 132), 'Pez')]
    E = huesos(52, 62, 82, (0, 0, 98), (0, 0, 102), (0, 0, 156), (29, 0, 91), (42, 2, 72), (44, -6, 53), (44, -9, 40), (12, 0, 52), (13, -2, 32), (13, 2, 12), (13, -17, 3), ex)
    isla([torno([(50, 21), (54, 25), (64, 27), (80, 27.5), (90, 26), (96, 22), (99, 20)], M('cobre'), lambda p: 'Cadera' if p[2] < 56 else 'Torso' if p[2] < 80 else 'Pecho', 0, sy=.92)], 1.1, 1700, 2, lados=13)
    isla([eli((0, 0, 51), (22, 19.5, 11), M('traje'), 'Cadera')], 1.1, 500)
    for z, R, m in ((57, 26.4, 'dorado'), (88, 26.6, 'dorado'), (100, 21.5, 'cobre')): isla([toro((0, 0, z), R, 1.9, M(m), 'Pecho' if z > 80 else 'Torso', plano=1.2)], .8, 520, 1)
    isla([toro((0, 0, 103.5), 20, 3.4, M('dorado'), 'Cabeza', plano=1.1)], .9, 640, 1)
    for k in range(10):
        a = k * math.pi / 5; isla([eli((23.4 * math.sin(a), -23.4 * math.cos(a), 103.5), 1.5, M('cobre'), 'Cabeza')], .5, 60, 1)
    # Reloj de presion: la aguja sube con el enojo
    isla([cil((0, -27, 78), 8.6, 5, 1.2, M('dorado'), 'Torso', g=(90, 0, 0))], .7, 420, 1); isla([cil((0, -29.4, 78), 7, 1, .4, M('esfera_reloj'), 'Torso', g=(90, 0, 0))], .5, 200, 1)
    isla([cap((0, -30.4, 78), (0, -30.4, 84), .75, .35, M('aguja'), 'Aguja'), eli((0, -30.6, 78), 1.3, M('grafito'), 'Aguja', .2)], .35, 140, 1)
    for s, l in ((1, 'I'), (-1, 'D')):
        isla([eli((28 * s, 0, 91), (9.5, 10.5, 10), M('cobre'), 'Brazo' + l)], .9, 420); isla([cap((29 * s, 0, 90), (42 * s, 2, 72), 7, 6.6, M('traje'), 'Brazo' + l), cap((42 * s, 2, 72), (44 * s, -5, 55), 6.6, 6.6, M('traje'), 'Ante' + l)], .9, 560)
        for t, a, b, h in ((.42, (29, 0, 90), (42, 2, 72), 'Brazo'), (.68, (29, 0, 90), (42, 2, 72), 'Brazo'), (.94, (29, 0, 90), (42, 2, 72), 'Brazo'), (.3, (42, 2, 72), (44, -5, 55), 'Ante'), (.58, (42, 2, 72), (44, -5, 55), 'Ante')):
            p = [a[i] + (b[i] - a[i]) * t for i in range(3)]; isla([toro((p[0] * s, p[1], p[2]), 6.9, 1.5, M('fuelle'), h + l, g=(4 if h == 'Brazo' else 20, -34 * s if h == 'Brazo' else -7 * s, 0))], .7, 220, 1)
        isla([toro((44 * s, -5, 54), 6.6, 2.3, M('dorado'), 'Ante' + l, g=(18, 0, 0))], .7, 260, 1); isla(mano('Mano' + l, (44 * s, -6, 53), (0, -.2, -1), 8, M('traje'), s, 3, .6), .7, 800, 1)
        isla([cap((12 * s, 0, 52), (13 * s, -2, 32), 10, 9, M('traje'), 'Muslo' + l), cap((13 * s, -2, 32), (13 * s, 1, 16), 9, 9, M('traje'), 'Pierna' + l)], .95, 520)
        for z in (24, 30, 37): isla([toro((13 * s, -1, z), 9, 1.6, M('fuelle'), ('Pierna' if z < 33 else 'Muslo') + l)], .7, 240, 1)
        isla([eli((13 * s, -4, 9), (11.5, 16.5, 10), M('cobre'), 'Pie' + l, 2), cil((13 * s, 2, 15), 10.4, 6, 1.5, M('cobre'), 'Pie' + l, 2), suelo(40)], .95, 700, 1)
        isla([libre(lambda p, s=s: np.maximum(np.hypot((p[:, 0] - 13 * s) / 12.4, (p[:, 1] + 4) / 17.4) * 13 - 13, np.abs(p[:, 2] - 2) - 2), (min(0, 27 * s), -23, -1), (max(0, 27 * s), 15, 5), M('grafito'), 'Pie' + l)], .8, 360, 1)
    # Tanque y valvula
    for s in (1, -1): isla([cap((9.5 * s, 28, 66), (9.5 * s, 28, 88), 8, 8, M('acero'), 'Pecho')], .95, 420)
    isla([toro((0, 31, 97), 6, 1.4, M('casco'), 'Pecho', g=(70, 0, 0)), cap((-6, 31, 97), (6, 31, 97), .9, .9, M('casco'), 'Pecho', .3), cap((0, 31, 91), (0, 31, 103), .9, .9, M('casco'), 'Pecho', .3), cap((0, 26, 88), (0, 31, 97), 2, 1.6, M('dorado'), 'Pecho', 1)], .6, 460, 1)
    isla([cadena([(9.5, 28, 95), (18, 24, 103), (23, 12, 104)], [2, 2, 2], M('fuelle'), 'Pecho')], .7, 260, 1)
    # El pez
    pc = lambda p, n: M('panza') if (n[2] < -.15 or (p[1] < -12 and p[2] < 121)) else M('pez')
    isla([eli((0, -3, 125), (15, 15.5, 12.5), pc, 'Pez', 4), cap((0, 6, 125), (0, 17, 128), 9.5, 3.4, pc, 'Pez', 5)], .75, 1500, 2)
    isla([libre(lambda p: np.maximum(np.abs(p[:, 0]) - 1.1, np.hypot((p[:, 1] - 20) / 6.5, (p[:, 2] - 130) / 9) * 7 - 7), (-2, 12, 119), (2, 27, 141), M('branquia'), 'ColaPez')], .6, 340, 1)
    isla([libre(lambda p: np.maximum(np.abs(p[:, 0]) - 1, np.hypot((p[:, 1] - 2) / 10, (p[:, 2] - 136) / 7) * 8 - 8), (-2, -9, 128), (2, 13, 144), M('branquia'), 'Pez')], .6, 340, 1)
    for s, l in ((1, 'I'), (-1, 'D')):
        for k, (dy, dz) in enumerate(((2, 7), (5, 2), (4, -4))): isla([cadena([(12 * s, 2, 127 - k * 2), (17.5 * s, 2 + dy * .6, 127 + dz * .7), (22 * s, 2 + dy, 127 + dz * 1.3)], [2, 1.7, .9], M('branquia'), 'Branquia' + l)], .5, 200, 1)
        ojo((9.6 * s, -14, 130), 6.4, s, iris='iris', parpado='pez', ri=.66, w='Pez')
        isla([eli((13 * s, -14.4, 121), (2.4, 1.6, 1.6), M('mejilla'), 'Pez')], .4, 70, 1)
    sonrisa((0, -19.6, 119.8), 3.8, .6); grito((0, -18.2, 119.4), (3.2, 2, 3))
    for i in range(4): isla([eli(E['Burbuja%d' % i][0], 1.5 + .4 * (i % 3), M('agua'), 'Burbuja%d' % i)], .5, 70, 1)
    # Pecera
    c = V3(0, 0, 128)
    isla([libre(lambda p: np.maximum(np.linalg.norm(p - c, axis=1) - 28, 103.6 - p[:, 2]), (-29, -29, 102), (29, 29, 157), M('agua'), 'Cabeza')], 1.3, 1500, 3, ranura=1)
    return E, 156


TODOS = {'Lumbrea': lumbrea, 'Bruk': bruk, 'Vexi': vexi, 'Glorp': glorp}
