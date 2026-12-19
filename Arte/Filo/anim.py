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
COMBATE = "combate" in argv[1:]
if COMBATE:
    # El FBX base contiene el rig y la katana en centímetros, con root incluido.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scn = bpy.context.scene
    scn.unit_settings.system = "METRIC"
    scn.unit_settings.scale_length = .01
    bpy.ops.import_scene.fbx(filepath=os.path.join(os.path.dirname(__file__), "SKM_Filo.fbx"), use_anim=False)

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
A.scale = (1, 1, 1) if COMBATE else (100, 100, 100)
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
bpy.ops.object.mode_set(mode="EDIT")
eb = A.data.edit_bones
r = eb.get("root") or eb.new("root"); r.head = (0, 0, 0); r.tail = (0, 10, 0); r.roll = 0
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
        cr, cf, cu = p.get("codoL",p["codo"]) if lado=="l" else p["codo"]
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
def cortes_con_paso(claves, numero):
    # Mismo avance que AvanzarPaso en el juego. Una pierna soporta el peso
    # mientras la otra despega. El desplazamiento real lo aporta la cápsula.
    largo = numero == 3
    a,b,d = (3,10,.60) if largo else (2,8,.30)
    def fase(f,ini,fin):
        x=max(0,min(1,(f-ini)/(fin-ini)))
        return x*x*(3-2*x)
    poses=[]
    p=dict(REPOSO)
    for f,k in claves:
        p=completar(k,p)
        poses.append((f,p))
    for f in range(claves[-1][0]+1):
        for (i,u),(j,v) in zip(poses,poses[1:]):
            if i<=f<=j: break
        t=fase(f,i,j)
        p=dict(u)
        for key,x in u.items():
            y=v[key]
            if isinstance(x,tuple):
                p[key]=tuple(a0+(a1-a0)*t for a0,a1 in zip(x,y))
            elif type(x) in (float,int) and y is not None:
                p[key]=x+(y-x)*t
        avance=d*fase(f,a,b)
        for lado,base,yaw,dr in [('R',-.07,18,.02),('L',.08,-8,-.02)]:
            lider=(lado=='R') != (numero==2)
            ini,fin=(a-1,b) if lider else (b-2,b+7)
            s=fase(f,ini,fin)
            elevacion=(.135 if largo else .096)*math.sin(math.pi*s)
            p['pie'+lado]=(dr,base+d*s-avance,elevacion,yaw)
        # Evitar extender la pierna de apoyo por sumar el avance a la pelvis.
        x,y,z=p['cadera']
        p['cadera']=(x,.30*y,min(-.05,z))
        yield f,p

def animacion(nombre, inicio, claves, loop=False):
    if "carrera_katana" in argv:
        if nombre!="Filo_CarreraKatana":
            return
    elif COMBATE and nombre not in ('Filo_Corte1','Filo_Corte2','Filo_Corte3','Filo_CorteFuerte','Filo_EnArmas','Filo_Vaina'):
        return
    if nombre in ('Filo_Corte1','Filo_Corte2','Filo_Corte3'):
        claves=list(cortes_con_paso(claves,int(nombre[-1])))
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

# Corte 2: diagonal hacia arriba, de abajo-izquierda a arriba-derecha (revÃ©s).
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

# ================================================================ arranques, frenadas y giros
# Arrancar y frenar llevan el avance en el hueso root (root motion) y los pies plantados en el piso:
# el avance sigue la misma fisica que el personaje en el juego (acelera y frena parejo), asi que si
# la animacion va al ritmo de la velocidad los pies no patinan.
FPS = 30.0
V_TROTE = 6.0     # m/s: trote del juego (600 cm/s, igual que las animaciones del maniqui)
V_CAMINA = 3.0    # m/s
ACEL = 24.0       # m/s2: MaxAcceleration 2400
FRENO = 24.0      # m/s2: BrakingDecelerationWalking 2400 (sin friccion de frenado)

def avance_arranque(f, vmax, a=ACEL):
    t = f / FPS
    ta = vmax / a
    return 0.5 * a * t * t if t <= ta else 0.5 * a * ta * ta + vmax * (t - ta)

def avance_frenada(f, v0, d=FRENO):
    t = min(f / FPS, v0 / d)
    return v0 * t - 0.5 * d * t * t

def suave(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)

def mezcla(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))

def zancada(f, f_desp, f_aterr, x0, x1, alto=0.12, dr0=0.0, dr1=0.0, yaw0=0.0, yaw1=0.0, punta=25.0):
    """Un pie que levanta el talon, despega en f_desp (en x0, metros adelante), vuela y aterriza de talon
    en f_aterr (en x1). Antes y despues queda plano en el piso."""
    if f <= f_desp - 3:
        return pie(x0, dr=dr0, yaw=yaw0)
    if f < f_desp:
        k = (f - (f_desp - 3)) / 3.0
        return pie(x0, cab=-punta * k, apoyo="punta", dr=dr0, yaw=yaw0)
    if f < f_aterr:
        t = (f - f_desp) / float(f_aterr - f_desp)
        s = suave(t)
        return pie(x0 + (x1 - x0) * s, du=alto * math.sin(math.pi * t), cab=-punta + (punta + 12) * t,
                   dr=dr0 + (dr1 - dr0) * s, yaw=yaw0 + (yaw1 - yaw0) * s)
    k = min(1.0, (f - f_aterr) / 2.0)
    if k < 1.0:
        return pie(x1, cab=12 * (1 - k), apoyo="talon", dr=dr1, yaw=yaw1)
    return pie(x1, dr=dr1, yaw=yaw1)

# ---------------------------------------------------------------- arrancar a correr (12 cuadros)
def _arranca_corre(f):
    av = avance_arranque(f, V_TROTE)
    k = suave(f / 8.0)
    pr = zancada(f, 2, 8, -0.07, avance_arranque(8, V_TROTE) + 0.25, alto=0.16, dr0=0.02, yaw0=18, punta=30)
    if f >= 9:
        pr = pie(avance_arranque(8, V_TROTE) + 0.25, cab=-30 * suave((f - 9) / 3.0), apoyo="punta")
    pl = zancada(f, 7, 15, 0.08, avance_arranque(15, V_TROTE) + 0.25, alto=0.2, dr0=-0.02, yaw0=-8, punta=35)
    s = math.sin(math.pi * min(1.0, f / 8.0))          # brazos: el izquierdo adelante cuando la pierna derecha avanza
    return dict(IDLE, avance=av, pies_mundo=True, pieR=pr, pieL=pl,
                cadera=(0.0, 0.0, -0.05 - 0.05 * math.sin(math.pi * min(1.0, f / 6.0)) - 0.025 * k),
                inclina=5 + 13 * k - 2 * suave((f - 8) / 4.0), giro=-6 + 10 * s, torso=4 - 14 * s,
                hoja=mezcla((0.32, 0.78, -0.53), (0.32, -0.8, -0.5), k), filo=mezcla((-0.6, 0.3, -0.2), (0.0, -0.3, -1.0), k),
                mano=mezcla((0.3, 0.2, 0.95), (0.31, -0.12, 0.98), k), manoL=(-0.3 + 0.06 * k, 0.07 + 0.22 * s, 0.97 + 0.1 * s),
                cabeza=-4 * s)
animacion("Filo_ArrancarCorrer", 1400, [(f, _arranca_corre(f)) for f in range(0, 13)])

# ---------------------------------------------------------------- arrancar a caminar (16 cuadros)
def _arranca_camina(f):
    av = avance_arranque(f, V_CAMINA)
    pr = zancada(f, 3, 11, -0.07, avance_arranque(11, V_CAMINA) + 0.3, alto=0.1, dr0=0.02, yaw0=18, yaw1=4)
    pl = zancada(f, 14, 24, 0.08, avance_arranque(24, V_CAMINA) + 0.3, alto=0.1, dr0=-0.02, yaw0=-8, yaw1=-4)
    s = math.sin(math.pi * min(1.0, f / 11.0))
    b = math.sin(math.pi * min(1.0, max(0.0, f - 2) / 9.0))
    k = suave(f / 10.0)
    return dict(IDLE, avance=av, pies_mundo=True, pieR=pr, pieL=pl,
                cadera=(0.0, 0.0, -0.05 + 0.02 * b - 0.02 * suave((f - 10) / 3.0)), inclina=5 + 3 * k,
                giro=-6 + 9 * s, torso=4 - 10 * s, cabeza=-3 * s,
                hoja=mezcla((0.32, 0.78, -0.53), (0.35, -0.8, -0.48), k), filo=mezcla((-0.6, 0.3, -0.2), (0.0, -0.3, -1.0), k),
                mano=mezcla((0.3, 0.2, 0.95), (0.33, -0.04, 0.95), k), manoL=(-0.32, 0.07 + 0.16 * s, 0.97 + 0.02 * s))
animacion("Filo_ArrancarCaminar", 1500, [(f, _arranca_camina(f)) for f in range(0, 17)])

# ---------------------------------------------------------------- frenar desde el trote (18 cuadros)
def _frena(f):
    av = avance_frenada(f, V_TROTE)
    fin = avance_frenada(30, V_TROTE)                    # 0.75 m
    pr = pie(0.55, cab=12 * (1 - suave(f / 2.0)), apoyo="talon" if f < 2 else None, dr=0.02, yaw=4)
    if f >= 10:                                          # acomoda el pie derecho para quedar en guardia
        pr = zancada(f, 11, 16, 0.55, fin - 0.07, alto=0.05, dr0=0.02, yaw0=4, yaw1=18, punta=12)
    pl = zancada(f, 0, 6, -0.38, fin + 0.08, alto=0.14, dr1=-0.02, yaw0=-4, yaw1=-8, punta=30)
    frenazo = math.sin(math.pi * min(1.0, f / 8.0))      # 0 -> 1 -> 0 mientras frena
    vuelve = suave((f - 6) / 12.0)
    k = suave(f / 12.0)
    return dict(IDLE, avance=av, pies_mundo=True, pieR=pr, pieL=pl,
                cadera=(0.0, 0.0, -0.08 - 0.05 * frenazo + 0.03 * vuelve),
                inclina=(14 - 22 * frenazo) * (1 - vuelve) + 5 * vuelve + 4 * math.sin(math.pi * max(0.0, min(1.0, (f - 8) / 10.0))),
                giro=-6 * k + 6 * (1 - k), torso=4 * k - 8 * (1 - k), cabeza=4 * frenazo - 3 * k,
                hoja=mezcla((0.32, -0.8, -0.5), (0.32, 0.78, -0.53), k), filo=mezcla((0.0, -0.3, -1.0), (-0.6, 0.3, -0.2), k),
                mano=mezcla((0.31, -0.12, 0.98), (0.3, 0.2, 0.95), k) if f > 0 else (0.31, -0.12, 0.98),
                manoL=(-0.26 - 0.06 * k, 0.25 * (1 - k) + 0.07 * k + 0.1 * frenazo, 1.05 - 0.08 * k))
animacion("Filo_FrenarCorrer", 1600, [(f, _frena(f)) for f in range(0, 19)])

# ---------------------------------------------------------------- girar en el sitio 90 grados (18 cuadros)
# El cuerpo empieza girado 90 grados (como quedo cuando la camara giro) y da dos pasos hasta mirar al frente.
CENTRO = rest("pelvis").translation.copy()
def pie_girado(lado, base, ang, du=0.0):
    dr, df, du0, yaw, cab = (tuple(base) + (0.0,))[:5]
    pos = rest("foot_" + lado).translation + W(dr, df, du0)
    c = Vector((CENTRO.x, CENTRO.y, pos.z))
    p2 = c + rotz(pos - c, ang)
    d = p2 - rest("foot_" + lado).translation
    return (-d.x / 100.0, -d.y / 100.0, d.z / 100.0 + du, yaw + ang, cab)

def rot_tupla(v, ang):
    w = rotz(Vector((-v[0], -v[1], v[2])), ang)
    return (-w.x, -w.y, w.z)

def _gira(f, signo):
    # signo +1: gira a la derecha (empieza mirando 90 a la izquierda); -1: a la izquierda
    g = 90.0 * signo
    cuerpo = g * (1 - suave((f - 1) / 12.0))
    lider, otro = ("r", "l") if signo > 0 else ("l", "r")
    t1 = suave((f - 2) / 6.0)
    t2 = suave((f - 7) / 6.0)
    pies = {lider: pie_girado(lider, IDLE["pie" + lider.upper()], g * (1 - t1), du=0.07 * math.sin(math.pi * max(0.0, min(1.0, (f - 2) / 6.0)))),
            otro: pie_girado(otro, IDLE["pie" + otro.upper()], g * (1 - t2), du=0.06 * math.sin(math.pi * max(0.0, min(1.0, (f - 7) / 6.0))))}
    baja = 0.02 * math.sin(math.pi * max(0.0, min(1.0, (f - 2) / 12.0)))
    return dict(IDLE, giro=IDLE["giro"] + cuerpo, torso=IDLE["torso"] - 0.3 * cuerpo, cabeza=-0.25 * cuerpo,
                pieR=pies["r"], pieL=pies["l"], cadera=(0.0, 0.0, -0.05 - baja),
                mano=rot_tupla(IDLE["mano"], cuerpo), hoja=rot_tupla(IDLE["hoja"], cuerpo), filo=rot_tupla(IDLE["filo"], cuerpo),
                manoL=rot_tupla(IDLE["manoL"], cuerpo))
animacion("Filo_GirarDer90", 1700, [(f, _gira(f, 1)) for f in range(0, 19)])
animacion("Filo_GirarIzq90", 1800, [(f, _gira(f, -1)) for f in range(0, 19)])

# ---------------------------------------------------------------- en el aire subiendo (se repite)
SUBE = dict(AIRE, cadera=(0, 0.0, 0.03), inclina=10, pieR=pie(0.0, du=0.36, cab=-28), pieL=pie(0.1, du=0.44, cab=-16),
            mano=(0.46, -0.06, 1.18), manoL=(-0.44, 0.1, 1.24))
animacion("Filo_SaltoBucle", 1900, [
    (0, dict(SUBE)),
    (10, dict(SUBE, inclina=12, pieR=pie(0.03, du=0.39, cab=-24), pieL=pie(0.08, du=0.42, cab=-19),
              mano=(0.47, -0.05, 1.21), manoL=(-0.45, 0.12, 1.27), cadera=(0, 0.0, 0.035))),
    (20, dict(SUBE)),
], loop=True)

# ---------------------------------------------------------------- brazo con la katana al moverse (pose para el brazo derecho)
BRAZO = dict(IDLE, mano=(0.33, -0.04, 0.95), hoja=(0.35, -0.8, -0.48), filo=(0.0, -0.3, -1.0))
animacion("Filo_BrazoKatana", 2000, [(0, dict(BRAZO)), (10, dict(BRAZO))], loop=True)

# ================================================================ combate
# ---------------------------------------------------------------- ataque fuerte: se agacha con la katana arriba a la
# derecha, se lanza hacia adelante (1.6 m de root motion) y corta en diagonal hasta abajo a la izquierda
def _avance_fuerte(f):
    tabla = [(0, 0.0), (9, 0.0), (11, 0.3), (13, 0.95), (15, 1.38), (17, 1.54), (20, 1.6), (34, 1.6)]
    for (fa, va), (fb, vb) in zip(tabla, tabla[1:]):
        if fa <= f <= fb:
            return va + (vb - va) * suave((f - fa) / float(fb - fa))
    return 1.6
FUERTE = [
    (0, dict(LISTO)),
    (8, dict(mano=(0.38, -0.25, 1.4), hoja=(0.4, -0.55, 0.73), filo=(0.1, 0.75, 0.6), torso=-42, giro=-18, inclina=-4,
             manoL=(0.33, -0.18, 1.33), cadera=(0, -0.04, -0.14), pieR=pie(-0.28, dr=0.05, yaw=25), pieL=pie(0.24, dr=-0.03, yaw=-10))),
    (10, dict(inclina=6, cadera=(0, 0.0, -0.12))),
    (12, dict(mano=(0.33, 0.12, 1.62), hoja=(0.2, 0.45, 0.87), filo=(0, 0.85, -0.4), torso=-25, giro=-10, inclina=10,
              manoL=(0.29, 0.07, 1.54), cadera=(0, 0.0, -0.02))),
    (14, dict(mano=(0.06, 0.72, 1.18), hoja=(-0.35, 0.9, -0.2), filo=(-0.35, 0.0, -0.93), torso=8, giro=4, inclina=22,
              manoL=(0.1, 0.62, 1.14), cadera=(0, 0.02, -0.12))),
    (16, dict(mano=(-0.2, 0.58, 0.78), hoja=(-0.6, 0.42, -0.68), filo=(-0.55, -0.35, -0.75), torso=24, giro=14, inclina=30,
              manoL=(-0.14, 0.52, 0.82), cadera=(0, 0.02, -0.24))),
    (22, dict(mano=(-0.26, 0.45, 0.66), hoja=(-0.62, 0.3, -0.72), filo=(-0.6, -0.4, -0.7), torso=26, giro=15, inclina=28,
              manoL=(-0.36, 0.14, 0.9), cadera=(0, 0.0, -0.22))),
    (34, dict(LISTO, cadera=(0, 0.0, -0.04))),
]
def _fuerte(f):
    # pies en el mundo: el izquierdo empuja y el derecho da el paso largo; al final el izquierdo se acomoda
    pr = zancada(f, 10, 15, -0.28, 1.5, alto=0.18, dr0=0.05, dr1=0.04, yaw0=25, yaw1=12, punta=30)
    if f < 8:
        pr = zancada(f,0,4,-.07,-.28,alto=.065,dr0=.02,dr1=.05,yaw0=18,yaw1=25,punta=10)
    # El combo puede cancelar en el cuadro 24. Completar el arrastre antes,
    # sin plantar atrás y volver a levantar el pie durante la mezcla.
    pl = zancada(f, 12, 23, .24, 1.68, alto=.16, dr0=-.03, dr1=-.02, yaw0=-10, yaw1=-8)
    if f < 8:
        pl = zancada(f,4,8,.08,.24,alto=.06,dr0=-.02,dr1=-.03,yaw0=-8,yaw1=-10,punta=9)
    if f >= 22:
        pr = zancada(f, 28, 33, 1.5, 1.53, alto=0.03, dr0=0.04, dr1=0.02, yaw0=12, yaw1=18, punta=8)
    return dict(avance=_avance_fuerte(f), pies_mundo=True, pieR=pr, pieL=pl)
CUERPOS = {}
acum = dict(REPOSO)
for fk, pk in FUERTE:
    acum = completar(pk, acum)
    CUERPOS[fk] = dict(acum)
def _interp_pose(pa, pb, t):
    q = dict(pa)
    for k, va in pa.items():
        vb = pb.get(k, va)
        if isinstance(va, (int, float)) and not isinstance(va, bool):
            q[k] = va + (vb - va) * t
        elif isinstance(va, tuple) and isinstance(vb, tuple) and len(va) == len(vb):
            q[k] = tuple(x + (y - x) * t for x, y in zip(va, vb))
    return q
llaves = [fk for fk, _ in FUERTE]
cl = []
for f in range(0, 35):
    for fa, fb in zip(llaves, llaves[1:]):
        if fa <= f <= fb:
            t = suave((f - fa) / float(fb - fa))
            cuerpo = _interp_pose(CUERPOS[fa], CUERPOS[fb], t)
            break
    cuerpo.update(_fuerte(f))
    cl.append((f, cuerpo))
animacion("Filo_CorteFuerte", 2100, cl)

# ---------------------------------------------------------------- esquivar: voltereta por el piso (4 m de root motion)
AVANCE_ESQ = [(0, 0.0), (2, 0.35), (4, 1.05), (6, 1.8), (8, 2.45), (10, 2.95), (12, 3.35), (14, 3.65), (16, 3.85), (20, 3.95)]
def _avance_esq(f):
    for (fa, va), (fb, vb) in zip(AVANCE_ESQ, AVANCE_ESQ[1:]):
        if fa <= f <= fb:
            t = (f - fa) / float(fb - fa)
            return va + (vb - va) * t
    return 3.95
ROLLO = dict(IDLE, cadera=(0, 0.0, -0.45), inclina=55, torso=0, giro=0, cabeza=-10, volt_h=0.45,
             pieR=pie(0.12, du=0.12, cab=-10, dr=0.03), pieL=pie(0.1, du=0.14, cab=-10, dr=-0.03),
             mano=(0.22, 0.25, 0.62), hoja=(0.3, -0.85, -0.42), filo=(0.0, -0.4, -1.0), manoL=(-0.2, 0.3, 0.6))
cl = [(0, dict(IDLE, avance=0.0, cadera=(0, 0.02, -0.16), inclina=28, pieR=pie(-0.25, dr=0.03, yaw=10), pieL=pie(0.12, dr=-0.02),
               mano=(0.3, 0.1, 0.85), hoja=(0.35, -0.8, -0.45), filo=(0.0, -0.4, -1.0), manoL=(-0.3, 0.25, 0.85)))]
for f in range(2, 13):
    t = (f - 2) / 10.0
    cl.append((f, dict(ROLLO, avance=_avance_esq(f), voltereta=360.0 * suave(t))))
cl.append((15, dict(IDLE, avance=_avance_esq(15), voltereta=360.0, volt_h=0.45, cadera=(0, 0.0, -0.28), inclina=26,
                    pieR=pie(-0.12, dr=0.03, yaw=14), pieL=pie(0.14, dr=-0.02, yaw=-10),
                    mano=(0.34, 0.12, 0.85), hoja=(0.4, -0.75, -0.5), filo=(0.0, -0.4, -1.0), manoL=(-0.34, 0.2, 0.82))))
cl.append((20, dict(IDLE, avance=_avance_esq(20), voltereta=360.0, volt_h=0.45)))
animacion("Filo_Esquivar", 2200, cl)

# ---------------------------------------------------------------- recibir un golpe (solo el cuerpo de arriba se sacude)
animacion("Filo_Golpe", 2300, [
    (0, dict(IDLE)),
    (2, dict(IDLE, inclina=-14, giro=10, torso=10, cadera=(0, -0.05, -0.08), cabeza=12, mano=(0.44, 0.05, 1.06),
             hoja=(0.45, 0.72, 0.1), manoL=(-0.48, -0.06, 1.14))),
    (6, dict(IDLE, inclina=-6, giro=4, torso=6, cadera=(0, -0.03, -0.07), cabeza=4)),
    (14, dict(IDLE)),
])

# ---------------------------------------------------------------- ninja run (Shift): 14 cuadros, 800 cm/s
# Postura de la referencia "Ninja Run": agachado y compacto, la espalda recta y casi horizontal (la cadera se
# inclina 24 grados y la columna el resto, sin doblarla), la cadera baja y un poco adelantada, las rodillas
# siempre dobladas, los dos brazos estirados hacia atras con los codos apenas doblados (la katana sigue la linea
# del brazo, hacia atras) y la cabeza alineada con la espalda pero mirando hacia adelante.
# Zancada calculada con la escala de Filo: pierna (cadera-tobillo) 86 cm, cadera a 73 cm del piso agachado.
# Con la pierna al 90% como maximo, el pie puede estar apoyado unos 80 cm (de 20 cm delante a 60 cm detras de
# la cadera): a 800 cm/s eso son 3 cuadros de apoyo (26.7 cm por cuadro). A 4.3 pasos por segundo (14 cuadros por
# ciclo) cada paso avanza 800 * 7 / 30 = 187 cm: 80 apoyado y 107 en el aire. El pie apoya debajo del centro de
# gravedad (el torso inclinado lo lleva delante de la cadera).
NINJA_PIERNA = [
    (0,  pie(0.20, cab=-4, apoyo="punta")),
    (1,  pie(-0.067)),
    (2,  pie(-0.333, cab=-14, apoyo="punta")),
    (3,  pie(-0.60, du=0.05, cab=-46, apoyo="punta")),
    (5,  pie(-0.66, du=0.32, cab=-72)),
    (7,  pie(-0.42, du=0.54, cab=-88)),
    (9,  pie(-0.04, du=0.52, cab=-55)),
    (11, pie(0.30, du=0.36, cab=-16)),
    (12, pie(0.40, du=0.22, cab=-6)),
    # el pie "rasca" hacia atras antes de tocar: llega al piso casi a la velocidad del cuerpo (no patina al apoyar)
    (13, pie(0.36, du=0.11, cab=-4)),
]
NINJA = dict(IDLE, inclina=88, cadera_inc=30, cabeza_alza=70, codo=(0.30, -0.05, 0.55),
             hoja=(0.18, -0.95, 0.12), filo=(0.0, 0.1, -1.0), giroL=(-70.0, 0.0))
def _ninja(f):
    s = onda(f, 14, math.pi / 2)                   # +1 con la pierna derecha adelante
    b = math.cos(2 * math.pi * (f - 1) / 7)       # +1 a mitad de cada apoyo (la cadera mas baja)
    giro = 7 * s
    torso = -1.4 * giro
    return dict(cadera=(0.012 * onda(f, 14, 0.6), 0.06, -0.20 - 0.025 * b), giro=giro, torso=torso,
                cabeza=-(giro + torso) * 0.7, cadera_lad=-3 * onda(f, 14, 0.6), inclina=88 - 2 * b,
                # brazos atras y alternados con las piernas (el de la pierna que va adelante va mas atras)
                mano=(0.24, -0.04 - 0.06 * s, 1.06 + 0.03 * s),
                manoL=(-0.24, -0.04 + 0.06 * s, 1.06 - 0.03 * s))
ciclo("Filo_SprintNinja", 2400, 14, NINJA, NINJA_PIERNA, 7, _ninja, paso=1)

# Guardia baja asimétrica. Mantiene los apoyos de Idle al bajar el centro de masa.
ARMAS = dict(IDLE, giro=-12, torso=17, inclina=10, cabeza=-4,
             mano=(.15,.40,1.06), hoja=(-.21,.88,.43), filo=(-.17,.47,-.86),
             manoL=(-.22,.26,1.07), cadera=(.012,.018,-.095))
animacion("Filo_EnArmas", 2500, [
    (0, ARMAS),
    (15, dict(torso=18, mano=(.14,.41,1.07), manoL=(-.215,.265,1.08))),
    (30, dict(inclina=8.7, mano=(.14,.405,1.083), hoja=(-.19,.87,.46), cadera=(.006,.018,-.087))),
    (48, dict(inclina=9.6, torso=16, mano=(.155,.40,1.066), manoL=(-.23,.26,1.073))),
    (60, ARMAS)], loop=True)
VAINA = dict(IDLE, giro=0, torso=24, inclina=10, cabeza=5, mano=(-.255,.16,1.0),
             hoja=(-.12,-.86,-.5), filo=(0,.5,-.86), manoL=(-.315,.035,.92))
animacion("Filo_Vaina", 2600, [(0, VAINA),(10, VAINA)], loop=True)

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
            base_cam = Vector(cam.location)
            for i, f in enumerate(cuadros):
                scn.frame_set(f)
                rp = A.matrix_world @ PB["root"].head
                cam.location = base_cam + Vector((rp.x, rp.y, 0.0))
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
if not COMBATE:
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "Filo_anims.blend"))
print("ANIM_FIN")
