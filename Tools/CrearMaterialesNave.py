# Crea los materiales sci-fi de la nave-tienda en /Game/Nave/Materiales.
# No usa texturas: los paneles, las juntas y la mugre se calculan en el material,
# en coordenadas del mundo, asi que no se estiran aunque la nave cambie de tamano.
#
# Como correrlo (con el editor cerrado), desde la carpeta del proyecto:
#   "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" JeanErick.uproject -run=pythonscript -script="Tools/CrearMaterialesNave.py"
# O dentro del editor: Tools > Execute Python Script.
# Si ya existen, los vuelve a crear con los valores de abajo.

import unreal

CARPETA = "/Game/Nave/Materiales"
MAESTRO = "M_NaveSciFi"

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

CODIGO_PANELES = """
float3 p = WP / max(Size, 1.0);
float3 an = abs(N);
float2 uv = an.z > 0.5 ? p.xy : (an.x > 0.5 ? p.yz : p.xz);
float2 f = abs(frac(uv) - 0.5);
float edge = 0.5 - max(f.x, f.y);
float lin = 1.0 - smoothstep(Line * 0.5, Line, edge);
float2 cell = floor(uv);
float h = frac(sin(dot(cell, float2(12.9898, 78.233))) * 43758.5453);
float2 g = uv * 0.37 + 3.1;
float2 i = floor(g);
float2 fr = frac(g);
fr = fr * fr * (3.0 - 2.0 * fr);
float a = frac(sin(dot(i, float2(127.1, 311.7))) * 43758.5453);
float b = frac(sin(dot(i + float2(1, 0), float2(127.1, 311.7))) * 43758.5453);
float c = frac(sin(dot(i + float2(0, 1), float2(127.1, 311.7))) * 43758.5453);
float d = frac(sin(dot(i + float2(1, 1), float2(127.1, 311.7))) * 43758.5453);
float n = lerp(lerp(a, b, fr.x), lerp(c, d, fr.x), fr.y);
float shade = lerp(1.0, 0.3, lin) * lerp(1.0 - Variation, 1.0, h) * lerp(1.0 - Grime, 1.0, n);
float rough = lin * 0.3 + (1.0 - n) * Grime * 0.4;
return float4(shade, rough, lin, n);
"""

# Zona: (color, metalico, rugosidad, tamano de panel en cm, grosor de junta,
#        variacion entre paneles, mugre, color de brillo, intensidad de brillo)
ZONAS = {
    "Suelo":             ((0.05, 0.055, 0.06), 0.9, 0.45, 100.0, 0.03, 0.25, 0.50, (0, 0, 0), 0.0),
    "Paredes":           ((0.45, 0.45, 0.42), 0.2, 0.60, 200.0, 0.015, 0.15, 0.45, (0, 0, 0), 0.0),
    "MostradorVentas":   ((0.80, 0.25, 0.04), 0.3, 0.50, 50.0, 0.03, 0.10, 0.35, (0, 0, 0), 0.0),
    "Exhibidores":       ((0.05, 0.15, 0.35), 0.6, 0.30, 50.0, 0.04, 0.10, 0.30, (0.1, 0.4, 1.0), 0.5),
    "Tablero":           ((0.02, 0.05, 0.02), 0.0, 0.20, 25.0, 0.06, 0.30, 0.10, (0.1, 1.0, 0.25), 3.0),
    "MostradorMisiones": ((0.80, 0.55, 0.02), 0.3, 0.50, 50.0, 0.03, 0.10, 0.35, (0, 0, 0), 0.0),
    "Computadora":       ((0.05, 0.02, 0.08), 0.5, 0.30, 25.0, 0.06, 0.20, 0.10, (0.5, 0.15, 1.0), 3.0),
    "Entrada":           ((0.02, 0.08, 0.08), 0.0, 0.40, 50.0, 0.05, 0.00, 0.00, (0.1, 0.9, 0.9), 4.0),
    "Bodega":            ((0.45, 0.05, 0.04), 0.4, 0.60, 40.0, 0.05, 0.20, 0.60, (0, 0, 0), 0.0),
}


def borrar_si_existe(ruta):
    if eal.does_asset_exist(ruta):
        eal.delete_asset(ruta)


def nodo(mat, clase, x, y):
    return mel.create_material_expression(mat, clase, x, y)


def escalar(mat, nombre, valor, x, y):
    n = nodo(mat, unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", nombre)
    n.set_editor_property("default_value", valor)
    return n


def vector(mat, nombre, valor, x, y):
    n = nodo(mat, unreal.MaterialExpressionVectorParameter, x, y)
    n.set_editor_property("parameter_name", nombre)
    n.set_editor_property("default_value", unreal.LinearColor(valor[0], valor[1], valor[2], 1.0))
    return n


def mascara(mat, canal, x, y):
    n = nodo(mat, unreal.MaterialExpressionComponentMask, x, y)
    for c in "rgba":
        n.set_editor_property(c, c == canal)
    return n


def crear_maestro():
    ruta = CARPETA + "/" + MAESTRO
    borrar_si_existe(ruta)
    mat = tools.create_asset(MAESTRO, CARPETA, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    wp = nodo(mat, unreal.MaterialExpressionWorldPosition, -1200, 0)
    normal = nodo(mat, unreal.MaterialExpressionVertexNormalWS, -1200, 100)
    size = escalar(mat, "PanelSize", 100.0, -1200, 200)
    line = escalar(mat, "LineWidth", 0.03, -1200, 300)
    variation = escalar(mat, "Variation", 0.2, -1200, 400)
    grime = escalar(mat, "Grime", 0.4, -1200, 500)

    custom = nodo(mat, unreal.MaterialExpressionCustom, -850, 200)
    custom.set_editor_property("code", CODIGO_PANELES)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("description", "Paneles")
    entradas = []
    for nombre in ("WP", "N", "Size", "Line", "Variation", "Grime"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nombre)
        entradas.append(ci)
    custom.set_editor_property("inputs", entradas)
    for origen, nombre in ((wp, "WP"), (normal, "N"), (size, "Size"), (line, "Line"),
                           (variation, "Variation"), (grime, "Grime")):
        mel.connect_material_expressions(origen, "", custom, nombre)

    sombra = mascara(mat, "r", -600, 100)
    rug_extra = mascara(mat, "g", -600, 300)
    mel.connect_material_expressions(custom, "", sombra, "")
    mel.connect_material_expressions(custom, "", rug_extra, "")

    color = vector(mat, "Color", (0.5, 0.5, 0.5), -600, -100)
    base = nodo(mat, unreal.MaterialExpressionMultiply, -350, 0)
    mel.connect_material_expressions(color, "", base, "A")
    mel.connect_material_expressions(sombra, "", base, "B")
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    metal = escalar(mat, "Metallic", 0.5, -350, 150)
    mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)

    rug = escalar(mat, "Roughness", 0.5, -600, 400)
    suma = nodo(mat, unreal.MaterialExpressionAdd, -350, 300)
    mel.connect_material_expressions(rug, "", suma, "A")
    mel.connect_material_expressions(rug_extra, "", suma, "B")
    mel.connect_material_property(suma, "", unreal.MaterialProperty.MP_ROUGHNESS)

    brillo_color = vector(mat, "EmissiveColor", (0, 0, 0), -600, 550)
    brillo = escalar(mat, "EmissiveStrength", 0.0, -600, 700)
    m1 = nodo(mat, unreal.MaterialExpressionMultiply, -350, 550)
    mel.connect_material_expressions(brillo_color, "", m1, "A")
    mel.connect_material_expressions(brillo, "", m1, "B")
    m2 = nodo(mat, unreal.MaterialExpressionMultiply, -200, 550)
    mel.connect_material_expressions(m1, "", m2, "A")
    mel.connect_material_expressions(sombra, "", m2, "B")
    mel.connect_material_property(m2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def crear_instancia(maestro, zona, v):
    nombre = "MI_Nave_" + zona
    borrar_si_existe(CARPETA + "/" + nombre)
    mi = tools.create_asset(nombre, CARPETA, unreal.MaterialInstanceConstant,
                            unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, maestro)
    color, metal, rug, panel, junta, var, mugre, brillo_color, brillo = v
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*color, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metal)
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rug)
    mel.set_material_instance_scalar_parameter_value(mi, "PanelSize", panel)
    mel.set_material_instance_scalar_parameter_value(mi, "LineWidth", junta)
    mel.set_material_instance_scalar_parameter_value(mi, "Variation", var)
    mel.set_material_instance_scalar_parameter_value(mi, "Grime", mugre)
    mel.set_material_instance_vector_parameter_value(mi, "EmissiveColor", unreal.LinearColor(*brillo_color, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", brillo)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)


maestro = crear_maestro()
for zona, valores in ZONAS.items():
    crear_instancia(maestro, zona, valores)
unreal.log("Materiales de la nave listos en " + CARPETA)
