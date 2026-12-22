"""Contorno dibujado de todo el juego (M_NaveContorno).

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering

El juego carga este material al arrancar y Unreal no deja borrar sus nodos: se reutilizan los que ya existen.
La linea se pinta antes del suavizado temporal, asi el TAA la afina igual que al resto de la imagen.
Solo se oscurece el lado lejano del borde: las piezas finas (capa, cuerdas, paja) conservan su color.
"""
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
CARPETA = "/Game/Nave/Materiales"

CODIGO = """
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float3 col = SceneTextureLookup(uv, 14, false).rgb;
float d = SceneTextureLookup(uv, 1, false).r;
float3 n = SceneTextureLookup(uv, 8, false).rgb;
// Grosor pensado a 1080p, proporcional a la resolucion.
float2 t = View.BufferSizeAndInvSize.zw * max(1.0, Thickness * View.ViewSizeAndInvSize.y / 1080.0);
const float2 dirs[4] = { float2(1,0), float2(0,1), float2(0.707,0.707), float2(0.707,-0.707) };
float silueta = 0.0, pliegue = 0.0, cerca = d;
for (int k = 0; k < 4; k++)
{
    float2 o = dirs[k] * t;
    float a = SceneTextureLookup(uv + o, 1, false).r;
    float b = SceneTextureLookup(uv - o, 1, false).r;
    // 1/z es lineal sobre un plano: la suma se anula en superficies inclinadas.
    // Positiva cuando este pixel esta DETRAS de un vecino.
    float salto = d / max(a, 1.0) + d / max(b, 1.0) - 2.0;
    silueta = max(silueta, salto);
    cerca = min(cerca, min(a, b));
    float3 na = SceneTextureLookup(uv + o, 8, false).rgb;
    float3 nb = SceneTextureLookup(uv - o, 8, false).rgb;
    // Arista dura: las dos caras difieren y la profundidad es continua.
    float plano = 1.0 - smoothstep(0.004, 0.02, abs(salto));
    pliegue = max(pliegue, plano * smoothstep(0.45, 1.05, 1.0 - dot(na, nb)));
}
float lejos = 1.0 - smoothstep(FadeStart, FadeEnd, cerca);
float linea = smoothstep(0.03, 0.11, silueta) * lerp(0.22, 1.0, lejos);
float interior = pliegue * Interior * (1.0 - smoothstep(FadeStart * 0.45, FadeEnd * 0.5, d));
float e = saturate(max(linea, interior)) * Strength;
return lerp(col, col * LineTint, e);
"""


def abrir(nombre, clase, fabrica):
    ruta = CARPETA + "/" + nombre
    if eal.does_asset_exist(ruta):
        return eal.load_asset(ruta)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(nombre, CARPETA, clase, fabrica)


def nodo_de(mat, clase, indice, x, y):
    """Devuelve el nodo numero `indice` de esa clase o crea uno nuevo."""
    hallado = unreal.find_object(None, "%s:%s_%d" % (mat.get_path_name(), clase.static_class().get_name(), indice))
    return hallado or mel.create_material_expression(mat, clase, x, y)


def crear_contorno():
    mat = abrir("M_NaveContorno", unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
    escena = nodo_de(mat, unreal.MaterialExpressionSceneTexture, 0, -800, 0)
    escena.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    nodo = nodo_de(mat, unreal.MaterialExpressionCustom, 0, -400, 0)
    nodo.set_editor_property("code", CODIGO)
    nodo.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    nodo.set_editor_property("description", "Contorno")
    escalares = [("Thickness", 1.15), ("Strength", 0.9), ("FadeStart", 900.0), ("FadeEnd", 4200.0), ("Interior", 0.38)]
    entradas = []
    for nombre in ["Dummy"] + [e[0] for e in escalares] + ["LineTint"]:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", nombre)
        entradas.append(ci)
    nodo.set_editor_property("inputs", entradas)
    mel.connect_material_expressions(escena, "Color", nodo, "Dummy")
    for i, (nombre, valor) in enumerate(escalares):
        p = nodo_de(mat, unreal.MaterialExpressionScalarParameter, i, -800, 220 + i * 90)
        p.set_editor_property("parameter_name", nombre)
        p.set_editor_property("default_value", valor)
        assert mel.connect_material_expressions(p, "", nodo, nombre), nombre
    v = nodo_de(mat, unreal.MaterialExpressionVectorParameter, 0, -800, 700)
    v.set_editor_property("parameter_name", "LineTint")
    v.set_editor_property("default_value", unreal.LinearColor(0.10, 0.105, 0.17, 1.0))
    assert mel.connect_material_expressions(v, "", nodo, "LineTint")
    assert mel.connect_material_property(nodo, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat, only_if_is_dirty=False)
    mi = abrir("MI_Nave_Contorno", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, mat)
    mel.update_material_instance(mi)
    eal.save_loaded_asset(mi, only_if_is_dirty=False)
    unreal.log("CONTORNO_OK")


if __name__ == "__main__":
    crear_contorno()
