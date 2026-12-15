# Rigging de Filo al esqueleto del maniqui de Unreal y exportacion FBX.
# blender -b Filo.blend -P rig.py -- manny.fbx salida.fbx carpeta_png
import bpy, bmesh, math, sys, os
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
MANNY, SALIDA, PNG = argv[0], argv[1], argv[2]
scn = bpy.context.scene
ROOT = bpy.data.objects["Filo"]
ROOT.rotation_euler = (0, 0, 0)
bpy.context.view_layer.update()

def sel(objs, activo=None):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = activo or objs[0]

# ---------------------------------------------------------------- piezas del personaje -> mallas
piezas = [o for o in ROOT.children if o.type in ("MESH", "CURVE")]
for o in piezas:
    for m in o.modifiers:
        if m.type == "SUBSURF":
            m.levels = min(m.levels, 1)
sel(piezas)
bpy.ops.object.convert(target="MESH")
piezas = [o for o in bpy.context.selected_objects]
for o in piezas:
    mw = o.matrix_world.copy(); o.parent = None; o.matrix_world = mw
# cabeza un poco mas grande (se lee mejor desde la camara del juego)
PIV = Vector((0, 0, 1.50))
CAB = ("Mascara", "Ojo", "Diente", "Raya", "Labio", "CorreaMascara", "Cabeza", "PeloCasco", "Flequillo",
       "Mono", "AtadoMono", "Mechon", "Cinta", "Nudo", "ColaCinta")
for o in piezas:
    if o.name.startswith(CAB):
        o.matrix_world = Matrix.Translation(PIV) @ Matrix.Scale(1.12, 4) @ Matrix.Translation(-PIV) @ o.matrix_world
sel(piezas)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
print("PIEZAS", len(piezas))

# ---------------------------------------------------------------- esqueleto del maniqui
antes = set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=MANNY)
nuevos = [o for o in bpy.data.objects if o not in antes]
A = [o for o in nuevos if o.type == "ARMATURE"][0]
mw = A.matrix_world.copy(); A.parent = None; A.matrix_world = mw
sel([A]); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
for o in nuevos:
    if o is not A:
        bpy.data.objects.remove(o, do_unlink=True)
for b in A.data.bones:
    b.use_deform = not (b.name.startswith("ik_") or b.name == "root")
sel([A]); bpy.ops.object.duplicate()
B = bpy.context.object; B.name = "PoseFilo"

# ---------------------------------------------------------------- poner B en la pose del modelo
EJE = Vector((0.03, -0.38, -1.0)).normalized()
G_R = Vector((-0.335, -0.04, 0.84))
b_ = Vector((-1, 0, 0)); b_ = (b_ - EJE * b_.dot(EJE)).normalized()
W_R = G_R + b_ * 0.03 - EJE * 0.045
W_L = Vector((0.33, -0.02, 0.90))
objetivo = {
    "l": [("upperarm_l", "lowerarm_l", Vector((0.27, 0.016, 1.15))),
          ("lowerarm_l", "hand_l", W_L),
          ("hand_l", "middle_01_l", W_L + Vector((0, -0.004, -0.085)))],
    "r": [("upperarm_r", "lowerarm_r", Vector((-0.27, 0.016, 1.15))),
          ("lowerarm_r", "hand_r", W_R),
          ("hand_r", "middle_01_r", G_R + b_ * 0.027 + EJE * 0.0)],
}
sel([B]); bpy.ops.object.mode_set(mode="POSE")
for lado, cadena in objetivo.items():
    for hueso, ref, punto in cadena:
        pb = B.pose.bones[hueso]
        cab = pb.head.copy(); hijo = B.pose.bones[ref].head.copy()
        R = (hijo - cab).normalized().rotation_difference((punto - cab).normalized()).to_matrix().to_4x4()
        pb.matrix = Matrix.Translation(cab) @ R @ Matrix.Translation(-cab) @ pb.matrix
        bpy.context.view_layer.update()
        print("AJUSTE", hueso, tuple(round(x, 3) for x in B.pose.bones[ref].head), tuple(round(x, 3) for x in punto))
bpy.ops.pose.armature_apply(selected=False)
bpy.ops.object.mode_set(mode="OBJECT")

# ---------------------------------------------------------------- pesos
CAND = ["pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "head",
        "clavicle_l", "clavicle_r", "upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r", "hand_l", "hand_r",
        "thigh_l", "thigh_r", "calf_l", "calf_r", "foot_l", "foot_r", "ball_l", "ball_r"]
def dist_seg(p, a, b):
    ab = b - a; t = max(0, min(1, (p - a).dot(ab) / max(ab.length_squared, 1e-9)))
    return (a + ab * t - p).length
def hueso_cercano(p, cands=CAND):
    mejor, dm = None, 1e9
    for n in cands:
        bb = B.data.bones[n]
        d = dist_seg(p, bb.head_local, bb.tail_local)
        if d < dm:
            mejor, dm = n, d
    return mejor
REGLAS = [
    (("Mango", "Rombo", "Pomo", "Tsuba", "Habaki", "Hoja", "FiloBrillo"), "hand_r"),
    (("Mascara", "Ojo", "Diente", "Raya", "Labio", "CorreaMascara", "Cabeza", "PeloCasco", "Flequillo",
      "Mono", "AtadoMono", "Mechon", "Cinta", "Nudo", "ColaCinta"), "head"),
    (("Bufanda",), "neck_01"),
    (("ColaBufanda",), "spine_05"),
    (("Vaina", "BocaVaina", "PuntaVaina", "AnilloVaina"), "pelvis"),
    (("Cinturon", "Hebilla", "Bolsa", "TapaBolsa", "BotonBolsa"), "pelvis"),
    (("Hombrera", "RibeteHombro", "RemacheHombro"), None),   # el brazo mas cercano
]
def regla(nombre):
    for pref, h in REGLAS:
        if any(nombre.startswith(p) for p in pref):
            return True, h
    return False, None

cuerpo = [o for o in piezas if o.name.startswith("Cuerpo")][0]
# cuerpo: pesos automaticos
sel([cuerpo, B], B)
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
print("GRUPOS_CUERPO", len(cuerpo.vertex_groups))
RIGIDO = REGLAS[:2] + [REGLAS[4]]
# fuente de pesos para la ropa: la piel sin manos ni dedos, para que nada de la cintura se pegue a la mano
fuente = cuerpo.copy(); fuente.data = cuerpo.data.copy(); bpy.context.scene.collection.objects.link(fuente)
MANO = ("hand", "thumb", "index", "middle", "ring", "pinky")
gi = [g.index for g in fuente.vertex_groups if g.name.startswith(MANO)]
import bmesh
bm = bmesh.new(); bm.from_mesh(fuente.data)
dl = bm.verts.layers.deform.active
quitar = [v for v in bm.verts if sum(w for k, w in v[dl].items() if k in gi) > 0.3]
bmesh.ops.delete(bm, geom=quitar, context="VERTS"); bm.to_mesh(fuente.data); bm.free()
fuente.modifiers.clear()
# fuente para el torso: solo columna, pelvis y cuello, asi la coraza no se estira con los brazos
torso = cuerpo.copy(); torso.data = cuerpo.data.copy(); bpy.context.scene.collection.objects.link(torso)
TOR = ("spine", "pelvis", "neck")
ti = [g.index for g in torso.vertex_groups if g.name.startswith(TOR)]
bm = bmesh.new(); bm.from_mesh(torso.data); dl = bm.verts.layers.deform.active
quitar = [v for v in bm.verts if sum(w for k, w in v[dl].items() if k in ti) < 0.6]
bmesh.ops.delete(bm, geom=quitar, context="VERTS"); bm.to_mesh(torso.data); bm.free()
torso.modifiers.clear()
for g in list(torso.vertex_groups):
    if not g.name.startswith(TOR):
        torso.vertex_groups.remove(g)
HOMBRO = ("Hombrera", "RibeteHombro", "RemacheHombro")
for o in piezas:
    if o is cuerpo:
        continue
    if o.name.startswith(("Falda", "BordeFalda")):
        gp = o.vertex_groups.new(name="pelvis"); gl = o.vertex_groups.new(name="thigh_l"); gr = o.vertex_groups.new(name="thigh_r")
        for v in o.data.vertices:
            p = o.matrix_world @ v.co
            f = max(0.0, min(1.0, (0.95 - p.z) / 0.3)) * 0.9
            lado = max(-1.0, min(1.0, p.x / 0.09))
            fl = f * (0.5 + 0.5 * lado); fr = f * (0.5 - 0.5 * lado)
            gp.add([v.index], 1 - fl - fr, "REPLACE")
            if fl > 0: gl.add([v.index], fl, "REPLACE")
            if fr > 0: gr.add([v.index], fr, "REPLACE")
        md = o.modifiers.new("Arm", "ARMATURE"); md.object = B
        o.parent = B
        continue
    centro = sum((o.matrix_world @ v.co for v in o.data.vertices), Vector()) / max(1, len(o.data.vertices))
    if o.name.startswith(HOMBRO):
        lado = "l" if centro.x > 0 else "r"
        g1 = o.vertex_groups.new(name="upperarm_" + lado); g2 = o.vertex_groups.new(name="clavicle_" + lado)
        idx = [v.index for v in o.data.vertices]
        g1.add(idx, 0.7, "REPLACE"); g2.add(idx, 0.3, "REPLACE")
        md = o.modifiers.new("Arm", "ARMATURE"); md.object = B
        o.parent = B
        continue
    h = None
    for pref, hh in RIGIDO:
        if o.name.startswith(pref):
            h = hh
    if h:
        g = o.vertex_groups.new(name=h)
        g.add([v.index for v in o.data.vertices], 1.0, "REPLACE")
    else:
        # ropa y armadura: copian los pesos de la piel mas cercana, asi se doblan junto con el cuerpo
        es_torso = 0.95 < centro.z < 1.5 and abs(centro.x) < 0.19
        md = o.modifiers.new("DT", "DATA_TRANSFER"); md.object = torso if es_torso else fuente
        md.use_vert_data = True; md.data_types_verts = {"VGROUP_WEIGHTS"}
        md.vert_mapping = "POLYINTERP_NEAREST"
        sel([o])
        bpy.ops.object.datalayout_transfer(modifier="DT")
        bpy.ops.object.modifier_apply(modifier="DT")
    md = o.modifiers.new("Arm", "ARMATURE"); md.object = B
    o.parent = B
bpy.data.objects.remove(fuente, do_unlink=True)
bpy.data.objects.remove(torso, do_unlink=True)
print("PESOS_OK")

# ---------------------------------------------------------------- llevar todo a la pose de referencia del maniqui
sel([B]); bpy.ops.object.mode_set(mode="POSE")
for pb in B.pose.bones:
    c = pb.constraints.new("COPY_TRANSFORMS"); c.target = A; c.subtarget = pb.name
bpy.ops.object.mode_set(mode="OBJECT")
bpy.context.view_layer.update()
for o in piezas:
    sel([o])
    for m in list(o.modifiers):
        if m.type == "ARMATURE":
            bpy.ops.object.modifier_apply(modifier=m.name)
    mw = o.matrix_world.copy(); o.parent = None; o.matrix_world = mw
bpy.data.objects.remove(B, do_unlink=True)

# ---------------------------------------------------------------- unir, limpiar y enlazar al maniqui
sel(piezas, cuerpo)
bpy.ops.object.join()
filo = bpy.context.object; filo.name = "SKM_Filo"; filo.data.name = "SKM_Filo"
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
tris = sum(len(p.vertices) - 2 for p in filo.data.polygons)
print("TRIS", tris, "VERTS", len(filo.data.vertices))
if tris > 220000:
    d = filo.modifiers.new("Dec", "DECIMATE"); d.ratio = 220000 / tris
    bpy.ops.object.modifier_apply(modifier="Dec")
    print("TRIS_DEC", sum(len(p.vertices) - 2 for p in filo.data.polygons))
# limitar a 4 influencias y normalizar
bpy.ops.object.mode_set(mode="WEIGHT_PAINT")
bpy.ops.object.vertex_group_limit_total(group_select_mode="ALL", limit=4)
bpy.ops.object.vertex_group_normalize_all(lock_active=False)
bpy.ops.object.mode_set(mode="OBJECT")
md = filo.modifiers.new("Arm", "ARMATURE"); md.object = A
filo.parent = A
print("MATERIALES", [m.name for m in filo.data.materials])

# ---------------------------------------------------------------- hornear texturas (lo que se ve en Cycles -> imagenes para Unreal)
import numpy as np
TEX = int(os.environ.get("FILO_TEX", "4096"))
CARPETA_TEX = os.path.join(PNG, "Texturas"); os.makedirs(CARPETA_TEX, exist_ok=True)
scn.render.engine = "CYCLES"
try:
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = "OPTIX"; prefs.get_devices()
    for d in prefs.devices:
        d.use = d.type == "OPTIX"
    scn.cycles.device = "GPU"
except Exception as e:
    print("sin GPU", e)
sel([filo]); bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.002)
bpy.ops.uv.pack_islands(margin=0.002)
bpy.ops.object.mode_set(mode="OBJECT")
print("UV_OK")

def imagen(nombre, datos):
    im = bpy.data.images.new(nombre, TEX, TEX, alpha=False)
    if datos:
        im.colorspace_settings.name = "Non-Color"
    return im
mats = list(filo.data.materials)
def poner_destino(im):
    for m in mats:
        n = m.node_tree.nodes.get("DestinoHorneo") or m.node_tree.nodes.new("ShaderNodeTexImage")
        n.name = "DestinoHorneo"; n.image = im
        m.node_tree.nodes.active = n
def hornear(tipo, im, muestras=8, **kw):
    poner_destino(im)
    scn.cycles.samples = muestras
    sel([filo])
    bpy.ops.object.bake(type=tipo, margin=12, use_clear=True, **kw)
    print("HORNEO", tipo)
def guardar(im, nombre):
    im.filepath_raw = os.path.join(CARPETA_TEX, nombre); im.file_format = "PNG"; im.save()

col = imagen("T_Filo_Color", False); hornear("DIFFUSE", col, 4, pass_filter={"COLOR"})
ao = imagen("T_Filo_AO", True); hornear("AO", ao, 48)
rug = imagen("T_Filo_Rugosidad", True); hornear("ROUGHNESS", rug, 4)
nor = imagen("T_Filo_Normal", True); hornear("NORMAL", nor, 4, normal_space="TANGENT")
emi = imagen("T_Filo_Emisivo", False); hornear("EMIT", emi, 4)
# metalico: cada material emite su valor de metalico
guardados = {}
for m in mats:
    nt = m.node_tree; p = nt.nodes.get("Principled BSDF"); out = nt.nodes.get("Material Output")
    guardados[m.name] = out.inputs["Surface"].links[0].from_socket if out.inputs["Surface"].links else None
    em = nt.nodes.new("ShaderNodeEmission"); em.name = "TmpMetal"
    v = p.inputs["Metallic"].default_value if p else 0.0
    em.inputs["Color"].default_value = (v, v, v, 1); em.inputs["Strength"].default_value = 1.0
    if p and p.inputs["Metallic"].links:
        nt.links.new(p.inputs["Metallic"].links[0].from_socket, em.inputs["Color"])
    nt.links.new(em.outputs[0], out.inputs["Surface"])
met = imagen("T_Filo_Metalico", True); hornear("EMIT", met, 1)
for m in mats:
    nt = m.node_tree; out = nt.nodes.get("Material Output")
    if guardados[m.name]:
        nt.links.new(guardados[m.name], out.inputs["Surface"])
    nt.nodes.remove(nt.nodes["TmpMetal"])
# sombra de contacto (AO) metida suave en el color, para que se lea el volumen
c = np.array(col.pixels[:], dtype=np.float32).reshape(-1, 4)
a = np.array(ao.pixels[:], dtype=np.float32).reshape(-1, 4)[:, :1]
c[:, :3] *= 0.45 + 0.55 * a
col.pixels.foreach_set(c.ravel())
for im, n in ((col, "T_Filo_Color.png"), (ao, "T_Filo_AO.png"), (rug, "T_Filo_Rugosidad.png"),
              (nor, "T_Filo_Normal.png"), (emi, "T_Filo_Emisivo.png"), (met, "T_Filo_Metalico.png")):
    guardar(im, n)
print("TEXTURAS_OK")

# material unico con las texturas horneadas (asi tambien se ve en Blender)
mf = bpy.data.materials.new("Filo"); mf.use_nodes = True
nt = mf.node_tree; p = nt.nodes["Principled BSDF"]
def tex(im, x):
    n = nt.nodes.new("ShaderNodeTexImage"); n.image = im; n.location = (-600, x); return n
nt.links.new(tex(col, 300).outputs[0], p.inputs["Base Color"])
nt.links.new(tex(rug, 0).outputs[0], p.inputs["Roughness"])
nt.links.new(tex(met, -300).outputs[0], p.inputs["Metallic"])
nm = nt.nodes.new("ShaderNodeNormalMap"); nt.links.new(tex(nor, -600).outputs[0], nm.inputs["Color"])
nt.links.new(nm.outputs[0], p.inputs["Normal"])
nt.links.new(tex(emi, -900).outputs[0], p.inputs["Emission Color"]); p.inputs["Emission Strength"].default_value = 20.0
filo.data.materials.clear(); filo.data.materials.append(mf)
for pl in filo.data.polygons:
    pl.material_index = 0

# ---------------------------------------------------------------- prueba visual: pose de referencia y una pose de brazos
for o in list(scn.objects):
    if o.type == "MESH" and o is not filo and o.name != "Piso":
        o.hide_render = True
cam = scn.camera; cam.data.lens = 60
cam.location = (0, -6.2, 1.0)
cam.rotation_euler = (Vector((0, 0, 0.95)) - cam.location).to_track_quat("-Z", "Y").to_euler()
scn.cycles.samples = 48; scn.render.resolution_x = 900; scn.render.resolution_y = 1100
scn.render.filepath = os.path.join(PNG, "rig_ref.png"); bpy.ops.render.render(write_still=True)
sel([A]); bpy.ops.object.mode_set(mode="POSE")
A.pose.bones["upperarm_l"].rotation_mode = "XYZ"; A.pose.bones["upperarm_l"].rotation_euler = (0, 0, math.radians(50))
A.pose.bones["lowerarm_r"].rotation_mode = "XYZ"; A.pose.bones["lowerarm_r"].rotation_euler = (0, 0, math.radians(-60))
A.pose.bones["thigh_l"].rotation_mode = "XYZ"; A.pose.bones["thigh_l"].rotation_euler = (0, 0, math.radians(40))
bpy.ops.object.mode_set(mode="OBJECT")
scn.render.filepath = os.path.join(PNG, "rig_pose.png"); bpy.ops.render.render(write_still=True)
sel([A]); bpy.ops.object.mode_set(mode="POSE"); bpy.ops.pose.select_all(action="SELECT"); bpy.ops.pose.transforms_clear()
bpy.ops.object.mode_set(mode="OBJECT")

# ---------------------------------------------------------------- exportar
# se guarda en metros para las vistas previas, y se exporta en centimetros reales:
# - el objeto se llama "Armature" (Unreal se lo salta) y se agrega un hueso "root" de verdad como el del maniqui
# - escena con unidad 0.01 y todo escalado x100 y aplicado, asi el root queda con escala 1
#   (antes el root salia con escala 100 y los huesos en metros: en el juego las animaciones encogian
#    al personaje y le subian las piernas)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(PNG, "Filo_rig.blend"))
scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01
sel([A, filo], A)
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
sel([A, filo], A)
bpy.ops.export_scene.fbx(filepath=SALIDA, use_selection=True, object_types={"ARMATURE", "MESH"},
                         add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False,
                         mesh_smooth_type="FACE", use_mesh_modifiers=False, use_tspace=False)
print("EXPORT_FIN")
