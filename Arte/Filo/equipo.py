# Equipo visible de Filo: separa la katana del cuerpo y arma piezas de PRUEBA que siguen al mismo esqueleto.
# Parte del SKM_Filo.fbx ya rigueado (no toca Filo.blend ni las texturas horneadas: todo reusa sus UV).
#   blender -b -P equipo.py -- <SKM_Filo.fbx> <carpeta_salida>
# Salida (FBX en centimetros, mismo esqueleto del maniqui, como rig.py):
#   SKM_Filo_Cuerpo.fbx     el cuerpo sin la katana
#   SKM_Arma_Katana.fbx     la katana sola (islas pegadas 100% a hand_r)
#   SKM_Arma_Nodachi.fbx    PRUEBA: la misma katana, mas larga y ancha
#   SKM_Equipo_Casco.fbx    PRUEBA: casco (pegado a head)
#   SKM_Equipo_Grebas.fbx   PRUEBA: grebas en las dos piernas (calf_l / calf_r)
#   vista_frente.png, vista_lado.png   control (cada pieza de un color)
# En Unreal: Tools/ImportarEquipoFilo.py; el juego las pone como mallas que siguen la pose del cuerpo.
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

def hueso(n):
    b = A.data.bones[n]
    return A.matrix_world @ b.head_local, A.matrix_world @ b.tail_local

def indice_grupo(o, n):
    g = o.vertex_groups.get(n)
    return g.index if g else -1

def peso(v, gi):
    for g in v.groups:
        if g.group == gi:
            return g.weight
    return 0.0

# ---------------------------------------------------------------- islas: la katana son las piezas sueltas 100% en hand_r
def islas(me):
    padre = list(range(len(me.vertices)))
    def raiz(i):
        while padre[i] != i:
            padre[i] = padre[padre[i]]
            i = padre[i]
        return i
    for e in me.edges:
        a, b = raiz(e.vertices[0]), raiz(e.vertices[1])
        if a != b:
            padre[a] = b
    grupos = {}
    for i in range(len(me.vertices)):
        grupos.setdefault(raiz(i), []).append(i)
    return list(grupos.values())

GI_MANO = indice_grupo(M, "hand_r")
todas = islas(M.data)
katana = set()
n_islas = 0
for isla in todas:
    if all(peso(M.data.vertices[i], GI_MANO) >= 0.99 for i in isla):
        katana.update(isla)
        n_islas += 1
print("ISLAS", len(todas), "katana", n_islas, "islas,", len(katana), "verts")
if not katana:
    raise SystemExit("EQUIPO_ERROR no se encontro la katana (islas 100% hand_r)")

def copiar(o, nombre):
    c = o.copy(); c.data = o.data.copy(); c.name = nombre; c.data.name = nombre
    scn.collection.objects.link(c)
    return c

def dejar_solo(o, quedan):
    """Borra de o los vertices que no estan en quedan (indices del original)."""
    bm = bmesh.new(); bm.from_mesh(o.data); bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.index not in quedan], context="VERTS")
    bm.to_mesh(o.data); bm.free()

todos = set(range(len(M.data.vertices)))
cuerpo = copiar(M, "SKM_Filo_Cuerpo"); dejar_solo(cuerpo, todos - katana)
arma = copiar(M, "SKM_Arma_Katana"); dejar_solo(arma, katana)
print("CUERPO verts", len(cuerpo.data.vertices), "KATANA verts", len(arma.data.vertices))

# ---------------------------------------------------------------- PRUEBA: nodachi (la katana mas larga y ancha)
agarre = hueso("hand_r")[0]
pts = [v.co.copy() for v in arma.data.vertices]
punta = max(pts, key=lambda p: (p - agarre).length)
eje = (punta - agarre).normalized()
nodachi = copiar(arma, "SKM_Arma_Nodachi")
for v in nodachi.data.vertices:
    d = v.co - agarre
    a = d.dot(eje)
    perp = d - eje * a
    hoja = a > 0.22                      # del mango para arriba se agranda; el mango queda en la mano
    v.co = agarre + eje * (a if a <= 0.22 else 0.22 + (a - 0.22) * 1.3) + perp * (1.7 if hoja else 1.0)
print("NODACHI eje", tuple(round(x, 3) for x in eje), "largo katana", round((punta - agarre).length, 3))

# ---------------------------------------------------------------- color plano para las piezas nuevas: el de la hombrera
GI_UA, GI_CL = indice_grupo(M, "upperarm_l"), indice_grupo(M, "clavicle_l")
uv_metal = None
uvl = M.data.uv_layers.active
for pl in M.data.polygons:
    v = M.data.vertices[pl.vertices[0]]
    if 0.6 < peso(v, GI_UA) < 0.8 and 0.2 < peso(v, GI_CL) < 0.4:
        uv_metal = uvl.data[pl.loop_indices[0]].uv.copy()
        break
print("UV_METAL", uv_metal)

def pieza(nombre, bm, pesos_por_vertice):
    """Malla nueva rigida a huesos, con el material del cuerpo y un solo punto de UV (color plano)."""
    me = bpy.data.meshes.new(nombre)
    bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(nombre, me); scn.collection.objects.link(o)
    o.data.materials.append(M.data.materials[0])
    uv = me.uv_layers.new(name=uvl.name)
    for d in uv.data:
        d.uv = uv_metal if uv_metal else (0.5, 0.5)
    for i, ws in enumerate(pesos_por_vertice):
        for h, w in ws.items():
            g = o.vertex_groups.get(h) or o.vertex_groups.new(name=h)
            g.add([i], w, "REPLACE")
    sel([o])
    s = o.modifiers.new("Grosor", "SOLIDIFY"); s.thickness = 0.008; s.offset = 1.0
    bpy.ops.object.modifier_apply(modifier="Grosor")
    for p in o.data.polygons:
        p.use_smooth = True
    return o

# ---------------------------------------------------------------- PRUEBA: casco (media esfera sobre la cabeza)
cab = [v.co for v in cuerpo.data.vertices if peso(v, indice_grupo(cuerpo, "head")) >= 0.99]
clo = Vector([min(p[i] for p in cab) for i in range(3)])
chi = Vector([max(p[i] for p in cab) for i in range(3)])
cc = (clo + chi) * 0.5
cr = (chi - clo) * 0.5
print("CABEZA centro", tuple(round(x, 3) for x in cc), "medio", tuple(round(x, 3) for x in cr))
corte = -0.05                          # se queda la parte de arriba (un poco mas de la mitad)
bm = bmesh.new()
bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=16, radius=1.0)
bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < corte], context="VERTS")
for v in bm.verts:
    v.co = Vector((cc.x + v.co.x * cr.x * 1.12, cc.y + v.co.y * cr.y * 1.12, cc.z + cr.z * 0.18 + v.co.z * cr.z))
casco = pieza("SKM_Equipo_Casco", bm, [{"head": 1.0}] * len(bm.verts))

# ---------------------------------------------------------------- PRUEBA: grebas (tubos en las canillas)
def greba(lado, bm):
    # Ojo: en el FBX importado la cola de cada hueso no dice nada (Blender la inventa); la canilla va de la
    # cabeza de calf (rodilla) a la cabeza de foot (tobillo).
    rodilla, tobillo = hueso("calf_" + lado)[0], hueso("foot_" + lado)[0]
    gi = indice_grupo(cuerpo, "calf_" + lado)
    eje_p = (tobillo - rodilla).normalized()
    dist = []
    for v in cuerpo.data.vertices:
        if peso(v, gi) > 0.8:
            d = v.co - rodilla
            a = d.dot(eje_p)
            dist.append((d - eje_p * a).length)
    dist.sort()
    radio = (dist[int(len(dist) * 0.85)] if dist else 0.06) * 1.12
    a0, a1 = rodilla + (tobillo - rodilla) * 0.22, rodilla + (tobillo - rodilla) * 0.86
    largo = (a1 - a0).length
    antes = len(bm.verts)
    r = bmesh.ops.create_cone(bm, cap_ends=False, segments=24, radius1=radio, radius2=radio * 0.86, depth=largo)
    rot = Vector((0, 0, 1)).rotation_difference(eje_p).to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=Matrix.Translation((a0 + a1) * 0.5) @ rot, verts=r["verts"])
    print("GREBA", lado, "radio", round(radio, 3), "largo", round(largo, 3))
    return len(bm.verts) - antes
bm = bmesh.new()
nl = greba("l", bm)
nr = greba("r", bm)
grebas = pieza("SKM_Equipo_Grebas", bm, [{"calf_l": 1.0}] * nl + [{"calf_r": 1.0}] * nr)

# ---------------------------------------------------------------- vistas de control (un color por pieza)
nuevas = [cuerpo, arma, nodachi, casco, grebas]
for o in nuevas:
    md = o.modifiers.get("Armature") or o.modifiers.new("Armature", "ARMATURE")
    md.object = A
    o.parent = A
colores = {cuerpo: (0.6, 0.6, 0.62, 1), arma: (0.2, 0.5, 1, 1), nodachi: (1, 0.85, 0.1, 1), casco: (1, 0.2, 0.2, 1), grebas: (0.2, 0.9, 0.3, 1)}
for o, c in colores.items():
    o.color = c
M.hide_render = True
scn.render.engine = "BLENDER_WORKBENCH"
scn.display.shading.color_type = "OBJECT"
scn.display.shading.light = "STUDIO"
scn.render.resolution_x = 900; scn.render.resolution_y = 1100
cam_d = bpy.data.cameras.new("Cam"); cam_d.type = "ORTHO"; cam_d.ortho_scale = 2.1
cam = bpy.data.objects.new("Cam", cam_d); scn.collection.objects.link(cam); scn.camera = cam
centro = (lo + hi) * 0.5
for nombre, pos in (("vista_frente", Vector((0, -6, 0))), ("vista_lado", Vector((6, 0, 0)))):
    for o, visible in ((nodachi, nombre == "vista_lado"), (arma, nombre == "vista_frente")):
        o.hide_render = not visible      # de frente la katana, de lado la nodachi
    cam.location = centro + pos
    cam.rotation_euler = (centro - cam.location).to_track_quat("-Z", "Y").to_euler()
    scn.render.filepath = os.path.join(SALIDA, nombre + ".png")
    bpy.ops.render.render(write_still=True)
    print("VISTA", scn.render.filepath)
for o in nuevas:
    o.hide_render = False

# ---------------------------------------------------------------- exportar como rig.py (centimetros, escala 1)
bpy.data.objects.remove(M, do_unlink=True)
for o in list(scn.objects):
    if o.type == "MESH" and o not in nuevas:
        bpy.data.objects.remove(o, do_unlink=True)
scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01
sel([A] + nuevas, A)
A.scale = (100, 100, 100)
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
for o in nuevas:
    sel([A, o], A)
    ruta = os.path.join(SALIDA, o.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=ruta, use_selection=True, object_types={"ARMATURE", "MESH"},
                             add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False,
                             mesh_smooth_type="FACE", use_mesh_modifiers=False, use_tspace=False)
    print("EXPORT", ruta, "verts", len(o.data.vertices))
print("EQUIPO_FIN")
