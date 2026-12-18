import unreal as u
from pathlib import Path
import json
folder=Path(globals().get('directorio_fuente', Path(__file__).resolve().parent))
target='/Game/Personajes/Eclipse'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def save(o):
 if not lib.save_loaded_asset(o,only_if_is_dirty=False):raise RuntimeError(str(o))
def load(f,op=None):
 task=u.AssetImportTask();task.filename=str(folder/f);task.destination_path=target
 task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False
 if op:task.options=op
 tools.import_asset_tasks([task])
 paths=list(task.imported_object_paths)
 if not paths:raise RuntimeError(f)
 return u.load_asset(paths[0])
dest='/Game/Personajes/Eclipse/M_Eclipse'
target='/Game/Personajes/Eclipse'
mat=lib.load_asset(dest) if lib.does_asset_exist(dest) else tools.create_asset('M_Eclipse',target,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('two_sided',True)
mel.delete_all_material_expressions(mat)
for j,k in enumerate(['Color','Luz','Normal','ORM']):
 tex=load('T_Eclipse_'+k+'.png')
 if k=='Normal':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
 if k=='ORM':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 tex.set_editor_property('srgb',k in ('Color','Luz'));save(tex)
 node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-730,j*280)
 node.set_editor_property('texture',tex)
 node.set_editor_property('sampler_type',{'Normal':u.MaterialSamplerType.SAMPLERTYPE_NORMAL,'ORM':u.MaterialSamplerType.SAMPLERTYPE_MASKS}.get(k,u.MaterialSamplerType.SAMPLERTYPE_COLOR))
 if k=='ORM':
  mel.connect_material_property(node,'R',u.MaterialProperty.MP_AMBIENT_OCCLUSION);mel.connect_material_property(node,'G',u.MaterialProperty.MP_ROUGHNESS);mel.connect_material_property(node,'B',u.MaterialProperty.MP_METALLIC)
 elif k=='Luz':
  mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-320,280);mul.set_editor_property('const_b',5.0)
  mel.connect_material_expressions(node,'RGB',mul,'A');mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 else:mel.connect_material_property(node,'RGB',u.MaterialProperty.MP_NORMAL if k=='Normal' else u.MaterialProperty.MP_BASE_COLOR)
mel.recompile_material(mat);save(mat)
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = str(folder)
DESTINO = "/Game/Personajes/Eclipse"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MALLAS = ["SKM_Eclipse"]
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
material = unreal.load_asset("/Game/Personajes/Eclipse/M_Eclipse")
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
    sk.set_editor_property("import_morph_targets", False)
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
    if nombre == "SKM_Eclipse" and fisica:
        malla.set_editor_property("physics_asset", fisica)
    EAL.save_loaded_asset(malla, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"EQUIPO_IMPORT {nombre} origen={b.origin} medio={b.box_extent}")
unreal.log("EQUIPO_IMPORT_FIN")
