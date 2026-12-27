"""Hornea las texturas originales del espacio que rodea la plataforma: python hornear.py [--prueba]
T_E_Planeta (color de día), T_E_PlanetaDatos (R nubes, G luces de ciudad, B mar), T_E_Luna, T_E_Galaxia.
Todas menos la luna se repiten sin costura: el planeta pasa por debajo desplazando la textura."""
import sys, numpy as np
from pathlib import Path
from PIL import Image
D = Path(__file__).resolve().parent / 'Texturas'
N = 1024 if '--prueba' in sys.argv else 4096
az = np.random.default_rng(927)


def campo(alto, ancho, beta, desde=1.0, hasta=1e9, semilla=0):
    """Ruido periódico con espectro 1/f^beta, entre las frecuencias dadas (ciclos por textura). Media 0, desvío 1."""
    g = np.random.default_rng(semilla)
    fy, fx = np.fft.fftfreq(alto) * alto, np.fft.rfftfreq(ancho) * ancho * alto / ancho
    f = np.hypot(fy[:, None], fx[None, :]).astype(np.float32)
    amp = np.where((f >= desde) & (f <= hasta), np.maximum(f, 1e-3) ** (-beta), 0).astype(np.float32)
    fase = np.exp(2j * np.pi * g.random(f.shape, dtype=np.float32)).astype(np.complex64)
    r = np.fft.irfft2(amp * fase, s=(alto, ancho)).astype(np.float32)
    return (r - r.mean()) / r.std()


def leer(t, x, y):
    """Lectura bilineal con repetición; x, y en píxeles."""
    h, w = t.shape
    x0, y0 = np.floor(x).astype(np.int32), np.floor(y).astype(np.int32)
    fx, fy = (x - x0).astype(np.float32), (y - y0).astype(np.float32)
    x0 %= w; y0 %= h; x1 = (x0 + 1) % w; y1 = (y0 + 1) % h
    return (t[y0, x0] * (1 - fx) + t[y0, x1] * fx) * (1 - fy) + (t[y1, x0] * (1 - fx) + t[y1, x1] * fx) * fy


def paso(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mezcla(a, b, t):
    return a + (np.asarray(b, np.float32) - a) * t[..., None]


def guardar(a, n):
    Image.fromarray((np.clip(a, 0, 1) * 255 + az.random(a.shape, dtype=np.float32) * .99).astype(np.uint8)).save(D / (n + '.png'), optimize=False, compress_level=9)
    print(n, a.shape, flush=True)


def planeta():
    Y, X = np.mgrid[0:N, 0:N].astype(np.float32)
    k = N / 4096
    # --- relieve: costas quebradas con cordilleras ---
    wx, wy = campo(N, N, 1.9, 2, 200, 1) * 90 * k, campo(N, N, 1.9, 2, 200, 2) * 90 * k
    base = campo(N, N, 1.75, 2, 1e9, 3)
    alt = leer(base, X + wx, Y + wy)
    cresta = 1 - np.abs(leer(campo(N, N, 1.5, 9, 1e9, 4), X + wx, Y + wy))
    tierra = paso(.12, .2, alt)
    alt2 = alt + .35 * np.clip(cresta, 0, 1) ** 2 * tierra
    gy, gx = np.gradient(alt2)
    sombra = np.clip(1 + (gx * .8 + gy * .6) / k * 4.5, .55, 1.45)
    humedo = campo(N, N, 1.8, 3, 400, 5) * .6 + campo(N, N, 1.2, 60, 1e9, 6) * .35
    grano = campo(N, N, .7, 200, 1e9, 7)
    c = np.zeros((N, N, 3), np.float32) + np.array([.012, .05, .095], np.float32)
    c = mezcla(c, [.03, .19, .23], paso(-.12, .17, alt))                      # mar poco hondo
    seco = mezcla(np.zeros_like(c) + np.array([.42, .24, .13], np.float32), [.62, .43, .25], paso(-.8, 1.2, humedo + grano * .2))
    verde = mezcla(np.zeros_like(c) + np.array([.09, .15, .07], np.float32), [.2, .23, .1], paso(-1, 1, grano))
    suelo = mezcla(seco, verde, paso(-.25, .55, humedo))
    suelo = mezcla(suelo, [.33, .29, .27], paso(1.0, 1.7, alt2))
    suelo = mezcla(suelo, [.86, .88, .9], paso(1.75, 2.2, alt2 + grano * .06))
    c = c + (suelo * sombra[..., None] - c) * tierra[..., None]
    # --- nubes: remolinos grandes, frentes y grano fino ---
    ux, uy = X.copy(), Y.copy()
    for cx, cy, r, giro in ((.27, .31, .13, 5.2), (.71, .62, .17, -4.4), (.55, .12, .08, 5.6), (.12, .78, .1, -5.), (.9, .2, .07, 4.5), (.42, .86, .07, 4.8)):
        dx, dy = (X / N - cx + .5) % 1 - .5, (Y / N - cy + .5) % 1 - .5
        d = np.hypot(dx, dy) / r
        a = giro * np.exp(-d * 1.7) * (1 - paso(.3, .48, d * r))     # se apaga antes del borde: sin costura
        s, co = np.sin(a), np.cos(a)
        ux += (dx * co - dy * s - dx) * N; uy += (dx * s + dy * co - dy) * N
    vx, vy = campo(N, N, 2.0, 2, 300, 11) * 150 * k, campo(N, N, 2.0, 2, 300, 12) * 95 * k
    px, py = ux + vx, uy + vy
    masa = leer(campo(N, N, 1.65, 3, 1e9, 13), px, py)
    fino = leer(campo(N, N, 1.15, 40, 1e9, 14), px, py)
    vetas = leer(campo(N, N, 1.4, 12, 1e9, 15), px * 1.0, py * 2.0)
    zonas = campo(N, N, 2.2, 1, 8, 16)
    nub = masa * .8 + fino * .33 + vetas * .3 + zonas * .42
    nubes = paso(-.05, 1.75, nub)
    # Cúmulos sueltos: campos de motas donde no hay frentes, y velo alto muy tenue.
    motas = paso(.55, 1.9, campo(N, N, .95, 70, 1e9, 17) + .55 * campo(N, N, 1.6, 8, 90, 18)) * paso(-.7, .7, campo(N, N, 1.8, 2, 30, 19))
    velo = .3 * paso(-.2, 2.2, leer(campo(N, N, 1.5, 6, 1e9, 20), px * 1.0, py * 3.0) + zonas * .5)
    nubes = 1 - (1 - nubes) * (1 - .8 * motas) * (1 - velo)
    # --- ciudades: racimos junto a la costa y caminos entre ellos ---
    racimo = paso(.7, 2.1, campo(N, N, 1.2, 14, 260, 21) + .7 * np.exp(-((alt - .35) / .28) ** 2))
    punto = paso(1.0, 2.8, campo(N, N, .2, 500, 1500, 22))
    red = np.exp(-(leer(campo(N, N, 1.5, 8, 120, 23), X, Y) / .03) ** 2) * paso(-.2, 1, campo(N, N, 1.5, 4, 60, 24))
    luces = np.clip((racimo * (.22 + 1.2 * punto) + red * (.18 + .4 * punto)), 0, 1) * tierra * (1 - paso(1.2, 1.7, alt2))
    guardar(np.clip(c, 0, 1) ** (1 / 2.2), 'T_E_Planeta')
    guardar(np.dstack([nubes, luces, 1 - tierra]), 'T_E_PlanetaDatos')


def luna():
    n = N // 4
    v, u = (np.mgrid[0:n, 0:n].astype(np.float32) + .5) / n * 2 - 1
    alt = campo(n, n, 1.9, 2, 1e9, 31) * .035
    g = np.random.default_rng(32)
    for i in range(900):
        r = .012 * (1 - g.random()) ** -.62
        r = min(r, .22)
        cx, cy = g.random(2) * 2 - 1
        x0, x1, y0, y1 = [int(np.clip((q + 1) / 2 * n, 0, n)) for q in (cx - 2 * r, cx + 2 * r, cy - 2 * r, cy + 2 * r)]
        if x1 <= x0 or y1 <= y0: continue
        d = np.hypot(u[y0:y1, x0:x1] - cx, v[y0:y1, x0:x1] - cy) / r
        alt[y0:y1, x0:x1] += r * (np.where(d < 1, (d * d - 1) * .42, 0) + .13 * np.exp(-((d - 1) / .16) ** 2))
    gy, gx = np.gradient(alt)
    mar = paso(.2, 1.2, campo(n, n, 2.1, 1, 60, 33))
    tono = (.62 - .27 * mar + campo(n, n, .9, 20, 1e9, 34) * .035)
    guardar(np.dstack([np.clip(.5 + gx * n / 2 * .35, 0, 1), np.clip(.5 + gy * n / 2 * .35, 0, 1), tono]), 'T_E_Luna')


def galaxia():
    h, w = N // 4, N
    v = ((np.arange(h, dtype=np.float32) + .5) / h * 2 - 1)[:, None]        # -1..1 = latitud galáctica -38..38 grados
    lon = (np.arange(w, dtype=np.float32) / w)[None, :]
    wa, wb = campo(h, w, 1.7, 1, 90, 41), campo(h, w, 1.7, 1, 90, 42)
    Y, X = np.mgrid[0:h, 0:w].astype(np.float32)
    k = h / 1024
    humo = leer(campo(h, w, 1.45, 2, 1e9, 43), X + wa * 50 * k, Y + wb * 34 * k)
    fino = campo(h, w, 1.0, 20, 1e9, 44)
    bulbo = np.exp(-(((lon - .5)) / .13) ** 2)
    banda = np.exp(-(np.abs(v + .05 * wa * .5) / (.23 + .16 * bulbo)) ** 1.55) * (.45 + .75 * bulbo)
    luz = banda * np.clip(.8 + .3 * humo + .14 * fino, 0, 2)
    centro = np.exp(-(np.abs(v + .035 * wb) / .17) ** 2)
    polvo = np.clip(centro * paso(-.35, 1.25, leer(campo(h, w, 1.5, 3, 1e9, 45), X + wb * 60 * k, Y + wa * 26 * k) + .35 * fino + .25), 0, 1)
    luz = luz * (1 - .9 * polvo)
    c = luz[..., None] * (np.array([.62, .68, .86], np.float32) + (np.array([1.0, .8, .6], np.float32) - np.array([.62, .68, .86], np.float32)) * np.clip(bulbo * 1.1 * np.exp(-(v / .3) ** 2), 0, 1)[..., None])
    rosa = paso(1.5, 3.2, campo(h, w, 1.3, 9, 300, 46)) * np.exp(-(v / .17) ** 2)
    c += rosa[..., None] * np.array([.42, .1, .14], np.float32)
    c *= (1 - paso(.72, 1, np.abs(v)))[..., None]
    guardar(np.clip(c * .72, 0, 1) ** (1 / 2.2), 'T_E_Galaxia')


D.mkdir(exist_ok=True)
for f in (planeta, luna, galaxia): f()
