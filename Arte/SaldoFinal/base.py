"""Ayudas de modelado de Saldo Final sobre el taller del restaurante. El frente de cada pieza mira a +X."""
import sys, bpy, bmesh, random
from pathlib import Path
from math import *
from mathutils import Vector as V, noise
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D)); sys.path.insert(0, str(D.parent / 'Restaurante'))
import taller as T
from taller import Pieza, y, estudio, registrar
from materiales import S, L
T.D = D
R = random.Random(4)
ROT = T.ROTULOS_EN
CON_TEXTURA = True


def material(n):
    m = bpy.data.materials.get(n)
    if m: return m
    m = bpy.data.materials.new(n); m.use_nodes = True; nt = m.node_tree; sh = nt.nodes['Principled BSDF']
    if n in L:
        c, f = L[n][:2]; sh.inputs['Emission Color'].default_value = (*c, 1); sh.inputs['Emission Strength'].default_value = f; return m
    if n == 'Cristal':
        sh.inputs['Base Color'].default_value = (.5, .7, .72, 1); sh.inputs['Alpha'].default_value = .16; sh.inputs['Roughness'].default_value = .05; return m
    c, ru, me, su, re, tc, tn, es = S[n]
    sh.inputs['Roughness'].default_value, sh.inputs['Metallic'].default_value, sh.inputs['Base Color'].default_value = ru, me, (*c, 1)
    if tc and CON_TEXTURA:
        im = nt.nodes.new('ShaderNodeTexImage'); im.image = bpy.data.images.load(str(D / 'Texturas' / ('T_S_%sC.png' % tc if 'Afiche' not in tc else 'T_S_%s.png' % tc)), check_existing=True)
        uv = nt.nodes.new('ShaderNodeTexCoord'); mp = nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (es, es, es); nt.links.new(uv.outputs['UV'], mp.inputs[0]); nt.links.new(mp.outputs[0], im.inputs[0])
        mx = nt.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs[0].default_value = 1; mx.inputs[7].default_value = (*c, 1); nt.links.new(im.outputs[0], mx.inputs[6]); nt.links.new(mx.outputs[2], sh.inputs['Base Color'])
    return m


T.material = material


def malla(o):
    b = bmesh.new(); b.from_mesh(o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()); bpy.data.objects.remove(o); return b


def org(p, nod, ar, mat, sub=2, ruido=0):
    """Volumen orgánico: nod {nombre: (punto, radio)} unidos por aristas."""
    ks = list(nod); me = bpy.data.meshes.new('o'); me.from_pydata([y(nod[k][0]) for k in ks], [(ks.index(a), ks.index(b)) for a, b in ar], []); o = bpy.data.objects.new('o', me); bpy.context.scene.collection.objects.link(o)
    o.modifiers.new('s', 'SKIN'); d = me.skin_vertices[0].data
    for i, k in enumerate(ks): r = nod[k][1]; d[i].radius = r if isinstance(r, tuple) else (r, r)
    d[0].use_root = True; o.modifiers.new('u', 'SUBSURF').levels = sub
    b = malla(o); arrugar(b, ruido); p.sumar(b, mat)


def arrugar(b, k, f=.09):
    if k:
        b.normal_update()
        for v in b.verts: v.co += v.normal * k * (noise.noise(v.co * f) + .5 * noise.noise(v.co * f * 2.3))


def loft(p, ctl, mat, n=20, pasos=4, arruga=.5, e=2.4, tapas=True, f=.11):
    """Secciones (z, cx, rx, ry[, cy]) suavizadas a lo largo de Z."""
    C = [tuple(c) + (0,) * (5 - len(c)) for c in ctl]; fil = []
    for i in range(len(C) - 1):
        q = [C[max(0, i - 1)], C[i], C[i + 1], C[min(len(C) - 1, i + 2)]]
        for k in range(pasos + (i == len(C) - 2)):
            t = k / pasos; fil.append([.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) for a, b, c, d in zip(*q)])
    F = []
    for z, cx, rx, ry, cy in fil:
        G = []
        for i in range(n):
            a = tau * i / n; c, s = cos(a), sin(a); q = V((cx + rx * copysign(abs(c) ** (2 / e), c), cy + ry * copysign(abs(s) ** (2 / e), s), z)); w = arruga * (noise.noise(q * f) * 1.6 + noise.noise(V((q.x * f, q.y * f, q.z * f * 3.1))) )
            G.append((q.x + c * w, q.y + s * w, z))
        F.append(G)
    p.piel(F, mat, tapas=tapas)


def bola(p, c, r, mat, esc=(1, 1, 1), n=12, rot=(0, 0, 0)):
    with p.en(c, rot): p.piel([[(r * esc[0] * sin(pi * (j + .001) / n * .999 + .001) * cos(tau * i / (n + 4)), r * esc[1] * sin(pi * (j + .001) / n * .999 + .001) * sin(tau * i / (n + 4)), -r * esc[2] * cos(pi * j / n)) for i in range(n + 4)] for j in range(n + 1)], mat, tapas=False)


def sombrero(p, r, h, mat='Sombrero', caida=.14, pecas=9, z=0, n=32, lam=True, punta=.0, semilla=1, ondas=.04):
    """Sombrero de hongo con láminas por debajo. z = borde."""
    q = random.Random(semilla); per = [(.001, 1), (.2, .97 + punta), (.42, .88), (.64, .7), (.82, .45), (.95, .16), (1, -.04), (.985, -caida), (.93, -caida * 1.1)]; fa = q.random() * 6
    on = lambda a, k: 1 + ondas * k * (sin(3 * a + fa) + .6 * sin(5 * a + fa * 2)); F = [[(r * u * on(tau * i / n, u) * cos(tau * i / n), r * u * on(tau * i / n, u) * sin(tau * i / n), z + h * v + r * ondas * u * u * sin(2 * tau * i / n + fa)) for i in range(n)] for u, v in per]
    p.piel(F, mat, tapas=False); borde = F[-1]; dentro = [(x * .3, w * .3, z + h * .02) for x, w, _ in borde]; p.piel([borde, dentro], 'Laminas', tapas=False)
    if lam:
        for i in range(0, n):
            a = tau * (i + .5) / n; u = r * .9 * on(a, 1); c, s = cos(a), sin(a); zb = z - h * caida * .9; b = bmesh.new(); pts = [b.verts.new(y(k)) for k in ((c * r * .24, s * r * .24, z + h * .02), (c * u, s * u, zb + h * .03), (c * u * .97, s * u * .97, zb - r * .035), (c * r * .3, s * r * .3, z - r * .07))]; b.faces.new(pts); b.faces.new([b.verts.new(k.co) for k in reversed(pts)]); p.sumar(b, 'Pecas', liso=False)
    for i in range(pecas):
        a = i * 2.4 + fa; u = .2 + .62 * q.random(); v = [k[1] for k in per]; zz = z + h * (1 - .92 * u ** 2.6); bola(p, (r * u * cos(a), r * u * sin(a), zz - r * .015), r * q.uniform(.06, .13), 'Pecas', (1, 1, .42), 7, (0, 0, 0))


def seta(p, c, h, r, mat='Sombrero', incl=(0, 0), semilla=1, pecas=7, tallo='Tallo', punta=0, n=20):
    with p.en(c, (incl[0], incl[1], 0)):
        loft(p, [(0, 0, r * .3, r * .3), (h * .2, 0, r * .2, r * .2), (h * .7, r * .03, r * .16, r * .16), (h, 0, r * .22, r * .22)], tallo, 10, 2, r * .02, 2); p.torno((0, 0, h * .74), [(r * .17, 0), (r * .34, -r * .1), (r * .3, -r * .08), (r * .16, r * .06)], 'Pecas', 12)
        sombrero(p, r, r * .72, mat, z=h, semilla=semilla, pecas=pecas, lam=r > 20, n=n, punta=punta)


def celda(p, c, t, i, mat='Producto', cols=4, filas=4, rot=(0, 0, 0), plano=False):
    """Caja o plano con la celda i del atlas en las caras."""
    b = bmesh.new(); bmesh.ops.create_cube(b, size=1)
    if plano: bmesh.ops.delete(b, geom=[f for f in b.faces if f.calc_center_median().x < .4], context='FACES')
    uv = b.loops.layers.uv.verify(); u0, v0 = i % cols / cols, 1 - (i // cols + 1) / filas
    for f in b.faces:
        nn = f.normal if f.normal.length else V((1, 0, 0))
        for l in f.loops:
            q = l.vert.co; k = max(range(3), key=lambda a: abs(nn[a])); a, d = ((q.y * (1 if nn.x > 0 else -1), q.z), (q.x * (-1 if nn.y > 0 else 1), q.z), (q.y, q.x))[k]
            l[uv].uv = (u0 + (a + .5) / cols * .98 + .002, v0 + (d + .5) / filas * .98 + .002)
    for v in b.verts: v.co = V((v.co.x * t[0], v.co.y * t[1], v.co.z * t[2]))
    p.sumar(b, mat, T.M.Translation(y(c)) @ T.giro(rot), proyectar=False, liso=False)


def lata(p, c, r, h, i, rot=(0, 0, 0)):
    with p.en(c, rot):
        b = bmesh.new(); n = 12; uv = b.loops.layers.uv.verify(); A = [[b.verts.new((r * cos(tau * k / n), r * sin(tau * k / n), z)) for k in range(n)] for z in (0, h)]
        for k in range(n):
            f = b.faces.new((A[0][k], A[0][(k + 1) % n], A[1][(k + 1) % n], A[1][k]))
            for l, (a, d) in zip(f.loops, ((k, 0), (k + 1, 0), (k + 1, 1), (k, 1))): l[uv].uv = (i % 4 / 4 + (a * 2 / n % 1.0001) / 4 * .98, 1 - (i // 4 + 1) / 4 + d / 4 * .98)
        p.sumar(b, 'Producto', proyectar=False); p.torno((0, 0, h - .2), [(r * 1.03, -.6), (r * 1.03, .5), (r * .9, .3), (.01, .1)], 'Metal', 12)


def letras(p, t, en, c, alto, mat, grosor=4, rot=(0, 0, 0), **k):
    ROT[t] = en; p.texto(t, c, alto, mat, grosor, (rot[0], rot[1], rot[2] + 180), fuente='/usr/share/fonts/opentype/inter/InterDisplay-Black.otf', **k)
