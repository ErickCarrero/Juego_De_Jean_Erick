"""Material comun de los personajes (M_Personaje) y sus instancias por personaje.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering
Tambien lo usa ImportarRonin.py.

Los colores de vertice traen R oclusion, G aristas vivas y B altura. Una malla sin ellos (blanco) usa ConVertices = 0.
El relleno y el borde se compensan con la exposicion: el personaje se lee igual en la nave que en la mina.
"""
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
CARPETA = "/Game/Personajes/Comun"

BASE = """
float ao = lerp(1.0, saturate(V.r * 1.35 + 0.12), ConVertices);
float viva = smoothstep(0.6, 1.0, V.g) * ConVertices;
float3 c = Color * Tinte.rgb * Claridad;
float gris = dot(c, float3(0.3, 0.59, 0.11));
c = max(0.0, lerp(gris.xxx, c, Saturacion));
// Sombra pintada con tono frio, desgaste claro en las aristas y pies algo mas oscuros.
c *= lerp(SombraColor.rgb, float3(1, 1, 1), smoothstep(0.0, 0.85, ao));
c *= 1.0 + viva * Desgaste;
c *= lerp(1.0, lerp(0.78, 1.06, smoothstep(0.0, 0.75, V.b)), ConVertices);
return saturate(c);
"""

LUZ = """
float3 N = normalize(Normal);
float3 E = normalize(Camara);
float ao = lerp(1.0, saturate(V.r * 1.35 + 0.12), ConVertices);
float f = pow(saturate(1.0 - abs(dot(N, E))), BordeAncho);
// Banda de cel shading: borde limpio que cae sobre todo desde arriba.
float borde = smoothstep(0.32, 0.62, f) * saturate(0.55 + 0.6 * N.z) * lerp(0.25, 1.0, ao);
float cielo = 0.55 + 0.45 * N.z;
float3 luz = Base * Relleno * cielo * lerp(0.35, 1.0, ao);
luz += borde * BordeColor.rgb * BordeFuerza * (0.25 + Base);
// Luz de ilustracion: una banda calida de borde duro que llega de arriba y de atras, siempre del mismo lado de la camara.
float3 Lado = normalize(cross(float3(0, 0, 1), E) + 0.0001);
float k = dot(N, normalize(float3(0, 0, 0.62) + Lado * 0.70 - E * 0.22));
luz += Cel * lerp(0.2, 1.0, ao) * CelColor.rgb * (smoothstep(0.40, 0.47, k) * Base * 1.3 + smoothstep(0.74, 0.79, k) * (Base + 0.05));
return luz * Exposicion + Luz * LuzFuerza;
"""


def abrir(ruta, clase, fabrica):
    if eal.does_asset_exist(ruta):
        return eal.load_asset(ruta)
    carpeta, nombre = ruta.rsplit("/", 1)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(nombre, carpeta, clase, fabrica)


def crear_base(texturas):
    ruta = CARPETA + "/M_Personaje"
    mat = abrir(ruta, unreal.Material, unreal.MaterialFactoryNew())
    usados = {}

    def nodo(clase, x, y):
        """Reutiliza los nodos ya creados: Unreal no deja borrarlos si el juego tiene cargado el material."""
        i = usados.get(clase, 0)
        usados[clase] = i + 1
        hallado = unreal.find_object(None, "%s:%s_%d" % (mat.get_path_name(), clase.static_class().get_name(), i))
        return hallado or mel.create_material_expression(mat, clase, x, y)

    for uso in ("used_with_skeletal_mesh", "used_with_morph_targets", "two_sided"):
        mat.set_editor_property(uso, True)
    mapas = {}
    for i, (clave, tipo) in enumerate([("Color", "COLOR"), ("ORM", "MASKS"), ("Normal", "NORMAL"), ("Luz", "COLOR")]):
        t = nodo(unreal.MaterialExpressionTextureSampleParameter2D, -1300, i * 280)
        t.set_editor_property("parameter_name", clave)
        t.set_editor_property("texture", texturas[i])
        t.set_editor_property("sampler_type", getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + tipo))
        mapas[clave] = t
    vert = nodo(unreal.MaterialExpressionVertexColor, -1300, 900)
    esc, col = {}, {}
    for i, (n, v) in enumerate([("ConVertices", 1.0), ("Claridad", 1.0), ("Saturacion", 1.08), ("Desgaste", 0.35), ("Relleno", 0.10),
                                ("BordeFuerza", 0.55), ("BordeAncho", 2.2), ("Rugosidad", 1.0), ("LuzFuerza", 0.0), ("Cel", 0.0)]):
        esc[n] = nodo(unreal.MaterialExpressionScalarParameter, -1300, 1050 + 80 * i)
        esc[n].set_editor_property("parameter_name", n)
        esc[n].set_editor_property("default_value", v)
    for i, (n, v) in enumerate([("Tinte", (1, 1, 1)), ("SombraColor", (0.42, 0.40, 0.58)), ("BordeColor", (0.62, 0.78, 1.0)), ("CelColor", (1.0, 0.62, 0.28))]):
        col[n] = nodo(unreal.MaterialExpressionVectorParameter, -1300, 1750 + 180 * i)
        col[n].set_editor_property("parameter_name", n)
        col[n].set_editor_property("default_value", unreal.LinearColor(*v, 1.0))
    normal = nodo(unreal.MaterialExpressionPixelNormalWS, -900, 900)
    camara = nodo(unreal.MaterialExpressionCameraVectorWS, -900, 1000)
    exposicion = nodo(unreal.MaterialExpressionEyeAdaptationInverse, -900, 1100)

    def codigo(nombre, texto, entradas, y):
        n = nodo(unreal.MaterialExpressionCustom, -500, y)
        n.set_editor_property("code", texto)
        n.set_editor_property("description", nombre)
        n.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        lista = []
        for k in entradas:
            ci = unreal.CustomInput()
            ci.set_editor_property("input_name", k)
            lista.append(ci)
        n.set_editor_property("inputs", lista)
        for k, (origen, salida) in entradas.items():
            assert mel.connect_material_expressions(origen, salida, n, k), k
        return n

    e = lambda *ns: {n: (esc[n], "") for n in ns}
    c = lambda *ns: {n: (col[n], "") for n in ns}
    base = codigo("Color", BASE, {"Color": (mapas["Color"], "RGB"), "V": (vert, ""), **e("ConVertices", "Claridad", "Saturacion", "Desgaste"), **c("Tinte", "SombraColor")}, 0)
    luz = codigo("Luz", LUZ, {"Base": (base, ""), "Normal": (normal, ""), "Camara": (camara, ""), "Exposicion": (exposicion, ""), "V": (vert, ""), "Luz": (mapas["Luz"], "RGB"),
                              **e("ConVertices", "Relleno", "BordeFuerza", "BordeAncho", "LuzFuerza", "Cel"), **c("BordeColor", "CelColor")}, 500)
    rug = nodo(unreal.MaterialExpressionMultiply, -500, 300)
    mel.connect_material_expressions(mapas["ORM"], "G", rug, "A")
    mel.connect_material_expressions(esc["Rugosidad"], "", rug, "B")
    P = unreal.MaterialProperty
    for o, s, p in [(base, "", P.MP_BASE_COLOR), (luz, "", P.MP_EMISSIVE_COLOR), (rug, "", P.MP_ROUGHNESS), (mapas["ORM"], "B", P.MP_METALLIC), (mapas["Normal"], "RGB", P.MP_NORMAL)]:
        assert mel.connect_material_property(o, s, p), str(p)
    mel.recompile_material(mat)
    assert eal.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def instancia(nombre, mapas, escalares=None, colores=None):
    mi = abrir(CARPETA + "/" + nombre, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, eal.load_asset(CARPETA + "/M_Personaje"))
    for k, t in mapas.items():
        mel.set_material_instance_texture_parameter_value(mi, k, t)
    for k, v in (escalares or {}).items():
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    for k, v in (colores or {}).items():
        mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1.0))
    mel.update_material_instance(mi)
    assert eal.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


def ronin():
    R = "/Game/Personajes/Filo/Ronin/T_Ronin_"
    t = [eal.load_asset(R + k) for k in ("Color", "ORM", "Normal", "Luz")]
    assert all(t)
    crear_base(t[:3] + [eal.load_asset("/Game/Personajes/Eclipse/T_Eclipse_Luz")])
    return instancia("MI_Filo", dict(zip(("Color", "ORM", "Normal", "Luz"), t)),
                     {"LuzFuerza": 1.1, "Claridad": 1.15, "Relleno": 0.16, "BordeFuerza": 1.0, "Cel": 0.55, "Desgaste": 0.6, "Saturacion": 1.0},
                     {"BordeColor": (1.0, 0.56, 0.20), "CelColor": (1.0, 0.60, 0.27), "SombraColor": (0.40, 0.36, 0.56)})


def archer():
    E = "/Game/Personajes/Eclipse/T_Eclipse_"
    mi = instancia("MI_Archer", {k: eal.load_asset(E + k) for k in ("Color", "ORM", "Normal", "Luz")},
                   {"ConVertices": 0.0, "LuzFuerza": 2.4, "Claridad": 1.2, "Relleno": 0.16, "BordeFuerza": 0.7},
                   {"BordeColor": (0.72, 0.62, 1.0)})
    malla = eal.load_asset("/Game/Personajes/Eclipse/SKM_EclipseViento")
    malla.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=mi, material_slot_name=r.get_editor_property("material_slot_name"))
                                            for r in malla.get_editor_property("materials")])
    assert eal.save_loaded_asset(malla, only_if_is_dirty=False)


if __name__ == "__main__":
    ronin()
    archer()
    unreal.log("PERSONAJE_OK")
