import unreal as u
from pathlib import Path
import json, os
folder=Path(__file__).resolve().parent
target='/Game/Minas'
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
mat=lib.load_asset(target+'/M_Minas')
assert mat
materials={k:lib.load_asset(target+'/'+v) for k,v in [('SM_M_Colonia','M_Colonia'),('SM_M_Pozo','M_Pozo'),('SM_M_Corona','M_Azurita')]}
assert all(materials.values())
catalogo=json.loads((folder/'Mallas.json').read_text())
base=json.loads((folder.parent/'Mallas.json').read_text())
catalogo.update({k:base[k] for k in ('SM_M_Pozo','SM_M_Colonia')})
catalogo['SM_M_Corona']={'colision':True}
for name,d in catalogo.items():
 if os.getenv("VETA_FRENTES")=="1" and name!="SM_M_Frentes":continue
 if os.getenv("VETA_VIADUCTO")=="1" and name not in ("SM_M_Pozo","SM_M_Carriles","SM_M_Socavon"):continue
 if name in ('SM_M_MandoVia','SM_M_BancaVia','SM_M_VagonExpedicion'):continue
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 if name=='SM_M_Corona':opt.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
 mesh=load(('../' if name in materials else '')+name+'.fbx',op)
 mesh.set_material(0,materials.get(name,mat))
 if d['colision']:
  bs=mesh.get_editor_property('body_setup')
  if bs:bs.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
 b=mesh.get_bounds()
 u.log('MINAS '+name+' '+str(b.origin)+' '+str(b.box_extent))
 if name=='SM_M_Corona':
  assert b.box_extent.x>5000
  save(mesh);continue
 size=[d['max'][k]-d['min'][k] for k in range(3)]
 assert all(abs(a*2-s)<2 for a,s in zip([b.box_extent.x,b.box_extent.y,b.box_extent.z],size)),name
 save(mesh)
u.log('MINAS_IMPORT_OK')
