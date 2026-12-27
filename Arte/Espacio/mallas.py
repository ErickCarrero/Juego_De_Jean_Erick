"""blender -b --factory-startup --python-exit-code 1 -P mallas.py [-- --fotos]
Objetos lejanos originales. Unidades: 1 = 1 m; se exportan en centímetros. El color va en los vértices
(RGB tono, A luz propia: 0 apagado, 1 encendido) porque todos comparten el material M_E_Lejos."""
import bpy, bmesh, sys, random
from math import sin, cos, pi, tau, radians
from mathutils import Vector as V, Matrix as M, noise
from pathlib import Path
D = Path(__file__).resolve().parent
(D / 'FBX').mkdir(exist_ok=True)
FOTOS = '--fotos' in sys.argv
CASCO, OSCURO, NARANJA, TEAL, PANEL = (.55, .55, .53), (.12, .13, .15), (.62, .2, .05), (.05, .26, .28), (.03, .05, .13)
CALIDA, FRIA, ROJA = (1, .62, .28), (.45, .85, 1), (1, .09, .04)


class Pieza:
    def __init__(s, nombre):
        s.n, s.bm = nombre, bmesh.new()
        s.c = s.bm.loops.layers.color.new('Col')
        s.az = random.Random(nombre)

    def sumar(s, caras, color, luz=0.):
        for f in caras:
            f.smooth = False
            for l in f.loops: l[s.c] = (*color, luz)

    def caja(s, p, t, color, rot=None, luz=0.):
        m = M.Translation(p) @ (rot or M()).to_4x4() @ M.Diagonal((*t, 1))
        r = bmesh.ops.create_cube(s.bm, size=1, matrix=m)
        s.sumar({f for v in r['verts'] for f in v.link_faces}, color, luz)

    def cil(s, p, r1, largo, color, eje='X', lados=20, r2=None, luz=0.):
        q = {'X': M.Rotation(pi / 2, 4, 'Y'), 'Y': M.Rotation(pi / 2, 4, 'X'), 'Z': M()}[eje]
        r = bmesh.ops.create_cone(s.bm, cap_ends=True, segments=lados, radius1=r1, radius2=r1 if r2 is None else r2, depth=largo, matrix=M.Translation(p) @ q)
        s.sumar({f for v in r['verts'] for f in v.link_faces}, color, luz)

    def anillo(s, r0, r1, z0, z1, n, color):
        """Aro de sección rectangular alrededor de Z."""
        vs = [[s.bm.verts.new((r * cos(tau * i / n), r * sin(tau * i / n), z)) for r, z in ((r0, z0), (r1, z0), (r1, z1), (r0, z1))] for i in range(n)]
        fs = []
        for i in range(n):
            a, b = vs[i], vs[(i + 1) % n]
            for k in range(4):
                fs.append(s.bm.faces.new((a[k], b[k], b[(k + 1) % 4], a[(k + 1) % 4])))
        s.sumar(fs, color)

    def cerrar(s, normales=True):
        if normales: bmesh.ops.recalc_face_normals(s.bm, faces=s.bm.faces)
        me = bpy.data.meshes.new(s.n); s.bm.to_mesh(me); s.bm.free()
        o = bpy.data.objects.new(s.n, me); bpy.context.scene.collection.objects.link(o)
        me.uv_layers.new(name='UVMap')
        return o


def roca(i):
    p = Pieza('SM_E_Roca%d' % i)
    bmesh.ops.create_icosphere(p.bm, subdivisions=5, radius=1)
    az = random.Random(77 + i)
    of = V((az.random() * 90, az.random() * 90, az.random() * 90))
    esc = V((1.25 + .4 * az.random(), .8 + .3 * az.random(), .7 + .3 * az.random()))
    crat = []
    for _ in range(26):
        d = V((az.gauss(0, 1), az.gauss(0, 1), az.gauss(0, 1))).normalized(); crat.append((d, .1 + .34 * az.random() ** 2.4))
    tajos = [(V((az.gauss(0, 1), az.gauss(0, 1), az.gauss(0, 1))).normalized(), .74 + .2 * az.random()) for _ in range(7)]
    for v in p.bm.verts:
        d = v.co.normalized()
        h = 1 + .34 * noise.fractal(d * 1.3 + of, 1, 2, 3) + .1 * abs(noise.fractal(d * 4 + of, .9, 2.1, 4)) + .03 * noise.fractal(d * 14 + of, .8, 2, 3)
        q = d * h
        for n, corte in tajos:                      # caras planas de roca partida
            e = q.dot(n) - corte
            if e > 0: q -= n * e * .82
        for c, r in crat:
            a = d.angle(c) / r
            if a < 1.5: q += d * r * ((a * a - 1) * .3 if a < 1 else 0) + d * r * .07 * max(0, 1 - abs(a - 1.05) / .3)
        v.co = V((q.x * esc.x, q.y * esc.y, q.z * esc.z))
    for f in p.bm.faces:
        f.smooth = True
        for l in f.loops:
            t = .30 + .1 * noise.noise(l.vert.co * 1.7 + of) + .06 * noise.noise(l.vert.co * 7 + of)
            l[p.c] = (t * 1.05, t * .96, t * .86, 0)
    return p.cerrar(False)


def ventanas(p, f, filas, cols, densidad=.55, color=None):
    """f(u, v) devuelve (posición, tamaño, rotación) de una ventana."""
    for i in range(cols):
        for j in range(filas):
            if p.az.random() < densidad:
                q, t, r = f((i + .5) / cols, (j + .5) / filas)
                p.caja(q, t, color or (CALIDA if p.az.random() < .75 else FRIA), r, luz=.35 + .65 * p.az.random())


def estacion():
    """Puerto orbital de 3 km: dos ruedas habitadas, eje con muelles y velas de paneles."""
    p = Pieza('SM_E_Estacion'); N = 96
    for z, R in ((260, 1480), (-420, 1130)):
        p.anillo(R - 95, R, z - 62, z + 62, N, CASCO)
        p.anillo(R - 130, R - 95, z - 38, z + 38, N, OSCURO)
        p.anillo(R, R + 14, z - 16, z + 16, N, NARANJA)
        for i in range(N):                               # módulos salientes para romper la silueta
            a = tau * (i + .5) / N; r = M.Rotation(a, 3, 'Z')
            if i % 3 == 0: p.caja(r @ V((R - 46, 0, z)), (112, 44, 150), TEAL if i % 12 == 0 else OSCURO, r)
            elif p.az.random() < .5: p.caja(r @ V((R - 40, 0, z + 72)), (58, 60, 30 + 30 * p.az.random()), CASCO, r)
        for lado in (-1, 1):
            ventanas(p, lambda u, v: (M.Rotation(tau * u, 3, 'Z') @ V((R - 80 + 62 * v, 0, z + lado * 62.8)), (6, 15, 2), M.Rotation(tau * u, 3, 'Z')), 3, 300, .42)
        ventanas(p, lambda u, v: (M.Rotation(tau * u, 3, 'Z') @ V((R + .8, 0, z - 52 + 104 * v)), (2, 16, 7), M.Rotation(tau * u, 3, 'Z')), 6, 260, .4)
        for i in range(6):
            r = M.Rotation(tau * i / 6 + .2, 3, 'Z')
            p.caja(r @ V((R / 2, 0, z)), (R - 120, 34, 34), OSCURO, r)
            for k in range(5): p.caja(r @ V((R * (.2 + .15 * k), 0, z)), (26, 52, 52), CASCO, r)
            for k in range(26):
                if p.az.random() < .6: p.caja(r @ V((R * (.14 + .031 * k), 0, z + 17.8)), (9, 5, 2), CALIDA, r, luz=.8)
    p.cil(V((0, 0, 0)), 105, 1500, CASCO, 'Z', 24)
    for z, r, h, c in ((260, 215, 190, OSCURO), (-420, 190, 160, OSCURO), (620, 170, 120, CASCO), (-700, 160, 150, TEAL), (0, 135, 260, NARANJA)): p.cil(V((0, 0, z)), r, h, c, 'Z', 24)
    p.cil(V((0, 0, 900)), 70, 460, OSCURO, 'Z', 16, 18); p.cil(V((0, 0, 1240)), 9, 420, CASCO, 'Z', 6)
    p.caja(V((0, 0, 1455)), (26, 26, 26), ROJA, luz=1)
    ventanas(p, lambda u, v: (M.Rotation(tau * u, 3, 'Z') @ V((105.8, 0, -640 + 1220 * v)), (2, 9, 8), M.Rotation(tau * u, 3, 'Z')), 40, 26, .4)
    for s in (-1, 1):                                    # velas solares y muelles de carga
        for k in range(4):
            x = s * (330 + 235 * k)
            p.caja(V((x, 0, -1010)), (215, 620, 5), PANEL)
            for j in range(-2, 3): p.caja(V((x, j * 124, -1007)), (217, 5, 5), OSCURO)
        p.caja(V((s * 620, 0, -1012)), (1240, 20, 20), CASCO)
        p.caja(V((0, s * 330, -40)), (90, 560, 60), OSCURO)
        for k in range(3):
            p.caja(V((s * 40, s * (270 + 140 * k), 30)), (150, 82, 74), (NARANJA, TEAL, CASCO)[k])
        p.caja(V((0, s * 616, -40)), (96, 12, 66), FRIA, luz=.9)
    p.cil(V((0, 0, -890)), 60, 330, OSCURO, 'Z', 16)
    return p.cerrar()


def carguero():
    """Carguero de contenedores de 420 m; avanza hacia +X."""
    p = Pieza('SM_E_Carguero')
    p.caja(V((0, 0, 0)), (330, 16, 16), OSCURO)
    for k in range(9):
        for s in (-1, 1):
            for z in (-1, 1):
                if p.az.random() < .9:
                    p.caja(V((-104 + 27 * k, s * 19, z * 17)), (25, 22, 24), p.az.choice([NARANJA, TEAL, CASCO, (.5, .36, .09), (.3, .07, .05), OSCURO]))
        p.caja(V((-117.5 + 27 * k, 0, 0)), (2.5, 66, 64), OSCURO)
    p.caja(V((160, 0, 4)), (70, 40, 42), CASCO); p.caja(V((198, 0, -1)), (26, 30, 26), CASCO); p.caja(V((150, 0, 32)), (32, 26, 18), OSCURO)
    p.caja(V((167.5, 0, 34)), (4, 24, 7), FRIA, luz=.8); p.caja(V((160, 0, -8)), (72, 42, 5), NARANJA)
    ventanas(p, lambda u, v: (V((130 + 60 * u, 20.6, -2 + 24 * v)), (2.4, 1, 1.8), None), 4, 14, .5)
    ventanas(p, lambda u, v: (V((130 + 60 * u, -20.6, -2 + 24 * v)), (2.4, 1, 1.8), None), 4, 14, .5)
    p.caja(V((-160, 0, 0)), (60, 58, 50), OSCURO); p.caja(V((-160, 0, 0)), (30, 74, 34), CASCO)
    for y in (-19, 19):
        for z in (-13, 13):
            p.cil(V((-198, y, z)), 12, 20, OSCURO, 'X', 16, 8.5); p.cil(V((-208.6, y, z)), 9.5, 1, FRIA, 'X', 16, luz=1)
    for q in ((0, 45, 33), (0, -45, 33), (208, 0, 0)): p.caja(V(q), (3, 3, 3), ROJA, luz=1)
    for s in (-1, 1): p.caja(V((-128, s * 74, 0)), (46, 90, 2), PANEL)
    return p.cerrar()


def baliza():
    """Baliza del carril de autos, 5 m."""
    p = Pieza('SM_E_Baliza')
    p.cil(V((0, 0, 0)), .55, 2.2, CASCO, 'Z', 10); p.cil(V((0, 0, 1.4)), .8, .5, NARANJA, 'Z', 10, .5); p.cil(V((0, 0, 1.95)), .42, .7, CALIDA, 'Z', 10, luz=1)
    p.cil(V((0, 0, -1.7)), .16, 1.6, OSCURO, 'Z', 6)
    return p.cerrar()


def esfera():
    p = Pieza('SM_E_Boveda')
    bmesh.ops.create_icosphere(p.bm, subdivisions=4, radius=1); bmesh.ops.reverse_faces(p.bm, faces=p.bm.faces)
    return p.cerrar(False)


bpy.ops.wm.read_factory_settings(use_empty=True)
todo = [roca(0), roca(1), roca(2), estacion(), carguero(), baliza(), esfera()]
for o in todo:
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=str(D / 'FBX' / (o.name + '.fbx')), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', colors_type='LINEAR', add_leaf_bones=False, bake_anim=False, axis_forward='-Z', axis_up='Y')
    print('MALLA', o.name, len(o.data.polygons), [round(x, 1) for x in o.dimensions], flush=True)
if FOTOS:
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = 12; sc.cycles.device = 'CPU'; sc.render.resolution_x, sc.render.resolution_y = 800, 520
    sc.world = bpy.data.worlds.new('w'); sc.world.color = (.004, .005, .008)
    m = bpy.data.materials.new('m'); m.use_nodes = True; nt = m.node_tree; b = nt.nodes['Principled BSDF']; a = nt.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Col'
    nt.links.new(a.outputs['Color'], b.inputs['Base Color']); nt.links.new(a.outputs['Color'], b.inputs['Emission Color']); mu = nt.nodes.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; mu.inputs[1].default_value = 5
    nt.links.new(a.outputs['Alpha'], mu.inputs[0]); nt.links.new(mu.outputs[0], b.inputs['Emission Strength'])
    l = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN')); l.data.energy = 4; l.rotation_euler = (radians(50), 0, radians(35)); sc.collection.objects.link(l)
    c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); c.data.clip_end = 1e6; sc.collection.objects.link(c); sc.camera = c
    for o in todo: o.data.materials.append(m); o.hide_render = True
    for o in todo[:6]:
        o.hide_render = False; r = max(o.dimensions); d = V((-1, -1.3, .75)).normalized()
        c.location = d * r * 1.25; c.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = str(D.parents[1] / 'Saved' / 'esp' / (o.name + '.png')); bpy.ops.render.render(write_still=True); o.hide_render = True
