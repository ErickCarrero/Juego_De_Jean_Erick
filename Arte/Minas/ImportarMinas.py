import unreal as u
from pathlib import Path
import json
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
import os
pozo=os.getenv('VETA_POZO')=='1'
gruta=os.getenv('VETA_GRUTA')=='1'
mat=lib.load_asset(target+'/M_Minas') if gruta else None
materials={}
if pozo:
 materials['SM_M_Gruta']=lib.load_asset(target+'/M_Gruta')
 assert materials['SM_M_Gruta']
 materials['SM_M_Pozo']=lib.load_asset(target+'/M_Pozo')
 materials['SM_M_Colonia']=lib.load_asset(target+'/M_Colonia')
 assert materials['SM_M_Pozo'] and materials['SM_M_Colonia']
elif not gruta:
 mat=lib.load_asset(target+'/M_Minas') if lib.does_asset_exist(target+'/M_Minas') else tools.create_asset('M_Minas',target,u.Material,u.MaterialFactoryNew())
 mat.modify();mel.delete_all_material_expressions(mat)
 mat.set_editor_property('used_with_instanced_static_meshes',True);mat.set_editor_property('two_sided',True)
 for i,(key,kind) in enumerate([('Color','COLOR'),('ORM','MASKS'),('Normal','NORMAL'),('Luz','COLOR')]):
  tx=load('T_Minas_'+key+'.png')
  if i in (1,2):
   tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if i==1 else u.TextureCompressionSettings.TC_NORMALMAP)
   tx.set_editor_property('srgb',False)
  if i==2:tx.set_editor_property('flip_green_channel',True)
  save(tx)
  node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-640,i*290-480)
  node.set_editor_property('texture',tx);node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
  if i==3:
   mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-280,385);mul.set_editor_property('const_b',4.0)
   assert mel.connect_material_expressions(node,'RGB',mul,'A')
   assert mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
  else:
   for ch,prop in [[('RGB','BASE_COLOR')],[('G','ROUGHNESS'),('B','METALLIC'),('R','AMBIENT_OCCLUSION')],[('RGB','NORMAL')]][i]:
    assert mel.connect_material_property(node,ch,getattr(u.MaterialProperty,'MP_'+prop))
 mel.recompile_material(mat);save(mat)
 col=lib.load_asset(target+'/M_Colonia') if lib.does_asset_exist(target+'/M_Colonia') else tools.create_asset('M_Colonia',target,u.Material,u.MaterialFactoryNew())
 col.modify();mel.delete_all_material_expressions(col)
 col.set_editor_property('two_sided',True)
 tx=load('T_Colonia.png')
 save(tx)
 node=mel.create_material_expression(col,u.MaterialExpressionTextureSample,-610,0)
 node.set_editor_property('texture',tx)
 assert mel.connect_material_property(node,'RGB',u.MaterialProperty.MP_BASE_COLOR)
 ambient=mel.create_material_expression(col,u.MaterialExpressionMultiply,-270,230)
 ambient.set_editor_property('const_b',0.24)
 assert mel.connect_material_expressions(node,'RGB',ambient,'A')
 assert mel.connect_material_property(ambient,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 mel.recompile_material(col);save(col)
 materials={'SM_M_Colonia':col,'SM_M_Lanzadera':col,'SM_M_Tren':col}
for key,strength in [('Explanada',.19),('Rayos',.83),('Vapor',.52),('Pozo',.52),('Gruta',.41),('Agua',.57),('LuzGruta',.62)]:
 if pozo:continue
 if gruta and key not in ('Gruta','Agua','LuzGruta'):continue
 name='M_'+key
 m=lib.load_asset(target+'/'+name) if lib.does_asset_exist(target+'/'+name) else tools.create_asset(name,target,u.Material,u.MaterialFactoryNew())
 m.modify();mel.delete_all_material_expressions(m)
 m.set_editor_property('two_sided',True)
 if key in ('Rayos','Vapor','LuzGruta'):
  m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
  m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 tex=load('T_'+key+'.png')
 address=u.TextureAddress.TA_WRAP if key=='Agua' else u.TextureAddress.TA_CLAMP
 tex.set_editor_property('address_x',address)
 tex.set_editor_property('address_y',address)
 save(tex)
 sample=mel.create_material_expression(m,u.MaterialExpressionTextureSample,-630,0)
 sample.set_editor_property('texture',tex)
 channel='RGB'
 if key=='Agua':
  # Dos escalas de ondas. El eje U apunta aguas arriba, también en los saltos.
  fine=mel.create_material_expression(m,u.MaterialExpressionTextureSample,-630,340)
  fine.set_editor_property('texture',tex)
  for layer,y,tiling,vx,vy in [(sample,0,1.,.044,.004),(fine,340,1.71,.116,-.013)]:
   uv=mel.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-1150,y)
   uv.set_editor_property('u_tiling',tiling)
   uv.set_editor_property('v_tiling',tiling)
   pan=mel.create_material_expression(m,u.MaterialExpressionPanner,-900,y)
   pan.set_editor_property('speed_x',vx)
   pan.set_editor_property('speed_y',vy)
   assert mel.connect_material_expressions(uv,'',pan,'Coordinate')
   assert mel.connect_material_expressions(pan,'',layer,'UVs')
  mix=mel.create_material_expression(m,u.MaterialExpressionLinearInterpolate,-415,80)
  mix.set_editor_property('const_alpha',.36)
  assert mel.connect_material_expressions(sample,'RGB',mix,'A')
  assert mel.connect_material_expressions(fine,'RGB',mix,'B')
  sample,channel=mix,''
 if key in ('Explanada','Pozo','Gruta','Agua'):
  assert mel.connect_material_property(sample,channel,u.MaterialProperty.MP_BASE_COLOR)
 scale=mel.create_material_expression(m,u.MaterialExpressionMultiply,-260,210)
 scale.set_editor_property('const_b',strength)
 assert mel.connect_material_expressions(sample,channel,scale,'A')
 output=scale
 if key in ('Pozo','Gruta'):
  glow=load('T_Faros.png' if key=='Pozo' else 'T_Esporas.png')
  save(glow)
  lights=mel.create_material_expression(m,u.MaterialExpressionTextureSample,-630,430)
  lights.set_editor_property('texture',glow)
  gain=mel.create_material_expression(m,u.MaterialExpressionMultiply,-260,440)
  gain.set_editor_property('const_b',5.0 if key=='Pozo' else 2.2)
  assert mel.connect_material_expressions(lights,'RGB',gain,'A')
  output=mel.create_material_expression(m,u.MaterialExpressionAdd,-85,315)
  assert mel.connect_material_expressions(scale,'',output,'A')
  assert mel.connect_material_expressions(gain,'',output,'B')
 assert mel.connect_material_property(output,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 mel.recompile_material(m);save(m)
 materials['SM_M_'+key]=m
if not pozo:materials['SM_M_Brillo']=materials['SM_M_Gruta']
if not gruta:
 for pieza in ('SM_M_Broca','SM_M_Prisma'):materials[pieza]=materials['SM_M_Pozo']
 m=lib.load_asset(target+'/M_Sondeo') if lib.does_asset_exist(target+'/M_Sondeo') else tools.create_asset('M_Sondeo',target,u.Material,u.MaterialFactoryNew())
 m.modify()
 mel.delete_all_material_expressions(m)
 m.set_editor_property('two_sided',True)
 m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 tx=mel.create_material_expression(m,u.MaterialExpressionTextureSampleParameter2D,-240,0)
 tx.set_editor_property('parameter_name','Senal')
 tx.set_editor_property('texture',lib.load_asset('/Engine/EngineResources/DefaultTexture'))
 assert mel.connect_material_property(tx,'RGB',u.MaterialProperty.MP_EMISSIVE_COLOR)
 mel.recompile_material(m)
 save(m)
for name,d in json.loads((folder/'Mallas.json').read_text()).items():
 if os.getenv('VETA_SONDEO')=='1' and name not in ('SM_M_Pozo','SM_M_Broca','SM_M_Prisma'):continue
 if os.getenv('VETA_COLONIA')=='1' and name!='SM_M_Colonia':continue
 if pozo and name not in ('SM_M_Pozo','SM_M_Broca','SM_M_Prisma','SM_M_Colonia','SM_M_Gruta'):continue
 if gruta and name not in ('SM_M_Cueva','SM_M_Gruta','SM_M_Brillo','SM_M_Agua','SM_M_LuzGruta'):continue
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 mesh=load(name+'.fbx',op)
 mesh.set_material(0,materials.get(name,mat))
 if d['colision']:
  bs=mesh.get_editor_property('body_setup')
  if bs:bs.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
 b=mesh.get_bounds()
 u.log('MINAS '+name+' '+str(b.origin)+' '+str(b.box_extent))
 size=[d['max'][k]-d['min'][k] for k in range(3)]
 assert all(abs(a*2-s)<2 for a,s in zip([b.box_extent.x,b.box_extent.y,b.box_extent.z],size)),name
 save(mesh)
u.log('MINAS_IMPORT_OK')
