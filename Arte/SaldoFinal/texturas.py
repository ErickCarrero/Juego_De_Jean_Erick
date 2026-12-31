"""Texturas repetibles de Saldo Final (numpy + Pillow). python texturas.py"""
import numpy as np, math, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from pathlib import Path
N = 1024
SAL = Path(__file__).resolve().parent / 'Texturas'
az = np.random.default_rng(77)
fy, fx = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N, indexing='ij')
yy, xx = np.mgrid[0:N, 0:N] / N


def rango(r):
    o = np.empty(r.size); o[np.argsort(r, axis=None)] = np.linspace(0, 1, r.size); return o.reshape(r.shape)
def ruido(e=2.0, a=1, b=400, ax=1.0, ay=1.0):
    f = np.hypot(fx * ax, fy * ay); f[0, 0] = 1
    return rango(np.fft.ifft2(np.where((f >= a) & (f <= b), f ** (-e / 2 - .5), 0) * np.exp(2j * np.pi * az.random((N, N)))).real)
def suave(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def borroso(r, s): return np.fft.ifft2(np.fft.fft2(r) * np.exp(-2 * (np.pi * s / N) ** 2 * (fx ** 2 + fy ** 2))).real
def mezcla(p, t):
    p = np.array(p, float); x = np.clip(t, 0, 1) * (len(p) - 1); i = np.minimum(x.astype(int), len(p) - 2); f = (x - i)[..., None]; return p[i] * (1 - f) + p[i + 1] * f
def guardar(n, a, lado=N):
    im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)); im = im if lado == N else im.resize((lado, lado), Image.LANCZOS); im.save(SAL / ('T_S_%s.png' % n), optimize=True)
def relieve(n, h, f, lado=N):
    dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * f, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * f
    v = np.dstack([-dx, -dy, np.ones_like(h)]); v /= np.linalg.norm(v, axis=2, keepdims=True); guardar(n + 'N', v * .5 + .5, lado)
def gris(v): return np.repeat(v[..., None], 3, 2)
def lineas(nx, ny, corre=0):
    """distancia a la junta y número de losa"""
    f = np.floor(yy * ny); u = xx * nx + (f % 2) * corre; d = np.minimum((.5 - abs(yy * ny % 1 - .5)) / ny, (.5 - abs(u % 1 - .5)) / nx); return d, (np.floor(u) % nx + f * nx).astype(int)
def puntos(n, r0, r1):
    """Voronoi repetible: distancia al borde aproximada e índice."""
    p = az.random((n, 2)); d1, d2, ix = np.full((N, N), 9.), np.full((N, N), 9.), np.zeros((N, N), int)
    for i, (a, b) in enumerate(p):
        dx, dy = (xx - a + .5) % 1 - .5, (yy - b + .5) % 1 - .5; d = np.hypot(dx, dy); m = d < d1; d2 = np.where(m, d1, np.minimum(d2, d)); ix[m] = i; d1 = np.where(m, d, d1)
    return d1, d2, ix


fino, medio, grande = ruido(.6, 40, 480), ruido(1.6, 8, 200), ruido(3, 1, 30)
grieta = suave(.0022, .0006, np.abs(ruido(2.4, 2, 90) - .5) * .06) * suave(.55, .8, grande)
ray = np.zeros((N, N))
for _ in range(260):
    x, y0, a, l, v = az.random() * N, az.random() * N, az.normal(0, .8), int(az.integers(20, 160)), az.random() * .8 + .2; k = np.arange(l * 2) / 2
    ray[(y0 + k * np.sin(a)).astype(int) % N, (x + k * np.cos(a)).astype(int) % N] = v
chorro = rango(ruido(1.5, 3, 300, ax=.2, ay=5) * .8 + ruido(1.5, 4, 80) * .2)
guardar('Campo', np.dstack([rango(ruido(2.6, 2, 60) * .72 + ruido(1.2, 12, 400) * .28), medio, np.clip(borroso(ray, .7) * 2.2, 0, 1), chorro]))

# terrazo: piedritas de color en cemento pulido, losas de 128 cm con junta de latón
base = .74 + .1 * (medio - .5); C = gris(base) * np.array([1, .97, .92]); H = np.zeros((N, N))
for n, col in ((900, (.36, .33, .33)), (700, (.86, .83, .78)), (420, (.66, .4, .33)), (260, (.32, .46, .46))):
    d1, d2, ix = puntos(n, 0, 0) if n < 500 else (None, None, None)
    if d1 is None:
        im = Image.new('L', (N, N)); D = ImageDraw.Draw(im); R = random.Random(n)
        for _ in range(n * 3):
            cx, cy, r = R.random() * N, R.random() * N, R.uniform(2, 7); q = [(cx + r * R.uniform(.5, 1.2) * math.cos(t), cy + r * R.uniform(.5, 1.2) * math.sin(t)) for t in (0, 1.2, 2.4, 3.7, 5)]
            for ox in (-N, 0, N):
                for oy in (-N, 0, N): D.polygon([(a + ox, b + oy) for a, b in q], fill=255)
        m = np.asarray(im.filter(ImageFilter.GaussianBlur(.6))) / 255.
    else: m = suave(.011, .009, d1 * (1 + (medio - .5) * .9))
    C = C * (1 - m[..., None]) + np.array(col) * m[..., None] * (.85 + .3 * fino[..., None])
d, ix = lineas(2, 2); j = suave(.0035, .0018, d); C = C * (1 - j[..., None]) + np.array([.42, .34, .2]) * j[..., None]; C *= (1 - .7 * grieta)[..., None]
guardar('TerrazoC', C); relieve('Terrazo', borroso(-grieta * 1.3 - j * .3 + fino * .02, .8), 4)

def losas(nom, n, paleta, junta, ajedrez=False, rota=.05):
    d, ix = lineas(n, n); k = np.array([az.random() for _ in range(n * n)]); t = k[ix]; tilt = az.normal(0, 1, (n * n, 2))
    m = suave(.0052, .0034, d); C = mezcla(paleta, t * .9 + .1 * medio)
    if ajedrez: C = np.where((((ix % n) + ix // n) % 2 == 0)[..., None], np.array(paleta[0]), np.array(paleta[-1])) * (.88 + .2 * medio[..., None])
    C = C * (.9 + .12 * fino[..., None]); falta = (t < rota) & (d > 0); C[falta] = gris(.34 + .2 * medio)[falta] * np.array([1, .95, .88])
    C = C * (1 - m[..., None]) + np.array(junta) * m[..., None] * (.7 + .5 * medio[..., None]); C *= (1 - .55 * grieta)[..., None]
    H = suave(.004, .011, d) * .8 + ((xx * n % 1 - .5) * tilt[ix, 0] + (yy * n % 1 - .5) * tilt[ix, 1]) * .09 - falta * (.7 - .5 * medio) - grieta * .7
    guardar(nom + 'C', C); relieve(nom, borroso(H, 1), 4)
losas('Baldosa', 4, [(.62, .66, .63), (.72, .75, .7), (.8, .8, .74)], (.2, .19, .17)); losas('Ajedrez', 4, [(.14, .15, .17), (.8, .75, .66)], (.1, .1, .1), True, .03)

# alfombra con dibujo de los noventa, gastada
C = mezcla([(.42, .42, .42), (.62, .62, .62)], medio * .4 + fino * .6); D = Image.new('L', (N, N)); q = ImageDraw.Draw(D); R = random.Random(5)
for _ in range(64):
    cx, cy, r, t, a = R.random() * N, R.random() * N, R.uniform(18, 46), R.choice('ozt'), R.random() * 6
    for ox in (-N, 0, N):
        for oy in (-N, 0, N):
            X, Y = cx + ox, cy + oy
            if t == 'o': q.arc((X - r, Y - r, X + r, Y + r), math.degrees(a), math.degrees(a) + 250, fill=R.choice((255,)), width=11)
            elif t == 'z': q.line([(X + (i - 2) * r * .55 * math.cos(a) - (i % 2) * r * .6 * math.sin(a), Y + (i - 2) * r * .55 * math.sin(a) + (i % 2) * r * .6 * math.cos(a)) for i in range(5)], fill=170, width=10)
            else: q.polygon([(X + r * .7 * math.cos(a + k * 2.094), Y + r * .7 * math.sin(a + k * 2.094)) for k in range(3)], fill=110)
D = np.asarray(D) / 255.; D = borroso(D, 1.2) * (.55 + .45 * fino); C = C * (1 + D[..., None] * np.array([1.0, .75, .4])); C *= (1 - .4 * suave(.7, .92, grande))[..., None]
guardar('AlfombraC', C); relieve('Alfombra', borroso(fino, .7) * .7 + D * .1, 3)

# techo de placas: 2x2 de 128 cm, con manchas de agua y picado acústico
d, ix = lineas(4, 4); m = suave(.007, .005, d); pic = suave(.93, .97, ruido(.2, 60, 300)); C = gris(.74 + .06 * fino - .35 * pic) * np.array([1, .98, .92])
agua = grande; an = suave(.72, .76, agua) * (1 - .55 * suave(.77, .85, agua)); C = C * (1 - an[..., None] * np.array([.35, .5, .68])); C = C * (1 - m[..., None]) + np.array([.55, .55, .53]) * m[..., None]
guardar('TechoC', C); relieve('Techo', borroso(suave(.004, .014, d) - pic * .4, 1), 4)

# pared pintada que se descascara
pel = suave(.79, .8, rango(ruido(2.3, 2, 120) * .8 + medio * .2)); bor = suave(.77, .79, rango(ruido(2.3, 2, 120))) * 0
C = gris(.78 + .1 * (medio - .5)); C = C * (1 - pel[..., None]) + np.array([.55, .52, .46]) * (.75 + .4 * fino[..., None]) * pel[..., None]; esc = suave(.72, .98, chorro); C *= 1 - esc[..., None] * np.array([.3, .36, .45]) * .8; C *= (1 - .6 * grieta)[..., None]
guardar('ParedC', C); relieve('Pared', borroso(-pel * .55 + medio * .12 - grieta * .7 + ruido(1.0, 20, 200) * .12, 1), 5)

# asfalto, hormigón, bloque
d1, d2, ix = puntos(330, 0, 0); ver = suave(.016, .003, d1) * (az.random(330)[ix] > .55); pl = rango(ruido(2.0, 6, 140, ax=.7)); C = mezcla([(.5, .47, .4), (.72, .69, .6), (.88, .86, .78)], pl * .6 + fino * .25 + .15 * medio); C = C * (1 - .55 * ver[..., None] * np.array([.1, .45, .5])); po = suave(.95, .985, ruido(.9, 30, 160)); C *= (1 - .45 * po)[..., None]
guardar('HongoC', C); relieve('Hongo', borroso(np.abs(pl - .5) * 1.2 + ver * .7 - po * .7 + fino * .12, 1.6), 4)
o = .5 + .5 * np.cos(xx * 2 * np.pi * 16); guardar('ChapaC', gris(.62 + .1 * (medio - .5) + .1 * o) * (1 - suave(.72, .98, chorro)[..., None] * np.array([.2, .4, .55]))); relieve('Chapa', borroso(suave(.2, .8, o) * 3, 2) + fino * .06, 4)
s = yy * 8 % 1; r = suave(.3, .7, .5 + .5 * np.cos(xx * 2 * np.pi * 64)); e = suave(.86, .9, s); C = gris(.3 + .2 * r * (1 - e)) * (1 - .5 * suave(.12, 0, s))[..., None]; C = C * (1 - e[..., None]) + np.array([.75, .55, .1]) * e[..., None]
guardar('EscaleraC', C); relieve('Escalera', borroso(r * .4 + s * 2.2 * suave(1, .97, s), 1), 3)

# envases: 16 diseños originales sin palabras
G = Path('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'); F = lambda t: ImageFont.truetype(str(G), t)
PAL = ['#d9483b', '#e8a13a', '#2f8f8a', '#5a4a8c', '#7bb36a', '#e2788c', '#3c6db0', '#ece0c4']
im = Image.new('RGB', (N, N)); D = ImageDraw.Draw(im); R = random.Random(12)
for i in range(16):
    X, Y = i % 4 * 256, i // 4 * 256; a, b, c = R.sample(PAL, 3); D.rectangle((X, Y, X + 255, Y + 255), fill=a); k = i % 6; cx, cy = X + 128, Y + 118
    if k == 0: D.ellipse((cx - 84, cy - 84, cx + 84, cy + 84), fill=b)
    elif k == 1: [D.rectangle((X + j * 52, Y, X + j * 52 + 24, Y + 255), fill=b) for j in range(5)]
    elif k == 2: D.polygon([(X, Y + 70), (X + 255, Y + 20), (X + 255, Y + 190), (X, Y + 236)], fill=b)
    elif k == 3: [D.ellipse((X + u * 64 + 12, Y + v * 64 + 12, X + u * 64 + 50, Y + v * 64 + 50), fill=b) for u in range(4) for v in range(4)]
    elif k == 4: [D.polygon([(cx, cy), (cx + 200 * math.cos(q * .524), cy + 200 * math.sin(q * .524)), (cx + 200 * math.cos(q * .524 + .26), cy + 200 * math.sin(q * .524 + .26))], fill=b) for q in range(12)]; D.rectangle((X, Y + 220, X + 255, Y + 255), fill=c)
    else: D.rectangle((X + 20, Y + 20, X + 235, Y + 235), outline=b, width=16)
    s = i % 5                                      # seta, ojo, pez, rayo, corazón
    if s == 0: D.pieslice((cx - 56, cy - 56, cx + 56, cy + 56), 180, 360, fill=c); D.rounded_rectangle((cx - 16, cy, cx + 16, cy + 54), 10, fill='#fff4de')
    elif s == 1: D.ellipse((cx - 62, cy - 36, cx + 62, cy + 36), fill='#fff4de'); D.ellipse((cx - 24, cy - 24, cx + 24, cy + 24), fill='#241f2e')
    elif s == 2: D.ellipse((cx - 60, cy - 28, cx + 36, cy + 28), fill=c); D.polygon([(cx + 24, cy), (cx + 66, cy - 32), (cx + 66, cy + 32)], fill=c); D.ellipse((cx - 42, cy - 12, cx - 30, cy), fill='#241f2e')
    elif s == 3: D.polygon([(cx + 10, cy - 66), (cx - 40, cy + 12), (cx - 4, cy + 12), (cx - 14, cy + 66), (cx + 42, cy - 14), (cx + 6, cy - 14)], fill=c)
    else: D.ellipse((cx - 50, cy - 44, cx + 2, cy + 8), fill=c); D.ellipse((cx - 2, cy - 44, cx + 50, cy + 8), fill=c); D.polygon([(cx - 47, cy - 8), (cx + 47, cy - 8), (cx, cy + 56)], fill=c)
    D.rectangle((X + 24, Y + 206, X + 24 + 90, Y + 214), fill='#fff4de'); D.rectangle((X + 24, Y + 222, X + 84, Y + 228), fill='#fff4de')
    for u in range(14): D.rectangle((X + 180 + u * 4, Y + 204, X + 180 + u * 4 + (u * 7 % 3), Y + 234), fill='#1b1820')
A = np.asarray(im) / 255.; A = A * (.8 + .2 * medio[..., None]) * (1 - .45 * suave(.7, .95, grande))[..., None]; guardar('ProductoC', A)

# afiches: 8 celdas de 256 x 512; una hoja por idioma
def hoja(lang, T):
    im = Image.new('RGB', (N, N)); D = ImageDraw.Draw(im)
    for i, (lin, a, b, c) in enumerate(T):
        X, Y = i % 4 * 256, i // 4 * 512; D.rectangle((X, Y, X + 255, Y + 511), fill=a); D.rectangle((X + 10, Y + 10, X + 245, Y + 501), outline=b, width=5); cx = X + 128
        D.pieslice((cx - 84, Y + 210, cx + 84, Y + 378), 180, 360, fill=b); D.rounded_rectangle((cx - 40, Y + 292, cx + 40, Y + 412), 26, fill='#ecdcc0')
        for s in (-1, 1): D.ellipse((cx + s * 20 - 9, Y + 322, cx + s * 20 + 9, Y + 342), fill='#241f2e')
        (D.arc((cx - 24, Y + 344, cx + 24, Y + 378), 10, 170, fill='#241f2e', width=5) if i % 2 else D.ellipse((cx - 14, Y + 356, cx + 14, Y + 386), fill='#241f2e'))
        for k in range(5): D.ellipse((cx - 62 + k * 28, Y + 236 + abs(k - 2) * 14, cx - 46 + k * 28, Y + 252 + abs(k - 2) * 14), fill='#fff4de')
        yq = Y + 34
        for t in lin[:-1]:
            s = 60
            while D.textlength(t, font=F(s)) > 212: s -= 1
            D.text((cx, yq), t, font=F(s), fill=c, anchor='ma'); yq += s * 1.12
        s = 34
        while D.textlength(lin[-1], font=F(s)) > 212: s -= 1
        D.text((cx, Y + 440), lin[-1], font=F(s), fill=c, anchor='ma')
    A = np.asarray(im) / 255.; A = A * (.78 + .24 * medio[..., None]) * (1 - .5 * suave(.72, .95, grande))[..., None] * (1 - suave(.8, .99, chorro)[..., None] * .35); guardar('Afiche' + lang, A)
CO = [('#b93a2e', '#ffd28a', '#fff4de'), ('#24564f', '#e8a13a', '#fff4de'), ('#e2b04a', '#b93a2e', '#2a1c22'), ('#33304f', '#e2788c', '#ffe9c4'), ('#ece0c4', '#b93a2e', '#2a1c22'), ('#5b2440', '#f0a15a', '#fff4de'), ('#2d5b86', '#ffd28a', '#fff4de'), ('#1f2226', '#d9483b', '#ffd28a')]
ES = [('TODO', '-90%', '¡ÚLTIMO DÍA!'), ('GRAN', 'LIQUIDACIÓN', 'otra vez'), ('2 x 1', 'EN TODO', 'lleve, lleve'), ('MODA', 'QUE MIRA', 'no se dé vuelta'), ('SONRÍA', 'COMPRE', 'repita'), ('CLIENTE', 'DEL MES', 'sigue aquí'), ('SIN', 'CAMBIOS', 'ni salidas'), ('CERRAMOS', 'PRONTO', 'desde 1996')]
EN = [('ALL', '90% OFF', 'LAST DAY!'), ('BIG', 'CLEARANCE', 'once again'), ('2 FOR 1', 'STOREWIDE', 'take, take'), ('FASHION', 'IS WATCHING', "don't turn around"), ('SMILE', 'BUY', 'repeat'), ('CUSTOMER', 'OF THE MONTH', 'still here'), ('NO', 'RETURNS', 'no exits'), ('CLOSING', 'SOON', 'since 1996')]
for l, T in (('ES', ES), ('EN', EN)): hoja(l, [(t, *c) for t, c in zip(T, CO)])
