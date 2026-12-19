import unreal as u
mel=u.MaterialEditingLibrary
def make(name,code,sand=False):
    path='/Game/Minas' if sand else '/Game/Personajes/Filo/Efectos'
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
make('M_VientoFilo',"""
float2 p=CoordV*2-1;
float r=length(p)*1.12;
float a=atan2(p.y,p.x+0.00001);
float t=RelojV;
float w=a*6-9*t+sin(a*3+4*t)*0.65;
float d=r-0.968+0.015*sin(w)+0.009*sin(17*a+8*t);
float veil=exp(-abs(d)*17)*(.16+.15*sin(3*a+4*t));
float cuts=0;
[unroll] for(int i=0;i<4;i++){
 float u=frac((a*0.47746483-t*(.66+i*.075))+i*.38);
 float x=d+.038*i-.06*(u-.5);
 cuts+=smoothstep(.0,.21,u)*(1-smoothstep(.24,.78,u))*exp(-abs(x)*(120+65*i));
}
float swirl=saturate(sin(r*45-w*2+sin(5*a+t)))*smoothstep(.4,1.,r)*(1-smoothstep(.77,1.,r));
return float4(float3(.32,1.45,2.1)*veil+float3(1.1,2.35,2.7)*cuts+float3(.022,.13,.2)*swirl,GainV*(.58+.38*sin(w+sin(a*3+t)))*(1-smoothstep(1.,1.105,r)));
""")
make('M_SedaFilo',"""
float a=CoordV.x*6.283185;
float y=CoordV.y;
float t=RelojV;
float glow=0;
[unroll] for(int i=0;i<4;i++){
 float phase=a*(i%2+1)+t*(4.+.63*i)+i*1.53;
 float v=y-(.24+.16*i+.12*sin(a+i*1.7+t*2.)+.038*sin(phase));
 float k=pow(saturate(.5+.5*cos(phase)),3);
 glow+=k*(.19*exp(-abs(v)*48)+1.4*exp(-abs(v)*196));
}
float wisps=pow(saturate(.5+.5*sin(21*a+sin(y*16+t*3)+2*t)),8)*.014;
return float4(float3(.48,1.55,2.0)*glow+float3(.22,.8,1.)*wisps, GainV*.58*smoothstep(.09,.3,y)*(1-smoothstep(.69,.91,y)));
""")
make('M_ArenaRasante',"""
struct NoiseV {
 float h(float2 p){float3 q=frac(p.xyx*float3(.1031,.103,.0973));q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
 float n(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3.-2.*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}
} nv;
float2 uv=CoordV;
float t=RelojV;
float2 p=float2(uv.x*4.-t*1.55,uv.y*3.);
p.y+=.7*nv.n(p*.75+float2(.27*t,0));
float n=.56*nv.n(p)+.29*nv.n(p*float2(2.1,4.3)+.14*t)+.15*nv.n(p*float2(6,19));
float band=pow(saturate(1.-abs(uv.y*2.-1.)),1.6);
float mask=smoothstep(.0,.2,uv.x)*(1.-smoothstep(.78,1.,uv.x))*band;
float veil=smoothstep(.27,.83,n)*mask;
return float4(float3(1.05,.57,.23),saturate(veil*GainV));
""",True)
