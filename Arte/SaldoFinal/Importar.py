"""Importa texturas, materiales y mallas de Arte/SaldoFinal a /Game/SaldoFinal (editor completo, por los LOD):
UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta absoluta> -RenderOffscreen -dx11 -unattended
SALDO_SOLO=materiales|mallas omite el resto; SALDO_PIEZA=SM_S_Auto,... limita las mallas y SALDO_MI=Espora,... rehace solo esos materiales. Al final: SALDO_IMPORT_OK"""
import unreal as u, json, os, sys
from pathlib import Path
D = Path(__file__).resolve().parent
sys.path.insert(0, str(D))
from materiales import S, L
DEST = '/Game/SaldoFinal'
lib, mel, tools = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.AssetToolsHelpers.get_asset_tools()
P, C, SA = u.MaterialProperty, u.CustomMaterialOutputType, u.MaterialSamplerType
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.PNG False')  # con Interchange la textura guarda la ruta del usuario de Windows
SOLO, FILTRO = os.getenv('SALDO_SOLO', ''), [x for x in os.getenv('SALDO_PIEZA', '').split(',') if x]


def guardar(o):
    if not lib.save_loaded_asset(o, only_if_is_dirty=False): raise RuntimeError(str(o))


def traer(f, carpeta, op=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=carpeta, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items(): t.set_editor_property(k, v)
    if op: t.set_editor_property('options', op)
    tools.import_asset_tasks([t]); r = list(t.get_editor_property('imported_object_paths'))
    if not r: raise RuntimeError(str(f))
    return u.load_asset(r[0])


tex = lambda n: u.load_asset(DEST + '/Texturas/T_S_' + n)
if not SOLO and not FILTRO and not os.getenv('SALDO_MI'):
    for f in sorted((D / 'Texturas').glob('T_S_*.png')):
        t = traer(f, DEST + '/Texturas')
        if f.stem.endswith('N') and not f.stem.endswith('EN'): t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('srgb', False)
        elif f.stem.endswith('Campo'): t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7); t.set_editor_property('srgb', False)
        guardar(t)


def crear(m, clase, x, y, **p):
    n = mel.create_material_expression(m, getattr(u, 'MaterialExpression' + clase), x, y)
    for k, v in p.items(): n.set_editor_property(k, v)
    return n
def unir(a, s, b, e): assert mel.connect_material_expressions(a, s, b, e), (a.get_name(), s, e)
def sacar(a, s, p): assert mel.connect_material_property(a, s, p), (a.get_name(), s)
def codigo(m, texto, entradas, extras=()):
    n = crear(m, 'Custom', -300, 0, code=texto, output_type=C.CMOT_FLOAT3); li, le = [], []
    for k in entradas: i = u.CustomInput(); i.set_editor_property('input_name', k); li.append(i)
    n.set_editor_property('inputs', li)
    for k, t in extras: o = u.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', t); le.append(o)
    n.set_editor_property('additional_outputs', le)
    for k, (o, s) in entradas.items(): unir(o, s, n, k)
    return n
def material(nombre):
    r = DEST + '/Materiales/' + nombre; m = lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset(nombre, DEST + '/Materiales', u.Material, u.MaterialFactoryNew())
    m.modify(); mel.delete_all_material_expressions(m); m.set_editor_property('used_with_instanced_static_meshes', True); return m
def esc(m, n, v, y): return crear(m, 'ScalarParameter', -1100, y, parameter_name=n, default_value=v), ''


SUP = """
float mugre = smoothstep(.45, .95, CampoG.a * .55 + CampoF.r * .45) * Suciedad, roce = CampoF.b * Suciedad * .4;
float ao = saturate(AO);
float3 c = Tinte.rgb * Base * 1.25 * (.84 + .32 * CampoG.g);
c = lerp(c, dot(c, .33) * .5 + .2, roce * .5);
c *= 1 - .55 * mugre; c = lerp(c, c * float3(.75, .62, .48), (1 - ao) * Suciedad);
Rug = saturate(Rugosidad + (CampoF.g - .5) * .2 + mugre * .3 + roce * .2);
Nor = normalize(float3(NorP.xy * Relieve, NorP.z)); Ocl = ao;
Emi = Golpe.rgb * Golpe.a + c * Brillo;
return c * lerp(.42, 1, ao);
"""


def superficie():
    m = material('M_S_Superficie'); lin, col, nor = SA.SAMPLERTYPE_LINEAR_COLOR, SA.SAMPLERTYPE_COLOR, SA.SAMPLERTYPE_NORMAL
    uv = crear(m, 'TextureCoordinate', -2100, 0); e = crear(m, 'ScalarParameter', -2100, 120, parameter_name='Escala', default_value=1.0); mu = crear(m, 'Multiply', -1900, 0); unir(uv, '', mu, 'A'); unir(e, '', mu, 'B')
    g = crear(m, 'Multiply', -1900, 200, const_b=.23); unir(uv, '', g, 'A')
    def mues(y, t, tipo, coord, param=None):
        n = crear(m, 'TextureSampleParameter2D' if param else 'TextureSample', -1600, y, texture=t, sampler_type=tipo, **({'parameter_name': param} if param else {})); unir(coord, '', n, 'UVs'); return n
    a, b = mues(-700, tex('Campo'), lin, g), mues(-450, tex('Campo'), lin, uv); base = mues(-200, u.load_asset('/Engine/EngineResources/WhiteSquareTexture'), col, mu, 'Dibujo'); np_ = mues(50, tex('ParedN'), nor, mu, 'RelieveTex')
    vc = crear(m, 'VertexColor', -1100, 900); ti = crear(m, 'VectorParameter', -1100, -300, parameter_name='Tinte', default_value=u.LinearColor(.5, .5, .5, 1)); go = crear(m, 'VectorParameter', -1100, -500, parameter_name='Golpe', default_value=u.LinearColor(0, 0, 0, 0))
    F1, F3 = C.CMOT_FLOAT1, C.CMOT_FLOAT3
    n = codigo(m, SUP, dict(CampoG=(a, 'RGBA'), CampoF=(b, 'RGBA'), Base=(base, 'RGB'), NorP=(np_, 'RGB'), AO=(vc, 'R'), Tinte=(ti, 'RGBA'), Golpe=(go, 'RGBA'), Suciedad=esc(m, 'Suciedad', .6, 100), Rugosidad=esc(m, 'Rugosidad', .55, 200), Relieve=esc(m, 'Relieve', .5, 400), Brillo=esc(m, 'Brillo', 0, 500)), [('Rug', F1), ('Nor', F3), ('Ocl', F1), ('Emi', F3)])
    me = esc(m, 'Metal', 0, 300)[0]
    for s, p in (('return', P.MP_BASE_COLOR), ('Rug', P.MP_ROUGHNESS), ('Nor', P.MP_NORMAL), ('Ocl', P.MP_AMBIENT_OCCLUSION), ('Emi', P.MP_EMISSIVE_COLOR)): sacar(n, s, p)
    sacar(me, '', P.MP_METALLIC); mel.recompile_material(m); guardar(m); return m


def luz():
    m = material('M_S_Luz'); m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    ti = crear(m, 'VectorParameter', -900, -200, parameter_name='Tinte', default_value=u.LinearColor(1, .5, .2, 1)); t, uv, op = crear(m, 'Time', -900, 300), crear(m, 'TextureCoordinate', -900, 450), crear(m, 'ObjectPositionWS', -900, 600)
    n = codigo(m, """
float s = dot(floor(O.xy * .1), float2(.137, .311));
float a = floor(T * 15 + s), r = frac(sin(a * 12.9898 + s) * 43758.5453), g = frac(sin(floor(T * .6 + s * .7) * 78.233) * 9631.73);
float corte = (g > .5 && r > .4) ? .93 : 0;
float ruido = frac(sin(dot(floor(UV * 420) + floor(T * 24) * 7.1, float2(12.98, 78.23))) * 43758.5), banda = .7 + .3 * sin(UV.y * 60 - T * 5);
return Tinte.rgb * Fuerza * (1 - Parpadeo * corte) * lerp(1, ruido * banda * 1.5, Estatica);
""", dict(T=(t, ''), UV=(uv, ''), O=(op, ''), Tinte=(ti, ''), Fuerza=esc(m, 'Fuerza', 6, 0), Parpadeo=esc(m, 'Parpadeo', 0, 100), Estatica=esc(m, 'Estatica', 0, 200)))
    sacar(n, '', P.MP_EMISSIVE_COLOR); mel.recompile_material(m); guardar(m); return m


def cristal():
    m = material('M_S_Cristal'); m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE); uv = crear(m, 'TextureCoordinate', -900, 0); t = crear(m, 'TextureSample', -700, 0, texture=tex('Campo'), sampler_type=SA.SAMPLERTYPE_LINEAR_COLOR); unir(uv, '', t, 'UVs')
    n = codigo(m, "float s = smoothstep(.45, 1, F.a * .6 + F.r * .4); Opa = .1 + .34 * s + F.b * .2; Rug = .06 + .5 * s; return lerp(float3(.05, .1, .1), float3(.2, .19, .16), s);", dict(F=(t, 'RGBA')), [('Opa', C.CMOT_FLOAT1), ('Rug', C.CMOT_FLOAT1)])
    sacar(n, 'return', P.MP_BASE_COLOR); sacar(n, 'Opa', P.MP_OPACITY); sacar(n, 'Rug', P.MP_ROUGHNESS); mel.recompile_material(m); guardar(m); return m


def haz():
    """Cono de luz visible de las linternas y las farolas: aditivo, se apaga con la distancia."""
    m = material('M_S_Haz'); m.set_editor_property('blend_mode', u.BlendMode.BLEND_ADDITIVE); m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    uv = crear(m, 'TextureCoordinate', -900, 0); ti = crear(m, 'VectorParameter', -900, -200, parameter_name='Tinte', default_value=u.LinearColor(1, .85, .6, 1)); fr = crear(m, 'Fresnel', -900, 300)
    n = codigo(m, "return Tinte.rgb * Fuerza * pow(saturate(1 - F), 3) * pow(saturate(UV.y), 2);", dict(UV=(uv, ''), Tinte=(ti, ''), F=(fr, ''), Fuerza=esc(m, 'Fuerza', .05, 0))); sacar(n, '', P.MP_EMISSIVE_COLOR); mel.recompile_material(m); guardar(m)


MI = [x for x in os.getenv('SALDO_MI', '').split(',') if x]
if FILTRO or MI: sup, lz, cr = [u.load_asset(DEST + '/Materiales/' + k) for k in ('M_S_Superficie', 'M_S_Luz', 'M_S_Cristal')]
else: sup, lz, cr = superficie(), luz(), cristal(); haz()
mats = {'Cristal': cr}
def instancia(n, padre, tinte, esc_, texs={}):
    r = DEST + '/Materiales/MI_S_' + n
    if (FILTRO or MI) and n not in MI: mats[n] = u.load_asset(r); return
    mi = lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset('MI_S_' + n, DEST + '/Materiales', u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, padre); mel.set_material_instance_vector_parameter_value(mi, 'Tinte', u.LinearColor(*tinte, 1))
    for k, v in esc_.items(): mel.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in texs.items(): mel.set_material_instance_texture_parameter_value(mi, k, tex(v))
    mel.update_material_instance(mi); guardar(mi); mats[n] = mi
for n, (c, ru, me, su, re, tc, tn, es) in list(S.items()) + [('AfichesEN', S['Afiches'][:5] + ('AficheEN',) + S['Afiches'][6:])]:
    t = {'RelieveTex': tn + 'N'}
    if tc: t['Dibujo'] = tc if 'Afiche' in tc else tc + 'C'
    instancia(n, sup, c, dict(Rugosidad=ru, Metal=me, Suciedad=su, Relieve=re, Escala=es), t)
for n, (c, f, pa, est) in L.items(): instancia(n, lz, c, dict(Fuerza=f, Parpadeo=pa, Estatica=est))

if SOLO != 'materiales' and (FILTRO or not MI):
    ed = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for nombre, d in json.loads((D / 'Mallas.json').read_text()).items():
        if FILTRO and nombre not in FILTRO: continue
        op = u.FbxImportUI()
        for k, v in dict(import_mesh=True, import_as_skeletal=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False).items(): op.set_editor_property(k, v)
        o = op.get_editor_property('static_mesh_import_data')
        for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, vertex_color_import_option=u.VertexColorImportOption.REPLACE).items(): o.set_editor_property(k, v)
        me = traer(D / 'FBX' / (nombre + '.fbx'), DEST + '/Mallas', op)
        for i, s in enumerate(me.get_editor_property('static_materials')):
            r = str(s.get_editor_property('material_slot_name')); assert r in mats, (nombre, r); me.set_material(i, mats[r])
        if d['tris'] > 900 and 'Casco' not in nombre:
            pasos = ((1, 1), (.5, .3), (.18, .1), (.06, .035)) if d['tris'] > 4000 else ((1, 1), (.45, .2), (.15, .05))
            ed.set_lods(me, u.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=[u.StaticMeshReductionSettings(percent_triangles=a, screen_size=b) for a, b in pasos]))
        b = me.get_bounding_box(); guardar(me); u.log('SALDO_MALLA %s lods=%d %s %s' % (nombre, ed.get_lod_count(me), b.min, b.max))
u.log('SALDO_IMPORT_OK')
