# Mallas para los efectos de Filo (en centimetros):
#  SM_Tajo: media luna de un corte. Arco en el plano XY, abombado hacia +X, U a lo largo (0 cola -> 1 punta), V de lado a lado.
#  SM_Espadita: katana chica apuntando a +X (para la burbuja del Circulo).
#  SM_Anillo: anillo plano de radio 100 (U alrededor, V de adentro hacia afuera).
# blender -b -P vfx.py -- carpeta
import bpy, bmesh, sys, os, math

OUT = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scn = bpy.context.scene
scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01

def objeto(nombre, bm):
    me = bpy.data.meshes.new(nombre)
    bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(nombre, me)
    scn.collection.objects.link(o)
    return o

def exportar(o):
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, o.name + ".fbx"), use_selection=True, object_types={"MESH"},
                             mesh_smooth_type="FACE", add_leaf_bones=False)

# ---------------------------------------------------------------- media luna
def tajo():
    bm = bmesh.new(); uv = bm.loops.layers.uv.new()
    R = 100.0; n = 48; a0, a1 = math.radians(-70), math.radians(70)
    filas = []
    for i in range(n + 1):
        t = i / n
        a = a0 + (a1 - a0) * t
        ancho = 26.0 * (math.sin(math.pi * min(1.0, t * 1.15)) ** 0.6) * (0.35 + 0.65 * t) + 0.5
        afuera = (R * math.cos(a), R * math.sin(a), 0)
        adentro = ((R - ancho) * math.cos(a), (R - ancho) * math.sin(a), 0)
        filas.append((bm.verts.new(adentro), bm.verts.new(afuera), t))
    for i in range(n):
        a, b = filas[i], filas[i + 1]
        f = bm.faces.new((a[0], b[0], b[1], a[1]))
        for lp in f.loops:
            v = lp.vert
            for fila in (a, b):
                if v is fila[0]:
                    lp[uv].uv = (fila[2], 0.0)
                elif v is fila[1]:
                    lp[uv].uv = (fila[2], 1.0)
    return objeto("SM_Tajo", bm)

# ---------------------------------------------------------------- espadita
def espadita():
    bm = bmesh.new(); uv = bm.loops.layers.uv.new()
    def caja(x0, x1, y, z):
        vs = [bm.verts.new((x, sy * y, sz * z)) for x in (x0, x1) for sy in (-1, 1) for sz in (-1, 1)]
        idx = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
        for c in idx:
            bm.faces.new([vs[k] for k in c])
    # hoja: de 0 a 56 cm, se afina hasta la punta
    n = 10
    filas = []
    for i in range(n + 1):
        t = i / n
        x = 56.0 * t
        w = 2.4 * (1 - 0.45 * t) if t < 0.9 else 2.4 * 0.55 * (1 - (t - 0.9) / 0.1) + 0.05
        cur = -2.0 * t * t
        filas.append([bm.verts.new((x, cur - w, 0.35)), bm.verts.new((x, cur + w, 0)), bm.verts.new((x, cur - w, -0.35))])
    for i in range(n):
        a, b = filas[i], filas[i + 1]
        bm.faces.new((a[0], b[0], b[1], a[1]))
        bm.faces.new((a[1], b[1], b[2], a[2]))
        bm.faces.new((a[2], b[2], b[0], a[0]))
    caja(-1.0, 0.0, 3.6, 3.6)        # tsuba
    caja(-13.0, -1.0, 1.1, 1.3)      # mango
    for f in bm.faces:
        for lp in f.loops:
            lp[uv].uv = (0.5, 0.5)
    return objeto("SM_Espadita", bm)

# ---------------------------------------------------------------- anillo
def anillo():
    bm = bmesh.new(); uv = bm.loops.layers.uv.new()
    n = 128; R0, R1 = 90.0, 100.0
    filas = []
    for i in range(n + 1):
        a = 2 * math.pi * i / n
        filas.append((bm.verts.new((R0 * math.cos(a), R0 * math.sin(a), 0)), bm.verts.new((R1 * math.cos(a), R1 * math.sin(a), 0)), i / n))
    for i in range(n):
        a, b = filas[i], filas[i + 1]
        f = bm.faces.new((a[0], a[1], b[1], b[0]))
        for lp in f.loops:
            v = lp.vert
            for fila in (a, b):
                if v is fila[0]:
                    lp[uv].uv = (fila[2], 0.0)
                elif v is fila[1]:
                    lp[uv].uv = (fila[2], 1.0)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.001)
    return objeto("SM_Anillo", bm)

for o in (tajo(), espadita(), anillo()):
    exportar(o)
    print("VFX_OK", o.name, len(o.data.vertices))
