import bpy, bmesh, math, sys, os
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
FBX, SALIDA = argv[0], argv[1]
os.makedirs(SALIDA, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
scn = bpy.context.scene

def sel(objs, activo=None):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = activo or objs[0]

# ---------------------------------------------------------------- importar (todo a metros, escala 1)
bpy.ops.import_scene.fbx(filepath=FBX)
A = [o for o in scn.objects if o.type == "ARMATURE"][0]
mallas = [o for o in scn.objects if o.type == "MESH"]
M = max(mallas, key=lambda o: len(o.data.vertices))
sel([A] + mallas, A)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
print("IMPORT armadura", A.name, "huesos", len(A.data.bones), "malla", M.name, "verts", len(M.data.vertices),
      "materiales", [m.name for m in M.data.materials])
lo = Vector([min(v.co[i] for v in M.data.vertices) for i in range(3)])
hi = Vector([max(v.co[i] for v in M.data.vertices) for i in range(3)])
print("BOUNDS", tuple(round(x, 3) for x in lo), tuple(round(x, 3) for x in hi))


from mathutils import Quaternion,Euler
OUT=SALIDA
# ---------------------------------------------------------------- a centimetros con hueso root (igual que la malla)
scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01
sel([A, M], A)
A.name = "Armature"
A.scale = (100, 100, 100)
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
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
# tobillos: las piernas se resuelven con un IK analitico de dos huesos (cadera -> rodilla -> tobillo) en cada
# cuadro (hornear_piernas), con la rodilla hacia el polo, y el pie con el giro de E_Pie. El IK de Blender con el
# pie dentro de la cadena se trababa en poses agachadas o con el pie atras: la rodilla quedaba de lado o hacia
# atras y el tobillo bajo el piso (la deformacion de la pierna en el Circulo).
E_TobR = empty("E_TobR"); E_TobL = empty("E_TobL")
TOB = {"r": E_TobR, "l": E_TobL}
polos = {}
for lado, s in (("r", 1), ("l", -1)):
    codo = rest("lowerarm_" + lado).translation
    p = empty("E_Codo" + lado, E_Giro)
    p.matrix_parent_inverse = Matrix.Identity(4)
    p.location = (codo + W(0.25 * s, -0.45, -0.1)) - E_Giro.location
    # rodilla: el polo va delante del pie, hacia donde apunta el pie (ver polo_rodilla); asi la rodilla siempre
    # queda sobre la punta del pie y no se tuerce cuando la cadera gira distinto que el pie
    q = empty("E_Rodilla" + lado)
    polos[lado] = (p, q)

def polo_rodilla(lado, pos_pie, yaw, T=None):
    s = 1 if lado == "r" else -1
    v = pos_pie + Matrix.Rotation(math.radians(yaw), 3, "Z") @ W(0.05 * s, 0.6, 0.0)
    return (T @ v.to_4d()).to_3d() if T is not None else v
for lado in ("r", "l"):
    polos[lado][1].location = polo_rodilla(lado, rest("foot_" + lado).translation, 0.0)

def con(pb, tipo, **kw):
    c = pb.constraints.new(tipo)
    for k, v in kw.items():
        setattr(c, k, v)
    return c

con(PB["pelvis"], "COPY_TRANSFORMS", target=E_Cadera)
iks = {}
iks["mano_r"] = con(PB["hand_r"], "IK", target=E_ManoR, pole_target=polos["r"][0], chain_count=3, use_rotation=True, use_tail=True)
iks["mano_l"] = con(PB["hand_l"], "IK", target=E_ManoL, pole_target=polos["l"][0], chain_count=3, use_rotation=True, use_tail=True)
for lado in ("r", "l"):
    TOB[lado].location = rest("foot_" + lado).translation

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

# ---------------------------------------------------------------- piernas: IK analitico de dos huesos
def _orto(v, eje):
    w = v - eje * v.dot(eje)
    return w.normalized() if w.length > 1e-6 else None

def _base(u, b):
    return Matrix((u, b, u.cross(b))).transposed()

def polo_efectivo(cad, obj, polo):
    """El polo guardado marca hacia donde mira el pie (un punto delante del pie). La rodilla apunta hacia alli
    desde la mitad de la pierna: asi no se abre hacia afuera con el pie atras y levantado (pierna de correr)
    ni se dobla al reves cuando el pie queda delante o detras de la cadera."""
    fwd = polo - obj
    fwd = fwd.normalized() if fwd.length > 1e-6 else Vector((0, -1, 0))
    return (cad + obj) * 0.5 + fwd * 60.0

PIERNA0 = {}
for lado in ("r", "l"):
    cad0 = rest("thigh_" + lado).translation; rod0 = rest("calf_" + lado).translation; tob0 = rest("foot_" + lado).translation
    polo0 = polo_efectivo(cad0, tob0, polo_rodilla(lado, tob0, 0.0))
    eje0 = (tob0 - cad0).normalized()
    dob0 = _orto(polo0 - cad0, eje0)
    u1 = (rod0 - cad0).normalized(); u2 = (tob0 - rod0).normalized()
    PIERNA0[lado] = dict(L1=(rod0 - cad0).length, L2=(tob0 - rod0).length,
                         B1=_base(u1, _orto(dob0, u1)), B2=_base(u2, _orto(dob0, u2)),
                         R1=rest("thigh_" + lado).to_3x3(), R2=rest("calf_" + lado).to_3x3(), R3=rest("foot_" + lado).to_3x3())
ULT_PIERNA = {}
ESTIRA_MAX = 0.995   # nunca la pierna del todo recta (la rodilla no se traba ni se dobla al reves)

def hornear_piernas(ini, fin):
    Ainv = A.matrix_world.inverted()
    for f in range(ini, fin + 1):
        scn.frame_set(f)
        for lado in ("r", "l"):
            k = PIERNA0[lado]
            bt, bc, bf = PB["thigh_" + lado], PB["calf_" + lado], PB["foot_" + lado]
            cad = bt.matrix.translation.copy()
            obj = Ainv @ TOB[lado].matrix_world.translation
            polo = polo_efectivo(cad, obj, Ainv @ polos[lado][1].matrix_world.translation)
            d = obj - cad
            dist = min(max(d.length, abs(k["L1"] - k["L2"]) + 0.5), (k["L1"] + k["L2"]) * ESTIRA_MAX)
            eje = d.normalized()
            dob = _orto(polo - cad, eje) or _orto(Vector((0, -1, 0)), eje)
            a = (k["L1"] ** 2 - k["L2"] ** 2 + dist ** 2) / (2 * dist)
            h = math.sqrt(max(k["L1"] ** 2 - a * a, 0.0))
            rod = cad + eje * a + dob * h
            tob = cad + eje * dist
            u1 = (rod - cad).normalized(); u2 = (tob - rod).normalized()
            G1 = _base(u1, _orto(dob, u1)) @ k["B1"].transposed()
            G2 = _base(u2, _orto(dob, u2)) @ k["B2"].transposed()
            rpie = (Ainv @ bpy.data.objects["E_Pie" + lado.upper()].matrix_world).to_3x3().normalized()
            for b, rot, pos in ((bt, G1 @ k["R1"], cad), (bc, G2 @ k["R2"], rod), (bf, rpie, tob)):
                m = rot.to_4x4(); m.translation = pos
                b.matrix = m
                bpy.context.view_layer.update()
                b.rotation_mode = "QUATERNION"
                q = b.rotation_quaternion.copy()
                u = ULT_PIERNA.get(b.name)
                if u is not None and q.dot(u) < 0:
                    q.negate(); b.rotation_quaternion = q
                ULT_PIERNA[b.name] = q.copy()
                b.keyframe_insert("rotation_quaternion", frame=f)
                b.keyframe_insert("location", frame=f)

# ---------------------------------------------------------------- poses
COLUMNA = ["spine_01", "spine_02", "spine_03", "spine_04", "spine_05"]
REPOSO = dict(cadera=(0, 0, 0), giro=0.0, torso=0.0, inclina=0.0, ladea=0.0, cabeza=None,
              mano=(0.3, 0.2, 0.96), hoja=(0.3, 0.8, -0.5), filo=(-0.6, 0.3, -0.2),
              manoL=(-0.34, 0.06, 0.98), pieR=(0, 0, 0, 0), pieL=(0, 0, 0, 0), rel=False,
              cadera_inc=0.0, cadera_lad=0.0, voltereta=0.0, volt_h=1.0,
              avance=0.0, lado_av=0.0, pies_mundo=False,
              cabeza_alza=0.0, codo=(0.25, -0.45, -0.1), giroL=(0.0, 0.0))

def completar(p, previo):
    q = dict(previo); q.update(p)
    return q

def aplicar(p, frame):
    """Pone los objetivos de la pose p y los guarda como claves en el cuadro dado."""
    giro = p["giro"]
    rel = p["rel"]
    # avance de la raiz (root motion): el hueso root y todo el cuerpo se mueven; los pies con pies_mundo
    # quedan donde se dicen (plantados en el piso aunque el cuerpo avance)
    av = W(p["lado_av"], p["avance"], 0.0)
    PB["root"].location = av
    PB["root"].keyframe_insert("location", frame=frame)
    Ta = Matrix.Translation(av)
    # voltereta: todo el cuerpo gira hacia adelante alrededor de un punto a la altura volt_h
    piv = Vector((0, 0, p["volt_h"] * 100.0))
    Tv = Ta @ Matrix.Translation(piv) @ Matrix.Rotation(math.radians(p["voltereta"]), 4, "X") @ Matrix.Translation(-piv)
    Tp = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(p["voltereta"]), 4, "X") @ Matrix.Translation(-piv)
    if not p["pies_mundo"]:
        Tp = Ta @ Tp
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
    rl = (Matrix.Rotation(math.radians(giro + p["torso"] * 0.6), 3, "Z")
          @ Matrix.Rotation(math.radians(p["giroL"][0]), 3, "X") @ Matrix.Rotation(math.radians(p["giroL"][1]), 3, "Y"))
    for lado, s in (("r", 1), ("l", -1)):
        cr, cf, cu = p["codo"]
        e = polos[lado][0]
        e.location = (rest("lowerarm_" + lado).translation + W(cr * s, cf, cu)) - rest("pelvis").translation
        e.keyframe_insert("location", frame=frame)
    poner_matriz(E_ManoL, Tv @ mat_hueso_en("hand_l", rl, g(W(*p["manoL"]))))
    # pies
    for lado, emp, clave in (("r", E_PieR, "pieR"), ("l", E_PieL, "pieL")):
        dr, df, du, yaw = p[clave][:4]
        cab = p[clave][4] if len(p[clave]) > 4 else 0.0   # punta del pie: + arriba, - abajo
        base = rest("foot_" + lado).translation
        pos = base + W(dr, df, du)
        rp = Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(-cab), 3, "X")
        yaw_pie = yaw
        if p.get("pies_giran"):
            pos = rest("pelvis").translation * Vector((1, 1, 0)) + rotz(pos - rest("pelvis").translation * Vector((1, 1, 0)), giro)
            rp = Matrix.Rotation(math.radians(yaw + giro), 3, "Z")
            yaw_pie = yaw + giro
        poner_matriz(emp, Tp @ mat_hueso_en("foot_" + lado, rp, pos))
        TOB[lado].location = (Tp @ pos.to_4d()).to_3d()
        TOB[lado].keyframe_insert("location", frame=frame)
        q = polos[lado][1]
        q.location = polo_rodilla(lado, pos, yaw_pie, Tp)
        q.keyframe_insert("location", frame=frame)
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
            # la cabeza compensa parte de la inclinacion (y cabeza_alza mas) para mirar hacia adelante
            d = Matrix.Rotation(math.radians(cab), 4, "Z") @ Matrix.Rotation(math.radians(-inc * 0.5 - p["cabeza_alza"]), 4, eje_inc)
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
    for ob in (E_Giro, E_ManoR, E_ManoL, E_PieR, E_PieL, E_TobR, E_TobL, polos["r"][1], polos["l"][1], polos["r"][0], polos["l"][0], A):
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
    hornear_piernas(inicio, fin)

# ---------------------------------------------------------------- las animaciones (30 cuadros por segundo)
LISTO = dict(REPOSO)
GUARDIA_L = (-0.28, 0.22, 1.02)


if "--pasajero" in argv:
    # Pelvis a 55 cm sobre la raíz. La raíz viaja 42 cm por encima de los raíles.
    scn.render.fps = 60
    ruta = os.path.join(OUT, "Pasajero.blend")
    if os.path.exists(ruta):
        raise RuntimeError("Conserva la edición de Pasajero.blend y elige otra salida")
    viaje = []
    for i in range(25):
        fase = math.tau*i/24
        d = .115*math.sin(2*fase)
        def bota(lado, avance):
            return (.145*lado, .436+avance, .06+avance*avance*1.18, -9*lado, -19+avance*80)
        viaje.append((i*6, dict(cadera=(0,0,-.43), pieR=bota(1,d), pieL=bota(-1,-d),
            mano=(.29,.045,.465), manoL=(-.29,.045,.465), inclina=6+2*math.cos(2*fase),
            ladea=2*math.sin(fase), cabeza=9*math.sin(fase), hoja=(.8,.3,-.1), filo=(0,0,-1))))
    animacion("Gesto_Pasajero",0,viaje,True)
    scn.frame_start, scn.frame_end = 0, 144
    scn.frame_set(0)
    bpy.ops.wm.save_as_mainfile(filepath=ruta)
elif "--gestos" in argv:
    # Mano izquierda libre para que Filo no salude con el filo de la katana.
    saludo=[(0,LISTO),(8,dict(manoL=(-.43,.22,1.39),torso=-8))]
    for k in range(7):
        saludo.append((14+7*k,dict(manoL=(-.65 if k%2 else -.31,.21,1.78),
            giroL=(15,25 if k%2 else -20),codo=(.35,-.21,.23),ladea=3 if k%2 else -2,cabeza=7)))
    animacion("Gesto_Saludo",0,saludo+[(68,LISTO)])
    asiento=dict(cadera=(0,-.14,-.78),pieR=(.12,.62,.005,-18,52),pieL=(-.16,.43,.008,18,38),
        mano=(.32,.28,.31),manoL=(-.31,.28,.36),inclina=12,hoja=(.8,.3,-.1),filo=(0,0,-1))
    animacion("Gesto_Sentarse",90,[(0,asiento),(39,dict(inclina=9,cabeza=14)),(74,dict(inclina=13,cabeza=-6)),(104,asiento)],True)
    baile=[]
    for k in range(33):
        a=k*math.pi/4
        x,y=math.sin(a),math.cos(a)
        baile.append((k*4,dict(cadera=(.115*x,.015*y,-.095+.056*math.cos(2*a)),
            giro=17*x,torso=-32*x,ladea=11*y,cabeza=14*x,mano=(.38+.2*y,.33,1.29+.32*x),
            manoL=(-.38+.2*y,.33,1.29-.32*x),pieR=(.09,.14*max(0,-x),.13*max(0,-x),-13),
            pieL=(-.09,.14*max(0,x),.13*max(0,x),13),hoja=(.7,.5,.25))))
    animacion("Gesto_Baile",220,baile,True)
    duda=dict(mano=(.58,.22,1.35),manoL=(-.58,.22,1.35),codo=(.14,-.33,-.33),
              hoja=(.9,.24,.1),giroL=(65,10),cabeza_alza=13,ladea=5)
    animacion("Gesto_Duda",370,[(0,LISTO),(10,duda),(19,dict(cabeza=43)),(39,dict(cabeza=-38,ladea=-6)),(55,duda),(69,LISTO)])
    avion=dict(mano=(.82,.05,1.43),manoL=(-.82,.05,1.43),hoja=(1,.15,.2),inclina=14)
    animacion("Gesto_Avion",470,[(0,avion),(19,dict(ladea=26,giro=16,cadera=(.1,0,-.075),
        mano=(.84,0,1.06),manoL=(-.64,0,1.79),pieL=(0,-.22,.23,0))),(39,avion),
        (58,dict(ladea=-26,giro=-16,cadera=(-.1,0,-.075),mano=(.64,0,1.79),manoL=(-.84,0,1.06),
        pieR=(0,-.22,.23,0))),(78,avion)],True)
else:
    tensa=dict(mano=(.095,.105,1.53),manoL=(-.085,.695,1.5),giro=-18,torso=-38,cabeza=51,hoja=(0,1,0),filo=(0,0,1),codo=(.44,-.33,1.6))
    animacion("Siro_Tensar",0,[(0,dict(LISTO)),(5,dict(tensa,mano=(.13,.41,1.42),manoL=(-.16,.5,1.42))),(17,tensa),(55,tensa)])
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
