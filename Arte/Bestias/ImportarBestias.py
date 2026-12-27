"""Importa las bestias a /Game/Fauna/Bestias. UnrealEditor-Cmd -run=pythonscript -script=<ruta completa> -AllowCommandletRendering -dx11
Con -Bestias=Iria,Cria trae solo esas y no toca las demás ni el material maestro."""
import unreal as u
from pathlib import Path
A=Path(__file__).resolve().parent if '__file__' in globals() else Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Arte/Bestias'
D='/Game/Fauna/Bestias'; lib=u.EditorAssetLibrary; tools=u.AssetToolsHelpers.get_asset_tools(); mel=u.MaterialEditingLibrary; P=u.MaterialProperty
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def guarda(o): assert lib.save_loaded_asset(o,only_if_is_dirty=False),o
def trae(f,op=None):
    t=u.AssetImportTask(); t.filename=str(f); t.destination_path=D; t.automated=True; t.replace_existing=True; t.replace_existing_settings=True; t.save=True
    if op: t.options=op
    tools.import_asset_tasks([t]); r=list(t.imported_object_paths); assert r,f; return u.load_asset(r[0])
TODAS=('Acechador','Fundidor','Polilla','Centinela','Iria','Cria'); tex={}
import re; f=re.search(r'-Bestias=([\w,]+)',u.SystemLibrary.get_command_line()); E=tuple(n for n in TODAS if not f or n in f.group(1).split(','))
for n in E:
    for k in ('Color','Luz','Normal','ORM'):
        t=trae(A/'Texturas'/f'T_{n}_{k}.png'); t.set_editor_property('srgb',k in('Color','Luz'))
        t.set_editor_property('compression_settings',{'Normal':u.TextureCompressionSettings.TC_NORMALMAP,'ORM':u.TextureCompressionSettings.TC_MASKS}.get(k,u.TextureCompressionSettings.TC_DEFAULT))
        if k=='Normal': t.set_editor_property('flip_green_channel',True)
        guarda(t); tex[n,k]=t
# Un material maestro y una variante por bestia.
def maestro():
    m=lib.load_asset(D+'/M_Bestia') if lib.does_asset_exist(D+'/M_Bestia') else tools.create_asset('M_Bestia',D,u.Material,u.MaterialFactoryNew())
    m.set_editor_property('used_with_skeletal_mesh',True); m.set_editor_property('two_sided',False); mel.delete_all_material_expressions(m)
    N=lambda k,x,y:mel.create_material_expression(m,getattr(u,'MaterialExpression'+k),x,y); S=u.MaterialSamplerType; nd={}
    for j,(k,s) in enumerate((('Color',S.SAMPLERTYPE_COLOR),('Luz',S.SAMPLERTYPE_COLOR),('Normal',S.SAMPLERTYPE_NORMAL),('ORM',S.SAMPLERTYPE_MASKS))):
        q=N('TextureSampleParameter2D',-900,j*280); q.set_editor_property('parameter_name',k); q.set_editor_property('texture',tex[E[0],k]); q.set_editor_property('sampler_type',s); nd[k]=q
    def par(n,v,x,y): q=N('ScalarParameter',x,y); q.set_editor_property('parameter_name',n); q.set_editor_property('default_value',v); return q
    co=N('Custom',-500,0); co.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    lz=N('Custom',-450,400); lz.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    def ent(c,ns,code):
        l=[]
        for n in ns: i=u.CustomInput(); i.set_editor_property('input_name',n); l.append(i)
        c.set_editor_property('inputs',l); c.set_editor_property('code',code)
    # Sube los oscuros sin quemar los claros: las cuevas se comen el detalle de la piel.
    ent(co,('C','Claro','Gama'),'return saturate(pow(max(C,1e-4),Gama)*Claro);')
    ent(lz,('L','Brillo','Fuerza','F','Nw','Color','Borde'),'return L*Brillo*Fuerza + Color*F*Borde*(.35+.65*saturate(Nw.z*.7+.5));')
    f=N('Fresnel',-900,1200); f.set_editor_property('exponent',3.6); f.set_editor_property('base_reflect_fraction',0.); nw=N('VertexNormalWS',-900,1350)
    cb=N('VectorParameter',-900,1450); cb.set_editor_property('parameter_name','ColorBorde'); cb.set_editor_property('default_value',u.LinearColor(.5,.62,.9,1))
    C=mel.connect_material_expressions
    for a,o,b,i in ((nd['Color'],'RGB',co,'C'),(par('Claro',1.1,-900,-150),'',co,'Claro'),(par('Gama',.75,-900,-250),'',co,'Gama'),(nd['Luz'],'RGB',lz,'L'),(par('Brillo',1.,-700,1000),'',lz,'Brillo'),(par('Fuerza',4.,-700,1100),'',lz,'Fuerza'),(f,'',lz,'F'),(nw,'',lz,'Nw'),(cb,'',lz,'Color'),(par('Borde',.3,-700,1600),'',lz,'Borde')): assert C(a,o,b,i),i
    for a,o,p in ((co,'',P.MP_BASE_COLOR),(lz,'',P.MP_EMISSIVE_COLOR),(nd['Normal'],'RGB',P.MP_NORMAL),(nd['ORM'],'R',P.MP_AMBIENT_OCCLUSION),(nd['ORM'],'G',P.MP_ROUGHNESS),(nd['ORM'],'B',P.MP_METALLIC)): assert mel.connect_material_property(a,o,p),p
    mel.recompile_material(m); guarda(m)
    return m
mel=u.MaterialEditingLibrary; m=maestro() if not f else lib.load_asset(D+'/M_Bestia')
for n in E:
    r=f'{D}/MI_{n}'; mi=lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset('MI_'+n,D,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi,m)
    for k in ('Color','Luz','Normal','ORM'): mel.set_material_instance_texture_parameter_value(mi,k,tex[n,k])
    for k,v in {'Acechador':dict(Gama=.78,Claro=1.02,Borde=.5),'Fundidor':dict(Gama=.8,Claro=1.1),'Polilla':dict(Gama=.85,Claro=1.05),'Centinela':dict(Gama=.68,Claro=1.15,Borde=.5),'Iria':dict(Gama=.74,Claro=1.05,Borde=.4),'Cria':dict(Gama=.76,Claro=1.05,Borde=.4)}[n].items(): mel.set_material_instance_scalar_parameter_value(mi,k,v)
    mel.update_material_instance(mi); guarda(mi)
    op=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=True,import_animations=False,import_materials=False,import_textures=False,create_physics_asset=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH).items(): op.set_editor_property(k,v)
    if lib.does_asset_exist(f'{D}/SKM_{n}_Skeleton'): op.set_editor_property('skeleton',u.load_asset(f'{D}/SKM_{n}_Skeleton'))
    trae(A/'FBX'/f'SKM_{n}.fbx',op); sk=u.load_asset(f'{D}/SKM_{n}')
    sk.set_editor_property('materials',[u.SkeletalMaterial(material_interface=mi,material_slot_name=x.get_editor_property('material_slot_name')) for x in sk.get_editor_property('materials')])
    sub=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem); lod=bool(sub and sub.regenerate_lod(sk,3)); es=sk.get_editor_property('skeleton'); guarda(es); guarda(sk)
    u.log(f'BESTIA_MEDIDA {n} {sk.get_bounds()} lod={lod}')
    for a in sorted((A/'Acciones').glob(f'AN_{n}_*.fbx')):
        op=u.FbxImportUI()
        for k,v in dict(import_mesh=False,import_as_skeletal=True,import_animations=True,import_materials=False,import_textures=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH,skeleton=es).items(): op.set_editor_property(k,v)
        d=op.get_editor_property('anim_sequence_import_data'); d.set_editor_property('animation_length',u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME); d.set_editor_property('import_custom_attribute',False); d.set_editor_property('use_default_sample_rate',False); d.set_editor_property('custom_sample_rate',30)
        q=trae(a,op); assert isinstance(q,u.AnimSequence) and q.get_play_length()>.2,a; guarda(q); u.log(f'BESTIA_CLIP {a.stem} {q.get_play_length():.3f}')
u.log('BESTIAS_IMPORT_OK')
