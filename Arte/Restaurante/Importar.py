"""Importa texturas, materiales y mallas de Arte/Restaurante a /Game/Restaurante.
UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta absoluta> -RenderOffscreen -dx11 -unattended   (los LOD necesitan el editor completo)
REST_PIEZA=SM_L_Auto,... limita las mallas; REST_SOLO=materiales omite mallas y texturas; REST_SOLO=mallas omite texturas."""
import unreal as u, json, os
from pathlib import Path
D = Path(__file__).resolve().parent
DEST = '/Game/Restaurante'
lib, mel, tools = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.AssetToolsHelpers.get_asset_tools()
P, C, S = u.MaterialProperty, u.CustomMaterialOutputType, u.MaterialSamplerType
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
SOLO = os.getenv('REST_SOLO', '')
FILTRO = [x for x in os.getenv('REST_PIEZA', '').split(',') if x]


def guardar(o):
    if not lib.save_loaded_asset(o, only_if_is_dirty=False):
        raise RuntimeError(str(o))


def traer(f, carpeta, op=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=carpeta, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items():
        t.set_editor_property(k, v)
    if op:
        t.set_editor_property('options', op)
    tools.import_asset_tasks([t])
    r = list(t.get_editor_property('imported_object_paths'))
    if not r:
        raise RuntimeError(str(f))
    return u.load_asset(r[0])


def tex(n):
    return u.load_asset(DEST + '/Texturas/T_L_' + n)


if not SOLO and not FILTRO:
    for f in sorted((D / 'Texturas').glob('T_L_*.png')):
        t = traer(f, DEST + '/Texturas')
        if f.stem.endswith('N'):
            t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('srgb', False)
        elif f.stem.endswith('Campo'):
            t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7); t.set_editor_property('srgb', False)
        guardar(t)


def crear(m, clase, x, y, **p):
    n = mel.create_material_expression(m, getattr(u, 'MaterialExpression' + clase), x, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    return n


def unir(a, s, b, e):
    assert mel.connect_material_expressions(a, s, b, e), (a.get_name(), s, e)


def sacar(a, s, p):
    assert mel.connect_material_property(a, s, p), (a.get_name(), s)


def codigo(m, texto, entradas, extras=()):
    n = crear(m, 'Custom', -300, 0, code=texto, output_type=C.CMOT_FLOAT3)
    li = []
    for k in entradas:
        i = u.CustomInput(); i.set_editor_property('input_name', k); li.append(i)
    n.set_editor_property('inputs', li)
    le = []
    for k, t in extras:
        o = u.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', t); le.append(o)
    n.set_editor_property('additional_outputs', le)
    for k, (o, s) in entradas.items():
        unir(o, s, n, k)
    return n


def material(nombre):
    r = DEST + '/Materiales/' + nombre
    m = lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset(nombre, DEST + '/Materiales', u.Material, u.MaterialFactoryNew())
    m.modify(); mel.delete_all_material_expressions(m)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    return m


def esc(m, n, v, y):
    return crear(m, 'ScalarParameter', -1100, y, parameter_name=n, default_value=v), ''


SUP = """
float f = CampoG.r * .56 + CampoF.r * .44 + (1 - saturate(AO)) * .22 + (CampoF.a - .5) * .16;
float k = saturate(Oxido);
float m = k > .985 ? 1 : k < .005 ? 0 : smoothstep(1 - k - .02, 1 - k + .05, f);
float borde = k < .005 ? 0 : smoothstep(1 - k - .14, 1 - k - .02, f) * (1 - m);
float3 pint = Tinte.rgb * Base * (.86 + .28 * CampoG.g);
pint = lerp(pint, pint * float3(.62, .5, .4), borde * .75);
float roce = CampoF.b * Suciedad * .55;
pint = lerp(pint, dot(pint, .33) * .4 + .34, roce);
float mugre = smoothstep(.5, .98, CampoG.a * .6 + CampoF.a * .4) * Suciedad;
pint *= 1 - .5 * mugre;
Metalico = lerp(saturate(Metal + roce * .4), .12, m);
Rug = saturate(lerp(Rugosidad + (CampoF.g - .5) * .16 + mugre * .22, .86, m));
float3 n = float3(NorP.xy * Relieve, NorP.z);
Nor = normalize(lerp(n, float3(NorO.xy * 1.2, NorO.z), m));
Ocl = AO;
float3 ox = lerp(dot(OxC, float3(.3, .59, .11)).xxx, OxC, .82) * (.42 + .62 * CampoG.g);
return lerp(pint, ox, m) * lerp(.5, 1, saturate(AO));
"""


def superficie():
    m = material('M_L_Superficie')
    uv = crear(m, 'TextureCoordinate', -2100, 0)
    e = crear(m, 'ScalarParameter', -2100, 120, parameter_name='Escala', default_value=1.0)
    mu = crear(m, 'Multiply', -1900, 0); unir(uv, '', mu, 'A'); unir(e, '', mu, 'B')
    g = crear(m, 'Multiply', -1900, 200, const_b=.31); unir(uv, '', g, 'A')
    def mues(x, y, t, tipo, coord, param=None):
        n = crear(m, 'TextureSampleParameter2D' if param else 'TextureSample', x, y, texture=t, sampler_type=tipo, **({'parameter_name': param} if param else {}))
        unir(coord, '', n, 'UVs'); return n
    lin, col, nor = S.SAMPLERTYPE_LINEAR_COLOR, S.SAMPLERTYPE_COLOR, S.SAMPLERTYPE_NORMAL
    a, b = mues(-1600, -700, tex('Campo'), lin, g), mues(-1600, -450, tex('Campo'), lin, uv)
    base = mues(-1600, -200, u.load_asset('/Engine/EngineResources/WhiteSquareTexture'), col, mu, 'Dibujo')
    np_ = mues(-1600, 50, tex('PinturaN'), nor, mu, 'RelieveTex')
    oc, on = mues(-1600, 300, tex('OxidoC'), col, uv), mues(-1600, 550, tex('OxidoN'), nor, uv)
    vc = crear(m, 'VertexColor', -1100, 900)
    ti = crear(m, 'VectorParameter', -1100, -300, parameter_name='Tinte', default_value=u.LinearColor(.5, .5, .5, 1))
    F1, F3 = C.CMOT_FLOAT1, C.CMOT_FLOAT3
    n = codigo(m, SUP, dict(CampoG=(a, 'RGBA'), CampoF=(b, 'RGBA'), Base=(base, 'RGB'), NorP=(np_, 'RGB'), OxC=(oc, 'RGB'), NorO=(on, 'RGB'), AO=(vc, 'R'), Tinte=(ti, ''),
                            Oxido=esc(m, 'Oxido', .3, 0), Suciedad=esc(m, 'Suciedad', .6, 100), Rugosidad=esc(m, 'Rugosidad', .55, 200), Metal=esc(m, 'Metal', 0, 300), Relieve=esc(m, 'Relieve', .5, 400)),
               [('Metalico', F1), ('Rug', F1), ('Nor', F3), ('Ocl', F1)])
    for s, p in (('return', P.MP_BASE_COLOR), ('Metalico', P.MP_METALLIC), ('Rug', P.MP_ROUGHNESS), ('Nor', P.MP_NORMAL), ('Ocl', P.MP_AMBIENT_OCCLUSION)):
        sacar(n, s, p)
    mel.recompile_material(m); guardar(m); return m


def luz():
    m = material('M_L_Luz'); m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    ti = crear(m, 'VectorParameter', -900, -200, parameter_name='Tinte', default_value=u.LinearColor(1, .5, .2, 1))
    t, vc = crear(m, 'Time', -900, 300), crear(m, 'VertexColor', -900, 450)
    n = codigo(m, """
float a = floor(T * 14), r = frac(sin(a * 12.9898) * 43758.5453), g = frac(sin(floor(T * .43) * 78.233) * 9631.73);
float corte = (g > .62 && r > .45) ? .85 : 0;
return Tinte.rgb * Fuerza * (1 - Parpadeo * corte) * lerp(1, saturate(AO), Sombra);
""", dict(T=(t, ''), Tinte=(ti, ''), Fuerza=esc(m, 'Fuerza', 6, 0), Parpadeo=esc(m, 'Parpadeo', 0, 100), Sombra=esc(m, 'Sombra', 0, 200), AO=(vc, 'R')))
    sacar(n, '', P.MP_EMISSIVE_COLOR); mel.recompile_material(m); guardar(m); return m


def capa():
    """Óxido y mugre que se ponen encima de los materiales que ya existen (SetOverlayMaterial)."""
    m = material('M_L_CapaOxido'); m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE)
    w, nw = crear(m, 'WorldPosition', -900, 0), crear(m, 'VertexNormalWS', -900, 120)
    tc, to = crear(m, 'TextureObject', -900, 260, texture=tex('Campo'), sampler_type=S.SAMPLERTYPE_LINEAR_COLOR), crear(m, 'TextureObject', -900, 420, texture=tex('OxidoC'), sampler_type=S.SAMPLERTYPE_COLOR)
    n = codigo(m, """
float3 a = abs(N); float3 q = W / 256.0;
float2 uv = a.z > a.x && a.z > a.y ? q.xy : a.x > a.y ? float2(q.y, -q.z) : float2(q.x, -q.z);
float4 g = Texture2DSample(TC, TCSampler, uv * .27 + .37), f = Texture2DSample(TC, TCSampler, uv);
float v = g.r * .56 + f.r * .44 + (a.z < .5 ? (f.a - .5) * .2 : 0);
float m = smoothstep(1 - Oxido - .02, 1 - Oxido + .06, v);
float mugre = smoothstep(.45, .95, g.a * .55 + f.g * .45) * Suciedad;
Opa = saturate(max(m * .94, mugre * .55 + Suciedad * .1));
Rug = lerp(.9, .84, m);
return lerp(float3(.035, .027, .02), Texture2DSample(TO, TOSampler, uv).rgb * (.42 + .6 * g.g), m);
""", dict(W=(w, ''), N=(nw, ''), TC=(tc, ''), TO=(to, ''), Oxido=esc(m, 'Oxido', .3, 600), Suciedad=esc(m, 'Suciedad', .6, 700)), [('Opa', C.CMOT_FLOAT1), ('Rug', C.CMOT_FLOAT1)])
    sacar(n, 'return', P.MP_BASE_COLOR); sacar(n, 'Opa', P.MP_OPACITY); sacar(n, 'Rug', P.MP_ROUGHNESS)
    mel.recompile_material(m); guardar(m)


sup, lz = superficie(), luz(); capa()
# ranura: (tinte lineal, óxido, rugosidad, metal, suciedad, relieve, escala, textura de dibujo, textura de relieve)
R = {
    'Teal': ((.035, .2, .21), .32, .5, 0, .8), 'Crema': ((.6, .49, .31), .25, .6, 0, .9), 'Rojo': ((.42, .035, .022), .25, .5, 0, .8), 'Mostaza': ((.62, .28, .025), .38, .52, 0, .8),
    'Gris': ((.15, .165, .175), .42, .5, .5, .8), 'Negro': ((.022, .024, .028), .24, .6, .2, .7), 'Metal': ((.5, .5, .49), .36, .38, .9, .8), 'Oxido': ((.3, .12, .05), 1, .9, 0, 1),
    'Cubierta': ((.17, .18, .19), .09, .72, .3, .9, 1.0, .5, 'CubiertaC', 'CubiertaN'), 'Diamante': ((.26, .27, .28), .36, .45, .8, .9, 1.0, 1.0, None, 'DiamanteN'),
    'Vinilo': ((.33, .018, .016), 0, .38, 0, .55), 'Madera': ((.72, .62, .52), 0, .7, 0, .9, 1.0, 1.0, 'MaderaC', 'MaderaN'), 'Goma': ((.018, .018, .02), 0, .7, 0, .5),
    'Cristal': ((.012, .03, .035), 0, .08, .1, .35, .05), 'Tela': ((.46, .05, .03), 0, .9, 0, 1), 'TelaClara': ((.66, .56, .4), .06, .85, 0, 1),
    'Pintura': ((.68, .47, .15), .16, .75, 0, 1), 'PinturaBlanca': ((.66, .65, .6), .16, .75, 0, 1), 'Carroceria': ((.5, .5, .5), .14, .34, .1, .7)}
L = {'NeonRojo': ((1, .035, .015), 4.2, .55, 0), 'NeonCian': ((.03, .75, .85), 3, .4, 0), 'NeonVerde': ((.03, 1, .2), 3.6, 0, 0), 'LuzCalida': ((1, .5, .18), 4, 0, 0), 'LuzFria': ((.1, .5, 1), .9, 0, 0),
     'Rotulo': ((1, .72, .38), 2.4, .35, 0), 'Interior': ((1, .47, .16), 4.5, 0, .92)}
mats = {}
for n, d in list(R.items()) + list(L.items()):
    r = DEST + '/Materiales/MI_L_' + n
    mi = lib.load_asset(r) if lib.does_asset_exist(r) else tools.create_asset('MI_L_' + n, DEST + '/Materiales', u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, lz if n in L else sup)
    mel.set_material_instance_vector_parameter_value(mi, 'Tinte', u.LinearColor(*d[0], 1))
    for k, v in zip(('Fuerza', 'Parpadeo', 'Sombra') if n in L else ('Oxido', 'Rugosidad', 'Metal', 'Suciedad', 'Relieve', 'Escala'), d[1:7]):
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    if len(d) > 7:
        if d[7]:
            mel.set_material_instance_texture_parameter_value(mi, 'Dibujo', tex(d[7]))
        mel.set_material_instance_texture_parameter_value(mi, 'RelieveTex', tex(d[8]))
    mel.update_material_instance(mi); guardar(mi); mats[n] = mi

if SOLO != 'materiales':
    ed = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for nombre, d in json.loads((D / 'Mallas.json').read_text()).items():
        if FILTRO and nombre not in FILTRO:
            continue
        op = u.FbxImportUI()
        for k, v in dict(import_mesh=True, import_as_skeletal=False, mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False).items():
            op.set_editor_property(k, v)
        o = op.get_editor_property('static_mesh_import_data')
        for k, v in dict(combine_meshes=True, auto_generate_collision=False, generate_lightmap_u_vs=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
                         vertex_color_import_option=u.VertexColorImportOption.REPLACE).items():
            o.set_editor_property(k, v)
        me = traer(D / 'FBX' / (nombre + '.fbx'), DEST + '/Mallas', op)
        for i, s in enumerate(me.get_editor_property('static_materials')):
            r = str(s.get_editor_property('material_slot_name')); assert r in mats, (nombre, r)
            me.set_material(i, mats[r])
        letras = nombre[-2:] in ('ES', 'EN')    # muy simplificadas dejan de leerse
        if d['tris'] > 5000:
            red = u.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=[
                u.StaticMeshReductionSettings(percent_triangles=1.0, screen_size=1.0), u.StaticMeshReductionSettings(percent_triangles=.5 if letras else .45, screen_size=.1 if letras else .32), u.StaticMeshReductionSettings(percent_triangles=.25 if letras else .15, screen_size=.03 if letras else .09)])
            ed.set_lods(me, red)
        b = me.get_bounding_box(); guardar(me)
        u.log('REST_MALLA %s lods=%d %s %s' % (nombre, ed.get_lod_count(me), b.min, b.max))
u.log('RESTAURANTE_IMPORT_OK')
