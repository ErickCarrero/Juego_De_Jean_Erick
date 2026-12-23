"""Importa la malla de Archer con los huesos de tela de Capa.py. No toca sonidos ni otros recursos."""
from pathlib import Path
folder=Path(__file__).resolve().parent
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = str(folder)
DESTINO = "/Game/Personajes/Eclipse"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MALLAS = ["SKM_EclipseViento"]
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
material = unreal.load_asset("/Game/Personajes/Comun/MI_Archer")
fisica = unreal.load_asset("/Game/Characters/Mannequins/Rigs/PA_Mannequin")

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
    sk.set_editor_property("import_morph_targets", True)
    sk.set_editor_property("update_skeleton_reference_pose", False)
    sk.set_editor_property("use_t0_as_ref_pose", False)
    return o

for nombre in MALLAS:
    fbx = os.path.join(CARPETA, nombre + ".fbx")
    if not os.path.exists(fbx):
        unreal.log_error(f"EQUIPO_ERROR falta {fbx} (corre Arte/Eclipse/Eclipse.py en Blender)")
        continue
    ruta = f"{DESTINO}/{nombre}"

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
    # Ranuras nuevas con M_Eclipse (cambiar las que devuelve get_editor_property no se guarda; ver ImportarFilo.py).
    malla.modify()
    malla.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=material, material_slot_name=r.get_editor_property("material_slot_name"))
                                            for r in malla.get_editor_property("materials")])
    if nombre == "SKM_EclipseViento" and fisica:
        malla.set_editor_property("physics_asset", fisica)
    EAL.save_loaded_asset(malla, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"EQUIPO_IMPORT {nombre} origen={b.origin} medio={b.box_extent}")
unreal.log("EQUIPO_IMPORT_FIN")

malla=unreal.load_asset('/Game/Personajes/Eclipse/SKM_EclipseViento')
assert malla and len(malla.get_editor_property('materials'))==1 and material
unreal.log('CAPA_LOD %s'%unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).get_lod_count(malla))
assert EAL.save_asset(ESQUELETO, only_if_is_dirty=False)
unreal.log("CAPA_IMPORT_OK")
