import unreal as u
mel=u.MaterialEditingLibrary
def make(name,code,sand=False):
    path='/Game/Nave/Materiales' if name=='M_OndaSalto' else '/Game/Personajes/Archer/Efectos'
    m=u.load_asset(path+'/'+name) if u.EditorAssetLibrary.does_asset_exist(path+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,path,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(m)
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT if sand else u.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    def node(cls,x,y):return mel.create_material_expression(m,cls,x,y)
    c=node(u.MaterialExpressionCustom,-550,0)
    c.set_editor_property('code',code)
    c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
    s=node(u.MaterialExpressionScalarParameter,-900,200)
    s.set_editor_property('parameter_name','Fuerza')
    s.set_editor_property('default_value',1.0)
    params={'CoordV':node(u.MaterialExpressionTextureCoordinate,-900,0),'RelojV':node(u.MaterialExpressionTime,-900,100),'GainV':s}
    args=[]
    for k in params:
        i=u.CustomInput()
        i.set_editor_property('input_name',k)
        args.append(i)
    c.set_editor_property('inputs',args)
    for k,v in params.items():assert mel.connect_material_expressions(v,'',c,k)
    for channels,prop in [('rgb',u.MaterialProperty.MP_EMISSIVE_COLOR),('a',u.MaterialProperty.MP_OPACITY)]:
        out=node(u.MaterialExpressionComponentMask,-300,len(channels)*90)
        for x in 'rgba':out.set_editor_property(x,x in channels)
        assert mel.connect_material_expressions(c,'',out,'')
        if sand and channels=='a':
            fade=node(u.MaterialExpressionDepthFade,-140,50)
            fade.set_editor_property('fade_distance_default',35.0)
            assert mel.connect_material_expressions(out,'',fade,'Opacity')
            out=fade
        assert mel.connect_material_property(out,'',prop)
    mel.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m,False)
    u.log('VFX_LISTO '+name)
make('M_OndaSalto',"""
float2 p=CoordV*2-1;
float r=length(p);
float a=atan2(p.y,p.x+.00001);
float t=RelojV;
float s=a*5+t*1.5+sin(a*3-t)*.8;
float d=r-.76+.024*sin(s)+.015*sin(11*a-2*t);
float arc=pow(saturate(.52+.48*cos(s)),2);
float pulse=exp(-abs(d)*55)*.46+exp(-abs(d+.037)*190)*.28;
float fog=exp(-abs(d)*10)*.2;
float rays=pow(saturate(.5+.5*sin(79*a+.3*sin(18*a)+t)),8)*exp(-abs(d)*19);
return float4(float3(.12,.68,2.8)*(arc*(pulse+fog+.13*rays)+.08*fog),GainV*smoothstep(.36,.65,r)*(1-smoothstep(.84,.99,r)));
""")
make('M_FocoUmbral',"""
float2 p=(CoordV-.5)*2;
float r=length(p);
float a=atan2(p.y,p.x+.00001);
float t=RelojV;
float c=saturate(GainV);
float lock=smoothstep(.965,1.,c);
float zen=saturate(GainV-1.);
float z=r-(.74-.29*c);
float k=a*3-5*t+z*5;
float arc=pow(saturate(.5+.5*cos(k)),2.)*exp(-abs(z+.014*sin(6*a-2*t))*42.);
float threads=pow(saturate(.5+.5*cos(5*a+8*t+z*12)),6.)*exp(-abs(z)*10.);
float knot=exp(-r*11)*(.6+lock*1.5);
float glint=exp(-min(abs(p.x),abs(p.y))*100.-r*4)*lock;
float3 tint=lerp(float3(1.6,.3,5.4),float3(2.2,.52,4.7),zen);
float3 col=tint*(.65*threads+2.8*arc+.43*exp(-abs(z)*12))+float3(2,1.1,2.6)*(knot+2.*glint);
return float4(col,(.16+.8*c)*(1.-smoothstep(.78,.99,r)));
""")

path='/Game/Nave/Materiales'
name='M_CieloSalto'
m=u.load_asset(path+'/'+name) if u.EditorAssetLibrary.does_asset_exist(path+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,path,u.Material,u.MaterialFactoryNew())
mel.delete_all_material_expressions(m)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('used_with_instanced_static_meshes',True)
x=mel.create_material_expression(m,u.MaterialExpressionConstant3Vector,-300,0)
x.set_editor_property('constant',u.LinearColor(.00018,.0004,.0018,1))
assert mel.connect_material_property(x,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
u.log('VFX_LISTO '+name)
