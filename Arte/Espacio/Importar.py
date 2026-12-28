"""Importa el espacio que rodea la plataforma a /Game/Restaurante/Espacio (carpeta que ya se empaqueta).
UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta absoluta> -RenderOffscreen -dx11 -unattended
ESP_SOLO=materiales rehace solo los materiales; ESP_SOLO=texturas, texturas y materiales."""
import unreal as u, os
from pathlib import Path
D = Path(__file__).resolve().parent
DEST = '/Game/Restaurante/Espacio'
lib, mel, tools = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.AssetToolsHelpers.get_asset_tools()
P = u.MaterialProperty
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
SOLO = os.getenv('ESP_SOLO', '')


def guardar(o):
    if not lib.save_loaded_asset(o, only_if_is_dirty=False): raise RuntimeError(str(o))


def traer(f, op=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=DEST, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items(): t.set_editor_property(k, v)
    if op: t.set_editor_property('options', op)
    tools.import_asset_tasks([t])
    r = list(t.get_editor_property('imported_object_paths'))
    if not r: raise RuntimeError(str(f))
    return u.load_asset(r[0])


if SOLO != 'materiales':
    for f in sorted((D / 'Texturas').glob('T_E_*.png')):
        t = traer(f)
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7)
        t.set_editor_property('srgb', f.stem in ('T_E_Planeta', 'T_E_Galaxia'))
        t.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_WORLD)
        t.set_editor_property('never_stream', True)   # el motor no puede calcular el detalle de un cielo analítico
        if f.stem == 'T_E_Luna': t.set_editor_property('address_x', u.TextureAddress.TA_CLAMP); t.set_editor_property('address_y', u.TextureAddress.TA_CLAMP)
        guardar(t)


def material(nombre):
    r = DEST + '/' + nombre
    m = lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset(nombre, DEST, u.Material, u.MaterialFactoryNew())
    m.modify(); mel.delete_all_material_expressions(m)
    m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    return m


def crear(m, clase, **p):
    n = mel.create_material_expression(m, getattr(u, 'MaterialExpression' + clase), -900, 0)
    for k, v in p.items(): n.set_editor_property(k, v)
    return n


def unir(a, s, b, e): assert mel.connect_material_expressions(a, s, b, e), (a.get_name(), s, e)
def vector(m, n, x, y, z): return crear(m, 'VectorParameter', parameter_name=n, default_value=u.LinearColor(x, y, z, 0)), ''
def escalar(m, n, v): return crear(m, 'ScalarParameter', parameter_name=n, default_value=v), ''
def textura(m, n, t):
    x = u.load_asset(DEST + '/' + t)
    tipo = u.MaterialSamplerType.SAMPLERTYPE_COLOR if x.get_editor_property('srgb') else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    return crear(m, 'TextureObject', texture=x, sampler_type=tipo), ''


# DirectX 12 también compila cada material para trazado de rayos, donde Sample no existe: ahí se lee la textura sin reducir.
# Sin esto el material entero falla en SM6 y el juego empaquetado usa el material por defecto. En pantalla no cambia nada.
TOMAR = """#if RAYTRACINGSHADER
#define TOMAR(T,M,UV) T.SampleLevel(M,UV,0)
#else
#define TOMAR(T,M,UV) T.Sample(M,UV)
#endif
"""


def codigo(m, texto, entradas):
    if 'TOMAR(' in texto: texto = TOMAR + texto
    n = crear(m, 'Custom', code=texto, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    li = []
    for k in entradas:
        i = u.CustomInput(); i.set_editor_property('input_name', k); li.append(i)
    n.set_editor_property('inputs', li)
    for k, (o, s) in entradas.items(): unir(o, s, n, k)
    assert mel.connect_material_property(n, '', P.MP_EMISSIVE_COLOR)


def cerrar(m):
    mel.recompile_material(m); guardar(m)


m = material('M_E_Boveda')
m.set_editor_property('two_sided', True); m.set_editor_property('is_sky', True)
cam = crear(m, 'CameraVectorWS')
local = crear(m, 'Transform', transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=u.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
menos = crear(m, 'Multiply', const_b=-1.0); unir(cam, '', menos, 'A'); unir(menos, '', local, '')
codigo(m, (D / 'cielo.hlsl').read_text(encoding='utf8'), {
    'Dir': (local, ''), 'Sol': vector(m, 'Sol', -.3, -.9, .3), 'Planeta': vector(m, 'Planeta', -.77, -.16, -.62), 'Luna': vector(m, 'Luna', .8, .4, .45),
    'RadioPlaneta': escalar(m, 'RadioPlaneta', .883), 'RadioLuna': escalar(m, 'RadioLuna', .1), 'Brillo': escalar(m, 'Brillo', 1), 'Tiempo': (crear(m, 'Time'), ''),
    'TexPlaneta': textura(m, 'TexPlaneta', 'T_E_Planeta'), 'TexDatos': textura(m, 'TexDatos', 'T_E_PlanetaDatos'), 'TexLuna': textura(m, 'TexLuna', 'T_E_Luna'), 'Galaxia': textura(m, 'Galaxia', 'T_E_Galaxia')})
cerrar(m)

LEJOS = """
float3 n=normalize(N), S=normalize(Sol);
float ndl=dot(n,S);
float3 base=Tono.rgb;
%s
float3 c=base*(pow(saturate(ndl),.85)*float3(1,.95,.87)*1.25+saturate(dot(n,normalize(Planeta))*.5+.5)*float3(.05,.11,.2)*PlanetaLuz+.006);
float onda=lerp(1,.12+3*pow(saturate(sin(Pos.x*.00052+Tiempo*3.2)),10),Pulso);
return (c+base*Luz*Luces*onda)*Brillo;
"""
GRANO = """
float3 w=pow(abs(n),4); w/=w.x+w.y+w.z;
float3 q=Pos*Grano;
float g=TOMAR(Tex,TexSampler,q.yz).b*w.x+TOMAR(Tex,TexSampler,q.xz).b*w.y+TOMAR(Tex,TexSampler,q.xy).b*w.z;
float2 k=(TOMAR(Tex,TexSampler,q.yz).rg-.5)*w.x+(TOMAR(Tex,TexSampler,q.xz).rg-.5)*w.y+(TOMAR(Tex,TexSampler,q.xy).rg-.5)*w.z;
ndl+=k.x*1.1+k.y*.7; base*=.45+1.0*g;
"""
for nombre, grano in (('M_E_Lejos', False), ('M_E_Roca', True)):
    m = material(nombre)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    vc = crear(m, 'VertexColor')
    ent = {'N': (crear(m, 'VertexNormalWS'), ''), 'Tono': (vc, ''), 'Luz': (vc, 'A'), 'Sol': vector(m, 'Sol', -.3, -.9, .3), 'Planeta': vector(m, 'Planeta', -.77, -.16, -.62),
           'PlanetaLuz': escalar(m, 'PlanetaLuz', 1), 'Luces': escalar(m, 'Luces', 7), 'Pulso': escalar(m, 'Pulso', 0), 'Brillo': escalar(m, 'Brillo', 1), 'Tiempo': (crear(m, 'Time'), ''),
           'Pos': (crear(m, 'WorldPosition'), '')}
    if grano:
        ent['Tex'] = textura(m, 'Tex', 'T_E_Luna'); ent['Grano'] = escalar(m, 'Grano', .00002)
    codigo(m, LEJOS % (GRANO if grano else ''), ent)
    cerrar(m)

if not SOLO:
    for f in sorted((D / 'FBX').glob('SM_E_*.fbx')):
        op = u.FbxImportUI()
        op.set_editor_property('import_mesh', True); op.set_editor_property('import_as_skeletal', False); op.set_editor_property('import_materials', False); op.set_editor_property('import_textures', False)
        op.set_editor_property('mesh_type_to_import', u.FBXImportType.FBXIT_STATIC_MESH); op.set_editor_property('automated_import_should_detect_type', False)
        d = op.get_editor_property('static_mesh_import_data')
        for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                         normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items(): d.set_editor_property(k, v)
        s = traer(f, op)
        s.set_material(0, u.load_asset(DEST + ('/M_E_Boveda' if 'Boveda' in f.stem else '/M_E_Roca' if 'Roca' in f.stem else '/M_E_Lejos')))
        guardar(s)
        print('ESPACIO_MALLA', f.stem, s.get_bounding_box().max)
print('ESPACIO_IMPORT_OK')
