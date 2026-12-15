# Filo (Ronin de humo) - modelo 3D procedural para Blender 4.x
# blender -b -P filo.py -- <carpeta_salida> [muestras]
import bpy, bmesh, math, sys, os
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = argv[0] if argv else os.path.dirname(__file__)
SAMPLES = int(argv[1]) if len(argv) > 1 else 128
VIEWS = argv[2].split(",") if len(argv) > 2 and argv[2] else []

bpy.ops.wm.read_factory_settings(use_empty=True)
scn = bpy.context.scene
ROOT = bpy.data.objects.new("Filo", None)
scn.collection.objects.link(ROOT)

# ---------------------------------------------------------------- materiales
def nodes_mat(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    return m, nt, nt.nodes, nt.links, nt.nodes["Principled BSDF"]

def noise(nodes, scale, detail=6.0):
    n = nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = scale
    n.inputs["Detail"].default_value = detail
    return n

def mat_metal(name, base, edge, rough=0.38, wear=0.6, laca=False):
    m, nt, N, L, p = nodes_mat(name)
    p.inputs["Metallic"].default_value = 1.0
    geo = N.new("ShaderNodeNewGeometry")
    ramp = N.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.53
    ramp.color_ramp.elements[1].position = 0.62
    L.new(geo.outputs["Pointiness"], ramp.inputs["Fac"])
    nz = noise(N, 60.0)
    mul = N.new("ShaderNodeMath"); mul.operation = "MULTIPLY"
    L.new(ramp.outputs["Color"], mul.inputs[0]); L.new(nz.outputs["Fac"], mul.inputs[1])
    mul2 = N.new("ShaderNodeMath"); mul2.operation = "MULTIPLY"; mul2.inputs[1].default_value = wear * 2
    L.new(mul.outputs[0], mul2.inputs[0])
    mix = N.new("ShaderNodeMix"); mix.data_type = "RGBA"
    mix.inputs[6].default_value = (*base, 1); mix.inputs[7].default_value = (*edge, 1)
    L.new(mul2.outputs[0], mix.inputs[0])
    L.new(mix.outputs[2], p.inputs["Base Color"])
    if laca:
        # placa lacada: no es metal, solo el borde gastado deja ver el metal
        cl = N.new("ShaderNodeClamp"); L.new(mul2.outputs[0], cl.inputs["Value"])
        L.new(cl.outputs[0], p.inputs["Metallic"])
    # rugosidad variable (manchas y rayones suaves)
    nr = noise(N, 14.0)
    mr = N.new("ShaderNodeMapRange")
    mr.inputs["To Min"].default_value = rough - 0.12; mr.inputs["To Max"].default_value = rough + 0.14
    L.new(nr.outputs["Fac"], mr.inputs["Value"]); L.new(mr.outputs["Result"], p.inputs["Roughness"])
    nb = noise(N, 180.0, 2.0)
    bump = N.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.06
    L.new(nb.outputs["Fac"], bump.inputs["Height"]); L.new(bump.outputs["Normal"], p.inputs["Normal"])
    return m

def mat_tela(name, base, rough=0.85, escala=900.0, sheen=0.08):
    m, nt, N, L, p = nodes_mat(name)
    p.inputs["Base Color"].default_value = (*base, 1)
    p.inputs["Roughness"].default_value = rough
    try:
        p.inputs["Sheen Weight"].default_value = sheen
    except KeyError:
        pass
    wv = N.new("ShaderNodeTexWave"); wv.inputs["Scale"].default_value = escala
    wv.wave_type = "BANDS"; wv.inputs["Distortion"].default_value = 2.0
    wv2 = N.new("ShaderNodeTexWave"); wv2.inputs["Scale"].default_value = escala
    wv2.bands_direction = "Y"; wv2.inputs["Distortion"].default_value = 2.0
    add = N.new("ShaderNodeMath"); add.operation = "ADD"
    L.new(wv.outputs["Fac"], add.inputs[0]); L.new(wv2.outputs["Fac"], add.inputs[1])
    nz = noise(N, 8.0)
    add2 = N.new("ShaderNodeMath"); add2.operation = "MULTIPLY_ADD"
    add2.inputs[1].default_value = 0.2
    L.new(add.outputs[0], add2.inputs[0]); L.new(nz.outputs["Fac"], add2.inputs[2])
    bump = N.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.18
    L.new(add2.outputs[0], bump.inputs["Height"]); L.new(bump.outputs["Normal"], p.inputs["Normal"])
    # variacion de color suave
    mix = N.new("ShaderNodeMix"); mix.data_type = "RGBA"
    mix.inputs[6].default_value = (*base, 1)
    mix.inputs[7].default_value = (base[0] * 0.65, base[1] * 0.65, base[2] * 0.65, 1)
    nz2 = noise(N, 3.0)
    L.new(nz2.outputs["Fac"], mix.inputs[0]); L.new(mix.outputs[2], p.inputs["Base Color"])
    return m

def mat_cuero(name, base, rough=0.55):
    m, nt, N, L, p = nodes_mat(name)
    vor = N.new("ShaderNodeTexVoronoi"); vor.inputs["Scale"].default_value = 260.0
    bump = N.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.12
    L.new(vor.outputs["Distance"], bump.inputs["Height"]); L.new(bump.outputs["Normal"], p.inputs["Normal"])
    geo = N.new("ShaderNodeNewGeometry")
    ramp = N.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.56; ramp.color_ramp.elements[1].position = 0.66
    L.new(geo.outputs["Pointiness"], ramp.inputs["Fac"])
    mix = N.new("ShaderNodeMix"); mix.data_type = "RGBA"
    mix.inputs[6].default_value = (*base, 1)
    mix.inputs[7].default_value = (min(base[0] * 1.9, 1), min(base[1] * 1.8, 1), min(base[2] * 1.6, 1), 1)
    L.new(ramp.outputs["Color"], mix.inputs[0]); L.new(mix.outputs[2], p.inputs["Base Color"])
    nr = noise(N, 20.0)
    mr = N.new("ShaderNodeMapRange")
    mr.inputs["To Min"].default_value = rough - 0.15; mr.inputs["To Max"].default_value = rough + 0.15
    L.new(nr.outputs["Fac"], mr.inputs["Value"]); L.new(mr.outputs["Result"], p.inputs["Roughness"])
    return m

def mat_simple(name, base, metal=0.0, rough=0.5, emis=None, fuerza=0.0, coat=0.0):
    m, nt, N, L, p = nodes_mat(name)
    p.inputs["Base Color"].default_value = (*base, 1)
    p.inputs["Metallic"].default_value = metal
    p.inputs["Roughness"].default_value = rough
    if coat:
        p.inputs["Coat Weight"].default_value = coat
    if emis:
        p.inputs["Emission Color"].default_value = (*emis, 1)
        p.inputs["Emission Strength"].default_value = fuerza
    return m

def mat_mascara():
    m, nt, N, L, p = nodes_mat("Mascara")
    p.inputs["Roughness"].default_value = 0.42
    try:
        p.inputs["Subsurface Weight"].default_value = 0.05
    except KeyError:
        pass
    nz = noise(N, 25.0)
    mix = N.new("ShaderNodeMix"); mix.data_type = "RGBA"
    mix.inputs[6].default_value = (0.86, 0.83, 0.77, 1); mix.inputs[7].default_value = (0.70, 0.66, 0.60, 1)
    mr = N.new("ShaderNodeMapRange"); mr.inputs["From Min"].default_value = 0.45; mr.inputs["From Max"].default_value = 0.75
    L.new(nz.outputs["Fac"], mr.inputs["Value"]); L.new(mr.outputs["Result"], mix.inputs[0])
    L.new(mix.outputs[2], p.inputs["Base Color"])
    nb = noise(N, 120.0, 3.0)
    bump = N.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.04
    L.new(nb.outputs["Fac"], bump.inputs["Height"]); L.new(bump.outputs["Normal"], p.inputs["Normal"])
    return m

M_ARM = mat_metal("MetalOscuro", (0.10, 0.105, 0.125), (0.55, 0.53, 0.50), 0.42, 0.55, laca=True)
M_ORO = mat_metal("Ornamento", (0.42, 0.26, 0.10), (0.85, 0.66, 0.38), 0.3, 0.4)
M_ACERO = mat_metal("Acero", (0.62, 0.64, 0.67), (0.9, 0.9, 0.92), 0.16, 0.3)
M_TELA = mat_tela("TelaNegra", (0.07, 0.066, 0.078))
M_TELA2 = mat_tela("TelaGris", (0.14, 0.13, 0.145))
M_ROJO = mat_tela("TelaRoja", (0.52, 0.03, 0.025), 0.75, 700.0, 0.15)
M_CUERO = mat_cuero("Cuero", (0.24, 0.12, 0.05))
M_CUERO2 = mat_cuero("CueroOscuro", (0.10, 0.065, 0.045))
M_MASC = mat_mascara()
M_PELO = mat_simple("Pelo", (0.03, 0.028, 0.035), 0.0, 0.45, coat=0.3)
M_OJO = mat_simple("OjoRojo", (1, 0.05, 0.02), 0, 0.3, (1, 0.06, 0.02), 60.0)
M_FILO = mat_simple("FiloRojo", (1, 0.1, 0.05), 0, 0.3, (1, 0.08, 0.03), 12.0)
M_NEGRO = mat_simple("Negro", (0.008, 0.007, 0.009), 0, 0.6)
M_DIENTE = mat_simple("Diente", (0.85, 0.8, 0.7), 0, 0.35)
M_PINTURA = mat_simple("PinturaRoja", (0.45, 0.02, 0.02), 0, 0.45)
M_LACA = mat_simple("Laca", (0.06, 0.055, 0.065), 0, 0.25, coat=1.0)
M_PISO = mat_simple("Piso", (0.012, 0.012, 0.014), 0, 0.45)

# ---------------------------------------------------------------- utilidades
def link(o, mat=None, smooth=True):
    if o.name not in scn.collection.objects and not o.users_collection:
        scn.collection.objects.link(o)
    o.parent = ROOT
    if mat:
        o.data.materials.clear()
        o.data.materials.append(mat)
    if smooth and o.type == "MESH":
        for pl in o.data.polygons:
            pl.use_smooth = True
    return o

def act(o):
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = o
    o.select_set(True)

def subsurf(o, lv=2):
    md = o.modifiers.new("Sub", "SUBSURF"); md.levels = lv; md.render_levels = lv
    return o

def bevel(o, w=0.004, seg=3):
    md = o.modifiers.new("Bev", "BEVEL"); md.width = w; md.segments = seg
    md.limit_method = "ANGLE"
    return o

def solid(o, t=0.008):
    md = o.modifiers.new("Sol", "SOLIDIFY"); md.thickness = t; md.offset = 0
    return o

def esfera(nombre, c, r, esc=(1, 1, 1), mat=None, seg=32, ring=16):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=ring, radius=r, location=c)
    o = bpy.context.object; o.name = nombre; o.scale = esc
    return link(o, mat)

def cubo(nombre, c, esc, mat=None, rot=(0, 0, 0), bev=0.006):
    bpy.ops.mesh.primitive_cube_add(size=1, location=c, rotation=rot)
    o = bpy.context.object; o.name = nombre; o.scale = esc
    link(o, mat, smooth=False)
    if bev:
        md = o.modifiers.new("Bev", "BEVEL"); md.width = bev; md.segments = 3
        o.modifiers.new("WN", "WEIGHTED_NORMAL")
    return o

def toro(nombre, c, R, r, esc=(1, 1, 1), mat=None, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=r, location=c, rotation=rot,
                                     major_segments=64, minor_segments=16)
    o = bpy.context.object; o.name = nombre; o.scale = esc
    return link(o, mat)

def tubo(nombre, p1, p2, r1, r2, mat=None, verts=32, tapas=True):
    """cono/cilindro entre dos puntos"""
    p1, p2 = Vector(p1), Vector(p2)
    d = p2 - p1
    bpy.ops.mesh.primitive_cone_add(vertices=verts, radius1=r1, radius2=r2, depth=d.length,
                                    end_fill_type="NGON" if tapas else "NOTHING")
    o = bpy.context.object; o.name = nombre
    o.location = (p1 + p2) / 2
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(d.normalized())
    return link(o, mat)

def curva(nombre, puntos, ancho, grosor, mat, radios=None, extrude=True):
    cu = bpy.data.curves.new(nombre, "CURVE"); cu.dimensions = "3D"
    sp = cu.splines.new("BEZIER"); sp.bezier_points.add(len(puntos) - 1)
    for i, p in enumerate(puntos):
        bp = sp.bezier_points[i]; bp.co = p
        bp.handle_left_type = bp.handle_right_type = "AUTO"
        bp.radius = radios[i] if radios else 1.0
    if extrude:
        cu.extrude = ancho; cu.bevel_depth = grosor
    else:
        cu.bevel_depth = ancho
    cu.bevel_resolution = 4; cu.resolution_u = 24
    cu.use_fill_caps = True
    o = bpy.data.objects.new(nombre, cu)
    scn.collection.objects.link(o)
    o.parent = ROOT
    o.data.materials.append(mat)
    return o

def borrar_verts(o, cond):
    bm = bmesh.new(); bm.from_mesh(o.data)
    mw = o.matrix_world.copy()
    vs = [v for v in bm.verts if cond(mw @ v.co)]
    bmesh.ops.delete(bm, geom=vs, context="VERTS")
    bm.to_mesh(o.data); bm.free()

def aplicar_escala(o):
    act(o); bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)

def espejo(o):
    md = o.modifiers.new("Esp", "MIRROR"); md.use_axis = (True, False, False)
    md.mirror_object = None
    return o

# ---------------------------------------------------------------- cuerpo base continuo (skin) con manos de dedos
EJE = Vector((0.03, -0.38, -1.0)).normalized()          # eje del mango de la katana
G_R = Vector((-0.335, -0.04, 0.84))                     # centro del agarre (mano derecha)

def cuerpo():
    V, R, E, NM = [], [], [], {}
    def nv(n, co, r):
        NM[n] = len(V); V.append(Vector(co)); R.append(r)
    def ed(a, b):
        E.append((NM[a], NM[b]))
    nv("pelvis", (0, 0, 0.98), 0.14); nv("cintura", (0, 0, 1.10), 0.12)
    nv("pecho", (0, 0, 1.30), 0.15); nv("cuello", (0, 0, 1.50), 0.055)
    ed("pelvis", "cintura"); ed("cintura", "pecho"); ed("pecho", "cuello")
    manos = {}
    for s, L in ((1, "L"), (-1, "R")):
        P_ = lambda x, y, z: (x * s, y, z)
        nv("clav" + L, P_(0.10, 0, 1.43), 0.065)
        nv("hombro" + L, P_(0.20, 0, 1.42), 0.062)
        nv("deltoide" + L, P_(0.232, 0.0, 1.36), 0.064)
        nv("biceps" + L, P_(0.252, 0.008, 1.26), 0.055)
        nv("codo" + L, P_(0.27, 0.016, 1.15), 0.045)
        if L == "R":
            b = Vector((-1, 0, 0)); b = (b - EJE * b.dot(EJE)).normalized()
            c = EJE.cross(b).normalized()
            W = G_R + b * 0.03 - EJE * 0.045
        else:
            W = Vector((0.33, -0.02, 0.90))
        codo = V[NM["codo" + L]]
        nv("antebrazo" + L, codo + (W - codo) * 0.35 + Vector((0.006 * s, -0.004, 0)), 0.05)
        nv("muneca" + L, W, 0.031)
        for a_, b_ in (("pecho", "clav"), ("clav", "hombro"), ("hombro", "deltoide"), ("deltoide", "biceps"),
                       ("biceps", "codo"), ("codo", "antebrazo"), ("antebrazo", "muneca")):
            ed(a_ if a_ == "pecho" else a_ + L, b_ + L)
        # ---- mano
        dedos = []
        if L == "R":   # puño cerrado alrededor del mango
            a = EJE
            nv("palmaA" + L, G_R + b * 0.03 - a * 0.012 - c * 0.008, 0.021)
            nv("palmaB" + L, G_R + b * 0.03 + a * 0.03 - c * 0.008, 0.019)
            for i, lg in enumerate((1.0, 1.06, 1.0, 0.85)):
                ci = G_R + a * (-0.022 + i * 0.019)
                rr = 0.027
                pts = [ci + (b * math.cos(math.radians(f)) + c * math.sin(math.radians(f))) * rr
                       for f in (10, 85, 150, 205 * lg)]
                dedos.append(("palmaA" if i < 2 else "palmaB", pts, (0.0105, 0.0095, 0.0085, 0.0072)))
            pul = [G_R + b * 0.02 - c * 0.024 - a * 0.03,
                   G_R + (b * math.cos(math.radians(-70)) + c * math.sin(math.radians(-70))) * 0.03 - a * 0.034,
                   G_R + (b * math.cos(math.radians(-130)) + c * math.sin(math.radians(-130))) * 0.028 - a * 0.026,
                   G_R + (b * math.cos(math.radians(-175)) + c * math.sin(math.radians(-175))) * 0.026 - a * 0.014]
            dedos.append(("palmaA", pul, (0.013, 0.011, 0.0095, 0.008)))
        else:          # mano relajada, dedos un poco doblados
            a = Vector((0, 0, -1)); b = Vector((1, 0, 0)); c = Vector((0, -1, 0))
            nv("palmaA" + L, W + a * 0.045 + c * 0.012, 0.02)
            nv("palmaB" + L, W + a * 0.045 - c * 0.012, 0.019)
            for i, lg in enumerate((1.0, 1.08, 1.0, 0.82)):
                k = W + a * 0.085 + c * (0.024 - i * 0.016) + b * 0.002
                j1 = k + (a * 0.03 - b * 0.008) * lg
                j2 = j1 + (a * 0.023 - b * 0.013) * lg
                tp = j2 + (a * 0.017 - b * 0.014) * lg
                dedos.append(("palmaA" if i < 2 else "palmaB", [k, j1, j2, tp], (0.0105, 0.0095, 0.0085, 0.0072)))
            t0 = W + a * 0.03 + c * 0.026 - b * 0.008
            t1 = t0 + a * 0.026 + c * 0.012 - b * 0.012
            t2 = t1 + a * 0.02 + c * 0.004 - b * 0.012
            dedos.append(("palmaA", [t0, t1, t2], (0.013, 0.0105, 0.0085)))
        ed("muneca" + L, "palmaA" + L); ed("muneca" + L, "palmaB" + L)
        for j, (pal, pts, rs) in enumerate(dedos):
            prev = pal + L
            for k, (p, r) in enumerate(zip(pts, rs)):
                n = f"dedo{L}{j}_{k}"; nv(n, p, r); ed(prev, n); prev = n
        manos[L] = (W, (W - V[NM["antebrazo" + L]]).normalized(), b, c, a)
        # ---- pierna
        nv("cadera" + L, P_(0.10, 0.0, 0.93), 0.095)
        nv("muslo" + L, P_(0.114, -0.006, 0.73), 0.09)
        nv("rodilla" + L, P_(0.12, -0.01, 0.52), 0.062)
        nv("pantorrilla" + L, P_(0.126, 0.01, 0.37), 0.066)
        nv("tobillo" + L, P_(0.13, 0.0, 0.12), 0.045)
        nv("talon" + L, P_(0.13, 0.03, 0.045), 0.042)
        nv("empeine" + L, P_(0.133, -0.07, 0.05), 0.044)
        nv("dedosPie" + L, P_(0.135, -0.15, 0.036), 0.034)
        ed("pelvis", "cadera" + L)
        for a_, b_ in (("cadera", "muslo"), ("muslo", "rodilla"), ("rodilla", "pantorrilla"),
                       ("pantorrilla", "tobillo"), ("tobillo", "talon"), ("tobillo", "empeine"), ("empeine", "dedosPie")):
            ed(a_ + L, b_ + L)
    me = bpy.data.meshes.new("Cuerpo")
    me.from_pydata([tuple(v) for v in V], E, [])
    o = bpy.data.objects.new("Cuerpo", me)
    scn.collection.objects.link(o)
    o.modifiers.new("Skin", "SKIN")
    for i, r in enumerate(R):
        me.skin_vertices[0].data[i].radius = (r, r)
    me.skin_vertices[0].data[NM["pelvis"]].use_root = True
    subsurf(o, 2)
    act(o)
    bpy.ops.object.modifier_apply(modifier="Skin")
    bpy.ops.object.modifier_apply(modifier="Sub")
    o.parent = ROOT
    for m in (M_TELA, M_TELA2, M_CUERO2):
        o.data.materials.append(m)
    for pl in o.data.polygons:
        p = pl.center
        pl.use_smooth = True
        idx = 0
        if p.z < 0.95 and abs(p.x) > 0.03 and p.z < 0.9:
            idx = 1
        if p.z < 0.21:
            idx = 2
        for L, (W, d, *_r) in manos.items():
            if (p - W).dot(d) > 0.004 and (p - W).length < 0.16:
                idx = 2
        pl.material_index = idx
    o.data.update()
    return o, {n: V[i] for n, i in NM.items()}, manos

C, P, MANOS = cuerpo()
P["manoR"] = G_R - Vector((0, -0.01, -0.01))
P["manoL"] = P["munecaL"]

# ---------------------------------------------------------------- cabeza
HC = Vector((0, 0.0, 1.635))
cab = esfera("Cabeza", HC, 0.115, (0.88, 0.98, 1.08), M_NEGRO)

# mascara esculpida: cejas enojadas, nariz, pomulos, huecos de ojos y sonrisa con dientes
MC = HC + Vector((0, -0.008, -0.006)); MR = (0.108, 0.12, 0.134)
bpy.ops.mesh.primitive_uv_sphere_add(segments=160, ring_count=80, radius=1, location=(0, 0, 0))
mas = bpy.context.object; mas.name = "Mascara"
def gs(u, s):
    return math.exp(-(u / s) ** 2)
def zceja(ax):
    return 0.10 + 0.32 * ax
def ojo_dentro(nx, nz):
    for s in (1, -1):
        cx, cz = 0.37 * s, zceja(0.37) - 0.15
        ang = math.radians(20 * s)
        dx, dz = nx - cx, nz - cz
        u = dx * math.cos(ang) + dz * math.sin(ang)
        w = -dx * math.sin(ang) + dz * math.cos(ang)
        if (u / 0.19) ** 2 + (w / (0.07 if w < 0 else 0.05)) ** 2 < 1:
            return True
    return False
def boca_sup(nx): return -0.40 + 0.40 * nx * nx
def boca_inf(nx): return -0.62 + 0.85 * nx * nx
def boca_dentro(nx, nz):
    return abs(nx) < 0.56 and boca_inf(nx) < nz < boca_sup(nx)
bm = bmesh.new(); bm.from_mesh(mas.data)
for v in bm.verts:
    x, y, z = v.co
    if y > 0:
        continue
    ax = abs(x)
    zb = zceja(ax)
    d = 0.0
    d += 0.085 * gs(z - zb, 0.07) * max(0.0, 1 - ax * 1.15)           # arco de cejas
    d -= 0.06 * gs(ax - 0.37, 0.2) * gs(z - (zb - 0.15), 0.12)        # cuencas
    d += 0.09 * gs(x, 0.075) * gs(z + 0.06, 0.17)                       # nariz
    d += 0.045 * gs(ax - 0.52, 0.17) * gs(z + 0.2, 0.15)               # pomulos
    d += 0.05 * gs(x, 0.42) * gs(z + 0.52, 0.2)                         # hocico
    d -= 0.03 * gs(x, 0.12) * gs(z - 0.42, 0.18)                        # frente hundida al centro
    v.co.y -= d
    if z < -0.2:                                                        # mandibula mas angosta
        f = min(1.0, (-0.2 - z) / 0.65)
        v.co.x *= 1 - 0.3 * f
bm.verts.ensure_lookup_table()
caras = [f for f in bm.faces if (lambda c: c.y > -0.22 or c.z > 0.7 or ojo_dentro(c.x / (1 - 0.3 * min(1, max(0, (-0.2 - c.z) / 0.65))), c.z)
         or boca_dentro(c.x / (1 - 0.3 * min(1, max(0, (-0.2 - c.z) / 0.65))), c.z))(f.calc_center_median())]
bmesh.ops.delete(bm, geom=caras, context="FACES")
for v in bm.verts:
    v.co = Vector((v.co.x * MR[0], v.co.y * MR[1], v.co.z * MR[2])) + MC
bm.to_mesh(mas.data); bm.free()
link(mas, M_MASC)
md = mas.modifiers.new("Sol", "SOLIDIFY"); md.thickness = 0.006; md.offset = -1
subsurf(mas, 1)

def sup(nx, nz, fuera=0.0):
    """punto aproximado en la superficie de la mascara (coords normalizadas)"""
    k = max(0.02, 1 - nx * nx - nz * nz)
    return Vector((nx * MR[0] * (1 - 0.3 * min(1, max(0, (-0.2 - nz) / 0.65))), MC.y - MR[1] * (math.sqrt(k) + fuera), MC.z + nz * MR[2]))

# ojos rojos detras de los huecos
for s in (1, -1):
    cz = zceja(0.37) - 0.15
    p = sup(0.37 * s, cz, -0.09)
    o = esfera("Ojo", p, 0.02, (1.3, 0.35, 0.5), M_OJO, 24, 12)
    o.rotation_euler = (0, math.radians(-20 * s), 0)
    # rayas rojas pintadas bajo el ojo
    for k in range(2):
        nx = 0.40 * s + 0.07 * s * k
        pts = [sup(nx, cz - 0.1, 0.06), sup(nx + 0.01 * s, cz - 0.3 - 0.06 * k, 0.05), sup(nx + 0.02 * s, cz - 0.48 + 0.12 * k, 0.04)]
        curva("Raya", [tuple(q) for q in pts], 0.0032, 0.0, M_PINTURA, None, extrude=False)
# dientes en la sonrisa
for i in range(13):
    nx = -0.48 + i * 0.08
    pt = sup(nx, boca_sup(nx) - 0.01, -0.02)
    bpy.ops.mesh.primitive_cone_add(vertices=4, radius1=0.0048, radius2=0, depth=0.013, location=pt, rotation=(math.pi, 0, 0))
    o = bpy.context.object; o.name = "Diente"; link(o, M_DIENTE, smooth=False)
    nx2 = nx + 0.04
    if abs(nx2) < 0.5:
        pt = sup(nx2, boca_inf(nx2) + 0.01, -0.02)
        bpy.ops.mesh.primitive_cone_add(vertices=4, radius1=0.0045, radius2=0, depth=0.011, location=pt)
        o = bpy.context.object; o.name = "Diente"; link(o, M_DIENTE, smooth=False)
# borde rojo de la boca
for fn in (boca_sup, boca_inf):
    pts = [tuple(sup(nx, fn(nx) + (0.025 if fn is boca_sup else -0.025), 0.05)) for nx in [-0.56 + i * 0.07 for i in range(17)]]
    curva("Labio", pts, 0.0022, 0.0, M_PINTURA, None, extrude=False)
# correa de la mascara
toro("CorreaMascara", HC + Vector((0, 0.01, 0.02)), 0.112, 0.006, (0.92, 1.0, 1.0), M_CUERO2)

# pelo: casco + flequillo + moño + mechones largos
pelo = esfera("PeloCasco", HC + Vector((0, 0.008, 0.012)), 0.124, (0.92, 1.0, 1.06), M_PELO, 48, 24)
aplicar_escala(pelo)
borrar_verts(pelo, lambda v: (v.y < HC.y - 0.02 and v.z < HC.z + 0.055) or v.z < HC.z - 0.07)
solid(pelo, 0.01); subsurf(pelo, 1)
for i, (x, l) in enumerate(((-0.07, 0.10), (-0.035, 0.07), (0.0, 0.05), (0.035, 0.075), (0.072, 0.11))):
    curva("Flequillo", [(x * 1.1, HC.y - 0.09, HC.z + 0.10), (x * 1.25, HC.y - 0.122, HC.z + 0.06),
                        (x * 1.35 + 0.01 * (1 if x > 0 else -1), HC.y - 0.118, HC.z + 0.06 - l)],
          0.02, 0.005, M_PELO, [1.0, 0.8, 0.15])
mono = esfera("Mono", HC + Vector((0, 0.045, 0.145)), 0.042, (1, 1, 0.85), M_PELO)
toro("AtadoMono", HC + Vector((0, 0.04, 0.118)), 0.03, 0.008, (1, 1, 1), M_ROJO, (math.radians(-15), 0, 0))
# mechones largos por la espalda y los lados
for i in range(11):
    a = math.radians(-120 + i * 24)
    x = math.sin(a) * 0.095; y = math.cos(a) * 0.075 + 0.02
    largo = 0.30 + 0.10 * math.cos(a * 0.7)
    curva("Mechon", [(x, HC.y + y, HC.z + 0.06), (x * 1.25, HC.y + y + 0.035, HC.z - 0.06),
                     (x * 1.35, HC.y + y + 0.06, HC.z - largo * 0.6),
                     (x * 1.2 + 0.01 * math.sin(i * 3), HC.y + y + 0.07, HC.z - largo)],
          0.02, 0.006, M_PELO, [1.0, 0.95, 0.7, 0.1])
# cinta roja en la cabeza con colas
toro("Cinta", HC + Vector((0, 0.003, 0.058)), 0.118, 0.012, (0.93, 1.0, 0.55), M_ROJO, (math.radians(-6), 0, 0))
esfera("Nudo", HC + Vector((0, 0.118, 0.055)), 0.018, (1.1, 0.7, 0.9), M_ROJO)
curva("ColaCinta1", [(0.005, HC.y + 0.12, HC.z + 0.05), (0.04, HC.y + 0.16, HC.z - 0.02), (0.08, HC.y + 0.20, HC.z - 0.12), (0.12, HC.y + 0.23, HC.z - 0.20)],
      0.02, 0.002, M_ROJO, [1, 1, 0.9, 0.5])
curva("ColaCinta2", [(-0.005, HC.y + 0.12, HC.z + 0.05), (0.03, HC.y + 0.18, HC.z - 0.04),
                     (0.05, HC.y + 0.2, HC.z - 0.15), (0.07, HC.y + 0.22, HC.z - 0.26)],
      0.018, 0.002, M_ROJO, [1, 1, 0.9, 0.5])

# ---------------------------------------------------------------- bufanda
buf = toro("Bufanda", (0, 0.0, 1.475), 0.088, 0.042, (1.0, 0.95, 0.8), M_ROJO)
subsurf(buf, 1)
toro("Bufanda2", (0, -0.005, 1.435), 0.11, 0.03, (1.05, 0.95, 0.7), M_ROJO, (math.radians(8), 0, 0))
curva("ColaBufanda", [(0.07, -0.09, 1.44), (0.11, -0.13, 1.33), (0.12, -0.14, 1.20),
                      (0.10, -0.15, 1.08), (0.13, -0.16, 0.98)],
      0.045, 0.006, M_ROJO, [1, 1, 0.95, 0.9, 0.7])
curva("ColaBufandaAtras", [(-0.03, 0.09, 1.45), (-0.08, 0.17, 1.38), (-0.16, 0.26, 1.33), (-0.26, 0.33, 1.30)],
      0.05, 0.006, M_ROJO, [1, 1, 0.9, 0.6])

# ---------------------------------------------------------------- torso: coraza con ornamento
cor = esfera("Coraza", (0, -0.005, 1.29), 0.2, (1.0, 0.74, 1.0), M_ARM, 48, 24)
aplicar_escala(cor)
borrar_verts(cor, lambda v: v.z > 1.44 or v.z < 1.13)
solid(cor, 0.012); subsurf(cor, 2)
# cresta central y lineas de oro
cubo("Cresta", (0, -0.152, 1.29), (0.012, 0.012, 0.25), M_ORO, (math.radians(-4), 0, 0), 0.004)
toro("Ribete", (0, -0.005, 1.15), 0.197, 0.007, (1, 0.75, 1), M_ORO)
toro("RibeteAlto", (0, -0.005, 1.425), 0.165, 0.007, (1, 0.8, 1), M_ORO)
for s in (1, -1):
    o = toro("Voluta", (0.08 * s, -0.146, 1.33), 0.032, 0.005, (1, 1, 1), M_ORO, (math.radians(90), 0, math.radians(-12 * s)))
    o = toro("Voluta2", (0.105 * s, -0.135, 1.24), 0.022, 0.004, (1, 1, 1), M_ORO, (math.radians(90), 0, math.radians(-25 * s)))
    esfera("Remache", (0.13 * s, -0.12, 1.39), 0.008, (1, 1, 1), M_ORO)
esfera("Emblema", (0, -0.16, 1.33), 0.022, (1, 0.4, 1), M_ORO)
esfera("GemaEmblema", (0, -0.168, 1.33), 0.01, (1, 0.5, 1), M_FILO)
# placas del abdomen (laminar)
for i, z in enumerate((1.125, 1.09, 1.055)):
    o = toro("Lamina", (0, -0.005, z), 0.168 + i * 0.006, 0.014, (1, 0.76, 0.55), M_ARM)
    toro("CordonLamina", (0, -0.005, z - 0.012), 0.17 + i * 0.006, 0.0035, (1, 0.76, 1), M_ROJO)
# ---------------------------------------------------------------- cinturon de cuero
toro("Cinturon", (0, 0.0, 1.005), 0.172, 0.03, (1, 0.78, 0.75), M_CUERO)
cubo("Hebilla", (0, -0.152, 1.005), (0.05, 0.012, 0.04), M_ORO, bev=0.004)
cubo("HebillaHueco", (0, -0.159, 1.005), (0.03, 0.006, 0.022), M_CUERO2, bev=0.002)
for s, ang in ((1, 55), (-1, 60)):
    a = math.radians(ang)
    o = cubo("Bolsa", (math.sin(a) * 0.19 * s, -math.cos(a) * 0.15, 0.96), (0.06, 0.04, 0.07), M_CUERO,
             (0, 0, -a * s), 0.012)
    o = cubo("TapaBolsa", (math.sin(a) * 0.195 * s, -math.cos(a) * 0.155, 0.99), (0.064, 0.044, 0.02), M_CUERO2,
             (0, 0, -a * s), 0.008)
    esfera("BotonBolsa", (math.sin(a) * 0.214 * s, -math.cos(a) * 0.172, 0.982), 0.006, (1, 1, 1), M_ORO)
# correa cruzada
curva("Correa", [(-0.16, -0.12, 1.42), (-0.05, -0.165, 1.28), (0.08, -0.16, 1.12), (0.16, -0.12, 1.02)],
      0.016, 0.004, M_CUERO, None)

# ---------------------------------------------------------------- falda / tela bajo el cinturon (con pliegues)
fal = tubo("Falda", (0, 0.01, 0.99), (0, 0.025, 0.62), 0.175, 0.265, M_TELA, 96, False)
act(fal); bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.subdivide(number_cuts=8); bpy.ops.object.mode_set(mode="OBJECT")
fal.scale = (1, 0.8, 1); aplicar_escala(fal)
bm = bmesh.new(); bm.from_mesh(fal.data)
for v in bm.verts:
    w = fal.matrix_world @ v.co
    th = math.atan2(w.x, -(w.y - 0.02))
    abajo = max(0.0, min(1.0, (0.99 - w.z) / 0.5))
    plieg = 0.014 * math.sin(th * 14) * abajo + 0.006 * math.sin(th * 5 + 1) * abajo
    d = Vector((w.x, w.y - 0.02, 0))
    if d.length > 0:
        v.co += fal.matrix_world.inverted().to_3x3() @ (d.normalized() * plieg)
    v.co.z += 0.02 * math.sin(th * 3) * abajo ** 2
bm.to_mesh(fal.data); bm.free()
borrar_verts(fal, lambda v: v.y < -0.05 and abs(v.x) < 0.035 + (0.95 - v.z) * 0.12 and v.z < 0.93)
borrar_verts(fal, lambda v: abs(v.x) > 0.12 and abs(v.y - 0.02) < 0.025 + (0.95 - v.z) * 0.08 and v.z < 0.80)
solid(fal, 0.012); subsurf(fal, 1)
# placas (tassets) colgando del cinturon: segmentos curvos de cilindro
def segmento(nombre, cz, alto, r, a, ancho_deg, mat, esp=0.008, abre=0.0):
    bpy.ops.mesh.primitive_cone_add(vertices=120, radius1=r + abre, radius2=r, depth=alto,
                                    end_fill_type="NOTHING", location=(0, 0.01, cz))
    o = bpy.context.object; o.name = nombre
    o.scale = (1, 0.85, 1); aplicar_escala(o)
    def fuera(v):
        th = math.degrees(math.atan2(v.x, -(v.y - 0.01)))
        d = (th - math.degrees(a) + 180) % 360 - 180
        return abs(d) > ancho_deg / 2
    borrar_verts(o, fuera)
    link(o, mat)
    solid(o, esp); bevel(o, 0.0025, 2)
    o.modifiers.new("WN", "WEIGHTED_NORMAL")
    return o
for ang in (-36, 36, -92, 92, 150, -150):
    a = math.radians(ang)
    for fila in range(3):
        cz = 0.905 - fila * 0.062
        r = 0.215 + fila * 0.016
        segmento("Placa", cz, 0.066, r, a, 34, M_ARM, 0.008, 0.012)
        segmento("RibetePlaca", cz - 0.03, 0.008, r + 0.014, a, 34.5, M_ORO, 0.006)
    x, y = math.sin(a) * 0.225, -math.cos(a) * 0.225 * 0.85 + 0.01
    curva("CordonPlaca", [(x * 0.95, y * 0.95, 0.98), (x, y, 0.93)], 0.004, 0.0, M_ROJO, None, extrude=False)

# ---------------------------------------------------------------- piernas: pantalon, grebas, botas
for s in (1, -1):
    # rodillera
    o = esfera("Rodillera", (0.122 * s, -0.07, 0.52), 0.06, (0.9, 0.55, 1.0), M_ARM)
    esfera("RemacheRod", (0.122 * s, -0.104, 0.52), 0.008, (1, 1, 1), M_ORO)
    # greba
    g = tubo("Greba", (0.128 * s, -0.012, 0.47), (0.132 * s, -0.008, 0.17), 0.076, 0.064, M_ARM, 32, False)
    borrar_verts(g, lambda v: v.y > -0.005)
    solid(g, 0.008); subsurf(g, 1)
    tubo("RibeteGreba", (0.128 * s, -0.012, 0.47), (0.128 * s, -0.012, 0.46), 0.079, 0.079, M_ORO)
    # correas de la greba
    for z in (0.40, 0.25):
        toro("CorreaGreba", (0.13 * s, 0.0, z), 0.074, 0.006, (1, 1, 1), M_CUERO2)
    # bota
    cubo("Suela", (0.135 * s, -0.06, 0.008), (0.095, 0.2, 0.016), M_NEGRO, bev=0.006)
    
# ---------------------------------------------------------------- brazos: manga, hombreras, brazales, guantes
for s, lado in ((1, "L"), (-1, "R")):
    h, cd, mu, ma = P["hombro" + lado], P["codo" + lado], P["muneca" + lado], P["mano" + lado]
    # hombrera de 3 laminas
    for k in range(3):
        o = esfera("Hombrera", h + Vector((0.025 * s + 0.018 * s * k, 0, 0.045 - 0.05 * k)), 0.105 - 0.008 * k,
                   (1.0, 1.0, 0.8), M_ARM, 48, 24)
        aplicar_escala(o)
        cz = o.location.z
        borrar_verts(o, lambda v, cz=cz: v.z < cz - 0.005 - 0.02 * k)
        o.rotation_euler = (0, math.radians(28 * s), 0)
        solid(o, 0.01); subsurf(o, 1)
        if k < 2:
            r = toro("RibeteHombro", o.location + Vector((0.004 * s, 0, -0.004)), 0.104 - 0.008 * k, 0.005,
                     (1, 1, 1), M_ORO, (0, math.radians(28 * s), 0))
    esfera("RemacheHombro", h + Vector((0.055 * s, -0.07, 0.07)), 0.009, (1, 1, 1), M_ORO)
    # brazal
    b = tubo("Brazal", mu + (cd - mu) * 0.75, mu + Vector((0, 0, 0.01)), 0.056, 0.044, M_ARM, 32, False)
    solid(b, 0.008); subsurf(b, 1)
    tubo("RibeteBrazal", mu + Vector((0, 0, 0.012)), mu + Vector((0, 0, 0.002)), 0.046, 0.046, M_ORO)
    for t in (0.3, 0.55):
        p = mu + (cd - mu) * t
        tubo("CordonRojo", p, p + (cd - mu).normalized() * 0.008, 0.055, 0.055, M_ROJO)

# ---------------------------------------------------------------- katana en la mano derecha
manoR = P["manoR"]
eje = Vector((0.03, -0.38, -1.0)).normalized()        # apunta hacia abajo y al frente
base_mango = manoR + Vector((0, -0.01, -0.01)) - eje * 0.09
tope = base_mango + eje * 0.24
tubo("Mango", base_mango, tope, 0.016, 0.016, M_ROJO, 16)
for k in range(7):
    p = base_mango + eje * (0.02 + k * 0.03)
    o = esfera("Rombo", p, 0.0085, (1, 1, 1), M_NEGRO, 8, 6)
tubo("Pomo", base_mango - eje * 0.012, base_mango + eje * 0.004, 0.018, 0.018, M_ORO)
tb = tubo("Tsuba", tope, tope + eje * 0.012, 0.043, 0.043, M_ARM, 32)
bevel(tb, 0.003)
tubo("Habaki", tope + eje * 0.012, tope + eje * 0.04, 0.014, 0.012, M_ORO, 12)

def hoja():
    largo = 0.78; n = 40
    bm = bmesh.new()
    # sistema local: eje de la hoja, "filo" hacia adelante-abajo
    up = eje
    X0 = Vector((0.85, -0.5, 0)); lado = (X0 - up * X0.dot(up)).normalized()
    lat = up.cross(lado).normalized()                     # grosor
    ini = tope + eje * 0.04
    filas = []
    for i in range(n + 1):
        t = i / n
        curvatura = -0.035 * (t ** 2)                     # sori: curva suave hacia el lomo
        ancho = 0.046 * (1 - 0.2 * t)
        grosor = 0.0075 * (1 - 0.4 * t)
        c = ini + up * (largo * t) + lado * curvatura
        if t > 0.92:                                      # kissaki
            f = (t - 0.92) / 0.08
            ancho *= (1 - f * 0.9)
            c = c + lado * (0.012 * f)
        lomo = c - lado * ancho * 0.5
        filo = c + lado * ancho * 0.5
        medio = c + lado * ancho * 0.05
        fila = [bm.verts.new(lomo + lat * grosor * 0.6), bm.verts.new(medio + lat * grosor),
                bm.verts.new(filo), bm.verts.new(medio - lat * grosor), bm.verts.new(lomo - lat * grosor * 0.6)]
        filas.append(fila)
    for i in range(n):
        a, b = filas[i], filas[i + 1]
        for j in range(5):
            k = (j + 1) % 5
            bm.faces.new((a[j], a[k], b[k], b[j]))
    bm.faces.new(list(reversed(filas[0])))
    tip = bm.verts.new(filas[-1][2].co + eje * 0.004)
    for j in range(5):
        k = (j + 1) % 5
        bm.faces.new((filas[-1][j], filas[-1][k], tip))
    me = bpy.data.meshes.new("Hoja"); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new("Hoja", me); scn.collection.objects.link(o)
    o.parent = ROOT; o.data.materials.append(M_ACERO)
    o.modifiers.new("WN", "WEIGHTED_NORMAL")
    # linea roja brillante del filo (hamon)
    pts = []
    for i in range(0, n + 1, 4):
        t = i / n
        c = ini + up * (largo * t * 0.96) + lado * (-0.035 * t ** 2)
        pts.append(tuple(c + lado * 0.046 * (1 - 0.2 * t) * 0.36))
    curva("FiloBrillo", pts, 0.003, 0.0, M_FILO, None, extrude=False)
    return o
hoja()

# vaina a la cadera izquierda
vi = Vector((0.17, -0.02, 1.0)); vf = Vector((0.33, 0.42, 0.58))
v = tubo("Vaina", vi, vf, 0.02, 0.017, M_LACA, 24)
v.scale = (1, 1.4, 1)
tubo("BocaVaina", vi - (vf - vi).normalized() * 0.01, vi + (vf - vi).normalized() * 0.02, 0.023, 0.023, M_ORO)
tubo("PuntaVaina", vf - (vf - vi).normalized() * 0.06, vf, 0.019, 0.016, M_ROJO)
for t in (0.3, 0.6):
    p = vi + (vf - vi) * t
    tubo("AnilloVaina", p, p + (vf - vi).normalized() * 0.01, 0.022, 0.022, M_ORO)

# ---------------------------------------------------------------- escenario: piso, luces, mundo
bpy.ops.mesh.primitive_circle_add(vertices=64, radius=3, fill_type="NGON", location=(0, 0, 0))
piso = bpy.context.object; piso.name = "Piso"; piso.data.materials.append(M_PISO)

w = bpy.data.worlds.new("Mundo"); scn.world = w; w.use_nodes = True
bg = w.node_tree.nodes["Background"]
bg.inputs["Color"].default_value = (0.012, 0.012, 0.016, 1); bg.inputs["Strength"].default_value = 1.0

def luz(nombre, loc, energia, color, tam, mira=(0, 0, 1.0)):
    l = bpy.data.lights.new(nombre, "AREA"); l.energy = energia; l.color = color
    l.shape = "DISK"; l.size = tam
    o = bpy.data.objects.new(nombre, l); scn.collection.objects.link(o)
    o.location = loc
    d = Vector(mira) - Vector(loc)
    o.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return o

luz("Clave", (-2.2, -2.6, 3.0), 260, (1.0, 0.93, 0.85), 1.4)
luz("Relleno", (2.6, -2.2, 1.4), 45, (0.75, 0.82, 1.0), 2.5)
luz("BordeRojo", (2.0, 2.4, 2.4), 320, (1.0, 0.22, 0.15), 0.9)
luz("BordeFrio", (-2.2, 2.2, 2.6), 220, (0.6, 0.75, 1.0), 0.9)

cam_d = bpy.data.cameras.new("Cam"); cam_d.lens = 92
cam = bpy.data.objects.new("Cam", cam_d); scn.collection.objects.link(cam)
cam.location = (0, -5.6, 1.15)
cam.rotation_euler = (Vector((0, 0, 0.92)) - cam.location).to_track_quat("-Z", "Y").to_euler()
scn.camera = cam

# ---------------------------------------------------------------- render
scn.render.engine = "CYCLES"
cy = scn.cycles
cy.samples = SAMPLES; cy.use_denoising = True
try:
    prefs = bpy.context.preferences.addons["cycles"].preferences
    for tipo in ("OPTIX", "CUDA"):
        try:
            prefs.compute_device_type = tipo
            prefs.get_devices()
            if any(d.type == tipo for d in prefs.devices):
                for d in prefs.devices:
                    d.use = d.type == tipo
                cy.device = "GPU"
                print("GPU:", tipo)
                break
        except Exception:
            pass
except Exception as e:
    print("sin GPU", e)
scn.render.resolution_x = 900; scn.render.resolution_y = 1350
scn.view_settings.view_transform = "AgX"
try:
    scn.view_settings.look = "AgX - Medium High Contrast"
except Exception:
    try:
        scn.view_settings.look = "Medium High Contrast"
    except Exception as e:
        print("look", e)
scn.render.film_transparent = False

vistas = {"frente": 0, "lado": 90, "atras": 180, "tres": -30}
for nombre in VIEWS:
    ROOT.rotation_euler = (0, 0, math.radians(vistas[nombre]))
    scn.render.filepath = os.path.join(OUT, f"filo_{nombre}.png")
    bpy.ops.render.render(write_still=True)
    print("render", nombre)
ROOT.rotation_euler = (0, 0, math.radians(-15))
cam.location = (0, -3.2, 1.66); cam_d.lens = 170
cam.rotation_euler = (Vector((0, 0, 1.6)) - cam.location).to_track_quat("-Z", "Y").to_euler()
scn.render.resolution_x = 900; scn.render.resolution_y = 900
scn.render.filepath = os.path.join(OUT, "filo_cara.png")
bpy.ops.render.render(write_still=True)
ROOT.rotation_euler = (0, 0, 0)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "Filo.blend"))
