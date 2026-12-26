"""Animaciones de katana de Filo segun las tablas de cuadros de Fred.

blender -b --python-exit-code 1 -P Arte/Katana/Katana.py -- carpeta_salida [--blend] [clip ...]

Las tablas van a 30 cuadros por segundo y empiezan en el cuadro 1. Cada clip se hornea a 60 por segundo.
Reutiliza el rig, los controles y el IK de piernas de Arte/Filo/anim.py.
"""
from pathlib import Path
import sys, math, bisect

base = Path(__file__).resolve().parent
args = sys.argv[sys.argv.index('--') + 1:]
salida = Path(args[0]).resolve()
pedidos = [a for a in args[1:] if not a.startswith('--')]
guardar = '--blend' in args
sys.path.insert(0, str(base))
import Brazos
src = base.parent / 'Filo' / 'anim.py'
sys.argv = ['blender', '--', str(salida), 'combate', 'carrera_katana']
txt = src.read_text(encoding='utf-8-sig')
setup, final = txt.split('# ---------------------------------------------------------------- vistas previas')
# La mano izquierda puede cerrar el mango: su pose es el reflejo de la derecha sobre el plano de la hoja.
clave = '    poner_matriz(E_ManoL, Tv @ mat_hueso_en("hand_l", rl, g(W(*p["manoL"]))))'
assert setup.count(clave) == 1
setup = setup.replace(clave, '''    libre = mat_hueso_en("hand_l", rl, g(W(*p["manoL"])))
    if p.get("dos", 0) > 0:
        libre = mezclar_matriz(libre, agarre_izquierdo(rot, g(W(*p["mano"]))), p["dos"])
    poner_matriz(E_ManoL, Tv @ libre)''')
__file__ = str(src)
exec(compile(setup, str(src), 'exec'))
scn.render.fps = 60

SEPARA = 9.2  # cm entre las dos manos a lo largo del mango
BASE_HOJA = base_hoja = min(hoja, key=lambda p: (p - mano0).length)
def agarre_izquierdo(rot, mano):
    d = (rot @ d0).normalized()
    e = rot @ e0
    n = d.cross(e).normalized()
    eje = mano + rot @ (BASE_HOJA - mano0)
    def refleja(v):
        return v - n * (2 * v.dot(n))
    espejo_reposo = Matrix(((-1, 0, 0), (0, 1, 0), (0, 0, 1)))
    cols = [refleja(rot @ (espejo_reposo @ Vector(c))) for c in ((1, 0, 0), (0, 1, 0), (0, 0, 1))]
    R = Matrix(cols).transposed()
    pos = mano - n * (2 * n.dot(mano - eje)) - d * SEPARA
    return mat_hueso_en("hand_l", R, pos)

def mezclar_matriz(a, b, t):
    m = a.to_quaternion().slerp(b.to_quaternion(), t).to_matrix().to_4x4()
    m.translation = a.translation.lerp(b.translation, t)
    return m

# ---------------------------------------------------------------- interpolacion
def pchip(xs, ys, x):
    """Curva suave que respeta los extremos de cada pose: no se pasa salvo donde la tabla lo pide."""
    if x <= xs[0]: return ys[0]
    if x >= xs[-1]: return ys[-1]
    n = len(xs)
    h = [xs[i + 1] - xs[i] for i in range(n - 1)]
    s = [(ys[i + 1] - ys[i]) / h[i] for i in range(n - 1)]
    m = [0.0] * n
    for i in range(1, n - 1):
        if s[i - 1] * s[i] > 0:
            a, b = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]
            m[i] = (a + b) / (a / s[i - 1] + b / s[i])
    i = bisect.bisect_right(xs, x) - 1
    t = (x - xs[i]) / h[i]
    return ((2 * t**3 - 3 * t**2 + 1) * ys[i] + (t**3 - 2 * t**2 + t) * h[i] * m[i]
            + (-2 * t**3 + 3 * t**2) * ys[i + 1] + (t**3 - t**2) * h[i] * m[i + 1])

CADERA = ('cadera', 'giro', 'cadera_inc', 'cadera_lad')
PECHO = ('torso', 'inclina', 'ladea', 'cabeza', 'cabeza_alza')
def pista(claves):
    acum = dict(REPOSO, dos=0.0, codoL=REPOSO['codo'], cabeza=0.0)
    filas = []
    q0 = None
    for f, p in claves:
        acum = dict(acum); acum.update(p)
        q = marco(Vector(acum['hoja']), Vector(acum['filo'])).to_quaternion()
        if q0 and q.dot(q0) < 0: q.negate()
        q0 = q
        filas.append((f, dict(acum, _q=tuple(q))))
    return filas

def leer(filas, clave, f):
    xs = [k for k, _ in filas]
    v = filas[0][1][clave]
    if isinstance(v, (tuple, list)):
        return tuple(pchip(xs, [p[clave][i] for _, p in filas], f) for i in range(len(v)))
    return pchip(xs, [float(p[clave]) for _, p in filas], f)

def muestra(filas, f, fin, adelanto=1.0):
    """La cadera va dos cuadros por delante de los brazos y el pecho uno."""
    rampa = min(1.0, (f - 1) / 3.0) * min(1.0, (fin - f) / 4.0) * adelanto
    p = {}
    for k in filas[0][1]:
        if k in ('rel', 'pies_mundo', 'pieR', 'pieL', 'hoja', 'filo', '_q'): continue
        d = 2.0 if k in CADERA else 1.0 if k in PECHO else 0.0
        p[k] = leer(filas, k, f + d * rampa)
    q = Quaternion(leer(filas, '_q', f)).normalized()
    R = q.to_matrix()
    p['hoja'] = tuple(R @ Vector((1, 0, 0))); p['filo'] = tuple(R @ Vector((0, 1, 0)))
    p['rel'] = False; p['pies_mundo'] = True
    return p

def curva(claves, f):
    return pchip([a for a, _ in claves], [b for _, b in claves], f)

def pisadas(inicial, pasos, f, raiz=None):
    """Pie en el mundo: (df, dr, yaw) y pasos (despega, apoya, df, dr, yaw, alto, punta)."""
    df, dr, yaw = inicial
    for desp, apoya, x1, d1, y1, alto, punta, *arco in pasos:
        if f < desp - 1.5: break
        if f < desp:
            return pie(df, cab=-punta * (f - desp + 1.5) / 1.5, apoyo='punta', dr=dr, yaw=yaw)
        if f < apoya:
            t = (f - desp) / (apoya - desp); s = suave(t)
            if raiz:
                # En un dash el pie en el aire viaja con el cuerpo y solo cambia su lugar respecto a la cadera.
                (a0, l0), (a1, l1), (a, l) = raiz(desp), raiz(apoya), raiz(f)
                df, x1 = df - a0 + a, x1 - a1 + a
                dr, d1 = dr - l0 + l, d1 - l1 + l
                df += (arco[0] if arco else 0) * math.sin(math.pi * t); x1 += (arco[0] if arco else 0) * math.sin(math.pi * t)
            return pie(df + (x1 - df) * s, du=alto * math.sin(math.pi * t) + .012 * punta / 10 * (1 - t),
                       cab=-punta + (punta + 10) * t, dr=dr + (d1 - dr) * s, yaw=yaw + (y1 - yaw) * s)
        df, dr, yaw = x1, d1, y1
        if f < apoya + 1.5:
            return pie(df, cab=10 * (1 - (f - apoya) / 1.5), apoyo='talon', dr=dr, yaw=yaw)
    return pie(df, dr=dr, yaw=yaw)

PIE_R, PIE_L = (-.07, .02, 18), (.08, -.02, -8)   # apoyos de la guardia
def en(pie0, avance, lado=0.0):
    return (pie0[0] + avance, pie0[1] + lado, pie0[2])

# ---------------------------------------------------------------- Idle_Combat: guardia media a dos manos
G = dict(giro=-10., torso=13., inclina=9., ladea=0., cabeza=-3., cabeza_alza=0., cadera=(.012, .018, -.095), cadera_inc=0., cadera_lad=0.,
         mano=(.085, .375, 1.055), hoja=(-.07, .85, .52), filo=(0, .52, -.85), dos=1., manoL=(-.22, .26, 1.0),
         codo=(.25, -.45, -.1), codoL=(.25, -.45, -.1), avance=0., lado_av=0.)
CLIPS = {}
def clip(nombre, fin, claves, avance=((1, 0.),), derecho=(), izquierdo=(), r0=PIE_R, l0=PIE_L, lado=((1, 0.),), extra=None, adelanto=1., vuelo=False):
    CLIPS[nombre] = dict(fin=fin, claves=claves, avance=avance, lado=lado, derecho=derecho, izquierdo=izquierdo, r0=r0, l0=l0, extra=extra, adelanto=adelanto, vuelo=vuelo, loop=False)

# ---------------------------------------------------------------- 1: diagonal descendente (24)
BAJA = dict(mano=(-.27, .39, .85), hoja=(-.77, .24, -.59), filo=(-.42, -.45, -.78), giro=18., torso=25., inclina=15., ladea=-4., cabeza=-34.,
            cadera=(-.01, .03, -.16), cadera_lad=0.)
clip('Filo_Ataque1', 24, [
    (1, G),
    (5, dict(mano=(.235, .03, 1.45), hoja=(.38, -.60, .70), filo=(.05, .78, .63), giro=-20., torso=-26., inclina=1., ladea=3., cabeza=32., cadera=(.03, -.07, -.15), cadera_lad=2.)),
    (6.4, dict(mano=(.25, .27, 1.60), hoja=(.36, .22, .91), filo=(-.1, .97, -.2), torso=-14., giro=-8., inclina=5.)),
    (7.2, dict(mano=(.15, .53, 1.46), hoja=(.10, .83, .55), filo=(-.35, .54, -.76), torso=0.)),
    (8, dict(mano=(-.02, .65, 1.17), hoja=(-.32, .93, -.16), filo=(-.55, -.05, -.83), torso=15., giro=15., inclina=15., ladea=-5., cabeza=-20., cadera=(0, .05, -.19), cadera_lad=-3.)),
    (9.2, dict(mano=(-.20, .52, .92), hoja=(-.70, .50, -.51), filo=(-.52, -.18, -.83))),
    (11, dict(BAJA, mano=(-.31, .38, .79), hoja=(-.83, .06, -.56), filo=(-.36, -.55, -.75), giro=22., torso=31., inclina=18., cabeza=-42., cadera=(-.015, .045, -.185))),
    (13, dict(BAJA)), (15, dict(BAJA)),
    (19, dict(mano=(-.12, .40, .94), hoja=(-.48, .70, .10), filo=(-.25, .05, -.96), giro=4., torso=18., inclina=12., ladea=-1., cabeza=-16., cadera=(0, .025, -.13))),
    (24, G)],
    avance=[(1, 0), (5, 0), (8, .60), (11, .75), (24, .75)],
    derecho=[(5, 8, .93, .05, 14, .11, 22), (19.5, 23, .68, .02, 18, .045, 10)],
    izquierdo=[(7, 11, .36, -.05, -14, .05, 30), (15.5, 20, .83, -.02, -8, .06, 20)])

# ---------------------------------------------------------------- 2: horizontal de izquierda a derecha (26)
ABIERTA = dict(mano=(.40, .13, 1.17), hoja=(.80, -.58, .13), filo=(-.58, -.80, 0), giro=-20., torso=-30., inclina=7., ladea=3., cabeza=42.,
               cadera=(.055, .02, -.14), cadera_lad=4.)
clip('Filo_Ataque2', 26, [
    (1, dict(G, **BAJA)),
    (6, dict(mano=(-.33, .24, 1.10), hoja=(-.80, -.58, .06), filo=(-.58, .80, .12), giro=26., torso=36., inclina=11., ladea=-3., cabeza=-52., cadera=(-.03, .0, -.18), cadera_lad=-3.)),
    (7.3, dict(mano=(-.24, .47, 1.20), hoja=(-.86, .50, .05), filo=(.50, .86, .05), torso=22., giro=16.)),
    (8.2, dict(mano=(-.07, .63, 1.25), hoja=(-.44, .90, .04), filo=(.90, .44, .02), torso=10., giro=6.)),
    (9, dict(mano=(.10, .66, 1.26), hoja=(.12, .99, .03), filo=(.99, -.12, 0), torso=-3., giro=-6., inclina=10., ladea=0., cabeza=6., cadera=(.01, .05, -.18), cadera_lad=2.)),
    (10.5, dict(mano=(.36, .50, 1.26), hoja=(.80, .60, .05), filo=(.60, -.80, 0), torso=-22., giro=-16.)),
    (13, dict(ABIERTA, mano=(.45, .20, 1.24), hoja=(.92, -.38, .10), filo=(-.38, -.92, 0), torso=-36., giro=-24., cabeza=52.)),
    (17, dict(ABIERTA)),
    (21, dict(mano=(.25, .30, 1.13), hoja=(.42, .74, .52), filo=(-.2, .50, -.84), torso=-6., giro=-14., inclina=8., cabeza=14., cadera=(.03, .02, -.115), cadera_lad=1.)),
    (26, G)],
    avance=[(1, 0), (6, .15), (9, .80), (13, .95), (26, .95)],
    r0=(.18, .05, 14), l0=(-.39, -.05, -14),
    izquierdo=[(4.5, 9, 1.12, -.05, -10, .11, 26), (22, 25, 1.03, -.02, -8, .03, 8)],
    derecho=[(8, 12, .60, .07, 26, .05, 34), (17.5, 22, .88, .02, 18, .06, 18)])

# ---------------------------------------------------------------- 3: remate vertical (34)
CLAVADO = dict(mano=(.0, .60, .67), hoja=(0, .86, -.51), filo=(0, -.51, -.86), giro=2., torso=3., inclina=36., ladea=0., cabeza=0., cabeza_alza=16.,
               cadera=(0, .05, -.31), cadera_lad=0.)
def tiembla(f, p):
    # Vibracion corta de muneca al chocar con el piso y rebote de dos a tres grados.
    if 13.5 <= f <= 18:
        a = 1.6 * math.exp(-(f - 13.5) * .55) * math.sin((f - 13.5) * math.pi)
        r = Matrix.Rotation(math.radians(a), 3, 'X')
        p['hoja'] = tuple(r @ Vector(p['hoja'])); p['filo'] = tuple(r @ Vector(p['filo']))
clip('Filo_Ataque3', 34, [
    (1, dict(G, **ABIERTA)),
    (5, dict(mano=(.30, .10, 1.50), hoja=(.48, -.50, .72), filo=(-.1, .78, .61), torso=-32., giro=-28., cadera=(.03, 0, -.18), inclina=9., cabeza=46.)),
    (9, dict(mano=(.055, .11, 1.77), hoja=(.05, -.66, .75), filo=(0, .75, .66), torso=-30., giro=-34., inclina=4., ladea=2., cabeza=52., cadera=(.02, -.03, -.24), cadera_lad=2.)),
    (10.6, dict(mano=(.045, .36, 1.78), hoja=(.03, .16, .98), filo=(0, .98, -.16), torso=-18., giro=-20., inclina=8., cadera=(.01, .0, -.14))),
    (11.8, dict(mano=(.02, .64, 1.43), hoja=(0, .88, .47), filo=(0, .47, -.88), torso=-6., giro=-8., inclina=19., cabeza=12., cadera=(0, .04, -.19))),
    (13, dict(CLAVADO)),
    (14.5, dict(CLAVADO, mano=(0, .58, .645), hoja=(0, .84, -.54), filo=(0, -.54, -.84), inclina=38., cadera=(0, .05, -.325))),
    (17, dict(CLAVADO, hoja=(0, .865, -.50), filo=(0, -.50, -.865))),
    (19, dict(CLAVADO, hoja=(0, .865, -.50), filo=(0, -.50, -.865))),
    (24, dict(mano=(.03, .46, .90), hoja=(-.28, .90, .33), filo=(-.05, .33, -.94), inclina=20., torso=9., giro=-3., cabeza_alza=8., cadera=(0, .03, -.19))),
    (34, G)],
    avance=[(1, 0), (4, 0), (9, .20), (13, 1.30), (17, 1.45), (34, 1.45)],
    r0=(-.35, .07, 26), l0=(.17, -.05, -10), extra=tiembla,
    derecho=[(8.5, 13, 1.66, .05, 8, .20, 36), (29, 33, 1.38, .02, 18, .05, 12)],
    izquierdo=[(10, 14.5, 1.06, -.06, -14, .13, 42), (24, 29, 1.53, -.02, -8, .06, 24)])

# ---------------------------------------------------------------- desvio (18) y guardia alta
ALTA = dict(mano=(.09, .38, 1.15), hoja=(-.50, .28, .82), filo=(.10, .96, -.27), giro=-8., torso=8., inclina=7., cabeza=0., cadera=(.01, 0, -.13))
def sacude(f, p):
    if 3 <= f <= 4.5:
        a = 3.2 * math.sin((f - 3) * 2 * math.pi) * (1 - (f - 3) / 1.6)
        r = Matrix.Rotation(math.radians(a), 3, 'Y')
        p['hoja'] = tuple(r @ Vector(p['hoja'])); p['filo'] = tuple(r @ Vector(p['filo']))
clip('Filo_Desvio', 18, [
    (1, G),
    (3, dict(ALTA, mano=(.08, .43, 1.20), hoja=(-.48, .32, .82), inclina=11., cadera=(.01, .01, -.145), ladea=-2.)),
    (5, dict(ALTA, mano=(.085, .37, 1.19), hoja=(-.57, .23, .79), inclina=3., torso=13., cadera=(.01, -.03, -.145), cabeza=-4.)),
    (8, dict(ALTA)),
    (12, dict(mano=(.09, .378, 1.10), hoja=(-.27, .62, .73), filo=(.06, .76, -.63), torso=11., inclina=8., cadera=(.012, .01, -.11))),
    (18, G)], adelanto=.5, extra=sacude)

# ---------------------------------------------------------------- dash (20): 80 % del avance en los primeros cuadros
RAPIDO = [(1, 0), (2, .20), (5, 1.80), (8, 2.35), (12, 2.50), (20, 2.50)]
COSTADO = dict(mano=(.29, .0, .88), hoja=(.16, -.90, -.38), filo=(0, -.38, -.92), dos=0., codo=(.30, -.35, .05))
clip('Filo_DashFrente', 20, [
    (1, G),
    (2, dict(COSTADO, mano=(.24, .14, .92), hoja=(.75, -.10, -.62), filo=(.1, -.98, .1), dos=.2, inclina=35., cadera=(0, .02, -.22), giro=-12., torso=0., cabeza_alza=14., manoL=(-.27, .16, .92))),
    (3.2, dict(COSTADO, inclina=39., dos=0., manoL=(-.33, -.12, .95), codoL=(.25, -.40, .15))),
    (5, dict(COSTADO, mano=(.28, -.06, .90), inclina=42., cadera=(0, .03, -.20), giro=6., torso=-4., cabeza_alza=20., manoL=(-.32, -.38, 1.06))),
    (8, dict(COSTADO, mano=(.27, -.01, .84), inclina=24., cadera=(0, -.02, -.27), giro=2., torso=2., cabeza_alza=8., manoL=(-.34, .02, .98))),
    (10, dict(mano=(.31, .16, .82), hoja=(.80, .15, -.58), filo=(.1, -.98, -.1), inclina=15.)),
    (12, dict(mano=(.22, .30, .93), hoja=(.42, .88, -.18), filo=(-.1, -.15, -.98), dos=.35, inclina=11., giro=-6., torso=8., cadera=(0, .01, -.16), cabeza_alza=0., manoL=(-.18, .24, .96), codo=G['codo'], codoL=G['codo'])),
    (15, dict(dos=1., mano=(.10, .37, 1.02), hoja=(.0, .90, .42), filo=(0, .42, -.90))),
    (20, G)],
    avance=RAPIDO, adelanto=.4, vuelo=True,
    derecho=[(2.3, 12, 2.43, .02, 18, .20, 58, -.42)], izquierdo=[(1.5, 8, 2.66, -.02, -6, .24, 10, .16), (13, 16.5, 2.58, -.02, -8, .025, 6)])
clip('Filo_DashAtras', 20, [
    (1, G),
    (2, dict(mano=(.10, .37, 1.04), inclina=-3., cadera=(0, -.05, -.18))),
    (5, dict(mano=(.11, .40, 1.10), hoja=(-.12, .80, .58), filo=(0, .58, -.80), inclina=-17., cadera=(0, -.03, -.17), giro=-14., cabeza_alza=-8.)),
    (8, dict(mano=(.09, .38, 1.0), hoja=(-.08, .88, .45), filo=(0, .45, -.88), inclina=8., cadera=(0, .02, -.25), cabeza_alza=0.)),
    (10, dict(inclina=19., cadera=(0, .04, -.21))),
    (13, dict(inclina=13., cadera=(0, .02, -.13))), (20, G)],
    avance=[(a, -b) for a, b in RAPIDO], adelanto=.4, vuelo=True,
    derecho=[(1.4, 8, -2.72, .05, 24, .15, 8, -.10), (13, 17, -2.57, .02, 18, .03, 8)],
    izquierdo=[(2.2, 11, -2.42, -.02, -8, .19, 30, .30)])
def dash_lado(nombre, s):
    # s = +1 derecha, -1 izquierda. La cadera sale primero y la pierna de apoyo cruza por delante.
    apoyo = dict(r0=PIE_R, l0=PIE_L)
    lejos = [(1.4, 6.5, .02, s * 2.62, -8 if s < 0 else 18, .13, 12), (13, 16.5, (PIE_L if s < 0 else PIE_R)[0], s * 2.5 + (PIE_L if s < 0 else PIE_R)[1], (PIE_L if s < 0 else PIE_R)[2], .03, 8)]
    cruza = PIE_R if s < 0 else PIE_L
    cerca = [(2.2, 11, cruza[0], s * 2.5 + cruza[1], cruza[2], .17, 40)]
    clip(nombre, 20, [
        (1, G),
        (2, dict(cadera=(s * .09, .02, -.18), cadera_lad=s * 7., ladea=s * 4., inclina=16., giro=-10. - s * 8.)),
        (5, dict(mano=(.12, .36, 1.0), hoja=(-.05 - s * .25, .86, .42), filo=(0, .42, -.86), cadera=(s * .10, .02, -.20), cadera_lad=s * 11., ladea=s * 19., inclina=19., giro=-10. - s * 14., torso=13. + s * 10.)),
        (8, dict(mano=(.10, .37, .97), hoja=(-.05 - s * .12, .92, .32), filo=(0, .32, -.92), cadera=(-s * .04, .02, -.26), cadera_lad=-s * 3., ladea=-s * 7., inclina=16., giro=-10., torso=13.)),
        (12, dict(mano=(.09, .37, 1.02), hoja=(-.07, .88, .45), filo=(0, .45, -.88), cadera=(-s * .02, .02, -.15), cadera_lad=0., ladea=-s * 2., inclina=12.)),
        (20, G)],
        lado=[(a, s * b) for a, b in RAPIDO], adelanto=.4, vuelo=True,
        derecho=lejos if s > 0 else cerca, izquierdo=cerca if s > 0 else lejos, **apoyo)
dash_lado('Filo_DashIzq', -1); dash_lado('Filo_DashDer', 1)

# ---------------------------------------------------------------- recibir golpe (18)
EMPUJE = [(1, 0), (3, .25), (6, .40), (18, .40)]
ABRE = dict(mano=(.40, .16, 1.10), hoja=(.62, .62, .48), filo=(-.3, .8, -.5), dos=0., manoL=(-.46, .12, 1.14))
CAE = dict(mano=(.37, .16, .88), hoja=(.55, .66, -.51), filo=(-.2, -.5, -.84), dos=0., manoL=(-.38, .20, .96))
RECOGE = dict(mano=(.20, .30, .98), hoja=(.20, .92, .33), filo=(0, .33, -.92), dos=.4, manoL=(-.20, .27, .98))
clip('Filo_HeridaFrente', 18, [
    (1, G),
    (2, dict(inclina=-6., cadera=(.012, .02, -.10), cabeza_alza=-3., dos=.6)),
    (3, dict(ABRE, inclina=-19., cadera=(.012, .0, -.115), torso=4., cabeza_alza=-2.)),
    (4.5, dict(ABRE, inclina=-14., cadera=(.01, -.06, -.14), cabeza_alza=-17.)),
    (6, dict(CAE, inclina=4., cadera=(.01, -.05, -.21), cabeza_alza=-6., torso=8.)),
    (10, dict(RECOGE, inclina=13., cadera=(.01, .02, -.16), cabeza_alza=4., torso=12.)),
    (13, dict(dos=1., mano=(.09, .37, 1.02), hoja=(0, .90, .42), filo=(0, .42, -.90))),
    (18, G)],
    avance=[(a, -b) for a, b in EMPUJE], adelanto=0.,
    izquierdo=[(2.6, 6, -.34, -.03, -8, .07, 14), (13, 16.5, -.32, -.02, -8, .012, 4)], derecho=[(6.5, 10, -.47, .02, 18, .05, 14)])
def herida_lado(nombre, s):
    # s = +1: el golpe llega por la izquierda y lo manda a la derecha.
    clip(nombre, 18, [
        (1, G),
        (2, dict(dos=.6, torso=13. - s * 12., ladea=s * 5.)),
        (3, dict(ABRE, torso=13. - s * 30., giro=-10. - s * 6., ladea=s * 14., cabeza=s * 12., inclina=2., cadera=(s * .03, 0, -.12))),
        (4.5, dict(ABRE, torso=13. - s * 25., ladea=s * 12., cabeza=-s * 14., inclina=6.)),
        (6, dict(CAE, torso=13. - s * 12., giro=-10., ladea=s * 3., cabeza=0., inclina=14., cadera=(-s * .02, 0, -.21))),
        (10, dict(RECOGE, torso=13., ladea=-s * 2., cabeza=-3., inclina=13., cadera=(0, .02, -.16))),
        (13, dict(dos=1., ladea=0., mano=(.09, .37, 1.02), hoja=(0, .90, .42), filo=(0, .42, -.90))),
        (18, G)],
        lado=[(a, s * b) for a, b in EMPUJE], adelanto=0.,
        derecho=[(2.4, 6, -.07, s * .40 + .02, 18, .07, 12)] if s > 0 else [(6, 9.5, -.07, s * .40 + .02, 18, .06, 14)],
        izquierdo=[(6, 9.5, .08, s * .40 - .02, -8, .06, 14)] if s > 0 else [(2.4, 6, .08, s * .40 - .02, -8, .07, 12)])
herida_lado('Filo_HeridaIzq', 1); herida_lado('Filo_HeridaDer', -1)
clip('Filo_HeridaAtras', 18, [
    (1, G),
    (3, dict(ABRE, mano=(.42, -.02, 1.08), manoL=(-.47, -.05, 1.10), inclina=-13., cadera=(.01, .10, -.12), cadera_inc=6., cabeza_alza=-16.)),
    (4.5, dict(inclina=-2., cadera=(.01, .08, -.15), cabeza_alza=2.)),
    (6, dict(CAE, inclina=24., cadera=(.01, .02, -.21), cadera_inc=4., cabeza_alza=8.)),
    (10, dict(RECOGE, inclina=15., cadera=(.01, .02, -.16), cadera_inc=0., cabeza_alza=2.)),
    (13, dict(dos=1., mano=(.09, .37, 1.02), hoja=(0, .90, .42), filo=(0, .42, -.90))),
    (18, G)],
    avance=EMPUJE, adelanto=0.,
    izquierdo=[(2.4, 6, .52, -.03, -8, .08, 16), (13, 16.5, .48, -.02, -8, .015, 4)], derecho=[(6, 10, .33, .02, 18, .06, 22)])

# ---------------------------------------------------------------- giros en el sitio: la capsula gira y el cuerpo la alcanza
def giro_sitio(nombre, fin, signo, total, r, lider, otro):
    g0 = total * signo
    def pose(f):
        falta = g0 * (1 - curva(r, f))
        k = curva([(1, 0), (4 if total < 100 else 5, 1), (r[-1][0] - 3, .8), (r[-1][0] + 1, 0)], f)
        cuerpo = falta - signo * 9 * k
        pies = {}
        for lado, tramos in ((('r', lider), ('l', otro)) if signo > 0 else (('l', lider), ('r', otro))):
            hecho = du = 0.0
            for a, b, hasta in tramos:
                t = max(0., min(1., (f - a) / (b - a)))
                hecho = hecho + (hasta - hecho) * suave(t)
                du += .065 * math.sin(math.pi * t) if 0 < t < 1 else 0
            pies[lado] = pie_girado(lado, IDLE['pie' + lado.upper()], g0 * (1 - hecho), du=du)
        baja = .03 * math.sin(math.pi * min(1., (f - 1) / (fin - 3.)))
        return dict(IDLE, giro=IDLE['giro'] + falta, torso=IDLE['torso'] - signo * 17 * k, cabeza=-3 + 1.5 * math.sin(1.) - signo * 27 * curva([(1, 0), (3, 1), (r[-1][0] - 2, .5), (r[-1][0], 0)], f),
                    ladea=-signo * 3 * k, pieR=pies['r'], pieL=pies['l'], cadera=(.012 * signo * k, 0, -.05 - baja), dos=0., avance=0., pies_mundo=True,
                    mano=rot_tupla(IDLE['mano'], cuerpo), hoja=rot_tupla(IDLE['hoja'], cuerpo), filo=rot_tupla(IDLE['filo'], cuerpo), manoL=rot_tupla(IDLE['manoL'], cuerpo))
    CLIPS[nombre] = dict(fin=fin, pose=pose, loop=False)
for lado, s in (('Der', 1), ('Izq', -1)):
    giro_sitio('Filo_Giro90' + lado, 16, s, 90., [(1, 0), (4, 15 / 90), (8, 65 / 90), (12, 1)], [(5.5, 11.5, 1.)], [(9.5, 14.5, 1.)])
    giro_sitio('Filo_Giro180' + lado, 22, s, 180., [(1, 0), (5, 20 / 180), (11, 95 / 180), (18, 1)], [(5.5, 11, .55), (16.5, 20.5, 1.)], [(11.5, 18, 1.)])

# ---------------------------------------------------------------- carrera con la katana en la mano (14, ciclo)
PIERNA = [(0, pie(.22, cab=6, apoyo='talon')), (1, pie(-.045)), (2, pie(-.31, cab=-14, apoyo='punta')), (3, pie(-.575, du=.03, cab=-44, apoyo='punta')),
          (5, pie(-.66, du=.27, cab=-74)), (7, pie(-.44, du=.47, cab=-86)), (9, pie(-.05, du=.46, cab=-52)), (11, pie(.31, du=.31, cab=-14)),
          (12, pie(.42, du=.18, cab=2)), (13, pie(.38, du=.075, cab=7))]
def sprint(f):
    f = (f - 1) % 14
    a = math.tau * f / 14
    s = math.cos(a)                       # +1: contacto derecho, pierna derecha adelante
    tarde = math.cos(a - math.tau * 2 / 14)   # la hoja sigue al brazo dos cuadros despues
    alto = curva([(0, -.04), (3, .015), (5.7, .03), (7, -.04)], f % 7)
    return dict(IDLE, dos=0., avance=0., pies_mundo=True, cadera=(.014 * math.sin(a), .05, -.105 + alto), cadera_inc=9., cadera_lad=-3. * math.sin(a),
                inclina=25., giro=9. * s, torso=-20. * s, ladea=1.5 * math.sin(a), cabeza=9. * s, cabeza_alza=9.,
                mano=(.31, -.13 - .115 * s, .99 + .035 * s), hoja=(.20 + .03 * tarde, -.86, -.44 + .10 * tarde), filo=(0, -.44, -.86), codo=(.28, -.42, .10),
                manoL=(-.24 + .05 * max(0, s), .02 + .30 * s, 1.09 + .13 * s), giroL=(20. + 30. * s, 0.), codoL=(.16, -.48, -.12),
                pieR=interp_ciclo(PIERNA, 14, f), pieL=espejo(interp_ciclo(PIERNA, 14, f + 7)))
CLIPS['Filo_SprintKatana'] = dict(fin=15, pose=sprint, loop=True)

def respira(base_pose, ini):
    def f_(f):
        r = (1 - math.cos(math.tau * (f - 1) / ini)) / 2
        p = dict(REPOSO); p.update(G); p.update(base_pose)
        x, y, z = p['mano']; p['mano'] = (x, y + .004 * r, z + .012 * r)
        x, y, z = p['cadera']; p['cadera'] = (x, y, z + .008 * r)
        p.update(inclina=p['inclina'] - 1.4 * r, torso=p['torso'] + 1.2 * r, pies_mundo=True, avance=0.,
                 pieR=pie(PIE_R[0], dr=PIE_R[1], yaw=PIE_R[2]), pieL=pie(PIE_L[0], dr=PIE_L[1], yaw=PIE_L[2]))
        return p
    return f_
CLIPS['Filo_EnGuardia'] = dict(fin=61, pose=respira({}, 60), loop=True)
CLIPS['Filo_GuardiaAlta'] = dict(fin=41, pose=respira(ALTA, 40), loop=True)

# ---------------------------------------------------------------- dedos
def cerrar_mano(f, lado, presion):
    signo = 1 if lado == 'r' else -1
    eje = (BR['index_01_' + lado].head_local - BR['pinky_01_' + lado].head_local).normalized()
    for dedo, angulos in [('index', (38, 55, 32)), ('middle', (44, 56, 35)), ('ring', (49, 58, 34)), ('pinky', (54, 61, 37)), ('thumb', (12, 23, 16))]:
        for i, ang in enumerate(angulos, 1):
            b = PB[f'{dedo}_0{i}_{lado}']
            local = b.bone.matrix_local.to_3x3().inverted() @ eje if dedo != 'thumb' else Vector((0, 1, 0))
            b.rotation_mode = 'QUATERNION'
            b.rotation_quaternion = Quaternion(local, math.radians(signo * ang * presion))
            b.keyframe_insert('rotation_quaternion', frame=f)

# ---------------------------------------------------------------- hornear
def punta_mundo():
    m = A.matrix_world @ PB['hand_r'].matrix
    return m @ (rest('hand_r').inverted() @ punta)
LARGO = {l: (rest('lowerarm_' + l).translation - rest('upperarm_' + l).translation).length + (rest('hand_' + l).translation - rest('lowerarm_' + l).translation).length for l in 'rl'}
def al_alcance(p):
    """Acerca las manos al hombro si el brazo no llega: el mango nunca se suelta por falta de brazo."""
    bpy.context.view_layer.update()
    mueve = Vector()
    for l, e in (('r', E_ManoR), ('l', E_ManoL)):
        if l == 'l' and p.get('dos', 0) < .5: continue
        m = e.matrix_world
        meta = m.translation - m.to_3x3() @ Vector((0, BR['hand_' + l].length, 0))
        falta = (A.matrix_world @ PB['upperarm_' + l].matrix).translation - meta
        sobra = falta.length - LARGO[l] * .985
        if sobra > .15: mueve += falta.normalized() * sobra
    if mueve.length < .15: return False
    r, a, u = p['mano']
    p['mano'] = (r - mueve.x / 100, a - mueve.y / 100, u + mueve.z / 100)
    return True

inicio = 0
for nombre, c in CLIPS.items():
    if pedidos and nombre not in pedidos: continue
    n = round((c['fin'] - 1) * 2)
    filas = pista(c['claves']) if 'claves' in c else None
    raiz = (lambda x: (curva(c['avance'], x), curva(c['lado'], x))) if c.get('vuelo') else None
    ULTIMO_Q.clear(); ULT_PIERNA.clear()
    for i in range(n + 1):
        f = 1 + i / 2
        if filas:
            p = muestra(filas, f, c['fin'], c['adelanto'])
            p['avance'] = curva(c['avance'], f); p['lado_av'] = curva(c['lado'], f)
            p['pieR'] = pisadas(c['r0'], c['derecho'], f, raiz); p['pieL'] = pisadas(c['l0'], c['izquierdo'], f, raiz)
            if c['extra']: c['extra'](f, p)
        else:
            p = completar(c['pose'](f), REPOSO)
        aplicar(p, inicio + i)
        for _ in range(3):
            if not al_alcance(p): break
            aplicar(p, inicio + i)
        cerrar_mano(inicio + i, 'r', .95)
        cerrar_mano(inicio + i, 'l', .22 + .73 * p.get('dos', 0))
    ANIMS[nombre] = (inicio, inicio + n, c['loop'])
    if c['loop']: costura_ciclica(inicio, inicio + n)
    hornear_piernas(inicio, inicio + n)
    # Medidas: avance de la raiz, punta de la hoja, apoyos que la pierna no alcanza y manos fuera del mango.
    peor = [0, 0]; manos = [0, 0]; lineas = []
    for i in range(n + 1):
        scn.frame_set(inicio + i); f = 1 + i / 2
        for l in 'rl':
            d = ((A.matrix_world @ PB['foot_' + l].matrix).translation - TOB[l].matrix_world.translation).length
            if d > peor[0]: peor = [round(d, 1), f]
        for l, e in (('r', E_ManoR), ('l', E_ManoL)):
            d = ((A.matrix_world @ PB['hand_' + l].matrix) @ Vector((0, BR['hand_' + l].length, 0)) - e.matrix_world.translation).length
            if d > manos[0]: manos = [round(d, 1), l + str(f)]
        if i % 2 == 0:
            r = A.matrix_world @ PB['root'].head; t = punta_mundo()
            lineas.append(f'{f:.0f}:({-r.y:.0f},{-r.x:.0f}|{-(t.x - r.x):.0f},{-(t.y - r.y):.0f},{t.z:.0f})')
    print('CLIP', nombre, 'pie_error', peor, 'mano_error', manos)
    if filas: print('   raiz(adelante,derecha)|punta(derecha,adelante,alto)', ' '.join(lineas))
    scn.timeline_markers.new(nombre, frame=inicio)
    inicio = (inicio + n) // 100 * 100 + 200
# Codos sin saltos, y cuello y hombros que acompanan. Las manos y la hoja quedan donde dicen las tablas.
Brazos.corregir_todo(A, ANIMS)
scn.frame_set(0)
exec(final[final.index('for nombre, (ini, fin, loop) in ANIMS.items():', final.index('# ---------------------------------------------------------------- exportar')):final.index('if not COMBATE')])
scn.frame_start = 0; scn.frame_end = inicio
if guardar:
    bpy.ops.wm.save_as_mainfile(filepath=str(salida / 'Katana.blend'), compress=True)
print('KATANA_OK', len(ANIMS))
