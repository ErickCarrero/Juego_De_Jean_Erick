import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = os.path.join(PROYECTO, "Arte", "Siro")
DESTINO = "/Game/Personajes/Siro"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
MALLAS = ["SKM_Siro"]
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
material = unreal.load_asset("/Game/Distrito/Forja/M_Forja")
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
    if nombre == "SKM_Siro" and fisica:
        malla.set_editor_property("physics_asset", fisica)
    EAL.save_loaded_asset(malla, only_if_is_dirty=False)
    b = malla.get_bounds()
    unreal.log(f"EQUIPO_IMPORT {nombre} origen={b.origin} medio={b.box_extent}")
unreal.log("EQUIPO_IMPORT_FIN")

import os
import sys
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
CARPETA = os.path.join(PROYECTO, "Arte", "Siro")
DESTINO = "/Game/Personajes/Siro"
ESQUELETO = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
CON_RAIZ = {"Filo_ArrancarCorrer", "Filo_ArrancarCaminar", "Filo_FrenarCorrer", "Filo_CorteFuerte", "Filo_Esquivar"}
COMPRESION = [
    ("bone_compression_settings", "/Engine/Animation/DefaultAnimBoneCompressionSettings"),
    ("curve_compression_settings", "/Engine/Animation/DefaultAnimCurveCompressionSettings"),
    ("variable_frame_stripping_settings", "/Engine/Animation/DefaultVariableFrameStrippingSettings"),
]

nombres=["Siro_Tensar"]
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
esqueleto = unreal.load_asset(ESQUELETO)

for nombre in nombres:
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
    t.set_editor_property("filename", os.path.join(CARPETA, nombre + ".fbx"))
    t.set_editor_property("destination_path", DESTINO)
    t.set_editor_property("destination_name", nombre)
    t.set_editor_property("automated", True)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("save", True)
    t.set_editor_property("options", op)
    herramientas.import_asset_tasks([t])
    seq = unreal.load_asset(f"{DESTINO}/{nombre}")
    if not isinstance(seq, unreal.AnimSequence):
        unreal.log_error(f"FILO_ANIM_ERROR {nombre}")
        continue
    seq.set_editor_property("enable_root_motion", nombre in CON_RAIZ)
    # Fuera de los montajes la raiz se queda en la capsula (el avance lo pone el movimiento del personaje).
    seq.set_editor_property("force_root_lock", nombre in CON_RAIZ)
    for prop, ruta in COMPRESION:
        if seq.get_editor_property(prop) is None:
            seq.set_editor_property(prop, unreal.load_asset(ruta))
    EAL.save_loaded_asset(seq, only_if_is_dirty=False)
    L = seq.get_play_length()
    r0 = unreal.AnimationLibrary.get_bone_pose_for_time(seq, "root", 0.0, False).translation
    r1 = unreal.AnimationLibrary.get_bone_pose_for_time(seq, "root", L, False).translation
    unreal.log(f"FILO_ANIM {nombre} {L:.2f}s raiz={nombre in CON_RAIZ} avance=({r1.x - r0.x:.0f},{r1.y - r0.y:.0f},{r1.z - r0.z:.0f})")
unreal.log("FILO_ANIMS_FIN")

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
mat=lib.load_asset(target+'/M_Forja')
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
u.log('SIRO_IMPORT_OK')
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

exec((Path(__file__).parent/'MaterialArcher.py').read_text(encoding='utf8'))
