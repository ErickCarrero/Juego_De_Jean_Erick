"""Láminas de revisión: python ver.py muebles | sala <nombre> x y z mx my mz lente"""
import sys, os, muebles, criaturas, plano
from base import *
from mathutils import Matrix as MX
os.makedirs('/tmp/rev', exist_ok=True); T.iniciar(); q = sys.argv[1]
def cierra(M): return {n: p.cerrar(ao=False) for n, p in M.items() if len(p.bm.faces)}
M = muebles.todo()
if q == 'muebles':
    O = cierra(M); x = w = 0; alto = 0; fila = []
    ns = [n for n in O if n not in ('Fuente', 'Luna', 'Radio', 'Farola')]; chico = [n for n in ns if max(O[n].dimensions) < 90]; gra = [n for n in ns if n not in chico]
    for lista, X, paso, ancho in ((gra, 0, 330, 3300), (chico, 900, 75, 1500)):
        y0 = -ancho / 2; xx = X
        for n in lista:
            d = max(O[n].dimensions.y, 40) + (40 if lista is gra else 22)
            if y0 + d > ancho / 2: y0 = -ancho / 2; xx += paso if lista is chico else -paso - 150
            O[n].location = y((xx, y0 + d / 2, 0 if n not in ('Tubo', 'Foco', 'Altavoz', 'Colgante', 'HongoPared', 'PataQueso', 'Moneda') and 'Afiche' not in n else 110)); y0 += d
    bpy.ops.mesh.primitive_plane_add(size=20000)
    for o in O.values(): print(o.name, sum(len(f.vertices) - 2 for f in o.data.polygons))
    estudio('/tmp/rev/muebles.png', (1900, 0, 1500), (-300, 0, 0), 26, (1900, 1100), muestras=24, sol=3, fondo=(.06, .06, .07)); estudio('/tmp/rev/chicos.png', (1500, 0, 520), (980, 0, 0), 24, (1900, 900), muestras=24, sol=3, fondo=(.06, .06, .07))
else:
    M.update({p.nombre[5:]: p for p in criaturas.maniquies()[:4]}); T.LETRAS = 'ES'; Ro = {}; muebles.rotulos(Ro); T.LETRAS = None; O = cierra(M); O.update({k: v for k, v in cierra(Ro).items()})
    for o in O.values(): o.hide_render = True
    C = cierra(muebles.casco(plano)); COL = bpy.context.scene.collection
    def pon(n, x, w, z, g, e=1): o = bpy.data.objects.new('i', O[n].data); o.matrix_world = MX.Translation(y((x, w, z))) @ T.giro((0, 0, g)) @ MX.Scale(e, 4); COL.objects.link(o)
    for t, x, w, z, g, e in plano.PROPS: pon(t, x, w, z, g, e)
    for x, w, g, p in plano.MANIQUIES: pon('Maniqui%d' % p, x, w, 0, g)
    for i, l in enumerate(plano.LOCALES): r = l['rotulo']; pon('Rotulo%d' % i, r[0], r[1], r[2], r[3])
    pon('RotuloFachada', -2450, 0, 800, 180); pon('RotuloPersonal', 1975, 0, 415, 180)
    v = [float(a) for a in sys.argv[3:]]
    for x, w, z, c, e, zz in plano.LUCES:
        if e and hypot(x - v[0], w - v[1]) < 5000: l = bpy.data.lights.new('l', 'POINT'); l.energy = {0: 6e5, 1: 2.4e6, 2: 1.6e6}[c]; l.color = ((.75, .9, 1), (1, .6, .3), (.8, .9, 1))[c]; l.shadow_soft_size = 30; o = bpy.data.objects.new('l', l); o.location = y((x, w, z - 30)); COL.objects.link(o)
    l = bpy.data.lights.new('f', 'SPOT'); l.energy = 9e5; l.color = (1, .87, .69); l.spot_size = radians(56); l.spot_blend = .6; o = bpy.data.objects.new('f', l); o.location = y((v[0], v[1] + 25, v[2] - 30)); o.rotation_euler = (y(v[3:6]) - y((v[0], v[1] + 25, v[2] - 30))).to_track_quat('-Z', 'Y').to_euler(); COL.objects.link(o)
    estudio('/tmp/rev/%s.png' % sys.argv[2], v[:3], v[3:6], v[6], (1500, 850), muestras=40, sol=0, fondo=(.0006, .0009, .0016))
