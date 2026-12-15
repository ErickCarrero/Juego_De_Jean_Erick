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
for o in piezas:
    if o is cuerpo:
        continue
    centro = sum((o.matrix_world @ v.co for v in o.data.vertices), Vector()) / max(1, len(o.data.vertices))
    if o.name.startswith(("Falda", "BordeFalda")):
        gp = o.vertex_groups.new(name="pelvis"); gl = o.vertex_groups.new(name="thigh_l"); gr = o.vertex_groups.new(name="thigh_r")
        for v in o.data.vertices:
            p = v.co
            f = max(0.0, min(1.0, (0.92 - p.z) / 0.42)) * 0.55
            lado = max(-1.0, min(1.0, p.x / 0.12))
            fl = f * max(0.0, lado); fr = f * max(0.0, -lado)
            gp.add([v.index], 1 - fl - fr, "REPLACE")
            if fl > 0: gl.add([v.index], fl, "REPLACE")
            if fr > 0: gr.add([v.index], fr, "REPLACE")
        continue
    ok, h = regla(o.name)
    if ok and h is None:
        h = hueso_cercano(centro, ["upperarm_l", "upperarm_r", "clavicle_l", "clavicle_r"])
        h = h.replace("clavicle", "upperarm")
    if not ok:
        h = hueso_cercano(centro)
    g = o.vertex_groups.new(name=h)
    g.add([v.index for v in o.data.vertices], 1.0, "REPLACE")

# cuerpo: pesos automaticos
sel([cuerpo, B], B)
bpy.ops.object.parent_set(type="ARMATURE_AUTO")
print("GRUPOS_CUERPO", len(cuerpo.vertex_groups))
for o in piezas:
    if o is cuerpo:
        continue
    md = o.modifiers.new("Arm", "ARMATURE"); md.object = B
    o.parent = B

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
sel([A, filo], A)
bpy.ops.export_scene.fbx(filepath=SALIDA, use_selection=True, object_types={"ARMATURE", "MESH"},
                         add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False,
                         mesh_smooth_type="FACE", use_mesh_modifiers=False, use_tspace=False)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(PNG, "Filo_rig.blend"))
print("EXPORT_FIN")
