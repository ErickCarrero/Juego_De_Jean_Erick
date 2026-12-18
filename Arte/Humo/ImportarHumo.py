from pathlib import Path
import unreal as u
D=Path(__file__).resolve().parent
dest='/Game/Personajes/Humo'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def save(a):assert lib.save_loaded_asset(a,only_if_is_dirty=False)
def get(path,op=None,where=dest):
 t=u.AssetImportTask();t.filename=str(path);t.destination_path=where;t.replace_existing=True;t.automated=True;t.save=True
 if op:t.options=op
 tools.import_asset_tasks([t])
 assert t.imported_object_paths,path
 return u.load_asset(t.imported_object_paths[0])
def mat(n):
 p=dest+'/'+n
 a=lib.load_asset(p) if lib.does_asset_exist(p) else tools.create_asset(n,dest,u.Material,u.MaterialFactoryNew())
 mel.delete_all_material_expressions(a)
 return a
def node(cls,x,y):return mel.create_material_expression(a,cls,x,y)
def prop(q,p,o=''):assert mel.connect_material_property(q,o,getattr(u.MaterialProperty,'MP_'+p))
def link(q,r,name,o=''):assert mel.connect_material_expressions(q,o,r,name)
def const(c,x,y):
 q=node(u.MaterialExpressionConstant3Vector,x,y);q.set_editor_property('constant',u.LinearColor(*c,1));return q
a=mat('M_Velo')
a.set_editor_property('used_with_skeletal_mesh',True)
a.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
a.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
a.set_editor_property('two_sided',True)
t=node(u.MaterialExpressionTextureSample,-900,50);t.set_editor_property('texture',u.load_asset('/Game/Personajes/Eclipse/T_Eclipse_Color'))
edge=node(u.MaterialExpressionFresnel,-930,380)
mix=node(u.MaterialExpressionLinearInterpolate,-570,300)
link(const((.19,.06,.45),-900,220),mix,'A');link(const((.80,.37,1.6),-900,590),mix,'B');link(edge,mix,'Alpha')
add=node(u.MaterialExpressionAdd,-255,50);link(t,add,'A','RGB');link(mix,add,'B');prop(add,'EMISSIVE_COLOR')
# Trama estable en pantalla. El mismo píxel se descarta en todas las capas del traje.
trama=node(u.MaterialExpressionCustom,-320,450)
trama.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
trama.set_editor_property('code','uint2 p = uint2(Parameters.SvPosition.xy); return ((p.x + 2u*p.y) % 5u) < 2u ? 1.0 : 0.0;')
prop(trama,'OPACITY_MASK')
mel.recompile_material(a);save(a)
a=mat('M_Capsula')
for j,k in enumerate(['Color','Luz','Normal','ORM']):
 tex=get(D.parent/'V0'/'Base'/('T_V0_'+k+'.png'))
 if k=='Normal':
  tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP);tex.set_editor_property('flip_green_channel',True)
 if k=='ORM':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 tex.set_editor_property('srgb',k in ['Luz','Color']);save(tex)
 t=node(u.MaterialExpressionTextureSample,-680,j*280);t.set_editor_property('texture',tex)
 t.set_editor_property('sampler_type',{'Normal':u.MaterialSamplerType.SAMPLERTYPE_NORMAL,'ORM':u.MaterialSamplerType.SAMPLERTYPE_MASKS}.get(k,u.MaterialSamplerType.SAMPLERTYPE_COLOR))
 if k=='ORM':
  for c,p in zip('RGB',['AMBIENT_OCCLUSION','ROUGHNESS','METALLIC']):prop(t,p,c)
 else:prop(t,{'Color':'BASE_COLOR','Normal':'NORMAL','Luz':'EMISSIVE_COLOR'}[k],'RGB')
mel.recompile_material(a);save(a)
op=u.FbxImportUI()
for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
opt=op.get_editor_property('static_mesh_import_data')
for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
obj=get(D/'SM_D_F9Humo.fbx',op,'/Game/Distrito/Forja');obj.set_material(0,a);save(obj)
assert 4<obj.get_bounds().box_extent.z<6
op=u.FbxImportUI()
for k,v in dict(import_mesh=False,import_as_skeletal=True,import_animations=True,import_materials=False,import_textures=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH,skeleton=u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')).items():op.set_editor_property(k,v)
ad=op.get_editor_property('anim_sequence_import_data')
ad.set_editor_property('animation_length',u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
ad.set_editor_property('remove_redundant_keys',False);ad.set_editor_property('import_custom_attribute',False)
ad.set_editor_property('use_default_sample_rate',False);ad.set_editor_property('custom_sample_rate',60)
seq=get(D/'AN_Humo.fbx',op)
assert isinstance(seq,u.AnimSequence)
assert .61<seq.get_play_length()<.66
u.log('HUMO_OK '+str(seq.get_play_length()))
