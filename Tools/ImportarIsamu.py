import os,unreal as u
folder=os.path.join(u.SystemLibrary.get_project_directory(),"Arte","Isamu")
base="/Game/Personajes/Isamu"
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX False")
def save(o):
    assert lib.save_loaded_asset(o,only_if_is_dirty=False)
def load(name,ext,op=None):
    t=u.AssetImportTask()
    t.filename=os.path.join(folder,name+ext)
    t.destination_path=base
    t.destination_name=name
    t.automated=True
    t.replace_existing=True
    t.replace_existing_settings=True
    t.save=True
    if op:t.options=op
    tools.import_asset_tasks([t])
    obj=u.load_asset(base+'/'+name)
    assert obj,name
    return obj
def options(sk=None):
    op=u.FbxImportUI()
    kind=u.FBXImportType.FBXIT_SKELETAL_MESH
    for k,v in dict(automated_import_should_detect_type=False,import_mesh=not sk,import_as_skeletal=True,original_import_type=kind,mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION if sk else kind,import_materials=False,import_textures=False,import_animations=bool(sk),create_physics_asset=False,skeleton=sk).items():op.set_editor_property(k,v)
    if sk:
        a=op.get_editor_property('anim_sequence_import_data')
        for k,v in dict(use_default_sample_rate=False,custom_sample_rate=60,remove_redundant_keys=False,import_custom_attribute=False,animation_length=u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME).items():a.set_editor_property(k,v)
    return op
mesh=load("SK_Isamu",".fbx",options())
sk=mesh.get_editor_property('skeleton')
assert sk and sk.get_path_name().startswith(base+'/')
save(sk)
u.log("ISAMU_SK "+sk.get_path_name())
u.log("ISAMU bounds "+str(mesh.get_bounds().box_extent))
mat=lib.load_asset(base+'/M_Isamu') if lib.does_asset_exist(base+'/M_Isamu') else tools.create_asset('M_Isamu',base,u.Material,u.MaterialFactoryNew())
mat.modify()
mel.delete_all_material_expressions(mat)
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('two_sided',True)
for i,key in enumerate(['Color','ORM']):
    tx=load('T_Isamu_'+key,'.png')
    if i:
        tx.set_editor_property('srgb',False)
        tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    save(tx)
    node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-450,310*i)
    node.set_editor_property('texture',tx)
    node.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS if i else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if not i:
        fill=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-205,-180)
        fill.set_editor_property('const_b',.24)
        assert mel.connect_material_expressions(node,'RGB',fill,'A')
        assert mel.connect_material_property(fill,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    for ch,prop in ([('G','ROUGHNESS'),('B','METALLIC')] if i else [('RGB','BASE_COLOR')]):
        assert mel.connect_material_property(node,ch,getattr(u.MaterialProperty,'MP_'+prop))
mel.recompile_material(mat)
save(mat)
slots=list(mesh.get_editor_property('materials'))
for slot in slots:slot.set_editor_property('material_interface',mat)
mesh.set_editor_property('materials',slots)
save(mesh)
for filename in sorted(os.listdir(folder)):
    if filename.startswith('AN_') and filename.endswith('.fbx'):
        seq=load(filename[:-4],'.fbx',options(sk))
        assert seq.get_editor_property('skeleton')==sk
        save(seq)
        u.log('ISAMU '+filename+' '+str(seq.get_play_length())+' '+str(u.AnimationLibrary.get_num_frames(seq)))
u.log("ISAMU_FIN")
