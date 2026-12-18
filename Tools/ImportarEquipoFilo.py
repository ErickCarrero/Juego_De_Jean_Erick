# Importa el equipo de Filo que arma Arte/Filo/equipo.py (Arte/Filo/Equipo/*.fbx) como Skeletal Meshes con el
# esqueleto del maniqui y el material horneado M_Filo, en /Game/Personajes/Filo/Equipo.
# SKM_Filo (el cuerpo con la katana pegada) no se toca: si algo sale mal, el juego sigue usando esa.
#   UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=<ruta completa>/Tools/ImportarEquipoFilo.py
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = os.path.join(PROYECTO, "Arte", "Filo", "Equipo")
DESTINO = "/Game/Personajes/Filo/Equipo"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MALLAS = ["SKM_Filo_Cuerpo", "SKM_Arma_Katana", "SKM_Arma_Nodachi", "SKM_Equipo_Casco", "SKM_Equipo_Grebas"]

veta=unreal.SystemLibrary.get_command_line().find("-EquipoVeta")>=0
if veta:
    MALLAS=["SKM_Veta_Sode","SKM_Veta_Coraza","SKM_Veta_Aguijon"]
arsenal="-ArsenalVeta" in unreal.SystemLibrary.get_command_line()
if arsenal:
    veta=True
    MALLAS=["SKM_Veta_"+p for p in ("Guantes","Centinela","Nahra","Colmillo","Grebas")]

unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
material = unreal.load_asset("/Game/Personajes/Filo/M_Filo")
fisica = unreal.load_asset("/Game/Characters/Mannequins/Rigs/PA_Mannequin")

MEL = unreal.MaterialEditingLibrary

def crear_material(nombre, color, metal, rug, emis):
    ruta = f"{DESTINO}/M_Veta_{nombre}"
    if unreal.EditorAssetLibrary.does_asset_exist(ruta):
        return unreal.load_asset(ruta)
    m = herramientas.create_asset(f"M_Veta_{nombre}", DESTINO, unreal.Material, unreal.MaterialFactoryNew())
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

if veta:
    paleta = [crear_material("Laca",(.19,.012,.025),.41,.39,.13),
              crear_material("Cobre",(.88,.39,.065),.71,.32,.26),
              crear_material("Jade",(.018,.65,.65),.52,.3,1.25)]

if arsenal:
    quitina=crear_material("Quitina",(.075,.019,.04),.09,.53,0)
    veneno=crear_material("Veneno",(.32,.72,.035),.16,.27,.95)
    hierro=crear_material("Hierro",(.095,.132,.19),.66,.36,0)
    tintes={"Grebas":[hierro,paleta[1],paleta[0]],"Guantes":[hierro,paleta[1],paleta[2]],"Centinela":[hierro,paleta[1],paleta[0]],
            "Nahra":[quitina,paleta[1],veneno],"Colmillo":[veneno]}

def opciones():
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("import_animations", False)
    o.set_editor_property("create_physics_asset", False)
    o.set_editor_property("skeleton", unreal.load_asset(ESQUELETO))
    sk = o.get_editor_property("skeletal_mesh_import_data")
    sk.set_editor_property("import_morph_targets", False)
    sk.set_editor_property("update_skeleton_reference_pose", False)
    sk.set_editor_property("use_t0_as_ref_pose", False)
    return o

for nombre in MALLAS:
    fbx = os.path.join(CARPETA, nombre + ".fbx")
    if not os.path.exists(fbx):
        unreal.log_error(f"EQUIPO_ERROR falta {fbx} (corre Arte/Filo/equipo.py en Blender)")
        continue
    ruta = f"{DESTINO}/{nombre}"
    if not veta and EAL.does_asset_exist(ruta):
        EAL.delete_asset(ruta)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", fbx)
    t.set_editor_property("destination_path", DESTINO)
    t.set_editor_property("destination_name", nombre)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", opciones())
    herramientas.import_asset_tasks([t])
    malla = unreal.load_asset(ruta)
    if not malla:
        unreal.log_error(f"EQUIPO_ERROR no se importo {nombre}")
        continue
    # Ranuras nuevas con M_Filo (cambiar las que devuelve get_editor_property no se guarda; ver ImportarFilo.py).
    malla.modify()
    malla.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=material, material_slot_name=r.get_editor_property("material_slot_name"))
                                            for r in malla.get_editor_property("materials")])
    if veta:
        colores=paleta if nombre!="SKM_Veta_Aguijon" else [paleta[2]]
        if arsenal:colores=tintes[nombre.removeprefix("SKM_Veta_")]
        slots=malla.get_editor_property("materials")
        unreal.log(f"VETA_SLOTS {nombre} {len(slots)}")
        malla.set_editor_property("materials",[unreal.SkeletalMaterial(material_interface=colores[i%len(colores)],material_slot_name=r.get_editor_property("material_slot_name")) for i,r in enumerate(slots)])
    if nombre == "SKM_Filo_Cuerpo" and fisica:
        malla.set_editor_property("physics_asset", fisica)
    EAL.save_loaded_asset(malla, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"EQUIPO_IMPORT {nombre} origen={b.origin} medio={b.box_extent}")
unreal.log("EQUIPO_IMPORT_FIN")
