import unreal as u

lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
# El plano se calcula en la cámara local y solo afecta al componente interpuesto.
CODE = '''
if (distance(Eye,LocalEye)>3.0) return 1;
float3 axis = Target-Eye;
float depth = dot(P-Eye,axis);
return (depth>0 && depth<dot(axis,axis)) ? 0 : 1;
'''

for src in lib.list_assets('/Game/Minas', recursive=True):
    name=src.split('.')[-1]
    if '/Visor/' in src or not (name.startswith(('M_V9_', 'M_NC_', 'M_FO_', 'M_E9_')) or name in ('M_Minas','M_Pozo','M_Gruta','M_Explanada','M_Colonia')):
        continue
    dest='/Game/Minas/Visor/'+name+'_Visor'
    if lib.does_asset_exist(dest):
        mat=lib.load_asset(dest)
        mask=mel.get_material_property_input_node(mat,u.MaterialProperty.MP_OPACITY_MASK)
        if not isinstance(mask,u.MaterialExpressionCustom):
            raise RuntimeError('Revisar manualmente '+dest)
        old=mask.get_editor_property('code')
        if old.strip()==CODE.strip():
            continue
        if 'return r>80+grain*12' not in old:
            raise RuntimeError('Conservar cambios manuales en '+dest)
        mat.modify()
        mask.set_editor_property('code',CODE)
        mel.recompile_material(mat)
        assert lib.save_loaded_asset(mat,only_if_is_dirty=False)
        u.log('VISOR_OK '+name)
        continue
    original=lib.load_asset(src)
    if original.get_editor_property('blend_mode')!=u.BlendMode.BLEND_OPAQUE:
        continue
    mat=lib.duplicate_asset(src,dest)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    def node(kind,x,y):
        return mel.create_material_expression(mat,kind,x,y)
    mask=node(u.MaterialExpressionCustom,-420,1700)
    mask.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    mask.set_editor_property('code',CODE)
    inputs=[]
    nodes=[]
    for i,(key,kind) in enumerate([('Eye',u.MaterialExpressionCameraPositionWS),('P',u.MaterialExpressionWorldPosition),('Target',u.MaterialExpressionVectorParameter),('LocalEye',u.MaterialExpressionVectorParameter)]):
        n=node(kind,-950,1450+180*i)
        if i>=2:
            n.set_editor_property('parameter_name','Visor'+key)
        ci=u.CustomInput()
        ci.set_editor_property('input_name',key)
        inputs.append(ci)
        nodes.append((n,key))
    mask.set_editor_property('inputs',inputs)
    for n,key in nodes:
        assert mel.connect_material_expressions(n,'',mask,key)
    assert mel.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat,only_if_is_dirty=False)
    u.log('VISOR_OK '+name)
