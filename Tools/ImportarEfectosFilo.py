# Importa las animaciones de katana de Filo (Arte/Filo/Anims) sobre el esqueleto del maniqui
# y las mallas de los efectos (Arte/Filo/Efectos), y crea sus materiales:
#   M_Filo_Tajo      media luna de luz que se dibuja de la cola a la punta (parametros Avance, Fuerza, Color)
#   M_Filo_Brillo    brillo plano aditivo (espaditas y anillo; parametros Fuerza, Color)
#   M_Filo_Niebla    humo translucido de bordes suaves (parametros Fuerza, Color)
# UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=Tools/ImportarEfectosFilo.py
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
ARTE = os.path.join(PROYECTO, "Arte", "Filo")
DESTINO = "/Game/Personajes/Filo"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
ANIMS = ["Filo_Corte1", "Filo_Corte2", "Filo_Corte3", "Filo_Paso", "Filo_CirculoCarga", "Filo_CirculoFinal", "Filo_Guardia",
         "Filo_Idle", "Filo_Caminar", "Filo_Correr", "Filo_Saltar", "Filo_DobleSalto", "Filo_Caer", "Filo_Aterrizar"]
MALLAS = ["SM_Tajo", "SM_Espadita", "SM_Anillo"]
COMPRESION = [
    ("bone_compression_settings", "/Engine/Animation/DefaultAnimBoneCompressionSettings"),
    ("curve_compression_settings", "/Engine/Animation/DefaultAnimCurveCompressionSettings"),
    ("variable_frame_stripping_settings", "/Engine/Animation/DefaultVariableFrameStrippingSettings"),
]

unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

def borrar(ruta):
    if EAL.does_asset_exist(ruta):
        EAL.delete_asset(ruta)

# ---------------------------------------------------------------- animaciones
esqueleto = unreal.load_asset(ESQUELETO)
for nombre in ANIMS:
    borrar(f"{DESTINO}/Anims/{nombre}")
    op = unreal.FbxImportUI()
    op.set_editor_property("import_mesh", False)
    op.set_editor_property("import_as_skeletal", True)
    op.set_editor_property("import_animations", True)
    op.set_editor_property("import_materials", False)
    op.set_editor_property("import_textures", False)
    op.set_editor_property("automated_import_should_detect_type", False)
    op.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    op.set_editor_property("original_import_type", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    op.set_editor_property("skeleton", esqueleto)
    ad = op.get_editor_property("anim_sequence_import_data")
    ad.set_editor_property("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    ad.set_editor_property("remove_redundant_keys", False)
    ad.set_editor_property("import_custom_attribute", False)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(ARTE, "Anims", nombre + ".fbx"))
    t.set_editor_property("destination_path", f"{DESTINO}/Anims")
    t.set_editor_property("destination_name", nombre)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", op)
    herramientas.import_asset_tasks([t])
    rutas = list(t.get_editor_property("imported_object_paths"))
    seq = None
    for r in rutas:
        a = unreal.load_asset(r)
        if isinstance(a, unreal.AnimSequence):
            seq = a
    if seq is None:
        unreal.log_error(f"FILO_ANIM_ERROR {nombre} {rutas}")
        continue
    # sin movimiento de raiz: el codigo mueve al personaje
    seq.set_editor_property("enable_root_motion", False)
    # al reimportar, Unreal a veces deja la animacion sin ajustes de compresion (y no se puede tocar)
    for prop, ruta in COMPRESION:
        if seq.get_editor_property(prop) is None:
            seq.set_editor_property(prop, unreal.load_asset(ruta))
    EAL.save_loaded_asset(seq)
    unreal.log(f"FILO_ANIM {nombre} {seq.get_path_name()} {seq.get_play_length():.2f}s")

# ---------------------------------------------------------------- mallas de efectos
for nombre in MALLAS:
    borrar(f"{DESTINO}/Efectos/{nombre}")
    op = unreal.FbxImportUI()
    op.set_editor_property("import_mesh", True)
    op.set_editor_property("import_as_skeletal", False)
    op.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    op.set_editor_property("import_materials", False)
    op.set_editor_property("import_textures", False)
    op.set_editor_property("import_animations", False)
    sm = op.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("auto_generate_collision", False)
    sm.set_editor_property("generate_lightmap_u_vs", False)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(ARTE, "Efectos", nombre + ".fbx"))
    t.set_editor_property("destination_path", f"{DESTINO}/Efectos")
    t.set_editor_property("destination_name", nombre)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", op)
    herramientas.import_asset_tasks([t])
    m = unreal.load_asset(f"{DESTINO}/Efectos/{nombre}")
    if m:
        unreal.log(f"FILO_MALLA {nombre} {m.get_bounds().box_extent}")
    else:
        unreal.log_error(f"FILO_MALLA_ERROR {nombre}")

# ---------------------------------------------------------------- materiales
def nuevo_material(nombre, mezcla, dos_caras=True):
    ruta = f"{DESTINO}/Efectos/{nombre}"
    borrar(ruta)
    m = herramientas.create_asset(nombre, f"{DESTINO}/Efectos", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", mezcla)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", dos_caras)
    return m

def expr(m, clase, x, y):
    return MEL.create_material_expression(m, clase, x, y)

def escalar(m, nombre, valor, x, y):
    e = expr(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", nombre)
    e.set_editor_property("default_value", valor)
    return e

def vector(m, nombre, color, x, y):
    e = expr(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", nombre)
    e.set_editor_property("default_value", unreal.LinearColor(*color))
    return e

def constante(m, v, x, y):
    e = expr(m, unreal.MaterialExpressionConstant, x, y)
    e.set_editor_property("r", v)
    return e

def mascara(m, entrada, canal, x, y):
    e = expr(m, unreal.MaterialExpressionComponentMask, x, y)
    e.set_editor_property("r", canal == "r")
    e.set_editor_property("g", canal == "g")
    e.set_editor_property("b", False)
    e.set_editor_property("a", False)
    MEL.connect_material_expressions(entrada, "", e, "")
    return e

def op2(m, clase, a, b, x, y, sa="", sb=""):
    e = expr(m, clase, x, y)
    MEL.connect_material_expressions(a, sa, e, "A")
    MEL.connect_material_expressions(b, sb, e, "B")
    return e

def sat(m, a, x, y):
    e = expr(m, unreal.MaterialExpressionSaturate, x, y)
    MEL.connect_material_expressions(a, "", e, "")
    return e

def potencia(m, a, exp_, x, y):
    e = expr(m, unreal.MaterialExpressionPower, x, y)
    MEL.connect_material_expressions(a, "", e, "Base")
    MEL.connect_material_expressions(constante(m, exp_, x - 150, y + 60), "", e, "Exponent")
    return e

Mul = unreal.MaterialExpressionMultiply
Add = unreal.MaterialExpressionAdd
Sub = unreal.MaterialExpressionSubtract

def guardar(m):
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m)
    unreal.log(f"FILO_MATERIAL {m.get_name()}")

# --- Tajo: U = a lo largo (0 cola, 1 punta), V = de adentro (0) al filo (1).
# La cabeza del tajo esta en U = Avance; detras deja una estela que se apaga. Brilla mas en el filo.
m = nuevo_material("M_Filo_Tajo", unreal.BlendMode.BLEND_ADDITIVE)
uv = expr(m, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
u = mascara(m, uv, "r", -1250, -60)
v = mascara(m, uv, "g", -1250, 120)
avance = escalar(m, "Avance", 1.0, -1400, -250)
fuerza = escalar(m, "Fuerza", 1.0, -400, 300)
color = vector(m, "Color", (0.55, 0.85, 1.0, 1.0), -400, 150)
dif = op2(m, Sub, avance, u, -1050, -150)                       # cuanto atras de la cabeza
frente = sat(m, op2(m, Mul, dif, constante(m, 10.0, -1050, -40), -900, -150), -760, -150)
estela = sat(m, op2(m, Sub, constante(m, 1.0, -1050, -300), op2(m, Mul, dif, constante(m, 1.6, -1050, -360), -900, -300), -760, -300), -620, -300)
estela = potencia(m, estela, 1.6, -480, -300)
largo = sat(m, op2(m, Mul, u, constante(m, 4.0, -1050, 40), -900, 40), -760, 40)   # la cola nace fina
filo = potencia(m, v, 3.0, -1050, 160)
cuerpo = op2(m, Mul, potencia(m, v, 1.2, -1050, 300), constante(m, 0.35, -900, 360), -800, 300)
borde = op2(m, Add, op2(m, Mul, filo, constante(m, 1.6, -900, 220), -800, 160), cuerpo, -650, 200)
borde = op2(m, Mul, borde, sat(m, op2(m, Mul, op2(m, Sub, constante(m, 1.02, -650, 560), v, -500, 560), constante(m, 25.0, -650, 620), -380, 560), -250, 560), -250, 200)
masc = op2(m, Mul, op2(m, Mul, frente, estela, -500, -200), op2(m, Mul, largo, borde, -400, 60), -300, -60)
final = op2(m, Mul, op2(m, Mul, masc, fuerza, -180, 0), color, -60, 80)
MEL.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
guardar(m)

# --- Brillo plano (espaditas, anillo del circulo).
m = nuevo_material("M_Filo_Brillo", unreal.BlendMode.BLEND_ADDITIVE)
fuerza = escalar(m, "Fuerza", 1.0, -500, 100)
color = vector(m, "Color", (0.55, 0.85, 1.0, 1.0), -500, -50)
fr = expr(m, unreal.MaterialExpressionFresnel, -500, 250)
fr.set_editor_property("exponent", 2.0)
fr.set_editor_property("base_reflect_fraction", 0.35)
final = op2(m, Mul, op2(m, Mul, color, fuerza, -300, 0), op2(m, Add, fr, constante(m, 0.6, -400, 350), -300, 250), -120, 60)
MEL.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
guardar(m)

# --- Niebla: esferas de humo con borde suave (de frente es espeso, en el borde se desvanece).
m = nuevo_material("M_Filo_Niebla", unreal.BlendMode.BLEND_TRANSLUCENT, dos_caras=False)
fuerza = escalar(m, "Fuerza", 1.0, -500, 200)
color = vector(m, "Color", (0.09, 0.09, 0.12, 1.0), -500, -50)
MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
fr = expr(m, unreal.MaterialExpressionFresnel, -700, 350)
fr.set_editor_property("exponent", 1.5)
fr.set_editor_property("base_reflect_fraction", 0.0)
suave = expr(m, unreal.MaterialExpressionOneMinus, -550, 350)
MEL.connect_material_expressions(fr, "", suave, "")
suave = potencia(m, suave, 1.8, -400, 350)
opac = op2(m, Mul, suave, fuerza, -200, 250)
MEL.connect_material_property(opac, "", unreal.MaterialProperty.MP_OPACITY)
guardar(m)

unreal.log("FILO_EFECTOS_FIN")
