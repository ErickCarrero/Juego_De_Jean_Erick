"""Taller de modelado para el restaurante y la nave de reparto (Blender 5.3).
Coordenadas de diseño: centímetros de Unreal (X al fondo, Y a la derecha, Z arriba). Aquí se invierte Y al crear,
igual que en Alisio, para que en el juego quede como está escrito."""
import bpy, bmesh, random, json, sys
from math import sin, cos, pi, tau, radians, hypot, atan2, ceil
from mathutils import Vector as V, Matrix as M, Euler
from pathlib import Path

D = Path(__file__).resolve().parent if '__file__' in globals() else Path.cwd()
# Las letras se exportan aparte para poder cambiarlas de idioma en el juego.
# None = pieza completa (fotos); 'sin' = pieza sin letras; 'ES' / 'EN' = solo las letras de ese idioma.
LETRAS = None
# EL BOCADO DUDOSO es el nombre PROVISIONAL del restaurante. Para cambiarlo: aquí, en letrero() y en totem().
ROTULOS_EN = {'PUERTO DUDOSO': 'PORT DUBIOUS', 'EL BOCADO DUDOSO': 'THE DUBIOUS BITE', 'EL BOCADO': 'THE DUBIOUS', 'DUDOSO': 'BITE', 'ABIERTO': 'OPEN', 'CERRADO': 'CLOSED', 'PARA LLEVAR': 'TAKEOUT', 'MUELLE 1': 'DOCK 1', 'PEDIDOS': 'ORDERS',
              'REPARTO ESPACIAL': 'SPACE DELIVERY', 'REPARTO': 'DELIVERY', 'A DOMICILIO': 'WE DELIVER', 'PD-01': 'PD-01'}
TEXEL = 256.0          # cm que cubre una repetición de textura
AZAR = random.Random(20261226)
COLORES = {            # solo para los renders de revisión: el color real está en los materiales de Unreal
    'Teal': (.05, .23, .24), 'Crema': (.62, .53, .36), 'Rojo': (.42, .05, .035), 'Mostaza': (.62, .32, .04), 'Gris': (.17, .19, .2),
    'Negro': (.025, .028, .032), 'Metal': (.45, .46, .46), 'Oxido': (.24, .09, .035), 'Cubierta': (.085, .09, .1), 'Diamante': (.2, .21, .22),
    'Vinilo': (.36, .03, .03), 'Madera': (.3, .15, .07), 'Goma': (.02, .02, .022), 'Cristal': (.02, .05, .06), 'Tela': (.55, .1, .06), 'TelaClara': (.7, .62, .46),
    'Pintura': (.75, .6, .3), 'PinturaBlanca': (.7, .7, .66), 'Rotulo': (1, .8, .5), 'NeonRojo': (1, .1, .06), 'NeonCian': (.08, .85, .9), 'NeonVerde': (.08, 1, .25), 'LuzCalida': (1, .55, .2), 'LuzFria': (.4, .8, 1), 'Carroceria': (.5, .5, .5),
    'Interior': (.5, .24, .08)}
LUCES = {'Rotulo': 2.2, 'NeonRojo': 9, 'NeonCian': 7, 'NeonVerde': 8, 'LuzCalida': 7, 'LuzFria': 9, 'Interior': 1.2}


def y(p):
    return V((p[0], -p[1], p[2]))


def giro(r):
    """r = (roll, pitch, yaw) de Unreal en grados."""
    return Euler((radians(r[0]), radians(r[1]), -radians(r[2])), 'XYZ').to_matrix().to_4x4()


class Pieza:
    def __init__(s, nombre):
        s.nombre, s.bm = nombre + (LETRAS if LETRAS in ('ES', 'EN') else ''), bmesh.new()
        s.uv = s.bm.loops.layers.uv.new('UVMap')
        s.mats = []
        s.pila = [M.Identity(4)]

    # --- marcos de referencia: con p.en(pos, giro): ... ---
    def en(s, pos=(0, 0, 0), rot=(0, 0, 0), esc=1.0):
        pieza = s

        class Marco:
            def __enter__(self):
                pieza.pila.append(pieza.pila[-1] @ M.Translation(y(pos)) @ giro(rot) @ M.Scale(esc, 4))

            def __exit__(self, *a):
                pieza.pila.pop()
        return Marco()

    def ranura(s, mat):
        if mat not in s.mats:
            s.mats.append(mat)
        return s.mats.index(mat)

    def sumar(s, b, mat, mat4=None, proyectar=True, liso=True, letra=False):
        """Une b (en espacio local, ya con Y invertida). La UV se proyecta por cara antes de girar la pieza."""
        uv = b.loops.layers.uv.verify()
        du, dv = AZAR.random(), AZAR.random()
        if LETRAS and letra != (LETRAS != 'sin'):
            b.free()
            return
        idx = s.ranura(mat)
        b.normal_update()
        if proyectar:
            for f in b.faces:
                n = f.normal
                ax = max(range(3), key=lambda i: abs(n[i]))
                for l in f.loops:
                    c = l.vert.co
                    a, d = ((c.y, c.z), (c.x, c.z), (c.x, c.y))[ax]
                    l[uv].uv = (a / TEXEL + du, d / TEXEL + dv)
        T = s.pila[-1] @ (mat4 or M.Identity(4))
        mapa = {}
        for v in b.verts:
            mapa[v] = s.bm.verts.new(T @ v.co)
        espejo = T.determinant() < 0
        for f in b.faces:
            ls = list(f.loops)
            if espejo:
                ls.reverse()
            try:
                g = s.bm.faces.new([mapa[l.vert] for l in ls])
            except ValueError:
                continue
            g.material_index, g.smooth = idx, liso
            for l0, l1 in zip(ls, g.loops):
                l1[s.uv].uv = l0[uv].uv
        b.free()

    # --- formas ---
    def caja(s, c, t, mat, bisel=1.5, seg=2, rot=(0, 0, 0), afina=None):
        """afina=(fx, fy): escala de la cara de arriba, para cuñas y troncos."""
        b = bmesh.new()
        bmesh.ops.create_cube(b, size=1)
        for v in b.verts:
            fx, fy = afina if (afina and v.co.z > 0) else (1, 1)
            v.co = V((v.co.x * t[0] * fx, v.co.y * t[1] * fy, v.co.z * t[2]))
        w = min(bisel, min(t) * .48)
        if w > .05:
            bmesh.ops.bevel(b, geom=b.edges[:], offset=w, segments=seg, profile=.5, affect='EDGES', clamp_overlap=True)
        s.sumar(b, mat, M.Translation(y(c)) @ giro(rot))

    def base(s, c, t, mat, **k):
        """Caja apoyada en c."""
        s.caja((c[0], c[1], c[2] + t[2] / 2), t, mat, **k)

    def torno(s, c, perfil, mat, seg=24, eje='z', rot=(0, 0, 0), arco=tau):
        """perfil = [(radio, altura)...] girado alrededor del eje."""
        b = bmesh.new()
        cerrado = arco > tau - .001
        filas = []
        n = seg if cerrado else seg + 1
        for r, h in perfil:
            filas.append([b.verts.new((max(r, .01) * cos(arco * i / seg), max(r, .01) * sin(arco * i / seg), h)) for i in range(n)])
        uv = b.loops.layers.uv.verify()
        du, dv = AZAR.random(), AZAR.random()
        largo = [0]
        for (r0, h0), (r1, h1) in zip(perfil, perfil[1:]):
            largo.append(largo[-1] + hypot(r1 - r0, h1 - h0))
        rm = max(r for r, _ in perfil)
        for j in range(len(perfil) - 1):
            for i in range(seg):
                k = (i + 1) % n
                f = b.faces.new((filas[j][i], filas[j][k], filas[j + 1][k], filas[j + 1][i]))
                for l, (a, q) in zip(f.loops, ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))):
                    l[uv].uv = (a / seg * arco * rm / TEXEL + du, largo[q] / TEXEL + dv)
        for fila, arriba in ((filas[0], False), (filas[-1], True)):
            if cerrado and hypot(*fila[0].co.xy) > .05:
                f = b.faces.new(fila if arriba else fila[::-1])
                for l in f.loops:
                    l[uv].uv = (l.vert.co.x / TEXEL + du, l.vert.co.y / TEXEL + dv)
        G = {'z': M.Identity(4), 'x': M.Rotation(pi / 2, 4, 'Y'), 'y': M.Rotation(pi / 2, 4, 'X')}[eje]
        s.sumar(b, mat, M.Translation(y(c)) @ giro(rot) @ G, proyectar=False)

    def cil(s, c, r, h, mat, eje='z', bisel=1.2, seg=24, r2=None, rot=(0, 0, 0)):
        r2 = r if r2 is None else r2
        w = min(bisel, h * .45, r * .6, max(r2, .1) * .6)
        q = w * .3
        s.torno(c, [(r - w, -h / 2), (r - q, -h / 2 + q), (r, -h / 2 + w), (r2, h / 2 - w), (r2 - q, h / 2 - q), (r2 - w, h / 2)], mat, seg, eje, rot)

    def aro(s, c, R, r, mat, eje='z', seg=36, lados=10, rot=(0, 0, 0)):
        s.torno(c, [(R + r * cos(tau * i / lados), r * sin(tau * i / lados)) for i in range(lados + 1)], mat, seg, eje, rot)

    def tubo(s, pts, r, mat, lados=10, codo=0, tapas=True):
        """Tubería por una serie de puntos; codo = radio de curva en las esquinas."""
        P = [V(p) for p in pts]
        if codo and len(P) > 2:
            Q = [P[0]]
            for a, b_, c in zip(P, P[1:], P[2:]):
                d = min(codo, (a - b_).length * .49, (c - b_).length * .49)
                p0, p1 = b_ + (a - b_).normalized() * d, b_ + (c - b_).normalized() * d
                for k in range(6):
                    t = k / 5
                    Q.append(p0 * (1 - t) ** 2 + b_ * 2 * t * (1 - t) + p1 * t * t)
            P = Q + [P[-1]]
        s.barrer(P, [(r * cos(tau * i / lados), r * sin(tau * i / lados)) for i in range(lados)], mat, tapas=tapas)

    def cable(s, a, b, caida, r, mat, n=14, lados=6):
        a, b = V(a), V(b)
        s.tubo([a.lerp(b, i / n) - V((0, 0, caida * 4 * (i / n) * (1 - i / n))) for i in range(n + 1)], r, mat, lados)

    def barrer(s, camino, perfil, mat, cerrado=False, tapas=True, abierto=False, arriba=(0, 0, 1)):
        """Arrastra un perfil (lado, alto) por un camino con esquinas a inglete. lado + = derecha del avance (visto en Unreal)."""
        P = [y(p) for p in camino]
        n, m = len(P), len(perfil)
        b = bmesh.new()
        uv = b.loops.layers.uv.verify()
        du, dv = AZAR.random(), AZAR.random()
        filas, largo = [], [0]
        up0 = y(arriba)
        prev = None
        for i, p in enumerate(P):
            d0 = (p - P[i - 1]).normalized() if (i or cerrado) else None
            d1 = (P[(i + 1) % n] - p).normalized() if (i < n - 1 or cerrado) else None
            d0, d1 = d0 or d1, d1 or d0
            t = (d0 + d1).normalized() if (d0 + d1).length > 1e-4 else d1
            up = up0 if abs(t.dot(up0)) < .97 else (prev or V((1, 0, 0)))
            lado = t.cross(up).normalized()
            alto = lado.cross(t).normalized()
            prev = alto
            est = 1 / max(.3, d1.dot(t))
            filas.append([b.verts.new(p + lado * (a * est) + alto * h) for a, h in perfil])
            if i:
                largo.append(largo[-1] + (p - P[i - 1]).length)
        if cerrado:
            largo.append(largo[-1] + (P[0] - P[-1]).length)
        acum = [0]
        for i in range(m):
            q0, q1 = perfil[i], perfil[(i + 1) % m]
            acum.append(acum[-1] + hypot(q1[0] - q0[0], q1[1] - q0[1]))
        for i in range(n if cerrado else n - 1):
            for j in range(m - 1 if abierto else m):
                k, q = (i + 1) % n, (j + 1) % m
                f = b.faces.new((filas[i][j], filas[k][j], filas[k][q], filas[i][q]))
                for l, (u, v) in zip(f.loops, ((largo[i], acum[j]), (largo[i + 1], acum[j]), (largo[i + 1], acum[j + 1]), (largo[i], acum[j + 1]))):
                    l[uv].uv = (u / TEXEL + du, v / TEXEL + dv)
        if tapas and not cerrado and not abierto:
            for fila in (filas[0][::-1], filas[-1]):
                f = b.faces.new(fila)
                for l, (a, h) in zip(f.loops, perfil):
                    l[uv].uv = (a / TEXEL + du, h / TEXEL + dv)
        if not abierto:
            bmesh.ops.recalc_face_normals(b, faces=b.faces[:])
        s.sumar(b, mat, proyectar=False)

    def losa(s, contorno, z0, z1, mat, bisel=0, tapa=True):
        """Polígono (x, y) extruido entre dos alturas."""
        b = bmesh.new()
        c = [b.verts.new((p[0], -p[1], z0)) for p in contorno]
        f = b.faces.new(c)
        ex = bmesh.ops.extrude_face_region(b, geom=[f])
        for v in ex['geom']:
            if isinstance(v, bmesh.types.BMVert):
                v.co.z = z1
        bmesh.ops.recalc_face_normals(b, faces=b.faces[:])
        if bisel:
            bmesh.ops.bevel(b, geom=[e for e in b.edges if e.calc_face_angle(0) > .3], offset=bisel, segments=2, profile=.5, affect='EDGES')
        s.sumar(b, mat)

    def piel(s, filas, mat, cerrado=True, tapas=True, doble=False):
        """Superficie entre secciones: filas de puntos (x, y, z) con la misma cantidad."""
        b = bmesh.new()
        F = [[b.verts.new(y(p)) for p in fila] for fila in filas]
        m = len(F[0])
        for i in range(len(F) - 1):
            for j in range(m if cerrado else m - 1):
                k = (j + 1) % m
                try:
                    b.faces.new((F[i][j], F[i + 1][j], F[i + 1][k], F[i][k]))
                except ValueError:
                    pass
        if tapas and cerrado:
            b.faces.new(F[0]); b.faces.new(F[-1][::-1])
        bmesh.ops.remove_doubles(b, verts=b.verts[:], dist=.02)
        bmesh.ops.recalc_face_normals(b, faces=b.faces[:])
        s.sumar(b, mat)

    def chapa(s, c, ancho, alto, mat, rot=(0, 0, 0), onda=16, hondo=3.2):
        """Chapa acanalada vertical que mira hacia -X, centrada en c."""
        n = max(2, round(ancho / onda))
        pts = []
        for i in range(n):
            a = -ancho / 2 + ancho * i / n
            w = ancho / n
            pts += [(a, 0), (a + w * .34, 0), (a + w * .5, hondo), (a + w * .84, hondo)]
        pts.append((ancho / 2, 0))
        b = bmesh.new()
        uv = b.loops.layers.uv.verify()
        du, dv = AZAR.random(), AZAR.random()
        filas = [[b.verts.new((-h, -a, z)) for a, h in pts] for z in (-alto / 2, 0, alto / 2)]
        for j in range(2):
            for i in range(len(pts) - 1):
                f = b.faces.new((filas[j][i], filas[j + 1][i], filas[j + 1][i + 1], filas[j][i + 1]))
                for l in f.loops:
                    l[uv].uv = (l.vert.co.y / TEXEL + du, l.vert.co.z / TEXEL + dv)
        if sum(f.normal.x for f in b.faces if f.normal.length) == 0:
            b.normal_update()
        if sum(f.normal.x for f in b.faces) > 0:
            bmesh.ops.reverse_faces(b, faces=b.faces[:])
        s.sumar(b, mat, M.Translation(y(c)) @ giro(rot), proyectar=False, liso=False)

    def texto(s, t, c, alto, mat, grosor=4, rot=(0, 0, 0), fuente=None, bisel=.6, separa=1.0):
        """Letras que miran hacia -X (rot yaw para girarlas)."""
        if LETRAS == 'EN':
            t = ROTULOS_EN[t]
        cu = bpy.data.curves.new('t', 'FONT')
        cu.body, cu.size, cu.extrude, cu.bevel_depth = t, alto, grosor / 2, bisel
        cu.align_x, cu.align_y, cu.space_character, cu.resolution_u = 'CENTER', 'CENTER', separa, 4
        if fuente:
            cu.font = bpy.data.fonts.load(fuente, check_existing=True)
        o = bpy.data.objects.new('t', cu)
        bpy.context.scene.collection.objects.link(o)
        me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        b = bmesh.new(); b.from_mesh(me)
        bmesh.ops.remove_doubles(b, verts=b.verts[:], dist=.01)
        bpy.data.objects.remove(o); bpy.data.curves.remove(cu)
        # El texto nace en XY mirando a +Z: se levanta para mirar a -X con la lectura de izquierda a derecha.
        G = M(((0, 0, -1, 0), (-1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
        s.sumar(b, mat, M.Translation(y(c)) @ giro(rot) @ G, liso=False, letra=True)

    def tornillos(s, a, b, n, r=2.2, mat='Metal', hacia=(-1, 0, 0), alto=1.4):
        a, b, h = V(a), V(b), V(hacia).normalized()
        q = V((0, 0, 1)).rotation_difference(y(h)).to_matrix().to_4x4()
        for i in range(n):
            p = a.lerp(b, i / max(1, n - 1))
            c = bmesh.new()
            filas = [[c.verts.new((ra * cos(tau * k / 8), ra * sin(tau * k / 8), z)) for k in range(8)] for ra, z in ((r, 0), (r * .85, alto * .7), (r * .4, alto))]
            for f0, f1 in zip(filas, filas[1:]):
                for k in range(8):
                    c.faces.new((f0[k], f0[(k + 1) % 8], f1[(k + 1) % 8], f1[k]))
            c.faces.new(filas[-1])
            s.sumar(c, mat, M.Translation(y(p)) @ q)

    def rejilla(s, c, ancho, alto, mat='Negro', marco='Metal', n=6, rot=(0, 0, 0)):
        """Rejilla de ventilación que mira hacia -X."""
        with s.en(c, rot):
            s.caja((2, 0, 0), (4, ancho, alto), 'Negro', bisel=.5, seg=1)
            for S in (-1, 1):
                s.caja((-1, S * (ancho / 2), 0), (8, 6, alto + 6), marco, bisel=1)
                s.caja((-1, 0, S * (alto / 2)), (8, ancho, 6), marco, bisel=1)
            for i in range(n):
                s.caja((-1, 0, -alto / 2 + alto * (i + .5) / n), (7, ancho - 6, alto / n * .3), mat if mat != 'Negro' else marco, bisel=.5, seg=1, rot=(0, 35, 0))

    # --- salida ---
    def cerrar(s, ao=True, angulo=38, distancia=170):
        me = bpy.data.meshes.new(s.nombre)
        s.bm.normal_update()
        s.bm.to_mesh(me); s.bm.free()
        for m in s.mats:
            me.materials.append(material(m))
        me.set_sharp_from_angle(angle=radians(angulo))
        o = bpy.data.objects.new(s.nombre, me)
        bpy.context.scene.collection.objects.link(o)
        bpy.context.view_layer.objects.active = o
        for q in bpy.context.scene.objects:
            q.select_set(q == o)
        w = o.modifiers.new('Normales', 'WEIGHTED_NORMAL'); w.keep_sharp = True; w.weight = 60
        bpy.ops.object.modifier_apply(modifier=w.name)
        me = o.data
        ca = me.color_attributes.new('Sombra', 'BYTE_COLOR', 'CORNER')
        for d in ca.data:
            d.color = (1, 1, 1, 1)
        me.color_attributes.active_color_index = 0
        me.color_attributes.render_color_index = 0
        if ao:
            hornear(o, distancia)
        return o


def material(n):
    m = bpy.data.materials.get(n)
    if m:
        return m
    m = bpy.data.materials.new(n); m.use_nodes = True
    sh = m.node_tree.nodes['Principled BSDF']
    c = COLORES.get(n, (.5, .5, .5))
    sh.inputs['Base Color'].default_value = (*c, 1)
    sh.inputs['Roughness'].default_value = {'Cristal': .08, 'Metal': .38, 'Vinilo': .35}.get(n, .6)
    sh.inputs['Metallic'].default_value = {'Metal': .9, 'Diamante': .7}.get(n, .1)
    if n in LUCES:
        sh.inputs['Emission Color'].default_value = (*c, 1); sh.inputs['Emission Strength'].default_value = LUCES[n]
    return m


def hornear(o, distancia):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 24
    sc.world = sc.world or bpy.data.worlds.new('W')
    sc.world.light_settings.distance = distancia
    otros = [q for q in sc.objects if q != o and not q.hide_render]
    for q in otros:
        q.hide_render = True
    bpy.ops.object.bake(type='AO', target='VERTEX_COLORS')
    for q in otros:
        q.hide_render = False


def gpu():
    try:
        pr = bpy.context.preferences.addons['cycles'].preferences
        pr.compute_device_type = 'OPTIX'; pr.get_devices()
        for d in pr.devices:
            d.use = d.type == 'OPTIX'
        bpy.context.scene.cycles.device = 'GPU'
    except Exception as e:
        print('GPU no disponible', e)


def iniciar():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system, sc.unit_settings.scale_length = 'METRIC', .01
    sc.render.engine = 'CYCLES'
    gpu()


REGISTRO = {}


def exportar(o, carpeta=None):
    carpeta = Path(carpeta or D / 'FBX'); carpeta.mkdir(exist_ok=True)
    for q in bpy.context.scene.objects:
        q.select_set(q == o)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=str(carpeta / (o.name + '.fbx')), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z',
                             apply_unit_scale=True, mesh_smooth_type='FACE', path_mode='STRIP', bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
    o.data.calc_loop_triangles()
    REGISTRO[o.name] = dict(tris=len(o.data.loop_triangles), ranuras=[m.name for m in o.data.materials])
    print('PIEZA', o.name, REGISTRO[o.name]['tris'], flush=True)


def registrar():
    f = D / 'Mallas.json'
    d = json.loads(f.read_text()) if f.exists() else {}
    d.update(REGISTRO)
    f.write_text(json.dumps(d, indent=1, sort_keys=True))


def estudio(salida, ojo, mira, lente=35, res=(1280, 720), muestras=48, sol=2.5, fondo=(.02, .03, .05), fuerza=1.0):
    """Render de revisión (coordenadas de Unreal)."""
    sc = bpy.context.scene
    for n in ('CamRev', 'SolRev', 'RelRev'):
        if n in bpy.data.objects:
            bpy.data.objects.remove(bpy.data.objects[n])
    c = bpy.data.objects.new('CamRev', bpy.data.cameras.new('CamRev'))
    c.data.lens, c.data.clip_end, c.data.clip_start = lente, 100000, 5
    c.location = y(ojo); c.rotation_euler = (y(mira) - y(ojo)).to_track_quat('-Z', 'Y').to_euler()
    sc.collection.objects.link(c); sc.camera = c
    for n, e, r, col in (('SolRev', sol, (.9, .15, 2.3), (1, .86, .7)), ('RelRev', sol * .35, (1.0, 0, -.9), (.5, .7, 1))):
        l = bpy.data.objects.new(n, bpy.data.lights.new(n, 'SUN')); l.data.energy, l.data.color, l.data.angle = e, col, .1
        l.rotation_euler = r; sc.collection.objects.link(l)
    sc.world = sc.world or bpy.data.worlds.new('W')
    sc.world.use_nodes = True
    bg = sc.world.node_tree.nodes.get('Background') or sc.world.node_tree.nodes.new('ShaderNodeBackground')
    sal = sc.world.node_tree.nodes.get('World Output') or sc.world.node_tree.nodes.new('ShaderNodeOutputWorld')
    sc.world.node_tree.links.new(bg.outputs[0], sal.inputs[0])
    bg.inputs[0].default_value = (*[f * 4 for f in fondo], 1); bg.inputs[1].default_value = fuerza
    sc.cycles.samples, sc.cycles.use_denoising = muestras, True
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = 'AgX'
    sc.render.filepath = str(salida)
    bpy.ops.render.render(write_still=True)


def redondo(pts, r, n=5, cerrado=False):
    """Redondea las esquinas de un camino en planta."""
    P = [V(p) for p in pts]
    out = []
    for i, p in enumerate(P):
        if not cerrado and i in (0, len(P) - 1):
            out.append(p); continue
        a, c = P[i - 1], P[(i + 1) % len(P)]
        ri = r[i] if isinstance(r, (list, tuple)) else r
        d = min(ri, (a - p).length * .49, (c - p).length * .49)
        if d < 1:
            out.append(p); continue
        p0, p1 = p + (a - p).normalized() * d, p + (c - p).normalized() * d
        for k in range(n + 1):
            t = k / n
            out.append(p0 * (1 - t) ** 2 + p * 2 * t * (1 - t) + p1 * t * t)
    return [tuple(q) for q in out]
