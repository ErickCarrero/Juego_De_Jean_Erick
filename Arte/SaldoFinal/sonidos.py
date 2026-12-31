"""Sonidos de Saldo Final: síntesis propia con numpy, sin grabaciones ni muestras. PROVISIONAL.
python sonidos.py -> Arte/Sonidos/Saldo/*.wav (tres tomas por evento) + AMB_Saldo y MUS_Saldo."""
import wave, zlib
from pathlib import Path
import numpy as np
SR = 32000; SAL = Path(__file__).resolve().parents[1] / 'Sonidos' / 'Saldo'; SAL.mkdir(parents=True, exist_ok=True)
rg = np.random.default_rng(1)
t_ = lambda d, sr=SR: np.arange(int(d * sr)) / sr
def filtro(x, f, sr=SR):
    X = np.fft.rfft(x, len(x) + 4096); q = np.fft.rfftfreq(len(x) + 4096, 1 / sr); return np.fft.irfft(X * f(q))[:len(x)]
banda = lambda a, b, o=2: (lambda q: 1 / np.sqrt(1 + (np.maximum(q, 1) / b) ** (2 * o)) / np.sqrt(1 + (a / np.maximum(q, 1)) ** (2 * o)))
def formantes(F, B=90): return lambda q: sum(g / np.sqrt(1 + ((q - f) / (B * (1 + f / 2500))) ** 2) for f, g in F)
def env(n, a, c, sr=SR): t = np.arange(n) / sr; return np.minimum(1, t / max(a, 1e-4)) * np.exp(-np.maximum(0, t - a) / c)
def ruido(d): return rg.standard_normal(int(d * SR))
def deriva(n, hz, k=1.): # curva lenta al azar
    m = max(4, int(n / SR * hz) + 3); return np.interp(np.linspace(0, m - 1, n), np.arange(m), rg.standard_normal(m)) * k
def voz(d, f0, f1, F, aire=.3, ronco=.25, temblor=.03):
    n = int(d * SR); f = np.interp(np.arange(n), [0, n * .35, n], [f0, (f0 + f1) * .56, f1]) * (1 + deriva(n, 9, temblor)); p = np.cumsum(f) / SR
    s = 2 * (p % 1) - 1; s = s * (1 - ronco + ronco * (np.sin(np.pi * p) > 0)) + aire * rg.standard_normal(n) * (.4 + .6 * (p % 1))
    F2 = [(q * rg.uniform(.94, 1.06), g) for q, g in F]; F3 = [(q * rg.uniform(.75, 1.2), g) for q, g in F]; m = np.linspace(0, 1, n)
    x = filtro(s, formantes(F2)) * (1 - m) + filtro(s, formantes(F3)) * m; h = np.minimum(1, np.arange(n) / SR / .05) * np.minimum(1, (n - np.arange(n)) / SR / (d * .35)); return x * h
A, O, U = [(700, 1), (1150, .55), (2500, .2)], [(430, 1), (820, .5), (2400, .12)], [(310, 1), (640, .4), (2200, .08)]
def pega(*c):
    n = max(int(o * SR) + len(x) for o, x, g in c); s = np.zeros(n)
    for o, x, g in c: i = int(o * SR); s[i:i + len(x)] += x / (np.abs(x).max() + 1e-9) * g
    return s
def golpe(f, c, d=.35): t = t_(d); return np.sin(2 * np.pi * np.cumsum(f * (1 + 1.6 * np.exp(-t / .018))) / SR) * np.exp(-t / c)
def campana(f, c=.8, d=1.6, P=((1, 1), (2.01, .5), (2.76, .35), (4.1, .2), (5.4, .12))): t = t_(d); return sum(g * np.sin(2 * np.pi * f * k * t) * np.exp(-t * k ** .7 / c) for k, g in P) * np.minimum(1, t / .002)
def metal(d, n=9, a=900, b=5200):
    c = []
    for _ in range(n): f = rg.uniform(a, b); c.append((rg.uniform(0, d), campana(f, rg.uniform(.03, .12), .3), rg.uniform(.3, 1)))
    return pega(*c)
def crujido(d, f=600): # plástico que se dobla
    n = int(d * SR); p = np.cumsum(np.abs(28 + deriva(n, 7, 16))) / SR; s = np.diff(np.floor(p), prepend=0) * rg.uniform(.4, 1, n); return (lambda y: np.tanh(y / (np.abs(y).max() + 1e-9) * 6))(filtro(s, formantes([(f, 1), (f * 2.3, .7), (f * 4.6, .4)], 60)))
def bolsas(d): n = int(d * SR); return filtro(rg.standard_normal(n), banda(1800, 9000)) * np.clip(deriva(n, 38), 0, None) ** 1.5
def megafono(x): x = filtro(x, banda(600, 2800, 3)); x = np.tanh(x / np.abs(x).max() * 5); return filtro(x, banda(500, 3400)) + .02 * rg.standard_normal(len(x))
soplo = lambda d, a, b: filtro(ruido(d), banda(a, b)) * np.sin(np.pi * np.linspace(0, 1, int(d * SR))) ** 1.5
golpeseco = lambda: pega((0, golpe(95, .07), 1), (0, soplo(.12, 300, 2500), .5))
def guarda(n, i, x, pico=.8, sr=SR):
    x = x - x.mean(0); x = x / np.abs(x).max() * pico
    if x.ndim == 1: k = min(300, len(x) // 4); x[-k:] *= np.linspace(1, 0, k)
    w = wave.open(str(SAL / (f'{n}_{i}.wav' if i is not None else f'{n}.wav')), 'wb'); w.setparams((1 if x.ndim == 1 else 2, 2, sr, 0, 'NONE', '')); w.writeframes((x * 32767).astype('<i2').tobytes()); w.close()
r = lambda a, b: rg.uniform(a, b)
def bestia(f, V, extra=lambda d: None, m=lambda x: x):
    def con(x, d, g=.5): e = extra(d); return pega((0, m(x), 1), (0, e, g)) if e is not None else m(x)
    return dict(
        Reposo=lambda: con(voz(r(.9, 1.5), f * r(.8, .95), f * .72, U, .55, .4), .8, .3), Descubre=lambda: con(voz(r(.8, 1.1), f * .9, f * r(1.4, 1.7), V, .5, .35, .06), .6),
        Aviso=lambda: con(voz(.55, f, f * 1.6, V, .6, .3, .05), .4), Ataque=lambda: pega((0, m(voz(.42, f * 1.5, f * .9, A, .7, .5, .08)), 1), (.04, soplo(.25, 500, 4500), .6)),
        Herida=lambda: con(voz(.26, f * 1.7, f * 1.1, A, .6, .3), .2, .4), Stagger=lambda: con(voz(.8, f * 1.3, f * .6, O, .5, .5, .09), .5),
        Morir=lambda: pega((0, m(voz(1.5, f * 1.35, f * .45, O, .6, .55, .08)), 1), (.55, golpeseco(), .8), (.6, soplo(.7, 200, 1800), .3)), Paso=lambda: pega((0, soplo(.2, 200, 1700), 1), (.05, golpe(80, .04, .15), .5)), Caida=golpeseco)
BANCOS = dict(
    Zombi=bestia(92, O),
    Carrito=bestia(84, O, lambda d: metal(d, 14)),
    Acaparador=bestia(66, U, bolsas),
    Promotora=bestia(205, A, m=megafono),
    Guardia=bestia(74, O, lambda d: filtro(ruido(d), banda(900, 2600)) * (deriva(int(d * SR), 30) > 0)),
    Gerente=bestia(52, O, lambda d: metal(d, 7, 1400, 4200)))
BANCOS['Carrito']['Paso'] = lambda: metal(.12, 5, 1500, 6000); BANCOS['Carrito']['Caida'] = lambda: pega((0, golpeseco(), 1), (0, metal(.5, 26, 500, 5000), .9))
ch = lambda n, s: BANCOS[n].__setitem__(s[0], s[1])
ch('Guardia', ('Descubre', lambda: pega((0, campana(1250, .05, .12), .5), (.13, campana(1250, .05, .12), .5), (.25, BANCOS['Guardia']['Aviso'](), 1))))
ch('Promotora', ('Megafono', lambda: pega((0, megafono(campana(660, .3, .5)), .6), (.3, megafono(np.concatenate([voz(.22, r(190, 330), r(180, 300), V, .3) for V in (A, O, U, A, O)])), 1), (1.4, np.sin(2 * np.pi * 2300 * t_(.35)), .3))))
ch('Gerente', ('Megafono', lambda: megafono(np.concatenate([voz(.3, r(60, 95), r(50, 80), V, .4) for V in (O, A, U, O)]))))
ch('Gerente', ('Recibo', lambda: pega((0, filtro(ruido(.5), banda(1500, 8000)) * np.sign(np.sin(2 * np.pi * 58 * t_(.5))), .8), (.05, soplo(.5, 700, 6000), 1), (0, golpe(70, .1), .7))))
ch('Gerente', ('Monedas', lambda: pega((0, golpe(48, .22, .6), 1), (0, campana(1900, .5), .5), (.05, metal(.8, 46, 2600, 7800), .9))))
BANCOS['Gerente']['Paso'] = lambda: pega((0, filtro(ruido(.3), banda(60, 420)) * env(int(.3 * SR), .02, .1), 1), (.03, metal(.1, 4), .25))
BANCOS['Maniqui'] = dict(Reposo=lambda: crujido(r(.25, .5), r(420, 700)), Descubre=lambda: pega((0, crujido(.7, 380), 1), (.1, soplo(.6, 2500, 7000), .25)), Aviso=lambda: crujido(.45, 900),
    Ataque=lambda: pega((0, soplo(.22, 600, 5000), .8), (.05, crujido(.2, 1100), .8), (.08, golpe(180, .03, .1), .8)), Herida=lambda: pega((0, golpe(260, .035, .15), 1), (0, crujido(.18, 1300), .6)), Stagger=lambda: crujido(.8, 520),
    Morir=lambda: pega(*[(k * .13 + r(0, .06), golpe(r(140, 330), .05, .2), r(.4, 1)) for k in range(7)], (0, crujido(.9, 600), .5)), Paso=lambda: pega((0, golpe(r(210, 260), .018, .08), 1), (.03, crujido(.08, 1400), .3)), Caida=lambda: golpe(170, .06))
def melodia(N, f, d=.33): return pega(*[(k * d, campana(f * 2 ** (n / 12), .5, 1.3), .8) for k, n in enumerate(N)])
BANCOS['Saldo'] = dict(Campana=lambda: filtro(melodia([7, 4, 0, 5], 392 * r(.965, 1.0)), banda(350, 3600)), Estampida=lambda: pega(*[(r(0, 1.4), golpe(r(60, 110), .06, .2), r(.3, 1)) for _ in range(34)], (0, voz(1.6, 95, 130, A, .8, .4, .08), .7), (.2, voz(1.3, 140, 90, O, .8, .4, .08), .5)),
    Alarma=lambda: np.concatenate([np.sign(np.sin(2 * np.pi * f * t_(.2))) * .6 + np.sin(2 * np.pi * f * 2 * t_(.2)) for f in (980, 740) * 3]), Linterna=lambda: pega((0, golpe(900, .006, .05), 1), (.05, golpe(1500, .004, .04), .7)),
    Etiqueta=lambda: pega((0, golpe(420, .02, .1), 1), (.08, campana(1560, .12, .3), .6), (.2, campana(2080, .16, .4), .6)), Caja=lambda: pega((0, metal(.1, 6, 900, 3000), .6), (.12, campana(2350, .5, 1.), 1), (.2, metal(.35, 14, 2800, 7000), .5)))
if __name__ == '__main__':
    n = 0
    for b, E in BANCOS.items():
        for e, f in E.items():
            for i in range(3): rg = np.random.default_rng(zlib.crc32(f'{b}{e}{i}'.encode())); guarda(f'{b}_{e}', i, f(), .55 if e in ('Reposo', 'Paso') else .8); n += 1
    # Ambiente: zumbido de tubos, ventilación y goteo lejano. Bucle sin costura (todo periódico en 40 s).
    rg = np.random.default_rng(7); D = 40; sr = 24000; N = D * sr; t = np.arange(N) / sr; q = np.fft.rfftfreq(N, 1 / sr); can = []
    for c in range(2):
        x = np.fft.irfft(np.fft.rfft(rg.standard_normal(N)) * (1 / (1 + (q / 140) ** 1.6) * (q > 25) + .02 * np.exp(-((q - 900) / 700) ** 2)), N); x = x / x.std() * .1 * (1 + .3 * np.sin(2 * np.pi * t * 3 / D + c))
        for f, g in ((100, .03), (200, .018), (300, .012), (500, .006), (1200, .003)): x += g * np.sin(2 * np.pi * f * t + c * f) * (1 + .6 * np.sin(2 * np.pi * t * (5 + f % 7) / D))
        for _ in range(11):
            s = campana(rg.uniform(700, 1900), .05, .4)[:9000]; e = np.zeros(N); i = rg.integers(N)
            for k in range(5): e[(i + np.arange(len(s)) + k * int(.21 * sr)) % N] += s * .5 ** k
            x += e * rg.uniform(.01, .035)
        can.append(x)
    guarda('AMB_Saldo', None, np.stack(can, 1), .6, sr)
    # Música de ascensor en un casete gastado: vals lento, desafinado, con ruido. Composición propia.
    rg = np.random.default_rng(11); bpm = 78; b = 60 / bpm; AC = [(0, 4, 7, 11), (9, 12, 16, 19), (2, 5, 9, 12), (7, 11, 14, 17), (0, 4, 7, 11), (8, 12, 15, 18), (2, 5, 8, 12), (7, 10, 13, 17)]; ME = [16, None, 19, 23, 21, 19, 17, None, 14, 17, 16, 14, 11, None, 14, 19, None, 16, 20, 18, 15, 17, 14, None, 13, None, 11]
    N = int(len(AC) * 3 * b * 2 * sr); x = np.zeros(N); f = lambda n: 220 * 2 ** ((n - 9 + 12) / 12) / 2
    def nota(o, hz, d, g, tipo):
        tt = np.arange(int(d * sr)) / sr; s = sum(np.sin(2 * np.pi * hz * k * tt) * a for k, a in ((1, 1), (2, .35), (3, .12))) if tipo else np.sin(2 * np.pi * hz * tt) + .5 * np.sin(2 * np.pi * hz * 4 * tt) * np.exp(-tt / .1)
        s *= np.minimum(1, tt / (.09 if tipo else .004)) * np.exp(-tt / (d * (.8 if tipo else .35))) * np.minimum(1, (d - tt) / .05); x[(int(o * sr) + np.arange(len(s))) % N] += s * g
    for v in range(2):
        for k, ac in enumerate(AC):
            o = (v * len(AC) + k) * 3 * b; nota(o, f(ac[0] - 12), 2.6 * b, .32, 1)
            for j in (1, 2): [nota(o + j * b, f(n), .8 * b, .1, 1) for n in ac[1:]]
        for k, m in enumerate(ME[:24]):
            if m is not None and (v == 0 or k % 5): nota((v * 24 + k) * b + (.02 if v else 0), f(m + 12), 1.7 * b, .17 if v == 0 else .12, 0)
    i = np.arange(N) / sr; T = N / sr; w = i + .0032 * np.sin(2 * np.pi * i * round(.9 * T) / T) + .0011 * np.sin(2 * np.pi * i * round(6.3 * T) / T); y = np.interp(w % T, i, x)
    y = np.fft.irfft(np.fft.rfft(y) * banda(170, 3300)(np.fft.rfftfreq(N, 1 / sr)), N); y = np.tanh(y / y.std() * .5); eco = sum(np.roll(y, int(d * sr)) * g for d, g in ((.19, .3), (.37, .2), (.61, .13)))
    rz = .012 * rg.standard_normal(N); corte = 1 - .85 * ((i % 19.7) > 19.35); guarda('MUS_Saldo', None, np.stack([y * corte + eco + rz, y * corte + np.roll(eco, 500) + rz[::-1]], 1), .6, sr)
    print('sonidos', n + 2)
