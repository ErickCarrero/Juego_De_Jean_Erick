import unreal as u
from pathlib import Path
import json
folder=Path(__file__).resolve().parent
target='/Game/Distrito/Forja'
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
dest='/Game/Personajes/Siro/M_Umbral'
target='/Game/Personajes/Siro'
mat=lib.load_asset(dest) if lib.does_asset_exist(dest) else tools.create_asset('M_Umbral',target,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('two_sided',True)
mel.delete_all_material_expressions(mat)
for j,k in enumerate(['Color','Luz','Normal','ORM']):
 tex=load('T_Umbral_'+k+'.png')
 if k=='Normal':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
 if k=='ORM':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 tex.set_editor_property('srgb',k in ('Color','Luz'));save(tex)
 node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-730,j*280)
 node.set_editor_property('texture',tex)
 node.set_editor_property('sampler_type',{'Normal':u.MaterialSamplerType.SAMPLERTYPE_NORMAL,'ORM':u.MaterialSamplerType.SAMPLERTYPE_MASKS}.get(k,u.MaterialSamplerType.SAMPLERTYPE_COLOR))
 if k=='ORM':
  mel.connect_material_property(node,'G',u.MaterialProperty.MP_ROUGHNESS);mel.connect_material_property(node,'B',u.MaterialProperty.MP_METALLIC)
 elif k=='Luz':
  mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-320,280);mul.set_editor_property('const_b',5.0)
  mel.connect_material_expressions(node,'RGB',mul,'A');mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 else:mel.connect_material_property(node,'RGB',u.MaterialProperty.MP_NORMAL if k=='Normal' else u.MaterialProperty.MP_BASE_COLOR)
mel.recompile_material(mat);save(mat)
target='/Game/Distrito/Forja'
for name,(tris,size) in json.loads((folder/'Mallas.json').read_text()).items():
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 mesh=load(name+'.fbx',op)
 mesh.set_material(0,mat)
 b=mesh.get_bounds()
 u.log('DISTRITO '+name+' '+str(b.origin)+' '+str(b.box_extent))
 assert all(abs(a*2-d)<1.5 for a,d in zip([b.box_extent.x,b.box_extent.y,b.box_extent.z],size)),name
 save(mesh)
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = os.path.join(PROYECTO, "Arte", "Umbral")
DESTINO = "/Game/Personajes/Siro"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MALLAS = ["SKM_Umbral"]
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
material = unreal.load_asset("/Game/Personajes/Siro/M_Umbral")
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
        unreal.log_error(f"EQUIPO_ERROR falta {fbx} (corre Arte/Filo/equipo.py en Blender)")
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
    # Ranuras nuevas con M_Filo (cambiar las que devuelve get_editor_property no se guarda; ver ImportarFilo.py).
    malla.modify()
    malla.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=material, material_slot_name=r.get_editor_property("material_slot_name"))
                                            for r in malla.get_editor_property("materials")])
    if nombre == "SKM_Umbral" and fisica:
        malla.set_editor_property("physics_asset", fisica)
    EAL.save_loaded_asset(malla, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"EQUIPO_IMPORT {nombre} origen={b.origin} medio={b.box_extent}")
unreal.log("EQUIPO_IMPORT_FIN")

import unreal as u
from pathlib import Path
for file in Path(__file__).parent.glob('T_Hab_*.png'):
 t=u.AssetImportTask();t.filename=str(file);t.destination_path='/Game/Personajes/Siro';t.automated=True;t.replace_existing=True;t.save=False
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
 tex=u.load_asset(t.imported_object_paths[0])
 tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
 tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
 tex.set_editor_property('never_stream',True)
 u.EditorAssetLibrary.save_loaded_asset(tex,only_if_is_dirty=False)
 u.log('HAB_OK '+file.stem)
u.log("UMBRAL_OK")
