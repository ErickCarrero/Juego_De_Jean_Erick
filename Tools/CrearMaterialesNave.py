# Crea los materiales estilizados de la nave-tienda en /Game/Nave/Materiales.
# No usa texturas: los paneles, las juntas y la mugre se calculan en el material,
# en coordenadas del mundo, asi que no se estiran aunque la nave cambie de tamano.
#
# Como correrlo (con el editor cerrado), desde la carpeta del proyecto:
#   "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" JeanErick.uproject -run=pythonscript -script="Tools/CrearMaterialesNave.py"
# O dentro del editor: Tools > Execute Python Script.
# Para regenerarlos, borra antes los .uasset de Content/Nave/Materiales: la nave los
# tiene cargados al arrancar y Unreal no deja editarlos desde este comando.

import unreal

CARPETA = "/Game/Nave/Materiales"
MAESTRO = "M_NaveSciFi"

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

CODIGO_PANELES = """
float3 p = WP / max(Size, 1.0);
float3 an = abs(N);
float2 uv0 = an.z > 0.5 ? p.xy : (an.x > 0.5 ? p.yz : p.xz);
float R = max(Ratio, 0.1);
float2 uv = float2(uv0.x / R, uv0.y);
bool madera = Tipo > 0.5 && Tipo < 1.5;
bool yeso = Tipo > 1.5 && Tipo < 2.5;
bool piedra = Tipo > 2.5 && Tipo < 3.5;
bool marmol = Tipo > 3.5 && Tipo < 4.5;
bool cepillado = Tipo > 4.5;
float fila = floor(uv.y);
if (madera) uv.x += frac(sin(fila * 91.73) * 437.58);
if (piedra) uv.x += 0.5 * fmod(abs(fila), 2.0);
float2 f = abs(frac(uv) - 0.5);
float edge = min((0.5 - f.x) * R, 0.5 - f.y);
float lin = yeso ? 0.0 : 1.0 - smoothstep(Line * 0.5, Line, edge);
float2 cell = floor(uv);
float h = frac(sin(dot(cell, float2(12.9898, 78.233))) * 43758.5453);
float2 g = uv0 * 0.37 + 3.1;
float2 i = floor(g);
float2 fr = frac(g);
fr = fr * fr * (3.0 - 2.0 * fr);
float a = frac(sin(dot(i, float2(127.1, 311.7))) * 43758.5453);
float b = frac(sin(dot(i + float2(1, 0), float2(127.1, 311.7))) * 43758.5453);
float c = frac(sin(dot(i + float2(0, 1), float2(127.1, 311.7))) * 43758.5453);
float d = frac(sin(dot(i + float2(1, 1), float2(127.1, 311.7))) * 43758.5453);
float n = lerp(lerp(a, b, fr.x), lerp(c, d, fr.x), fr.y);
float2 g2 = madera ? float2(uv.x * 3.0, uv.y * 14.0) + h * 17.0 : (cepillado ? float2(uv0.x * 0.6, uv0.y * 45.0) + h * 5.0 : uv0 * 2.3 + 7.7);
float2 i2 = floor(g2);
float2 f2 = frac(g2);
f2 = f2 * f2 * (3.0 - 2.0 * f2);
float a2 = frac(sin(dot(i2, float2(127.1, 311.7))) * 43758.5453);
float b2 = frac(sin(dot(i2 + float2(1, 0), float2(127.1, 311.7))) * 43758.5453);
float c2 = frac(sin(dot(i2 + float2(0, 1), float2(127.1, 311.7))) * 43758.5453);
float d2 = frac(sin(dot(i2 + float2(1, 1), float2(127.1, 311.7))) * 43758.5453);
float n2 = lerp(lerp(a2, b2, f2.x), lerp(c2, d2, f2.x), f2.y);
float shade = lerp(1.0, 0.55, lin) * lerp(1.0 - Variation, 1.0, h) * lerp(1.0 - Grime, 1.0, n);
float rough = lin * 0.3 + (1.0 - n) * Grime * 0.4;
if (madera)
{
    float s = sin((frac(uv.y) * 6.0 + sin(uv.x * 9.42 + h * 40.0) * 0.45 + h * 9.0) * 6.2832);
    float veta = smoothstep(0.55, 1.0, s);
    shade *= (1.0 - veta * 0.17) * lerp(0.86, 1.06, n2);
    shade *= lerp(0.88, 1.0, smoothstep(0.0, 0.07, edge));
}
else if (yeso)
{
    shade *= lerp(0.92, 1.04, n2);
}
else if (piedra)
{
    shade *= lerp(0.84, 1.05, n2) * lerp(0.9, 1.0, smoothstep(0.0, 0.12, edge));
}
else if (cepillado)
{
    // Metal cepillado: rayitas finas a lo largo y un brillo suave que cambia, sin cuadros.
    shade *= lerp(0.9, 1.05, n2) * lerp(0.94, 1.03, n);
}
else if (marmol)
{
    float v = abs(sin((uv0.x * 0.8 + uv0.y * 0.55) * 3.2 + n * 7.0 + n2 * 2.2));
    float veta = 1.0 - smoothstep(0.0, 0.07, v);
    float v2 = abs(sin((uv0.x * 0.3 - uv0.y * 1.1) * 4.7 + n2 * 5.0 + h * 9.0));
    veta = max(veta, (1.0 - smoothstep(0.0, 0.035, v2)) * 0.6);
    shade *= lerp(1.0, 0.78, veta) * lerp(0.97, 1.02, n2);
}
shade *= lerp(1.0, TopBoost, saturate(N.z));
return float4(shade, rough, lin, n);
"""

# Estilo: tienda acogedora y estilizada. Colores planos y saturados, madera calida,
# casi nada de mugre, y las caras de arriba un poco mas claras (luz suave desde arriba).
#
# Zona: (color, metalico, rugosidad, tamano de panel en cm, proporcion del panel
#        (>1 = tablones largos), grosor de junta, variacion entre paneles, mugre,
#        brillo de caras de arriba, color de brillo, intensidad de brillo)
ZONAS = {
    # Piso de tablones de madera (28 cm de ancho, ~2 m de largo)
    "Suelo":             ((0.30, 0.15, 0.07), 0.0, 0.70, 28.0, 7.0, 0.035, 0.30, 0.15, 1.00, (0, 0, 0), 0.0),
    # Paredes y techo de yeso calido
    "Paredes":           ((0.60, 0.48, 0.34), 0.0, 0.90, 120.0, 1.0, 0.02, 0.00, 0.12, 1.00, (0, 0, 0), 0.0),
    "MostradorVentas":   ((0.42, 0.20, 0.08), 0.0, 0.65, 18.0, 6.0, 0.04, 0.25, 0.08, 1.15, (0, 0, 0), 0.0),
    "Exhibidores":       ((0.55, 0.32, 0.15), 0.0, 0.65, 16.0, 5.0, 0.04, 0.25, 0.06, 1.15, (0, 0, 0), 0.0),
    # Corcho del tablero
    "Tablero":           ((0.50, 0.32, 0.16), 0.0, 0.95, 6.0, 1.0, 0.02, 0.00, 0.30, 1.00, (0, 0, 0), 0.0),
    # Madera pintada de verde azulado
    "MostradorMisiones": ((0.08, 0.27, 0.28), 0.0, 0.70, 18.0, 6.0, 0.04, 0.15, 0.08, 1.15, (0, 0, 0), 0.0),
    "Computadora":       ((0.07, 0.075, 0.09), 0.5, 0.30, 200.0, 1.0, 0.0005, 0.10, 0.03, 1.15, (0, 0, 0), 0.0),
    "Pantalla":          ((0.02, 0.08, 0.06), 0.0, 0.20, 6.0, 1.0, 0.10, 0.10, 0.0, 1.00, (0.1, 1.0, 0.45), 0.35),
    # Losas de piedra en la entrada
    "Entrada":           ((0.36, 0.34, 0.31), 0.0, 0.90, 45.0, 1.6, 0.05, 0.25, 0.15, 1.00, (0, 0, 0), 0.0),
    # Cajas de madera de la bodega
    "Bodega":            ((0.50, 0.30, 0.12), 0.0, 0.70, 14.0, 4.0, 0.05, 0.20, 0.08, 1.15, (0, 0, 0), 0.0),
    # Decoracion
    "MaderaOscura":      ((0.20, 0.09, 0.04), 0.0, 0.65, 15.0, 6.0, 0.04, 0.25, 0.05, 1.20, (0, 0, 0), 0.0),
    # Hierro forjado oscuro (faroles, marcos, patas)
    "Metal":             ((0.06, 0.06, 0.07), 0.7, 0.45, 50.0, 1.0, 0.0005, 0.05, 0.10, 1.15, (0, 0, 0), 0.0),
    "Papel":             ((0.85, 0.80, 0.65), 0.0, 0.90, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (0, 0, 0), 0.0),
    "FrascoVerde":       ((0.02, 0.25, 0.06), 0.0, 0.15, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (0.15, 0.9, 0.3), 0.45),
    "FrascoMorado":      ((0.20, 0.05, 0.30), 0.0, 0.15, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (0.6, 0.15, 1.0), 0.45),
    "FrascoAmbar":       ((0.35, 0.15, 0.02), 0.0, 0.15, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (1.0, 0.5, 0.05), 0.45),
    "Hojas":             ((0.08, 0.35, 0.08), 0.0, 0.70, 30.0, 1.0, 0.0005, 0.20, 0.0, 1.25, (0, 0, 0), 0.0),
    "Maceta":            ((0.55, 0.20, 0.10), 0.0, 0.80, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.10, (0, 0, 0), 0.0),
    # Vidrio del farol: luz calida de vela
    "Lampara":           ((1.00, 0.70, 0.35), 0.0, 0.50, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (1.0, 0.55, 0.2), 6.0),
    "ProductoA":         ((0.45, 0.27, 0.11), 0.0, 0.70, 10.0, 3.0, 0.06, 0.20, 0.05, 1.20, (0, 0, 0), 0.0),
    "ProductoB":         ((0.75, 0.62, 0.40), 0.0, 0.85, 15.0, 1.0, 0.03, 0.10, 0.10, 1.10, (0, 0, 0), 0.0),
    "Tapete":            ((0.45, 0.12, 0.10), 0.0, 0.95, 60.0, 1.0, 0.03, 0.05, 0.10, 1.00, (0, 0, 0), 0.0),
    # Nave del jugador (base): casco de paneles claros, piso de metal, luces frias y armadura
    # Nave: metal oscuro tipo canon de arma, con paneles y juntas finas (el oro y las luces dan el contraste)
    "Casco":             ((0.11, 0.12, 0.14), 0.85, 0.36, 380.0, 3.0, 0.0025, 0.04, 0.06, 1.00, (0, 0, 0), 0.0),
    "PisoNave":          ((0.10, 0.105, 0.12), 0.9, 0.36, 300.0, 2.0, 0.003, 0.05, 0.08, 1.00, (0, 0, 0), 0.0),
    # Luz suave para fondos iluminados (exhibidores y casillero)
    "LuzSuave":          ((0.20, 0.45, 0.80), 0.0, 0.40, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (0.25, 0.65, 1.0), 0.35),
    "Grafito":           ((0.05, 0.055, 0.065), 0.5, 0.30, 150.0, 1.0, 0.0005, 0.0, 0.02, 1.10, (0, 0, 0), 0.0),
    "Oro":               ((1.00, 0.72, 0.32), 1.0, 0.28, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (0, 0, 0), 0.0),
    "LuzNave":           ((0.60, 0.90, 1.00), 0.0, 0.40, 100.0, 1.0, 0.0005, 0.0, 0.0, 1.00, (0.4, 0.8, 1.0), 2.0),
    "Armadura":          ((0.10, 0.16, 0.24), 0.9, 0.30, 20.0, 1.0, 0.04, 0.10, 0.05, 1.20, (0, 0, 0), 0.0),
}

# Tipo de superficie: 0 = paneles, 1 = tablones de madera con veta, 2 = yeso o corcho, 3 = losas de piedra, 4 = marmol, 5 = metal cepillado.
TIPOS = {
    "Suelo": 1, "Paredes": 2, "MostradorVentas": 1, "Exhibidores": 1, "Tablero": 2,
    "MostradorMisiones": 1, "Entrada": 3, "Bodega": 1, "MaderaOscura": 1, "ProductoA": 1,
    "ProductoB": 2, "Tapete": 2, "Casco": 5, "PisoNave": 5, "Grafito": 5, "Computadora": 5,
}

ESPACIO = "M_NaveEspacio"
CODIGO_ESPACIO = """
float3 p = WP / 40.0;
float3 an = abs(N);
float2 uv = an.z > 0.5 ? p.xy : (an.x > 0.5 ? p.yz : p.xz);
float2 cell = floor(uv);
float2 f = frac(uv) - 0.5;
float h = frac(sin(dot(cell, float2(12.9898, 78.233))) * 43758.5453);
float h2 = frac(sin(dot(cell, float2(39.346, 11.135))) * 43758.5453);
float d = length(f - (float2(h, h2) - 0.5) * 0.6);
float star = (h > 0.82) ? saturate(1.0 - d * 12.0) * (0.5 + h2 * 1.5) : 0.0;
float2 g = uv * 0.08;
float2 i = floor(g);
float2 fr = frac(g);
fr = fr * fr * (3.0 - 2.0 * fr);
float a = frac(sin(dot(i, float2(127.1, 311.7))) * 43758.5453);
float b = frac(sin(dot(i + float2(1, 0), float2(127.1, 311.7))) * 43758.5453);
float c = frac(sin(dot(i + float2(0, 1), float2(127.1, 311.7))) * 43758.5453);
float e = frac(sin(dot(i + float2(1, 1), float2(127.1, 311.7))) * 43758.5453);
float n = lerp(lerp(a, b, fr.x), lerp(c, e, fr.x), fr.y);
float3 col = lerp(float3(0.005, 0.01, 0.04), float3(0.15, 0.04, 0.25), n * n);
col += float3(0.02, 0.15, 0.2) * smoothstep(0.6, 1.0, n);
return col + star * float3(1.0, 0.95, 0.85) * 6.0;
"""

def cargar_o_crear(nombre, clase, fabrica):
    ruta = CARPETA + "/" + nombre
    if eal.does_asset_exist(ruta):
        return eal.load_asset(ruta)
    return tools.create_asset(nombre, CARPETA, clase, fabrica)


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
    mat = cargar_o_crear(MAESTRO, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    wp = nodo(mat, unreal.MaterialExpressionWorldPosition, -1200, 0)
    normal = nodo(mat, unreal.MaterialExpressionVertexNormalWS, -1200, 100)
    size = escalar(mat, "PanelSize", 100.0, -1200, 200)
    line = escalar(mat, "LineWidth", 0.03, -1200, 300)
    variation = escalar(mat, "Variation", 0.2, -1200, 400)
    grime = escalar(mat, "Grime", 0.4, -1200, 500)
    ratio = escalar(mat, "PanelRatio", 1.0, -1200, 600)
    top = escalar(mat, "TopBoost", 1.15, -1200, 700)
    tipo = escalar(mat, "Tipo", 0.0, -1200, 800)

    custom = nodo(mat, unreal.MaterialExpressionCustom, -850, 200)
    custom.set_editor_property("code", CODIGO_PANELES)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("description", "Paneles")
    entradas = []
    for nombre in ("WP", "N", "Size", "Line", "Variation", "Grime", "Ratio", "TopBoost", "Tipo"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nombre)
        entradas.append(ci)
    custom.set_editor_property("inputs", entradas)
    for origen, nombre in ((wp, "WP"), (normal, "N"), (size, "Size"), (line, "Line"),
                           (variation, "Variation"), (grime, "Grime"),
                           (ratio, "Ratio"), (top, "TopBoost"), (tipo, "Tipo")):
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
    mi = cargar_o_crear(nombre, unreal.MaterialInstanceConstant,
                        unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, maestro)
    color, metal, rug, panel, ratio, junta, var, mugre, top, brillo_color, brillo = v
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*color, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Metallic", metal)
    mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rug)
    mel.set_material_instance_scalar_parameter_value(mi, "PanelSize", panel)
    mel.set_material_instance_scalar_parameter_value(mi, "LineWidth", junta)
    mel.set_material_instance_scalar_parameter_value(mi, "Variation", var)
    mel.set_material_instance_scalar_parameter_value(mi, "Grime", mugre)
    mel.set_material_instance_scalar_parameter_value(mi, "PanelRatio", ratio)
    mel.set_material_instance_scalar_parameter_value(mi, "TopBoost", top)
    mel.set_material_instance_vector_parameter_value(mi, "EmissiveColor", unreal.LinearColor(*brillo_color, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", brillo)
    mel.set_material_instance_scalar_parameter_value(mi, "Tipo", float(TIPOS.get(zona, 0)))
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi)


def crear_espacio():
    # Ventana al espacio: fondo oscuro con nebulosa y estrellas, sin luz de la escena.
    mat = cargar_o_crear(ESPACIO, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    wp = nodo(mat, unreal.MaterialExpressionWorldPosition, -800, 0)
    normal = nodo(mat, unreal.MaterialExpressionVertexNormalWS, -800, 100)
    custom = nodo(mat, unreal.MaterialExpressionCustom, -450, 0)
    custom.set_editor_property("code", CODIGO_ESPACIO)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Espacio")
    entradas = []
    for nombre in ("WP", "N"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nombre)
        entradas.append(ci)
    custom.set_editor_property("inputs", entradas)
    mel.connect_material_expressions(wp, "", custom, "WP")
    mel.connect_material_expressions(normal, "", custom, "N")
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    mi = cargar_o_crear("MI_Nave_Espacio", unreal.MaterialInstanceConstant,
                        unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, mat)
    eal.save_loaded_asset(mi)


CODIGO_HOLO = """
float3 q = normalize(P) * Escala;
float t = sin(q.x * 1.7 + sin(q.y * 2.3 + q.z * 0.7) * 1.4)
        + sin(q.y * 1.9 + sin(q.z * 1.6 + q.x * 1.1) * 1.3)
        + sin(q.z * 2.1 + sin(q.x * 1.8 - q.y * 0.9) * 1.2);
t = t / 3.0 + sin(q.x * 5.1 + q.y * 4.3) * 0.08 + sin(q.z * 6.7 - q.x * 3.9) * 0.06;
float tierra = smoothstep(Umbral - 0.04, Umbral + 0.04, t);
float costa = 1.0 - smoothstep(0.0, 0.06, abs(t - Umbral));
float lat = normalize(P).z;
float polo = smoothstep(0.82, 0.9, abs(lat)) * Polos;
float bandas = 0.5 + 0.5 * sin(lat * 18.0 + t * 3.0);
float3 col = lerp(ColorMar, ColorTierra, lerp(tierra, bandas, Gas));
col = lerp(col, float3(0.9, 0.97, 1.0), polo);
col += ColorTierra * costa * 0.6 * (1.0 - Gas);
float scan = 0.75 + 0.25 * sin(WPz * 0.9 + Tiempo * 4.0);
return col * scan * 2.2 + ColorMar * Fr * 3.0;
"""


def crear_holo():
    # Planeta holografico de la consola de la nave: continentes, polos y bandas,
    # con lineas de escaneo y brillo en el borde. Los colores se cambian por mundo.
    mat = cargar_o_crear("M_NaveHolo", unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    pos = nodo(mat, unreal.MaterialExpressionLocalPosition, -1000, 0)
    wp = nodo(mat, unreal.MaterialExpressionWorldPosition, -1000, 100)
    wpz = mascara(mat, "b", -800, 100)
    mel.connect_material_expressions(wp, "", wpz, "")
    tiempo = nodo(mat, unreal.MaterialExpressionTime, -1000, 200)
    fres = nodo(mat, unreal.MaterialExpressionFresnel, -1000, 300)
    fres.set_editor_property("exponent", 3.0)
    tierra = vector(mat, "ColorTierra", (0.2, 1.0, 0.5), -1000, 400)
    mar = vector(mat, "ColorMar", (0.05, 0.35, 1.0), -1000, 500)
    escala = escalar(mat, "Escala", 2.5, -1000, 600)
    umbral = escalar(mat, "Umbral", 0.1, -1000, 700)
    polos = escalar(mat, "Polos", 1.0, -1000, 800)
    gas = escalar(mat, "Gas", 0.0, -1000, 900)
    custom = nodo(mat, unreal.MaterialExpressionCustom, -500, 300)
    custom.set_editor_property("code", CODIGO_HOLO)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Planeta")
    nombres = ("P", "WPz", "Tiempo", "Fr", "ColorTierra", "ColorMar", "Escala", "Umbral", "Polos", "Gas")
    entradas = []
    for nombre in nombres:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nombre)
        entradas.append(ci)
    custom.set_editor_property("inputs", entradas)
    for origen, nombre in zip((pos, wpz, tiempo, fres, tierra, mar, escala, umbral, polos, gas), nombres):
        mel.connect_material_expressions(origen, "", custom, nombre)
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    opac = nodo(mat, unreal.MaterialExpressionLinearInterpolate, -300, 600)
    opac.set_editor_property("const_a", 0.55)
    opac.set_editor_property("const_b", 0.95)
    mel.connect_material_expressions(fres, "", opac, "Alpha")
    mel.connect_material_property(opac, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    mi = cargar_o_crear("MI_Nave_Holo", unreal.MaterialInstanceConstant,
                        unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, mat)
    eal.save_loaded_asset(mi)


def crear_vidrio():
    # Vidrio de los frascos de los exhibidores: transparente, con brillo en los bordes.
    mat = cargar_o_crear("M_NaveVidrio", unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    color = vector(mat, "Color", (0.55, 0.85, 1.0), -700, 0)
    fres = nodo(mat, unreal.MaterialExpressionFresnel, -700, 200)
    fres.set_editor_property("exponent", 2.5)
    opac = nodo(mat, unreal.MaterialExpressionLinearInterpolate, -400, 250)
    opac.set_editor_property("const_a", 0.10)
    opac.set_editor_property("const_b", 0.60)
    mel.connect_material_expressions(fres, "", opac, "Alpha")
    mel.connect_material_property(opac, "", unreal.MaterialProperty.MP_OPACITY)
    brillo = escalar(mat, "Brillo", 1.2, -700, 350)
    borde = nodo(mat, unreal.MaterialExpressionMultiply, -400, 100)
    mel.connect_material_expressions(color, "", borde, "A")
    mel.connect_material_expressions(fres, "", borde, "B")
    emis = nodo(mat, unreal.MaterialExpressionMultiply, -200, 100)
    mel.connect_material_expressions(borde, "", emis, "A")
    mel.connect_material_expressions(brillo, "", emis, "B")
    mel.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = nodo(mat, unreal.MaterialExpressionConstant, -400, 400)
    rough.set_editor_property("r", 0.05)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    mi = cargar_o_crear("MI_Nave_Vidrio", unreal.MaterialInstanceConstant,
                        unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, mat)
    eal.save_loaded_asset(mi)
    # Vidrio de la nave: casi sin brillo propio, para que se vea lo de adentro.
    mi2 = cargar_o_crear("MI_Nave_VidrioNave", unreal.MaterialInstanceConstant,
                         unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi2, mat)
    mel.set_material_instance_scalar_parameter_value(mi2, "Brillo", 0.08)
    mel.update_material_instance(mi2)
    eal.save_loaded_asset(mi2)


CODIGO_CONTORNO = """
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
// Muestras simetricas en centros de pixel, incluso con jitter temporal.
float2 t = View.BufferSizeAndInvSize.zw * max(1.0, floor(Thickness + 0.5));
float d = SceneTextureLookup(uv, 1, false).r;
float3 n = SceneTextureLookup(uv, 8, false).rgb;
float2 curvature = 0.0;
float nd = 0.0;
for (int k = 0; k < 4; k++)
{
    float2 off = k == 0 ? float2(t.x, 0.0) : (k == 1 ? float2(-t.x, 0.0) : (k == 2 ? float2(0.0, t.y) : float2(0.0, -t.y)));
    float dk = SceneTextureLookup(uv + off, 1, false).r;
    float3 nk = SceneTextureLookup(uv + off, 8, false).rgb;
    // En perspectiva, 1/z es lineal en pantalla sobre un plano.
    // Las pendientes opuestas se cancelan, los saltos de profundidad permanecen.
    float delta = d / max(dk, 0.001) - 1.0;
    curvature += k < 2 ? float2(delta, 0.0) : float2(0.0, delta);
    nd += 1.0 - saturate(dot(n, nk));
}
float dd = max(abs(curvature.x), abs(curvature.y));
float edge = saturate(smoothstep(0.02, 0.06, dd) + smoothstep(0.3, 0.8, nd));
edge *= 1.0 - smoothstep(3000.0, 8000.0, d);
float3 col = SceneTextureLookup(uv, 14, false).rgb;
return lerp(col, col * 0.2, edge * Strength);
"""


def crear_contorno():
    # Post-proceso: contorno oscuro en los bordes de los objetos, estilo dibujado.
    mat = cargar_o_crear("M_NaveContorno", unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    escena = nodo(mat, unreal.MaterialExpressionSceneTexture, -800, 0)
    escena.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    grosor = escalar(mat, "Thickness", 1.5, -800, 200)
    fuerza = escalar(mat, "Strength", 0.85, -800, 300)
    custom = nodo(mat, unreal.MaterialExpressionCustom, -450, 0)
    custom.set_editor_property("code", CODIGO_CONTORNO)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("description", "Contorno")
    entradas = []
    for nombre in ("Dummy", "Thickness", "Strength"):
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nombre)
        entradas.append(ci)
    custom.set_editor_property("inputs", entradas)
    mel.connect_material_expressions(escena, "Color", custom, "Dummy")
    mel.connect_material_expressions(grosor, "", custom, "Thickness")
    mel.connect_material_expressions(fuerza, "", custom, "Strength")
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    mi = cargar_o_crear("MI_Nave_Contorno", unreal.MaterialInstanceConstant,
                        unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, mat)
    eal.save_loaded_asset(mi)


def crear_cubo_biselado():
    # Cubo de 100 cm con las aristas redondeadas, para que los muebles no se vean de prueba.
    ruta = "/Game/Nave/Mallas/SM_CuboBiselado"
    if eal.does_asset_exist(ruta):
        eal.delete_asset(ruta)
    malla = unreal.DynamicMesh()
    opciones = unreal.GeometryScriptPrimitiveOptions()
    unreal.GeometryScript_Primitives.append_box(
        malla, opciones, unreal.Transform(), 100.0, 100.0, 100.0, 0, 0, 0,
        unreal.GeometryScriptPrimitiveOriginMode.CENTER)
    bisel = unreal.GeometryScriptMeshBevelOptions()
    bisel.set_editor_property("bevel_distance", 7.0)
    bisel.set_editor_property("subdivisions", 2)
    unreal.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(malla, bisel)
    corte = unreal.GeometryScriptSplitNormalsOptions()
    corte.set_editor_property("split_by_opening_angle", True)
    corte.set_editor_property("opening_angle_deg", 50.0)
    unreal.GeometryScript_Normals.compute_split_normals(malla, corte, unreal.GeometryScriptCalculateNormalsOptions())
    op = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    op.set_editor_property("enable_recompute_normals", False)
    op.set_editor_property("enable_collision", True)
    resultado = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(malla, ruta, op)
    unreal.log("Cubo biselado: %s" % (resultado,))
    eal.save_asset(ruta)


crear_espacio()
crear_vidrio()
crear_holo()
crear_contorno()
crear_cubo_biselado()
maestro = crear_maestro()
for zona, valores in ZONAS.items():
    crear_instancia(maestro, zona, valores)
unreal.log("Materiales de la nave listos en " + CARPETA)
