"""Visitas del restaurante hacia /Game/Visitantes (autos) y /Game/Personajes/Visitantes (humanos y mascotas).
UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta absoluta> -RenderOffscreen -dx11 -unattended   (los LOD necesitan el editor completo)
VISITAS=materiales,autos,gente,clientes limita lo que se trae (clientes: clips Comer, Beber y Conducir de los cuatro pueblos); VISITA_SOLO=Perro,... una lista."""
import unreal as u, json, os, sys
from pathlib import Path
D = Path(__file__).resolve().parent; RAIZ = D.parent.parent
sys.path.insert(0, str(RAIZ / 'Tools'))
import MaterialPersonaje as MP
import ImportarPuerto as IP
lib, mel = u.EditorAssetLibrary, u.MaterialEditingLibrary
P = u.MaterialProperty
AUTOS, GENTE = '/Game/Visitantes', '/Game/Personajes/Visitantes'
QUE = os.getenv('VISITAS', 'materiales,autos,gente,clientes').split(','); SOLO = [x for x in os.getenv('VISITA_SOLO', '').split(',') if x]
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
guardar, cargar, opciones = IP.guardar, IP.cargar, IP.opciones


def material(nombre, luz):
    m = MP.abrir(AUTOS + '/Materiales/' + nombre, u.Material, u.MaterialFactoryNew()); mel.delete_all_material_expressions(m)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_ADDITIVE if luz else u.BlendMode.BLEND_TRANSLUCENT)
    if luz: m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    else: m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    def n(c, x, y, **k):
        e = mel.create_material_expression(m, getattr(u, 'MaterialExpression' + c), x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def une(a, b, e, s=''): assert mel.connect_material_expressions(a, s, b, e), (nombre, e)
    return m, n, une


def vidrio():
    m, n, une = material('M_V_Vidrio', False)
    c = n('VectorParameter', -800, 0, parameter_name='Tinte', default_value=u.LinearColor(.035, .06, .07, 1)); f = n('Fresnel', -800, 220, exponent=3.0, base_reflect_fraction=.04)
    a = n('LinearInterpolate', -500, 220, const_a=.10, const_b=.55); une(f, a, 'Alpha')
    r, e = n('Constant', -500, 400, r=.05), n('Constant', -500, 480, r=.9)
    for o, p in ((c, P.MP_BASE_COLOR), (a, P.MP_OPACITY), (r, P.MP_ROUGHNESS), (e, P.MP_SPECULAR)): assert mel.connect_material_property(o, '', p)
    mel.recompile_material(m); guardar(m); return m


def llama():
    """Fuerza y color por dato de la pieza: 0 fuerza, 1 a 3 color."""
    m, n, une = material('M_V_Estela', True)
    f = n('ScalarParameter', -1000, 0, parameter_name='Fuerza', default_value=1.0, use_custom_primitive_data=True, primitive_data_index=0)
    c = n('VectorParameter', -1000, 120, parameter_name='Color', default_value=u.LinearColor(.12, .5, 1, 1), use_custom_primitive_data=True, primitive_data_index=1)
    fr = n('Fresnel', -1000, 340, exponent=1.0, base_reflect_fraction=0.0); i = n('OneMinus', -820, 340); une(fr, i, ''); w = n('Power', -660, 340, const_exponent=1.6); une(i, w, 'Base')
    ex = n('EyeAdaptationInverse', -1000, 520); a = n('Multiply', -480, 0); une(f, a, 'A'); une(w, a, 'B'); b = n('Multiply', -320, 60); une(a, b, 'A'); une(c, b, 'B'); d = n('Multiply', -160, 60); une(b, d, 'A'); une(ex, d, 'B')
    assert mel.connect_material_property(d, '', P.MP_EMISSIVE_COLOR); mel.recompile_material(m); guardar(m); return m


def instancias():
    B = '/Game/Restaurante/Materiales/'; T = '/Game/Restaurante/Texturas/T_L_'; r = {}
    # (tinte, oxido, rugosidad, metal, suciedad, relieve, escala)
    S = {'Pintura1': ((.45, .1, .05), .035, .24, .12, .22, .12), 'Pintura2': ((.72, .64, .48), .03, .28, .05, .25, .12), 'Cromo': ((.78, .79, .8), .02, .14, 1, .15, .05), 'Laton': ((.72, .43, .14), .03, .27, .95, .3, .1),
         'Asiento': ((.36, .15, .06), 0, .42, 0, .35, .6), 'Interior2': ((.055, .05, .055), 0, .75, 0, .4, .4), 'Goma2': ((.02, .02, .022), 0, .72, 0, .4, .3), 'Lona2': ((.35, .28, .12), 0, .9, 0, .5, 1),
         'Roca2': ((.2, .19, .2), 0, .92, 0, .6, 1), 'Hoja': ((.09, .28, .05), 0, .75, 0, .2, .3), 'Madera2': ((.62, .42, .26), 0, .5, 0, .3, .8)}
    L = {'Faro': ((1, .84, .58), 5.0), 'Piloto': ((1, .05, .02), 2.6), 'Impulso': ((.15, .6, 1), 4.0), 'Aguja2': ((1, .6, .2), 1.5)}
    for n, d in list(S.items()) + list(L.items()):
        mi = MP.abrir(AUTOS + '/Materiales/MI_V_' + n, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, u.load_asset(B + ('M_L_Luz' if n in L else 'M_L_Superficie'))); mel.set_material_instance_vector_parameter_value(mi, 'Tinte', u.LinearColor(*d[0], 1))
        for k, v in zip(('Fuerza',) if n in L else ('Oxido', 'Rugosidad', 'Metal', 'Suciedad', 'Relieve'), d[1:]): mel.set_material_instance_scalar_parameter_value(mi, k, v)
        if n == 'Madera2': mel.set_material_instance_texture_parameter_value(mi, 'Dibujo', u.load_asset(T + 'MaderaC')); mel.set_material_instance_texture_parameter_value(mi, 'RelieveTex', u.load_asset(T + 'MaderaN'))
        mel.update_material_instance(mi); guardar(mi)


def texturas():
    m = {}
    for k, tipo in (('ColorA', 0), ('ColorB', 0), ('Luz', 0), ('ORM', 1), ('Normal', 2)):
        t = cargar('Arte/Visitantes/T_Visita_%s.png' % k, GENTE)
        if tipo: t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS if tipo == 1 else u.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('srgb', False)
        if tipo == 2: t.set_editor_property('flip_green_channel', True)
        guardar(t); m[k] = t
    for c in 'AB': MP.instancia('MI_Visita_' + c, dict(Color=m['Color' + c], ORM=m['ORM'], Normal=m['Normal'], Luz=m['Luz']), {'LuzFuerza': 1.6, 'Relleno': .13, 'BordeFuerza': .5, 'Claridad': 1.05, 'Piel': .55})


def auto(n, tris):
    op = opciones(False); d = op.get_editor_property('static_mesh_import_data')
    for k, v in dict(auto_generate_collision=False, generate_lightmap_u_vs=False, combine_meshes=True, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, vertex_color_import_option=u.VertexColorImportOption.REPLACE).items(): d.set_editor_property(k, v)
    m = cargar('Arte/Visitantes/FBX/%s.fbx' % n, AUTOS, op)
    for i, x in enumerate(m.get_editor_property('static_materials')):
        k = str(x.get_editor_property('material_slot_name')); a = '/Game/Restaurante/Materiales/MI_L_' + k
        r = u.load_asset(AUTOS + '/Materiales/' + ('M_V_Estela' if n == 'SM_V_Estela' else 'M_V_Vidrio' if k == 'Vidrio' else 'MI_V_' + k)) if n != 'SM_V_Plazas' else u.load_asset(a); assert r, (n, k); m.set_material(i, r)
    if tris > 2500:
        S = u.StaticMeshReductionSettings; u.get_editor_subsystem(u.StaticMeshEditorSubsystem).set_lods(m, u.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=[S(percent_triangles=1.0, screen_size=1.0), S(percent_triangles=.42, screen_size=.24), S(percent_triangles=.12, screen_size=.075), S(percent_triangles=.03, screen_size=.02)]))
    guardar(m); b = m.get_bounding_box(); u.log('VISITA_AUTO %s %s %s' % (n, b.min, b.max))


def clips(n, carpeta, prefijo, destino, sk, lista):
    for c in lista:
        op = opciones(True, import_mesh=False, import_animations=True, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION, original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH, skeleton=sk); ad = op.get_editor_property('anim_sequence_import_data')
        ad.set_editor_property('animation_length', u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME); ad.set_editor_property('remove_redundant_keys', False); ad.set_editor_property('import_custom_attribute', False)
        q = cargar('%s/%s%s_%s.fbx' % (carpeta, prefijo, n, c), destino, op); assert isinstance(q, u.AnimSequence); guardar(q); u.log('VISITA_CLIP %s %.3f' % (q.get_name(), q.get_play_length()))


def ser(n):
    s = GENTE + '/SKM_Vis_' + n; op = opciones(True); d = op.get_editor_property('skeletal_mesh_import_data'); d.set_editor_property('vertex_color_import_option', u.VertexColorImportOption.REPLACE); d.set_editor_property('update_skeleton_reference_pose', True)
    if lib.does_asset_exist(s + '_Skeleton'): op.set_editor_property('skeleton', u.load_asset(s + '_Skeleton'))
    m = cargar('Arte/Visitantes/FBX/SKM_Vis_%s.fbx' % n, GENTE, op); mi = u.load_asset(MP.CARPETA + '/MI_Visita_A')
    m.set_editor_property('materials', [u.SkeletalMaterial(material_interface=mi, material_slot_name=x.get_editor_property('material_slot_name')) for x in m.get_editor_property('materials')])
    u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem).regenerate_lod(m, 4); guardar(m); sk = m.get_editor_property('skeleton'); guardar(sk); b = m.get_bounds(); u.log('VISITA_SER %s %s %s' % (n, b.origin, b.box_extent))
    clips(n, 'Arte/Visitantes/Acciones', 'AN_Vis_', GENTE, sk, sorted(f.stem.rsplit('_', 1)[1] for f in (D / 'Acciones').glob('AN_Vis_%s_*.fbx' % n)))


if 'materiales' in QUE: vidrio(); llama(); instancias(); texturas()
elif 'texturas' in QUE: texturas()
if 'autos' in QUE:
    for n, d in json.loads((D / 'Mallas.json').read_text()).items():
        if not SOLO or n[5:] in SOLO: auto(n, d['tris'])
if 'gente' in QUE:
    for f in sorted((D / 'FBX').glob('SKM_Vis_*.fbx')):
        if not SOLO or f.stem[8:] in SOLO: ser(f.stem[8:])
if 'clientes' in QUE:
    for n in ('Lumbrea', 'Bruk', 'Vexi', 'Glorp'):
        if not SOLO or n in SOLO: clips(n, 'Arte/Clientes/Acciones', 'AN_Cli_', IP.GENTE, u.load_asset(IP.GENTE + '/SKM_Cli_%s' % n).get_editor_property('skeleton'), ('Comer', 'Beber', 'Conducir'))
if 'beber' in QUE:      # solo el clip de beber, sin tocar mallas ni los demas clips
    for n in ('Rosa', 'Ramon', 'Pia', 'Noa'): clips(n, 'Arte/Visitantes/Acciones', 'AN_Vis_', GENTE, u.load_asset(GENTE + '/SKM_Vis_%s' % n).get_editor_property('skeleton'), ('Beber',))
    for n in ('Lumbrea', 'Bruk', 'Vexi', 'Glorp'): clips(n, 'Arte/Clientes/Acciones', 'AN_Cli_', IP.GENTE, u.load_asset(IP.GENTE + '/SKM_Cli_%s' % n).get_editor_property('skeleton'), ('Beber',))
u.log('VISITAS_IMPORT_OK')
