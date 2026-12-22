"""Ejecutar después de Aracnidos.py con UnrealEditor-Cmd -run=pythonscript."""
import unreal as u
from pathlib import Path
folder=Path(__file__).resolve().parent
target='/Game/Minas/Aracnidos'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def crear(nombre,clase,fabrica):
    ruta=target+'/'+nombre
    return lib.load_asset(ruta) if lib.does_asset_exist(ruta) else tools.create_asset(nombre,target,clase,fabrica)
def save(o):assert lib.save_loaded_asset(o,False),o
mat=crear('M_Aracnido',u.Material,u.MaterialFactoryNew())
mat.modify()
mel.delete_all_material_expressions(mat)
N=lambda k,x,y:mel.create_material_expression(mat,getattr(u,'MaterialExpression'+k),x,y)
def L(a,o,b,k):assert mel.connect_material_expressions(a,o,b,k),(a,b,k)
def P(a,o,k):assert mel.connect_material_property(a,o,getattr(u.MaterialProperty,'MP_'+k)),k
def esc(n,v,x,y):
    e=N('ScalarParameter',x,y);e.set_editor_property('parameter_name',n);e.set_editor_property('default_value',v);return e
def vec(n,c,x,y):
    e=N('VectorParameter',x,y);e.set_editor_property('parameter_name',n);e.set_editor_property('default_value',u.LinearColor(*c));return e
c=N('TextureSample',-1300,-300);c.texture=lib.load_asset('/Game/Minas/T_Nahra_Color')
m=N('TextureSample',-1300,100);m.texture=lib.load_asset('/Game/Minas/T_Nahra_RME')
m.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS)
hl=N('Custom',-800,-250)
hl.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
nombres=['Tex','Luz','Tinte','ColorLuz','Mezcla']
ent=[]
for n in nombres:
    e=u.CustomInput();e.set_editor_property('input_name',n);ent.append(e)
hl.set_editor_property('inputs',ent)
# La cutícula toma el tinte de la casta. Ojos y veneno conservan su color salvo Mezcla.
hl.set_editor_property('code','float g=saturate(Luz*9);float y=dot(Tex,float3(.3,.55,.15));\nfloat3 piel=Tex*Tinte;\nfloat3 brillo=lerp(Tex,ColorLuz*y*2.4,Mezcla);\nreturn lerp(piel,brillo,g);')
tin=vec('Tinte',(1,1,1,1),-1300,400);cl=vec('ColorLuz',(1,.2,.03,1),-1300,600);mz=esc('MezclaLuz',0,-1300,800)
for a,o,k in [(c,'RGB','Tex'),(m,'B','Luz'),(tin,'','Tinte'),(cl,'','ColorLuz'),(mz,'','Mezcla')]:L(a,o,hl,k)
P(hl,'','BASE_COLOR');P(m,'R','ROUGHNESS');P(m,'G','METALLIC')
sp=N('Constant',-400,-350);sp.set_editor_property('r',.115);P(sp,'','SPECULAR')
g=esc('BrilloOjosYVeneno',7,-800,150);mu=N('Multiply',-600,100);L(g,'',mu,'A');L(m,'B',mu,'B')
em=N('Multiply',-400,50);L(hl,'',em,'A');L(mu,'',em,'B')
# Contraluz tenue para separar la silueta del fondo oscuro. Más marcado por arriba.
fr=N('Fresnel',-900,450);fr.set_editor_property('exponent',3.2);fr.set_editor_property('base_reflect_fraction',.0)
nw=N('VertexNormalWS',-900,600)
bo=N('Custom',-600,450)
bo.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
ent=[]
for n in ['F','Nw','Color','Fuerza','Golpe']:
    e=u.CustomInput();e.set_editor_property('input_name',n);ent.append(e)
bo.set_editor_property('inputs',ent)
bo.set_editor_property('code','return Color*F*Fuerza*(.35+.65*saturate(Nw.z*.7+.5))+Golpe*(.25+F)*float3(1,.55,.3);')
cb=vec('ColorBorde',(.35,.55,1,1),-900,700);fb=esc('Borde',.12,-900,900);go=esc('Golpe',0,-900,1000)
for a,k in [(fr,'F'),(nw,'Nw'),(cb,'Color'),(fb,'Fuerza'),(go,'Golpe')]:L(a,'',bo,k)
ad=N('Add',-200,200);L(em,'',ad,'A');L(bo,'',ad,'B');P(ad,'','EMISSIVE_COLOR')
mel.recompile_material(mat);save(mat)
castas={'Nahra':((.98,.98,1.06,1),(1,.2,.03,1),0,7,(.85,.55,.5,1),.2),
        'Huso':((.42,.8,1.3,1),(.03,.62,1,1),1,8,(.3,.7,1,1),.26),
        'Viuda':((1.25,.92,.66,1),(.3,1,.05,1),0,6,(.95,.68,.42,1),.2)}
mis={}
for n,(t,l,mzv,b,cbv,fbv) in castas.items():
    mi=crear('MI_'+n,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi,mat)
    for k,v in [('Tinte',t),('ColorLuz',l),('ColorBorde',cbv)]:mel.set_material_instance_vector_parameter_value(mi,k,u.LinearColor(*v))
    for k,v in [('MezclaLuz',mzv),('BrilloOjosYVeneno',b),('Borde',fbv)]:mel.set_material_instance_scalar_parameter_value(mi,k,v)
    save(mi);mis[n]=mi
total=0
for f in sorted(folder.glob('SM_A_*.fbx')):
    op=u.FbxImportUI()
    for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
    opt=op.get_editor_property('static_mesh_import_data')
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
    t=u.AssetImportTask()
    for k,v in dict(filename=str(f),destination_path=target,automated=True,replace_existing=True,replace_existing_settings=True,options=op).items():t.set_editor_property(k,v)
    tools.import_asset_tasks([t])
    malla=u.load_asset(t.get_editor_property('imported_object_paths')[0])
    malla.set_material(0,mis.get(f.stem.split('_')[2],mis['Huso']))
    b=malla.get_bounds()
    u.log('ARACNIDO %s %s %s'%(f.stem,b.origin,b.box_extent))
    save(malla);total+=1
assert total==18,total
u.log('ARACNIDOS_IMPORT_OK')
