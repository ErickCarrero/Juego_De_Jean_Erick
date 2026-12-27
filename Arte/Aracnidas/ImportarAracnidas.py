"""Importa Huso, Viuda y Nahra a /Game/Fauna/Aracnidas. UnrealEditor.exe <proyecto> -ExecutePythonScript=<ruta completa> -RenderOffscreen -unattended -dx11
(como commandlet no crea los LOD; con el editor los tiene que dar lod=3)
Con -Castas=Huso,Viuda trae solo esas."""
import unreal as u, re
from pathlib import Path
A=Path(__file__).resolve().parent if '__file__' in globals() else Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Arte/Aracnidas'
D='/Game/Fauna/Aracnidas'; lib=u.EditorAssetLibrary; tools=u.AssetToolsHelpers.get_asset_tools(); mel=u.MaterialEditingLibrary; P=u.MaterialProperty
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def guarda(o): assert lib.save_loaded_asset(o,only_if_is_dirty=False),o
def trae(f,op=None):
    t=u.AssetImportTask(); t.filename=str(f); t.destination_path=D; t.automated=True; t.replace_existing=True; t.replace_existing_settings=True; t.save=True
    if op: t.options=op
    tools.import_asset_tasks([t]); r=list(t.imported_object_paths); assert r,f; return u.load_asset(r[0])
f=re.search(r'-Castas=([\w,]+)',u.SystemLibrary.get_command_line()); E=[n for n in ('Huso','Viuda','Nahra') if not f or n in f.group(1).split(',')]; tex={}
for n in E:
    for k in ('Color','Luz','Normal','ORM'):
        t=trae(A/'Texturas'/f'T_{n}_{k}.png'); t.set_editor_property('srgb',k in('Color','Luz'))
        t.set_editor_property('compression_settings',{'Normal':u.TextureCompressionSettings.TC_NORMALMAP,'ORM':u.TextureCompressionSettings.TC_MASKS}.get(k,u.TextureCompressionSettings.TC_DEFAULT))
        if k=='Normal': t.set_editor_property('flip_green_channel',True)
        guarda(t); tex[n,k]=t
def maestro():
    m=lib.load_asset(D+'/M_Aracnida') if lib.does_asset_exist(D+'/M_Aracnida') else tools.create_asset('M_Aracnida',D,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(m); N=lambda k,x,y:mel.create_material_expression(m,getattr(u,'MaterialExpression'+k),x,y); S=u.MaterialSamplerType; nd={}
    for j,(k,s) in enumerate((('Color',S.SAMPLERTYPE_COLOR),('Luz',S.SAMPLERTYPE_COLOR),('Normal',S.SAMPLERTYPE_NORMAL),('ORM',S.SAMPLERTYPE_MASKS))):
        q=N('TextureSampleParameter2D',-900,j*280); q.set_editor_property('parameter_name',k); q.set_editor_property('texture',tex[E[0],k]); q.set_editor_property('sampler_type',s); nd[k]=q
    def par(n,v,y): q=N('ScalarParameter',-900,y); q.set_editor_property('parameter_name',n); q.set_editor_property('default_value',v); return q
    def cod(y,ns,code):
        c=N('Custom',-450,y); c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3); l=[]
        for n in ns: i=u.CustomInput(); i.set_editor_property('input_name',n); l.append(i)
        c.set_editor_property('inputs',l); c.set_editor_property('code',code); return c
    # Sube los oscuros sin quemar los claros: las cuevas se comen el detalle.
    co=cod(0,('C','Claro','Gama'),'return saturate(pow(max(C,1e-4),Gama)*Claro);')
    lz=cod(400,('L','Brillo','Fuerza','F','Nw','Color','Borde','Golpe'),'return L*Brillo*Fuerza + Color*F*Borde*(.35+.65*saturate(Nw.z*.7+.5)) + Golpe*(.25+F)*float3(1,.55,.3);')
    fr=N('Fresnel',-900,1200); fr.set_editor_property('exponent',3.6); fr.set_editor_property('base_reflect_fraction',0.); nw=N('VertexNormalWS',-900,1350)
    cb=N('VectorParameter',-900,1450); cb.set_editor_property('parameter_name','ColorBorde'); cb.set_editor_property('default_value',u.LinearColor(.5,.62,.9,1))
    for a,o,b,i in ((nd['Color'],'RGB',co,'C'),(par('Claro',1.1,-150),'',co,'Claro'),(par('Gama',.75,-250),'',co,'Gama'),(nd['Luz'],'RGB',lz,'L'),(par('Brillo',1.,1600),'',lz,'Brillo'),(par('Fuerza',4.,1700),'',lz,'Fuerza'),(fr,'',lz,'F'),(nw,'',lz,'Nw'),(cb,'',lz,'Color'),(par('Borde',.35,1800),'',lz,'Borde'),(par('Golpe',0.,1900),'',lz,'Golpe')): assert mel.connect_material_expressions(a,o,b,i),i
    for a,o,p in ((co,'',P.MP_BASE_COLOR),(lz,'',P.MP_EMISSIVE_COLOR),(nd['Normal'],'RGB',P.MP_NORMAL),(nd['ORM'],'R',P.MP_AMBIENT_OCCLUSION),(nd['ORM'],'G',P.MP_ROUGHNESS),(nd['ORM'],'B',P.MP_METALLIC)): assert mel.connect_material_property(a,o,p),p
    mel.recompile_material(m); guarda(m); return m
m=lib.load_asset(D+'/M_Aracnida') if f and lib.does_asset_exist(D+'/M_Aracnida') else maestro()
V={'Huso':dict(Gama=.8,Claro=1.05,Borde=.5,Fuerza=4.),'Viuda':dict(Gama=.86,Claro=1.05,Borde=.3,Fuerza=1.2),'Nahra':dict(Gama=1.05,Claro=1.,Borde=.45,Fuerza=2.6)}
sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem); total=0
for n in E:
    r=f'{D}/MI_{n}'; mi=lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset('MI_'+n,D,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()); mel.set_material_instance_parent(mi,m)
    for k in ('Color','Luz','Normal','ORM'): mel.set_material_instance_texture_parameter_value(mi,k,tex[n,k])
    for k,v in V[n].items(): mel.set_material_instance_scalar_parameter_value(mi,k,v)
    mel.update_material_instance(mi); guarda(mi)
    for a in sorted((A/'FBX').glob(f'SM_{n}_*.fbx')):
        op=u.FbxImportUI()
        for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items(): op.set_editor_property(k,v)
        d=op.get_editor_property('static_mesh_import_data')
        for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items(): d.set_editor_property(k,v)
        s=trae(a,op); s.set_material(0,mi); lod=0
        if sub:
            o=u.StaticMeshReductionOptions(); o.set_editor_property('auto_compute_lod_screen_size',False); o.set_editor_property('reduction_settings',[u.StaticMeshReductionSettings(1.,1.),u.StaticMeshReductionSettings(.42,.14),u.StaticMeshReductionSettings(.15,.05)]); lod=sub.set_lods(s,o)
        b=s.get_bounds(); u.log(f'ARACNIDA {a.stem} {b.origin} {b.box_extent} lod={lod}'); guarda(s); total+=1
u.log(f'ARACNIDAS_IMPORT_OK {total}')
u.SystemLibrary.quit_editor()
