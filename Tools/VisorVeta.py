import unreal as u

lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
# Solo variantes nuevas. No reescribir materiales que ya se hayan editado.
for src in lib.list_assets('/Game/Minas', recursive=True):
    name=src.split('.')[-1]
    if '/Visor/' in src or not (name.startswith(('M_V9_', 'M_NC_', 'M_FO_', 'M_E9_')) or name in ('M_Minas','M_Pozo','M_Gruta','M_Explanada','M_Colonia')):
        continue
    dest='/Game/Minas/Visor/'+name+'_Visor'
    if lib.does_asset_exist(dest):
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
    mask.set_editor_property('code',"""
// Do not cut shadows, reflection captures or other local cameras.
if (distance(Eye,LocalEye)>3.0) return 1;
float3 axis = Target-Eye;
float lengthToHero = max(1.0,length(axis));
float3 ray = P-Eye;
float t = dot(ray, axis)/(lengthToHero*lengthToHero);
if (t<=0 || t>=1.0-30.0/lengthToHero) return 1;
float3 offset = ray/max(t,0.001)-axis;
offset.z *= 0.62;
float r = length(offset);
float grain = frac(52.982 * frac(dot(floor(Parameters.SvPosition.xy),float2(.06711,.00584))));
return r>80+grain*12 ? 1 : 0;
""")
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
