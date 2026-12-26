"""Clientes y utensilios de Puerto Madera (Arte/Clientes, Arte/Cocina) hacia /Game/Personajes/Puerto y /Game/Nave/Cocina.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering
"""
import os
import sys
import unreal as u
RAIZ = os.path.join(u.SystemLibrary.get_project_directory(), "")
sys.path.insert(0, os.path.join(RAIZ, "Tools"))
import MaterialPersonaje as MP
eal, mel = u.EditorAssetLibrary, u.MaterialEditingLibrary
GENTE, COCINA = "/Game/Personajes/Puerto", "/Game/Nave/Cocina"
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")


def guardar(o): assert eal.save_loaded_asset(o, only_if_is_dirty=False), str(o)


def cargar(ruta, destino, op=None):
    t = u.AssetImportTask()
    for k, v in dict(filename=os.path.join(RAIZ, ruta), destination_path=destino, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items(): t.set_editor_property(k, v)
    if op: t.set_editor_property("options", op)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    r = list(t.get_editor_property("imported_object_paths"))
    assert r, ruta
    return u.load_asset(r[0])


def texturas():
    m = {}
    for k, tipo in (("ColorA", 0), ("ColorB", 0), ("Luz", 0), ("ORM", 1), ("Normal", 2)):
        t = cargar("Arte/Clientes/T_Puerto_%s.png" % k, GENTE)
        if tipo:
            t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS if tipo == 1 else u.TextureCompressionSettings.TC_NORMALMAP)
            t.set_editor_property("srgb", False)
        if tipo == 2: t.set_editor_property("flip_green_channel", True)
        guardar(t); m[k] = t
    return m


def vidrio():
    ruta = GENTE + "/M_Pecera"
    if eal.does_asset_exist(ruta): return eal.load_asset(ruta)
    m = MP.abrir(ruta, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE)
    m.set_editor_property("used_with_skeletal_mesh", True)
    n = lambda c, x, y: mel.create_material_expression(m, c, x, y)
    col = n(u.MaterialExpressionVectorParameter, -800, 0); col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", u.LinearColor(.16, .55, .62, 1))
    f = n(u.MaterialExpressionFresnel, -800, 250); f.set_editor_property("exponent", 2.6); f.set_editor_property("base_reflect_fraction", 0.0)
    a = n(u.MaterialExpressionLinearInterpolate, -500, 250); a.set_editor_property("const_a", .10); a.set_editor_property("const_b", .62)
    mel.connect_material_expressions(f, "", a, "Alpha")
    ex = n(u.MaterialExpressionEyeAdaptationInverse, -800, 420)
    l = n(u.MaterialExpressionMultiply, -500, 60); mel.connect_material_expressions(col, "", l, "A"); mel.connect_material_expressions(f, "", l, "B")
    l2 = n(u.MaterialExpressionMultiply, -300, 60); mel.connect_material_expressions(l, "", l2, "A"); mel.connect_material_expressions(ex, "", l2, "B")
    r = n(u.MaterialExpressionConstant, -500, 420); r.set_editor_property("r", .06)
    P = u.MaterialProperty
    for o, p in ((col, P.MP_BASE_COLOR), (l2, P.MP_EMISSIVE_COLOR), (a, P.MP_OPACITY), (r, P.MP_ROUGHNESS)): assert mel.connect_material_property(o, "", p)
    mel.recompile_material(m); guardar(m)
    return m


def vapor():
    """Volumen blando sin luz: vapor, burbujas y llamas. El dato 0 es la opacidad y del 1 al 3 el color."""
    ruta = COCINA + "/M_Vapor"
    if eal.does_asset_exist(ruta): return
    m = MP.abrir(ruta, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    n = lambda c, x, y: mel.create_material_expression(m, c, x, y)
    def dato(nombre, i, y, vec=False):
        p = n(u.MaterialExpressionVectorParameter if vec else u.MaterialExpressionScalarParameter, -900, y)
        p.set_editor_property("parameter_name", nombre); p.set_editor_property("use_custom_primitive_data", True); p.set_editor_property("primitive_data_index", i); return p
    a, c = dato("Alfa", 0, 0), dato("Color", 1, 200, True)
    f = n(u.MaterialExpressionFresnel, -900, 420); f.set_editor_property("exponent", 1.0); f.set_editor_property("base_reflect_fraction", 0.0)
    i = n(u.MaterialExpressionOneMinus, -700, 420); mel.connect_material_expressions(f, "", i, "")
    p = n(u.MaterialExpressionPower, -520, 420); p.set_editor_property("const_exponent", 1.7); mel.connect_material_expressions(i, "", p, "Base")
    o = n(u.MaterialExpressionMultiply, -340, 200); mel.connect_material_expressions(a, "", o, "A"); mel.connect_material_expressions(p, "", o, "B")
    d = n(u.MaterialExpressionDepthFade, -160, 200); d.set_editor_property("fade_distance_default", 5.0); mel.connect_material_expressions(o, "", d, "InOpacity" if False else "Opacity")
    ex = n(u.MaterialExpressionEyeAdaptationInverse, -900, 620); e = n(u.MaterialExpressionMultiply, -340, 0); mel.connect_material_expressions(c, "", e, "A"); mel.connect_material_expressions(ex, "", e, "B")
    P = u.MaterialProperty; assert mel.connect_material_property(e, "", P.MP_EMISSIVE_COLOR); assert mel.connect_material_property(d, "", P.MP_OPACITY)
    mel.recompile_material(m); guardar(m)


def materiales(t):
    def mi(n, c, esc=None, col=None):
        return MP.instancia(n, dict(Color=t["Color" + c], ORM=t["ORM"], Normal=t["Normal"], Luz=t["Luz"]), dict({"LuzFuerza": 1.6, "Relleno": .13, "BordeFuerza": .5, "Claridad": 1.05, "Piel": .55}, **(esc or {})), col)
    velo = {"Relleno": .62, "LuzFuerza": .5, "BordeFuerza": .8, "Piel": .9}
    return dict(A=mi("MI_Puerto_A", "A"), B=mi("MI_Puerto_B", "B"), VA=mi("MI_Puerto_VeloA", "A", velo), VB=mi("MI_Puerto_VeloB", "B", velo), Pecera=vidrio())


def opciones(esq, **k):
    op = u.FbxImportUI()
    for a, v in dict(dict(import_mesh=True, import_as_skeletal=esq, import_animations=False, import_materials=False, import_textures=False, create_physics_asset=False, automated_import_should_detect_type=False,
                          mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if esq else u.FBXImportType.FBXIT_STATIC_MESH), **k).items(): op.set_editor_property(a, v)
    return op


def cliente(n, mats):
    s = "SKM_Cli_" + n
    op = opciones(True); d = op.get_editor_property("skeletal_mesh_import_data")
    d.set_editor_property("vertex_color_import_option", u.VertexColorImportOption.REPLACE); d.set_editor_property("update_skeleton_reference_pose", True)
    if eal.does_asset_exist(GENTE + "/" + s + "_Skeleton"): op.set_editor_property("skeleton", u.load_asset(GENTE + "/" + s + "_Skeleton"))
    m = cargar("Arte/Clientes/%s.fbx" % s, GENTE, op)
    r = [mats["A"], mats["VA"] if n == "Lumbrea" else mats["Pecera"]]
    m.set_editor_property("materials", [u.SkeletalMaterial(material_interface=r[1 if "Velo" in str(x.get_editor_property("material_slot_name")) or "Pecera" in str(x.get_editor_property("material_slot_name")) else 0],
                                                           material_slot_name=x.get_editor_property("material_slot_name")) for x in m.get_editor_property("materials")])
    sub = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    u.log("CLIENTE_LOD %s %s" % (n, sub.regenerate_lod(m, 3)))
    guardar(m); sk = m.get_editor_property("skeleton"); guardar(sk)
    b = m.get_bounds(); u.log("CLIENTE_MEDIDA %s %s %s" % (n, b.origin, b.box_extent)); assert 70 < b.box_extent.z < 125
    for clip in ("Reposo", "Caminar", "Llevar", "Impaciente", "Enojo", "Feliz"):
        op = opciones(True, import_mesh=False, import_animations=True, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION, original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH, skeleton=sk)
        ad = op.get_editor_property("anim_sequence_import_data")
        ad.set_editor_property("animation_length", u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME); ad.set_editor_property("remove_redundant_keys", False); ad.set_editor_property("import_custom_attribute", False)
        q = cargar("Arte/Clientes/Acciones/AN_Cli_%s_%s.fbx" % (n, clip), GENTE, op)
        assert isinstance(q, u.AnimSequence); guardar(q); u.log("CLIENTE_CLIP %s %.3f" % (q.get_name(), q.get_play_length()))


def pieza(f, mats):
    op = opciones(False); d = op.get_editor_property("static_mesh_import_data")
    for k, v in dict(auto_generate_collision=False, generate_lightmap_u_vs=False, combine_meshes=True, vertex_color_import_option=u.VertexColorImportOption.REPLACE).items(): d.set_editor_property(k, v)
    m = cargar("Arte/Cocina/FBX/" + f, COCINA, op)
    for i, x in enumerate(m.get_editor_property("static_materials")):
        k = str(x.get_editor_property("material_slot_name")); m.set_material(i, mats["Pecera"] if "Pecera" in k else mats["VA"] if "Velo" in k else mats["A"])
    guardar(m); b = m.get_bounding_box(); u.log("COCINA_MEDIDA %s %s %s" % (f, b.min, b.max))


if __name__ == "__main__":
    solo = os.environ.get("PUERTO", "clientes,cocina")
    mats = materiales(texturas())
    if "clientes" in solo:
        for n in ("Lumbrea", "Bruk", "Vexi", "Glorp"): cliente(n, mats)
    c = os.path.join(RAIZ, "Arte/Cocina/FBX")
    if "cocina" in solo and os.path.isdir(c):
        vapor()
        for f in sorted(os.listdir(c)): pieza(f, mats)
    u.log("PUERTO_OK")
