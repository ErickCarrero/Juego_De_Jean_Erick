# Animaciones de katana para Filo, hechas sobre el esqueleto del maniqui (sirven para el juego tal cual).
# Se arman con objetivos: mano derecha (posicion + direccion de la hoja + hacia donde mira el filo),
# mano izquierda, pies, cadera y giro del torso. IK resuelve brazos y piernas; despues se exporta cada
# animacion a FBX (centimetros, con hueso root) para importarla en Unreal sobre SK_Mannequin.
#
# blender -b Filo_rig.blend -P anim.py -- carpeta_salida [render]
import bpy, sys, os, math
from mathutils import Vector, Matrix, Quaternion, Euler

argv = sys.argv[sys.argv.index("--") + 1:]
OUT = argv[0]
RENDER = len(argv) > 1 and argv[1] == "render"
os.makedirs(OUT, exist_ok=True)
scn = bpy.context.scene

A = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
M = [o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith("SKM_Filo")][0]

def sel(objs, activo=None):
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = activo or objs[0]

# ---------------------------------------------------------------- a centimetros con hueso root (igual que la malla)
scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01
sel([A, M], A)
A.name = "Armature"
A.scale = (100, 100, 100)
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
bpy.ops.object.mode_set(mode="EDIT")
eb = A.data.edit_bones
r = eb.new("root"); r.head = (0, 0, 0); r.tail = (0, 10, 0); r.roll = 0
for b in eb:
    if b.parent is None and b.name != "root":
        b.parent = r; b.use_connect = False
bpy.ops.object.mode_set(mode="OBJECT")
for o in scn.objects:
    if o.type == "MESH" and o is not M:
        o.hide_render = True
scn.render.fps = 30

PB = A.pose.bones
BR = A.data.bones
def rest(b):
    return BR[b].matrix_local.copy()

# ---------------------------------------------------------------- espacio del personaje: mira a -Y, derecha = -X
def W(r, f, u):
    return Vector((-r, -f, u)) * 100.0
def D(r, f, u):
    return Vector((-r, -f, u)).normalized()
def rotz(v, grados):
    return Matrix.Rotation(math.radians(grados), 3, "Z") @ v

# ---------------------------------------------------------------- la hoja en reposo (vertices rigidos de hand_r)
gi = M.vertex_groups["hand_r"].index
mano0 = rest("hand_r").translation
hoja = []
for v in M.data.vertices:
    w = 0.0
    for g in v.groups:
        if g.group == gi:
            w = g.weight
    if w > 0.99 and (v.co - mano0).length > 25.0:
        hoja.append(v.co.copy())
punta = max(hoja, key=lambda p: (p - mano0).length)
d0 = (punta - mano0).normalized()
# el filo: la hoja se curva hacia el lomo, asi que el centro de la hoja queda del lado del filo
base = min(hoja, key=lambda p: (p - mano0).length)
medio = [p for p in hoja if 0.4 < (p - base).dot(d0) / (punta - base).dot(d0) < 0.6]
cm = sum(medio, Vector()) / len(medio)
cuerda = (base + punta) * 0.5
e0 = cm - cuerda
e0 = (e0 - d0 * e0.dot(d0)).normalized()
print("HOJA", len(hoja), "dir", tuple(round(x, 2) for x in d0), "filo", tuple(round(x, 2) for x in e0), "largo", round((punta - mano0).length, 1))

def marco(d, e):
    d = d.normalized(); e = (e - d * e.dot(d)).normalized()
    return Matrix((d, e, d.cross(e))).transposed()
F0 = marco(d0, e0)

# ---------------------------------------------------------------- objetivos (empties)
def empty(nombre, padre=None):
    o = bpy.data.objects.new(nombre, None)
    scn.collection.objects.link(o)
    o.empty_display_size = 5
    if padre:
        o.parent = padre
    return o

E_Giro = empty("E_Giro"); E_Giro.rotation_mode = "XYZ"
E_Giro.location = rest("pelvis").translation
E_Cadera = empty("E_Cadera", E_Giro)
E_Cadera.matrix_parent_inverse = Matrix.Identity(4)
E_Cadera.rotation_mode = "QUATERNION"
E_Cadera.rotation_quaternion = rest("pelvis").to_quaternion()
E_ManoR = empty("E_ManoR"); E_ManoR.rotation_mode = "QUATERNION"
E_ManoL = empty("E_ManoL"); E_ManoL.rotation_mode = "QUATERNION"
E_PieR = empty("E_PieR"); E_PieR.rotation_mode = "QUATERNION"
E_PieL = empty("E_PieL"); E_PieL.rotation_mode = "QUATERNION"
polos = {}
for lado, s in (("r", 1), ("l", -1)):
    codo = rest("lowerarm_" + lado).translation
    p = empty("E_Codo" + lado, E_Giro)
    p.matrix_parent_inverse = Matrix.Identity(4)
    p.location = (codo + W(0.25 * s, -0.45, -0.1)) - E_Giro.location
    rod = rest("calf_" + lado).translation
    q = empty("E_Rodilla" + lado, E_Giro)
    q.matrix_parent_inverse = Matrix.Identity(4)
    q.location = (rod + W(0.05 * s, 0.6, 0.0)) - E_Giro.location
    polos[lado] = (p, q)

def con(pb, tipo, **kw):
    c = pb.constraints.new(tipo)
    for k, v in kw.items():
        setattr(c, k, v)
    return c

con(PB["pelvis"], "COPY_TRANSFORMS", target=E_Cadera)
iks = {}
iks["mano_r"] = con(PB["hand_r"], "IK", target=E_ManoR, pole_target=polos["r"][0], chain_count=3, use_rotation=True, use_tail=True)
iks["mano_l"] = con(PB["hand_l"], "IK", target=E_ManoL, pole_target=polos["l"][0], chain_count=3, use_rotation=True, use_tail=True)
iks["pie_r"] = con(PB["foot_r"], "IK", target=E_PieR, pole_target=polos["r"][1], chain_count=3, use_rotation=True, use_tail=True)
iks["pie_l"] = con(PB["foot_l"], "IK", target=E_PieL, pole_target=polos["l"][1], chain_count=3, use_rotation=True, use_tail=True)

def mat_hueso_en(b, rot, pos_cabeza):
    """Matriz del objetivo IK: el hueso con esa rotacion y su cabeza en pos (el IK usa la cola)."""
    R0 = rest(b).to_3x3()
    cola = BR[b].tail_local - BR[b].head_local
    Rn = rot @ R0
    m = Rn.to_4x4()
    m.translation = pos_cabeza + rot @ cola
    return m

ULTIMO_Q = {}
def poner_matriz(o, m):
    o.matrix_world = m
    if o.rotation_mode == "QUATERNION":
        q = o.rotation_quaternion.copy()
        u = ULTIMO_Q.get(o.name)
        if u is not None and q.dot(u) < 0:
            q.negate(); o.rotation_quaternion = q
        ULTIMO_Q[o.name] = q.copy()

# calibrar los angulos de polo para que, con los objetivos en reposo, la pose sea la de reposo
def calibrar(ik, emp, b, medio):
    poner_matriz(emp, mat_hueso_en(b, Matrix.Identity(3), rest(b).translation))
    mejor, err = 0.0, 1e9
    for paso in (15.0, 3.0, 0.5):
        centro = mejor
        for k in range(-12, 13):
            a = centro + k * paso
            ik.pole_angle = math.radians(a)
            bpy.context.view_layer.update()
            e = ((A.matrix_world @ PB[medio].head) - rest(medio).translation).length
            if e < err:
                mejor, err = a, e
    ik.pole_angle = math.radians(mejor)
    print("POLO", b, round(mejor, 1), "error", round(err, 2))
calibrar(iks["mano_r"], E_ManoR, "hand_r", "lowerarm_r")
calibrar(iks["mano_l"], E_ManoL, "hand_l", "lowerarm_l")
calibrar(iks["pie_r"], E_PieR, "foot_r", "calf_r")
calibrar(iks["pie_l"], E_PieL, "foot_l", "calf_l")

# ---------------------------------------------------------------- poses
COLUMNA = ["spine_01", "spine_02", "spine_03", "spine_04", "spine_05"]
REPOSO = dict(cadera=(0, 0, 0), giro=0.0, torso=0.0, inclina=0.0, ladea=0.0, cabeza=None,
              mano=(0.3, 0.2, 0.96), hoja=(0.3, 0.8, -0.5), filo=(-0.6, 0.3, -0.2),
              manoL=(-0.34, 0.06, 0.98), pieR=(0, 0, 0, 0), pieL=(0, 0, 0, 0), rel=False,
              cadera_inc=0.0, cadera_lad=0.0, voltereta=0.0, volt_h=1.0)

def completar(p, previo):
    q = dict(previo); q.update(p)
    return q

def aplicar(p, frame):
    """Pone los objetivos de la pose p y los guarda como claves en el cuadro dado."""
    giro = p["giro"]
    rel = p["rel"]
    # voltereta: todo el cuerpo gira hacia adelante alrededor de un punto a la altura volt_h
    piv = Vector((0, 0, p["volt_h"] * 100.0))
    Tv = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(p["voltereta"]), 4, "X") @ Matrix.Translation(-piv)
    E_Giro.location = (Tv @ (rest("pelvis").translation + W(*p["cadera"])).to_4d()).to_3d()
    # cadera: giro (Z), inclinacion hacia adelante (X) y ladeo (Y; positivo = baja el lado derecho)
    E_Giro.rotation_euler = (math.radians(p["voltereta"] + p["cadera_inc"]), math.radians(-p["cadera_lad"]), math.radians(giro))
    E_Giro.keyframe_insert("location", frame=frame)
    E_Giro.keyframe_insert("rotation_euler", frame=frame)

    def g(v):
        return rotz(v, giro) if rel else v
    # mano derecha y espada
    rot = marco(g(D(*p["hoja"])), g(D(*p["filo"]))) @ F0.transposed()
    poner_matriz(E_ManoR, Tv @ mat_hueso_en("hand_r", rot, g(W(*p["mano"]))))
    # mano izquierda: su rotacion de reposo girada con el cuerpo
    rl = Matrix.Rotation(math.radians(giro + p["torso"] * 0.6), 3, "Z")
    poner_matriz(E_ManoL, Tv @ mat_hueso_en("hand_l", rl, g(W(*p["manoL"]))))
    # pies
    for lado, emp, clave in (("r", E_PieR, "pieR"), ("l", E_PieL, "pieL")):
        dr, df, du, yaw = p[clave][:4]
        cab = p[clave][4] if len(p[clave]) > 4 else 0.0   # punta del pie: + arriba, - abajo
        base = rest("foot_" + lado).translation
        pos = base + W(dr, df, du)
        rp = Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(-cab), 3, "X")
        if p.get("pies_giran"):
            pos = rest("pelvis").translation * Vector((1, 1, 0)) + rotz(pos - rest("pelvis").translation * Vector((1, 1, 0)), giro)
            rp = Matrix.Rotation(math.radians(yaw + giro), 3, "Z")
        poner_matriz(emp, Tv @ mat_hueso_en("foot_" + lado, rp, pos))
    for o in (E_ManoR, E_ManoL, E_PieR, E_PieL):
        o.keyframe_insert("location", frame=frame)
        o.keyframe_insert("rotation_quaternion", frame=frame)

    # columna y cabeza: giro/inclinacion repartidos, en ejes del mundo
    scn.frame_set(frame)
    for b in COLUMNA + ["neck_01", "head"]:
        PB[b].rotation_mode = "QUATERNION"
        PB[b].rotation_quaternion = (1, 0, 0, 0)
    bpy.context.view_layer.update()
    eje_lado = rotz(Vector((0, -1, 0)), giro)   # hacia adelante del personaje
    eje_inc = rotz(Vector((1, 0, 0)), giro)     # inclinar hacia adelante
    cab = p["cabeza"] if p["cabeza"] is not None else -0.55 * p["torso"]
    inc = p["inclina"] - p["cadera_inc"]   # la columna hereda la inclinacion de la cadera
    lad = p["ladea"] - p["cadera_lad"]
    for b, frac in [(n, 1.0 / len(COLUMNA)) for n in COLUMNA] + [("head", None)]:
        if frac is None:
            d = Matrix.Rotation(math.radians(cab), 4, "Z") @ Matrix.Rotation(math.radians(-inc * 0.5), 4, eje_inc)
        else:
            d = (Matrix.Rotation(math.radians(p["torso"] * frac), 4, "Z")
                 @ Matrix.Rotation(math.radians(inc * frac), 4, eje_inc)
                 @ Matrix.Rotation(math.radians(lad * frac), 4, eje_lado))
        actual = PB[b].matrix.copy()
        h = actual.translation.copy()
        nueva = Matrix.Translation(h) @ d @ Matrix.Translation(-h) @ actual
        PB[b].matrix = nueva
        bpy.context.view_layer.update()
    for b in COLUMNA + ["head"]:
        PB[b].keyframe_insert("rotation_quaternion", frame=frame)

def suavizar_quats():
    """Evita que un cuaternion salte al otro lado de la esfera entre claves."""
    for o in (E_ManoR, E_ManoL, E_PieR, E_PieL):
        if not o.animation_data:
            continue
    # (las claves se insertan en orden; los saltos se corrigen al poner cada matriz)

from bpy_extras import anim_utils
def curvas(ob):
    ad = ob.animation_data
    if not ad or not ad.action:
        return []
    cb = anim_utils.action_get_channelbag_for_slot(ad.action, ad.action_slot)
    return list(cb.fcurves) if cb else []

def costura_ciclica(ini, fin):
    """En las animaciones que se repiten, las curvas pasan por la costura (ultimo cuadro = primero) sin frenar:
    las claves de adentro quedan con manijas automaticas y las de los extremos con la pendiente del ciclo."""
    periodo = fin - ini
    for ob in (E_Giro, E_ManoR, E_ManoL, E_PieR, E_PieL, A):
        for fc in curvas(ob):
            ks = [k for k in fc.keyframe_points if ini - 0.01 <= k.co.x <= fin + 0.01]
            if len(ks) < 3:
                continue
            for k in ks:
                k.interpolation = "BEZIER"
                k.handle_left_type = "AUTO"; k.handle_right_type = "AUTO"
            fc.update()
            k0, k1, kp, kn = ks[0], ks[1], ks[-2], ks[-1]
            dt = (k1.co.x - k0.co.x) + (kn.co.x - kp.co.x)
            pend = (k1.co.y - kp.co.y) / dt if dt > 0 else 0.0
            for k, izq, der in ((k0, kn.co.x - kp.co.x, k1.co.x - k0.co.x), (kn, kn.co.x - kp.co.x, k1.co.x - k0.co.x)):
                k.handle_left_type = "FREE"; k.handle_right_type = "FREE"
                k.handle_left = (k.co.x - izq / 3.0, k.co.y - pend * izq / 3.0)
                k.handle_right = (k.co.x + der / 3.0, k.co.y + pend * der / 3.0)

ANIMS = {}
def animacion(nombre, inicio, claves, loop=False):
    previo = dict(REPOSO)
    fin = inicio
    ultimo_q = {}
    for frame, p in claves:
        previo = completar(p, previo)
        aplicar(previo, inicio + frame)
        fin = inicio + frame
    ANIMS[nombre] = (inicio, fin, loop)
    if loop:
        costura_ciclica(inicio, fin)

# ---------------------------------------------------------------- las animaciones (30 cuadros por segundo)
LISTO = dict(REPOSO)
GUARDIA_L = (-0.28, 0.22, 1.02)

# Corte 1: horizontal de derecha a izquierda, con paso adelante.
animacion("Filo_Corte1", 0, [
    (0, dict(LISTO)),
    (4, dict(mano=(0.44, -0.08, 1.3), hoja=(0.55, -0.55, 0.62), filo=(-0.3, 1, 0.2), torso=-38, giro=-14, inclina=-4,
             manoL=GUARDIA_L, cadera=(0, -0.03, -0.02))),
    (7, dict(mano=(0.12, 0.62, 1.18), hoja=(0.1, 1.0, 0.05), filo=(-1, 0, 0), torso=-5, giro=0, inclina=10,
             manoL=(-0.36, 0.05, 1.0), cadera=(0, 0.12, -0.07), pieR=(0.02, 0.24, 0, 10))),
    (10, dict(mano=(-0.42, 0.42, 1.08), hoja=(-0.95, -0.05, -0.05), filo=(0, -1, 0), torso=38, giro=12, inclina=12,
              manoL=(-0.42, -0.2, 1.02), cadera=(0, 0.14, -0.09), pieR=(0.02, 0.28, 0, 15))),
    (14, dict(mano=(-0.4, 0.3, 1.0), hoja=(-0.85, -0.3, -0.35), filo=(0, -1, 0.3), torso=34, giro=10, inclina=10,
              cadera=(0, 0.13, -0.08))),
    (22, dict(LISTO, cadera=(0, 0.08, -0.03), pieR=(0.02, 0.2, 0, 5))),
])

# Corte 2: diagonal hacia arriba, de abajo-izquierda a arriba-derecha (revés).
animacion("Filo_Corte2", 100, [
    (0, dict(mano=(-0.35, 0.32, 1.0), hoja=(-0.8, -0.1, -0.4), filo=(0, -1, 0.3), torso=30, giro=8, inclina=8,
             cadera=(0, 0.05, -0.05))),
    (4, dict(mano=(-0.38, 0.3, 0.74), hoja=(-0.55, 0.35, -0.75), filo=(0.6, 0.3, 0.7), torso=42, giro=14, inclina=18,
             manoL=(-0.2, 0.3, 0.95), cadera=(0, 0.04, -0.12))),
    (8, dict(mano=(0.0, 0.62, 1.12), hoja=(0.35, 0.8, 0.5), filo=(0.6, -0.2, 0.75), torso=0, giro=0, inclina=8,
             manoL=(-0.38, 0.05, 1.0), cadera=(0, 0.1, -0.06), pieL=(0.0, 0.2, 0, -10))),
    (11, dict(mano=(0.42, 0.32, 1.55), hoja=(0.6, -0.05, 0.8), filo=(0.2, -0.6, 0.7), torso=-36, giro=-12, inclina=-6,
              manoL=(-0.42, -0.1, 1.05), cadera=(0, 0.12, 0.0), pieL=(0.0, 0.24, 0, -12))),
    (15, dict(mano=(0.42, 0.18, 1.48), hoja=(0.45, -0.5, 0.72), filo=(0.2, -0.6, 0.7), torso=-32, giro=-10, inclina=-4,
              cadera=(0, 0.11, -0.01))),
    (22, dict(LISTO, cadera=(0, 0.06, -0.03), pieL=(0.0, 0.18, 0, -5))),
])

# Corte 3: golpe fuerte de arriba hacia abajo, con estocada larga.
animacion("Filo_Corte3", 200, [
    (0, dict(LISTO)),
    (6, dict(mano=(0.1, 0.02, 1.78), hoja=(0.05, -0.55, 0.82), filo=(0, -0.8, -0.6), torso=-12, giro=-6, inclina=-14,
             manoL=(-0.06, 0.08, 1.72), cadera=(0, -0.04, 0.03), pieR=(0, 0.06, 0, 0))),
    (9, dict(mano=(0.06, 0.6, 1.5), hoja=(0.0, 0.92, 0.38), filo=(0, 0.4, -0.9), torso=-4, giro=0, inclina=8,
             manoL=(-0.08, 0.5, 1.42), cadera=(0, 0.14, -0.08), pieR=(0.02, 0.3, 0.06, 5))),
    (12, dict(mano=(0.03, 0.78, 0.78), hoja=(0.0, 0.55, -0.83), filo=(0, -0.83, -0.55), torso=0, giro=0, inclina=32,
              manoL=(-0.1, 0.62, 0.86), cadera=(0, 0.24, -0.24), pieR=(0.02, 0.48, 0, 6), pieL=(0, -0.26, 0, -8),
              cabeza=0)),
    (19, dict(mano=(0.03, 0.75, 0.74), hoja=(0.0, 0.5, -0.86), filo=(0, -0.86, -0.5), inclina=30,
              manoL=(-0.35, 0.1, 0.9), cadera=(0, 0.23, -0.23))),
    (30, dict(LISTO, cadera=(0, 0.12, -0.05), pieR=(0.02, 0.25, 0, 5), pieL=(0, -0.1, 0, 0))),
])

# Paso fantasma: aparece agachado y corta de un tiron desde la cadera (iai).
animacion("Filo_Paso", 300, [
    (0, dict(mano=(-0.14, 0.2, 0.86), hoja=(-0.35, -0.85, -0.2), filo=(0.3, 0, 1), torso=32, giro=10, inclina=22,
             manoL=(-0.2, 0.25, 0.88), cadera=(0, 0.06, -0.18), pieR=(0.04, 0.3, 0, 10), pieL=(-0.04, -0.2, 0, -10))),
    (3, dict(mano=(0.22, 0.72, 1.05), hoja=(0.9, 0.35, 0.1), filo=(0.2, -1, 0), torso=-8, giro=0, inclina=16,
             manoL=(-0.4, -0.05, 0.95))),
    (6, dict(mano=(0.6, 0.22, 1.1), hoja=(0.75, -0.6, 0.05), filo=(-0.6, -0.75, 0), torso=-42, giro=-12, inclina=14,
             manoL=(-0.45, -0.18, 1.0))),
    (13, dict(mano=(0.58, 0.18, 1.08), hoja=(0.7, -0.65, 0.0), torso=-40, giro=-12, inclina=12)),
    (22, dict(LISTO, cadera=(0, 0.04, -0.04), pieR=(0.04, 0.15, 0, 5), pieL=(-0.02, -0.08, 0, -5))),
])

# Circulo de filos (carga): agachado, con la espada abajo a la derecha y la hoja hacia atras,
# listo para cortar de abajo hacia arriba. Se queda asi respirando mientras dura el circulo.
CARGA = dict(mano=(0.34, -0.02, 0.7), hoja=(0.45, -0.75, -0.48), filo=(0, 0.5, 1), torso=-35, giro=-12, inclina=20,
             manoL=(-0.25, 0.35, 0.92), cadera=(0, -0.02, -0.2), pieR=(0.06, -0.22, 0, 25), pieL=(-0.04, 0.22, 0, -10))
animacion("Filo_CirculoCarga", 400, [
    (0, dict(CARGA)),
    (20, dict(CARGA, cadera=(0, -0.02, -0.185), mano=(0.34, -0.01, 0.715), inclina=18, manoL=(-0.25, 0.36, 0.94))),
    (40, dict(CARGA)),
], loop=True)

# Circulo de filos (final): el corte de abajo hacia arriba, de la derecha baja a la izquierda alta.
animacion("Filo_CirculoFinal", 500, [
    (0, dict(CARGA)),
    (3, dict(CARGA, mano=(0.38, -0.08, 0.64), torso=-42, cadera=(0, -0.03, -0.21))),
    (7, dict(mano=(0.05, 0.62, 1.05), hoja=(-0.1, 0.75, 0.65), filo=(-0.6, 0, 0.8), torso=0, giro=0, inclina=6,
             manoL=(-0.35, 0.1, 1.0), cadera=(0, 0.1, -0.08), pieR=(0.06, -0.1, 0, 15), pieL=(-0.04, 0.25, 0, -10))),
    (10, dict(mano=(-0.32, 0.38, 1.62), hoja=(-0.45, 0.1, 0.89), filo=(-0.7, -0.3, 0.5), torso=38, giro=12, inclina=-8,
              manoL=(-0.42, -0.15, 1.05), cadera=(0, 0.14, 0.02), pieR=(0.04, 0.05, 0.03, 10))),
    (15, dict(mano=(-0.33, 0.33, 1.58), hoja=(-0.55, 0.0, 0.83), torso=36, cadera=(0, 0.13, 0.0))),
    (26, dict(LISTO, cadera=(0, 0.08, -0.03), pieR=(0.02, 0.0, 0, 5), pieL=(0, 0.12, 0, -5))),
])

# Guardia de acero: la katana de frente, horizontal, con la mano izquierda apoyada en el lomo.
GUARDIA = dict(mano=(0.18, 0.4, 1.3), hoja=(-0.97, 0.05, 0.22), filo=(0, 1, 0.1), torso=-8, giro=0, inclina=4,
               manoL=(-0.28, 0.42, 1.38), cadera=(0, 0, -0.1), pieR=(0.1, -0.12, 0, 15), pieL=(-0.08, 0.14, 0, -10))
animacion("Filo_Guardia", 600, [
    (0, dict(GUARDIA)),
    (20, dict(GUARDIA, cadera=(0, 0, -0.09), mano=(0.18, 0.4, 1.31), manoL=(-0.28, 0.42, 1.39))),
    (40, dict(GUARDIA)),
], loop=True)

# ================================================================ locomocion (todas con la katana en la mano)
# pie(): parametros de un pie. apoyo "punta" deja la bola del pie en el piso (talon levantado),
# "talon" deja el talon en el piso (punta arriba). df es donde quedaria el tobillo con el pie plano.
BOLA = (0.149, -0.074)     # bola del pie respecto al tobillo (adelante, arriba), en reposo
TALON = (-0.07, -0.075)

def _giro_fu(v, grados):
    a = math.radians(grados)
    return (v[0] * math.cos(a) - v[1] * math.sin(a), v[0] * math.sin(a) + v[1] * math.cos(a))

def pie(df, du=0.0, cab=0.0, apoyo=None, dr=0.0, yaw=0.0):
    if apoyo == "punta":
        o = _giro_fu(BOLA, cab)
        return (dr, df + BOLA[0] - o[0], BOLA[1] - o[1] + du, yaw, cab)
    if apoyo == "talon":
        o = _giro_fu(TALON, cab)
        return (dr, df + TALON[0] - o[0], TALON[1] - o[1] + du, yaw, cab)
    return (dr, df, du, yaw, cab)

def espejo(pp):
    dr, df, du, yaw, cab = pp
    return (-dr, df, du, -yaw, cab)

def interp_ciclo(tabla, periodo, f):
    """Interpola (con vuelta) una tabla [(cuadro, tupla de numeros o pie)] en el cuadro f."""
    f = f % periodo
    pts = sorted(tabla, key=lambda t: t[0])
    pts = pts + [(pts[0][0] + periodo, pts[0][1])]
    for (fa, va), (fb, vb) in zip(pts, pts[1:]):
        if fa <= f <= fb:
            t = 0.0 if fb == fa else (f - fa) / (fb - fa)
            t = t * t * (3 - 2 * t)  # suave entre claves gruesas
            return tuple(a + (b - a) * t for a, b in zip(va, vb))
    return pts[0][1]

def ciclo(nombre, inicio, periodo, base, pierna, fase_izq, extra, paso=2):
    """Arma un ciclo: la pierna derecha sigue la tabla 'pierna'; la izquierda es la misma tabla corrida
    'fase_izq' cuadros y en espejo. extra(f) devuelve lo demas de la pose (cadera, brazos, torso) en el cuadro f."""
    claves = []
    for f in range(0, periodo + 1, paso):
        pr = interp_ciclo(pierna, periodo, f)
        pl = espejo(interp_ciclo(pierna, periodo, f + fase_izq))
        claves.append((f, dict(base, pieR=pr, pieL=pl, **extra(f))))
    animacion(nombre, inicio, claves, loop=True)

def onda(f, periodo, desfase=0.0):
    return math.sin(2 * math.pi * (f / periodo) + desfase)

# ---------------------------------------------------------------- quieto (respira, la katana baja al frente)
IDLE = dict(LISTO, cadera=(0.0, 0.0, -0.05), giro=-6, torso=4, inclina=5,
            mano=(0.3, 0.2, 0.95), hoja=(0.32, 0.78, -0.53), filo=(-0.6, 0.3, -0.2),
            manoL=(-0.33, 0.07, 0.97), pieR=pie(-0.07, dr=0.02, yaw=18), pieL=pie(0.08, dr=-0.02, yaw=-8))
def _idle(f):
    r = (1 - math.cos(2 * math.pi * f / 60)) * 0.5     # 0 -> 1 -> 0 (respiracion)
    return dict(cadera=(0.004 * onda(f, 60), 0.0, -0.05 + 0.008 * r), inclina=5 - 2.2 * r, torso=4 + 1.5 * r,
                mano=(0.3, 0.2, 0.95 + 0.012 * r), manoL=(-0.33, 0.07, 0.97 + 0.012 * r), cabeza=-3 + 1.5 * onda(f, 60, 1.0))
claves = []
for f in range(0, 61, 6):
    claves.append((f, dict(IDLE, **_idle(f))))
animacion("Filo_Idle", 700, claves, loop=True)

# ---------------------------------------------------------------- caminar (28 cuadros, ~150 cm/s)
CAMINA_PIERNA = [
    (0,  pie(0.30, cab=14, apoyo="talon")),
    (4,  pie(0.13)),
    (10, pie(-0.16)),
    (14, pie(-0.33, cab=-18, apoyo="punta")),
    (17, pie(-0.42, cab=-38, apoyo="punta")),
    (20, pie(-0.30, du=0.11, cab=-30)),
    (24, pie(0.06, du=0.10, cab=-4)),
    (27, pie(0.27, du=0.03, cab=10)),
]
def _camina(f):
    s = onda(f, 28, math.pi / 2)            # +1 cuando la pierna derecha va adelante (f=0)
    b = math.cos(2 * math.pi * f / 14)      # +1 en los apoyos dobles (cuadros 0 y 14)
    giro = 6 * s
    torso = -1.5 * giro
    return dict(cadera=(0.018 * onda(f, 28), 0.0, -0.035 - 0.015 * b), giro=giro, torso=torso, cabeza=-(giro + torso),
                cadera_lad=-3 * onda(f, 28), inclina=5,
                mano=(0.3, 0.17 + 0.06 * s, 0.96 + 0.01 * b), manoL=(-0.31, 0.02 + 0.16 * s, 0.98 + 0.03 * abs(s)))
ciclo("Filo_Caminar", 800, 28, dict(IDLE), CAMINA_PIERNA, 14, _camina)

# ---------------------------------------------------------------- correr (16 cuadros, ~780 cm/s): cuerpo inclinado,
# la katana atras con la hoja hacia abajo, el brazo libre marca el paso
CORRE_PIERNA = [
    (0,  pie(0.34, cab=10, apoyo="talon")),
    (1,  pie(0.10)),
    (2,  pie(-0.16, cab=-10, apoyo="punta")),
    (3,  pie(-0.40, cab=-40, apoyo="punta")),
    (5,  pie(-0.52, du=0.20, cab=-62)),
    (7,  pie(-0.38, du=0.42, cab=-72)),
    (9,  pie(-0.06, du=0.52, cab=-48)),
    (11, pie(0.26, du=0.44, cab=-14)),
    (13, pie(0.46, du=0.22, cab=6)),
    (15, pie(0.46, du=0.06, cab=12)),
]
CORRER = dict(IDLE, hoja=(0.32, -0.8, -0.5), filo=(0.0, -0.3, -1.0), inclina=16)
def _corre(f):
    s = onda(f, 16, math.pi / 2)            # +1 con la pierna derecha adelante
    b = math.cos(2 * math.pi * f / 8)       # +1 en cada apoyo
    giro = 10 * s
    torso = -1.6 * giro
    return dict(cadera=(0.02 * onda(f, 16, 0.6), 0.0, -0.075 - 0.035 * b), giro=giro, torso=torso,
                cabeza=-(giro + torso) + 2, cadera_lad=-4 * onda(f, 16, 0.6), inclina=16 - 2 * b,
                mano=(0.31, -0.06 - 0.13 * s, 0.98 - 0.03 * s), manoL=(-0.24, 0.0 + 0.27 * s, 1.05 + 0.08 * s))
ciclo("Filo_Correr", 900, 16, CORRER, CORRE_PIERNA, 8, _corre, paso=1)

# ---------------------------------------------------------------- saltar (despega y sube encogiendo las piernas)
AIRE = dict(IDLE, rel=False, hoja=(0.55, -0.7, -0.35), filo=(0.0, -0.3, -1.0), cabeza=0)
animacion("Filo_Saltar", 1000, [
    (0, dict(AIRE, cadera=(0, 0.02, 0.03), inclina=10, pieR=pie(-0.18, du=0.08, cab=-45), pieL=pie(0.16, du=0.30, cab=-12),
             mano=(0.36, -0.12, 1.12), manoL=(-0.28, 0.24, 1.32))),
    (5, dict(AIRE, cadera=(0, 0.0, 0.02), inclina=6, pieR=pie(-0.08, du=0.30, cab=-35), pieL=pie(0.12, du=0.42, cab=-18),
             mano=(0.42, -0.1, 1.2), manoL=(-0.36, 0.18, 1.3))),
    (14, dict(AIRE, cadera=(0, 0.0, 0.03), inclina=10, pieR=pie(0.0, du=0.36, cab=-28), pieL=pie(0.1, du=0.44, cab=-16),
              mano=(0.46, -0.06, 1.18), manoL=(-0.44, 0.1, 1.24))),
])

# ---------------------------------------------------------------- cayendo (se repite)
CAE = dict(AIRE, cadera=(0, 0.0, 0.0), inclina=4, pieR=pie(0.1, du=0.2, cab=-16), pieL=pie(-0.12, du=0.12, cab=-32),
           mano=(0.5, -0.06, 1.22), manoL=(-0.5, 0.06, 1.26))
animacion("Filo_Caer", 1200, [
    (0, dict(CAE)),
    (12, dict(CAE, pieR=pie(0.04, du=0.16, cab=-22), pieL=pie(-0.06, du=0.17, cab=-26), mano=(0.5, -0.04, 1.27),
              manoL=(-0.5, 0.08, 1.31), inclina=6)),
    (24, dict(CAE)),
], loop=True)

# ---------------------------------------------------------------- doble salto: voltereta hacia adelante encogido
TUCK = dict(AIRE, cadera=(0, 0.0, 0.06), inclina=24, pieR=pie(0.16, du=0.5, cab=-20), pieL=pie(0.12, du=0.48, cab=-22, dr=0.01),
            mano=(0.42, 0.12, 0.98), hoja=(0.7, -0.55, -0.45), manoL=(-0.2, 0.3, 0.92))
claves = [(0, dict(AIRE, cadera=(0, 0.0, 0.03), inclina=8, pieR=pie(0.0, du=0.3, cab=-25), pieL=pie(0.1, du=0.4, cab=-16),
                   mano=(0.45, -0.06, 1.2), manoL=(-0.42, 0.12, 1.26))),
          (2, dict(TUCK, voltereta=12))]
for f in range(3, 15):
    t = (f - 2) / 12.0
    ang = 12 + 348 * (1 - (1 - t) ** 2.2)          # arranca rapido y frena al abrirse
    claves.append((f, dict(TUCK if f < 13 else CAE, voltereta=ang, inclina=24 if f < 13 else 10)))
claves.append((20, dict(CAE, voltereta=360)))
animacion("Filo_DobleSalto", 1100, claves)

# ---------------------------------------------------------------- aterrizar: amortigua y vuelve a la guardia
animacion("Filo_Aterrizar", 1300, [
    (0, dict(CAE, cadera=(0, 0, -0.04), pieR=pie(0.05, dr=0.03, yaw=14), pieL=pie(-0.06, dr=-0.03, yaw=-12))),
    (3, dict(IDLE, cadera=(0, 0.02, -0.24), inclina=26, giro=-4, pieR=pie(0.06, dr=0.04, yaw=16), pieL=pie(-0.1, dr=-0.04, yaw=-14),
             mano=(0.48, -0.12, 0.92), hoja=(0.6, -0.7, -0.3), filo=(0.0, -0.3, -1.0), manoL=(-0.36, 0.3, 0.7))),
    (8, dict(IDLE, cadera=(0, 0.01, -0.12), inclina=12, pieR=pie(0.0, dr=0.03, yaw=17), pieL=pie(0.0, dr=-0.03, yaw=-10),
             mano=(0.36, 0.08, 0.94), manoL=(-0.34, 0.12, 0.92))),
    (16, dict(IDLE)),
])

# ---------------------------------------------------------------- vistas previas
if RENDER:
    scn.render.engine = "CYCLES"
    try:
        prefs = bpy.context.preferences.addons["cycles"].preferences
        prefs.compute_device_type = "OPTIX"; prefs.get_devices()
        for dv in prefs.devices:
            dv.use = dv.type == "OPTIX"
        scn.cycles.device = "GPU"
    except Exception:
        pass
    scn.cycles.samples = 12; scn.cycles.use_denoising = True
    scn.render.resolution_x = 360; scn.render.resolution_y = 420
    if scn.world is None:
        scn.world = bpy.data.worlds.new("W")
    scn.world.use_nodes = True
    bg = scn.world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.55, 0.45, 0.35, 1); bg.inputs[1].default_value = 0.9
    cam = scn.camera
    SOLO = os.environ.get("SOLO", "").split(",")
    for nombre, (ini, fin, loop) in ANIMS.items():
        if SOLO != [""] and nombre not in SOLO:
            continue
        cuadros = sorted(set([ini + round((fin - ini) * k / 7) for k in range(8)]))
        for vista, ang in (("f", -35.0),):
            cam.data.lens = 55
            rr = 300.0
            cam.location = (math.sin(math.radians(ang)) * rr, -math.cos(math.radians(ang)) * rr, 130.0)
            cam.rotation_euler = (Vector((0, 0, 95)) - Vector(cam.location)).to_track_quat("-Z", "Y").to_euler()
            for i, f in enumerate(cuadros):
                scn.frame_set(f)
                scn.render.filepath = os.path.join(OUT, f"{nombre}_{vista}{i}.png")
                bpy.ops.render.render(write_still=True)
        print("PREVIA", nombre)

# ---------------------------------------------------------------- exportar cada animacion
for nombre, (ini, fin, loop) in ANIMS.items():
    scn.frame_start = ini; scn.frame_end = fin
    sel([A], A)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, nombre + ".fbx"), use_selection=True, object_types={"ARMATURE"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True,
                             bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
                             bake_anim_force_startend_keying=True, bake_anim_step=1.0, bake_anim_simplify_factor=0.0,
                             use_armature_deform_only=False)
    print("ANIM_FBX", nombre, ini, fin)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "Filo_anims.blend"))
print("ANIM_FIN")
