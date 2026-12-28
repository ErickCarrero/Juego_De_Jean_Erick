"""Materiales del modo creativo: el brillo de lo elegido y la pintura sobre las texturas originales.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering
"""
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
P = unreal.MaterialProperty
S = unreal.CustomMaterialOutputType
CARPETA = "/Game/Creativo"


def nuevo(nombre):
    ruta = CARPETA + "/" + nombre
    if eal.does_asset_exist(ruta):
        eal.delete_asset(ruta)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nombre, CARPETA, unreal.Material, unreal.MaterialFactoryNew())
    assert m, ruta
    return m


def crear(mat, clase, x, y, **p):
    n = mel.create_material_expression(mat, clase, x, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    return n


def unir(o, salida, d, entrada):
    assert mel.connect_material_expressions(o, salida, d, entrada), (o.get_name(), salida, d.get_name(), entrada)


def poner(o, salida, prop):
    assert mel.connect_material_property(o, salida, prop), (o.get_name(), salida, str(prop))


def cerrar(mat):
    mel.recompile_material(mat)
    assert eal.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log("CREATIVO_MATERIAL_OK " + mat.get_name())


# Se ve a traves de lo que tenga delante: en un monton de tubos hay que saber cual esta elegido.
m = nuevo("M_CreativoMarca")
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("disable_depth_test", True)
m.set_editor_property("two_sided", False)
c = crear(m, unreal.MaterialExpressionVectorParameter, -500, 0, parameter_name="Color", default_value=unreal.LinearColor(.1, 1, .7, .3))
# Borde marcado y centro suave, para que siga viendose la textura. Sin la exposicion del mapa, que lo volvia opaco.
e = crear(m, unreal.MaterialExpressionEyeAdaptationInverse, -300, -120)
unir(c, "", e, "")
poner(e, "", P.MP_EMISSIVE_COLOR)
f = crear(m, unreal.MaterialExpressionFresnel, -700, 260, exponent=2.2, base_reflect_fraction=.35)
x = crear(m, unreal.MaterialExpressionMultiply, -250, 200)
unir(c, "A", x, "A")
unir(f, "", x, "B")
s = crear(m, unreal.MaterialExpressionMultiply, -100, 200, const_b=2.)
unir(x, "", s, "A")
poner(s, "", P.MP_OPACITY)
cerrar(m)

m = nuevo("M_CreativoTinte")
T = unreal.MaterialSamplerType
texturas = [("Base", T.SAMPLERTYPE_COLOR, "/Engine/EngineResources/WhiteSquareTexture"),
            ("Normal", T.SAMPLERTYPE_NORMAL, "/Engine/EngineMaterials/FlatNormal"),
            ("ORM", T.SAMPLERTYPE_LINEAR_COLOR, "/Engine/EngineMaterials/DefaultWhiteGrid_Low"),
            ("Luz", T.SAMPLERTYPE_COLOR, "/Engine/EngineResources/WhiteSquareTexture")]
nodos = {}
for i, (nombre, tipo, defecto) in enumerate(texturas):
    # Las texturas del motor no siempre estan en el registro de recursos al correr sin ventana.
    tex = unreal.load_object(None, defecto + "." + defecto.split("/")[-1])
    assert tex or nombre == "ORM", defecto
    if nombre == "ORM":
        # Sirve cualquiera sin sRGB del propio juego; cada pieza pone la suya.
        filtro = [a for a in eal.list_assets("/Game/Minas", recursive=True) if a.split(".")[-1].endswith("_ORM")]
        assert filtro, "sin ORM en Minas"
        tex = eal.load_asset(filtro[0])
        if tex.get_editor_property("compression_settings") == unreal.TextureCompressionSettings.TC_MASKS:
            tipo = T.SAMPLERTYPE_MASKS
    nodos[nombre] = crear(m, unreal.MaterialExpressionTextureSampleParameter2D, -1000, i * 280, parameter_name=nombre, texture=tex, sampler_type=tipo)
    nodos["Con" + nombre] = crear(m, unreal.MaterialExpressionScalarParameter, -1000, i * 280 + 220, parameter_name="Con" + nombre, default_value=0.0)
nodos["Tinte"] = crear(m, unreal.MaterialExpressionVectorParameter, -1000, 1200, parameter_name="Tinte", default_value=unreal.LinearColor(1, 1, 1, 1))

n = crear(m, unreal.MaterialExpressionCustom, -500, 200, output_type=S.CMOT_FLOAT3, code="""
// El dibujo de la textura se conserva como claro y oscuro del color nuevo.
float claro = dot(Base, float3(.3, .59, .11));
float dibujo = lerp(1.0, saturate(pow(max(claro, 1e-4), .6) * 1.55 + .1), ConBase);
Normales = normalize(lerp(float3(0, 0, 1), Normal, ConNormal));
Rug = lerp(.7, ORM.g, ConORM);
Metal = lerp(0.0, ORM.b * .5, ConORM);
Oclusion = lerp(1.0, ORM.r, ConORM);
Brillo = Luz * ConLuz * 2.0;
return Tinte.rgb * dibujo;
""")
entradas = []
for k in nodos:
    e = unreal.CustomInput()
    e.set_editor_property("input_name", k)
    entradas.append(e)
n.set_editor_property("inputs", entradas)
salidas = []
for k, t in [("Normales", S.CMOT_FLOAT3), ("Rug", S.CMOT_FLOAT1), ("Metal", S.CMOT_FLOAT1), ("Oclusion", S.CMOT_FLOAT1), ("Brillo", S.CMOT_FLOAT3)]:
    e = unreal.CustomOutput()
    e.set_editor_property("output_name", k)
    e.set_editor_property("output_type", t)
    salidas.append(e)
n.set_editor_property("additional_outputs", salidas)
for k, o in nodos.items():
    unir(o, "", n, k)
poner(n, "return", P.MP_BASE_COLOR)
poner(n, "Normales", P.MP_NORMAL)
poner(n, "Rug", P.MP_ROUGHNESS)
poner(n, "Metal", P.MP_METALLIC)
poner(n, "Oclusion", P.MP_AMBIENT_OCCLUSION)
poner(n, "Brillo", P.MP_EMISSIVE_COLOR)
m.set_editor_property("used_with_instanced_static_meshes", True)
cerrar(m)
unreal.log("CREATIVO_MATERIALES_FIN")
