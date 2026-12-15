# Importa el modelo de Filo (Arte/Filo/SKM_Filo.fbx) como SkeletalMesh con el esqueleto del maniqui
# y le pone el material M_Filo con las texturas horneadas en Blender (Arte/Filo/Texturas).
# UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=Tools/ImportarFilo.py
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
FBX = os.path.join(PROYECTO, "Arte", "Filo", "SKM_Filo.fbx")
DESTINO = "/Game/Personajes/Filo"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"

# Usar el importador FBX clasico (permite elegir el esqueleto).
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")

# nombre: (color, metalico, rugosidad, emisivo)
MATERIALES = {
    "TelaNegra":   ((0.018, 0.017, 0.021), 0.0, 0.85, 0.0),
    "TelaGris":    ((0.035, 0.033, 0.040), 0.0, 0.85, 0.0),
    "TelaRoja":    ((0.22, 0.012, 0.012), 0.0, 0.75, 0.0),
    "CueroOscuro": ((0.03, 0.02, 0.015), 0.0, 0.55, 0.0),
    "Cuero":       ((0.085, 0.042, 0.018), 0.0, 0.5, 0.0),
    "Negro":       ((0.008, 0.007, 0.009), 0.0, 0.6, 0.0),
    "Mascara":     ((0.80, 0.77, 0.71), 0.0, 0.42, 0.0),
    "OjoRojo":     ((1.0, 0.05, 0.02), 0.0, 0.3, 40.0),
    "FiloRojo":    ((1.0, 0.1, 0.05), 0.0, 0.3, 15.0),
    "PinturaRoja": ((0.45, 0.02, 0.02), 0.0, 0.45, 0.0),
    "Diente":      ((0.85, 0.8, 0.7), 0.0, 0.35, 0.0),
    "Pelo":        ((0.012, 0.011, 0.014), 0.0, 0.38, 0.0),
    "MetalOscuro": ((0.05, 0.05, 0.058), 1.0, 0.36, 0.0),
    "Ornamento":   ((0.62, 0.42, 0.18), 1.0, 0.3, 0.0),
    "Acero":       ((0.62, 0.64, 0.67), 1.0, 0.16, 0.0),
    "Laca":        ((0.02, 0.018, 0.02), 0.0, 0.15, 0.0),
}

herramientas = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary

def crear_material(nombre, color, metal, rug, emis):
    ruta = f"{DESTINO}/M_Filo_{nombre}"
    if unreal.EditorAssetLibrary.does_asset_exist(ruta):
        unreal.EditorAssetLibrary.delete_asset(ruta)
    m = herramientas.create_asset(f"M_Filo_{nombre}", DESTINO, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_skeletal_mesh", True)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1))
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    me = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 150)
    me.set_editor_property("r", metal)
    MEL.connect_material_property(me, "", unreal.MaterialProperty.MP_METALLIC)
    # rugosidad con una variacion suave de ruido para que no se vea plano
    ru = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -400, 250)
    ru.set_editor_property("r", rug)
    MEL.connect_material_property(ru, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if emis > 0:
        e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 350)
        e.set_editor_property("constant", unreal.LinearColor(color[0] * emis, color[1] * emis, color[2] * emis, 1))
        MEL.connect_material_property(e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m

# ---------------------------------------------------------------- texturas horneadas en Blender -> material M_Filo
CARPETA_TEX = os.path.join(PROYECTO, "Arte", "Filo", "Texturas")
def importar_textura(nombre, datos=False, normal=False):
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(CARPETA_TEX, nombre + ".png"))
    t.set_editor_property("destination_path", DESTINO)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", False)
    herramientas.import_asset_tasks([t])
    tx = unreal.load_asset(f"{DESTINO}/{nombre}")
    if normal:
        tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tx.set_editor_property("flip_green_channel", True)  # Blender hornea normales estilo OpenGL
        tx.set_editor_property("srgb", False)
    elif datos:
        tx.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tx.set_editor_property("srgb", False)
    unreal.EditorAssetLibrary.save_loaded_asset(tx)
    return tx

def material_horneado():
    ruta = f"{DESTINO}/M_Filo"
    if unreal.EditorAssetLibrary.does_asset_exist(ruta):
        unreal.EditorAssetLibrary.delete_asset(ruta)
    m = herramientas.create_asset("M_Filo", DESTINO, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_skeletal_mesh", True)
    def muestra(tx, y, tipo):
        n = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSample, -500, y)
        n.set_editor_property("texture", tx)
        n.set_editor_property("sampler_type", tipo)
        return n
    col = muestra(importar_textura("T_Filo_Color"), -300, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    MEL.connect_material_property(col, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    rug = muestra(importar_textura("T_Filo_Rugosidad", datos=True), 0, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    MEL.connect_material_property(rug, "R", unreal.MaterialProperty.MP_ROUGHNESS)
    met = muestra(importar_textura("T_Filo_Metalico", datos=True), 200, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    MEL.connect_material_property(met, "R", unreal.MaterialProperty.MP_METALLIC)
    nor = muestra(importar_textura("T_Filo_Normal", normal=True), 400, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MEL.connect_material_property(nor, "RGB", unreal.MaterialProperty.MP_NORMAL)
    ao = muestra(importar_textura("T_Filo_AO", datos=True), 600, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    MEL.connect_material_property(ao, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    emi = muestra(importar_textura("T_Filo_Emisivo"), 800, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 800)
    k = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -350, 900)
    k.set_editor_property("r", 25.0)
    MEL.connect_material_expressions(emi, "RGB", mul, "A")
    MEL.connect_material_expressions(k, "", mul, "B")
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m

def poner_material(malla, mat):
    # Ojo: cambiar el campo de cada ranura que devuelve get_editor_property no se guarda (la malla se quedaba
    # con las ranuras vacias y en el juego salia gris). Hay que armar ranuras nuevas y guardar a la fuerza.
    malla.modify()
    nuevas = []
    for r in malla.get_editor_property("materials"):
        nombre = r.get_editor_property("material_slot_name")
        nuevas.append(unreal.SkeletalMaterial(material_interface=mat, material_slot_name=nombre))
        unreal.log(f"FILO_RANURA {nombre}")
    malla.set_editor_property("materials", nuevas)
    unreal.EditorAssetLibrary.save_loaded_asset(malla, only_if_is_dirty=False)
    if any(r.get_editor_property("material_interface") is None for r in malla.get_editor_property("materials")):
        unreal.log_error("FILO_ERROR la malla quedo sin material")

# ---------------------------------------------------------------- importar la malla
opciones = unreal.FbxImportUI()
opciones.set_editor_property("import_mesh", True)
opciones.set_editor_property("import_as_skeletal", True)
opciones.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
opciones.set_editor_property("import_materials", False)
opciones.set_editor_property("import_textures", False)
opciones.set_editor_property("import_animations", False)
opciones.set_editor_property("create_physics_asset", False)
opciones.set_editor_property("skeleton", unreal.load_asset(ESQUELETO))
sk = opciones.get_editor_property("skeletal_mesh_import_data")
sk.set_editor_property("import_morph_targets", False)
sk.set_editor_property("update_skeleton_reference_pose", False)
sk.set_editor_property("use_t0_as_ref_pose", False)

# borrar la malla vieja: si no, Unreal conserva su esqueleto de referencia anterior al reimportar
if unreal.EditorAssetLibrary.does_asset_exist(f"{DESTINO}/SKM_Filo"):
    unreal.EditorAssetLibrary.delete_asset(f"{DESTINO}/SKM_Filo")
tarea = unreal.AssetImportTask()
tarea.set_editor_property("filename", FBX)
tarea.set_editor_property("destination_path", DESTINO)
tarea.set_editor_property("destination_name", "SKM_Filo")
tarea.set_editor_property("automated", True)
tarea.set_editor_property("replace_existing", True)
tarea.set_editor_property("save", True)
tarea.set_editor_property("options", opciones)
herramientas.import_asset_tasks([tarea])
unreal.log("FILO_IMPORT " + str(list(tarea.get_editor_property("imported_object_paths"))))

malla = unreal.load_asset(f"{DESTINO}/SKM_Filo")
if not malla:
    unreal.log_error("FILO_ERROR no se importo la malla")
else:
    # el arma de fisica del maniqui sirve para colisiones de la capsula/ragdoll
    fis = unreal.load_asset("/Game/Characters/Mannequins/Rigs/PA_Mannequin")
    if fis:
        malla.set_editor_property("physics_asset", fis)
    # El material y las texturas que ya estan se reusan tal cual (FILO_MATERIAL_NUEVO=1 los vuelve a armar desde los PNG).
    mat = unreal.load_asset(f"{DESTINO}/M_Filo")
    if not mat or os.environ.get("FILO_MATERIAL_NUEVO"):
        mat = material_horneado()
    poner_material(malla, mat)
    # los huesos nuevos (bufanda, cinta, pelo) se agregan al esqueleto compartido: hay que guardarlo
    esq = unreal.load_asset(ESQUELETO)
    nombres = []
    try:
        opc = unreal.AnimPoseEvaluationOptions()
        opc.set_editor_property("optional_skeletal_mesh", malla)
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(unreal.load_asset("/Game/Personajes/Filo/Anims/Filo_Idle"), 0.0, opc)
        nombres = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(pose)]
    except Exception as e:
        unreal.log_warning(f"FILO_HUESOS no se pudieron leer: {e}")
    unreal.log(f"FILO_HUESOS_ESQUELETO {len(nombres)} cadenas={[n for n in nombres if n.split('_')[0] in ('bufanda', 'cinta', 'pelo')]}")
    unreal.EditorAssetLibrary.save_loaded_asset(esq, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"FILO_BOUNDS {b.box_extent}")
    unreal.EditorAssetLibrary.save_loaded_asset(malla, only_if_is_dirty=False)
unreal.log("FILO_FIN")
