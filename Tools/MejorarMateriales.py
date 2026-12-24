"""Acabado de superficies: ruido procedural, relieve, cavidad, rugosidad variada, luz bajo la piel y agua.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering

Se intercala entre las texturas y la salida de cada material, sin cambiar los atlas ni las mallas. Un material que ya
lo tiene se salta: para cambiar los valores por defecto, recupera el .uasset de Git y vuelve a ejecutar. Los
importadores de Arte rehacen sus materiales desde cero, asi que despues de cualquiera de ellos hay que pasar este.
Filo no entra: su dibujo no recibe la luz del nivel.
"""
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
P = unreal.MaterialProperty
S = unreal.CustomMaterialOutputType
MARCA = "DetalleManchas"

# Relieve por gradiente de superficie: vale para cualquier altura en cm y no necesita otra textura de normales.
RELIEVE = """
float3 dpx = ddx(Parameters.WorldPosition_CamRelative), dpy = ddy(Parameters.WorldPosition_CamRelative);
float3 ng = normalize(Parameters.TangentToWorld[2]);
float3 r1 = cross(dpy, ng), r2 = cross(ng, dpx);
float det = dot(dpx, r1);
float3 grad = sign(det) * (ddx(alto) * r1 + ddy(alto) * r2) / max(abs(det), 1e-5);
grad *= min(1.0, 0.7 / max(length(grad), 1e-4));
float3 inclina = mul(Parameters.TangentToWorld, grad);
"""

DETALLE = """
float cerca = 1.0 - smoothstep(900.0, 2800.0, Parameters.ScreenPosition.w);
float alto = Ruido * Relieve * cerca;
""" + RELIEVE + """
Normales = normalize(Normal - inclina);
Rug = clamp(Rugosidad * RugEscala + Ruido * RugVaria, 0.05, 1.0);
float3 c = Base * (1.0 + Ruido * Manchas) * lerp(1.0, saturate(AO), Cavidad);
Carne = c * TonoCarne.rgb * PielFuerza * (1.0 - saturate(Metal));
return c;
"""

ONDAS = """
float alto = (Onda + Fina * 0.45) * Altura * (1.0 - smoothstep(1500.0, 5200.0, Parameters.ScreenPosition.w));
""" + RELIEVE + """
Normales = normalize(float3(0, 0, 1) - inclina);
// La espuma clara de la textura es mate; el resto refleja casi como un espejo.
float espuma = smoothstep(0.25, 0.65, dot(Base, float3(0.3, 0.59, 0.11)));
Rug = lerp(0.07, 0.55, espuma);
Brillo = Base * lerp(0.42, 0.62, espuma);
return Base * lerp(0.55, 1.0, espuma);
"""


def crear(mat, clase, x, y, **p):
    n = mel.create_material_expression(mat, clase, x, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    return n


def unir(o, salida, d, entrada):
    assert mel.connect_material_expressions(o, salida, d, entrada), (o.get_name(), salida, d.get_name(), entrada)


def poner(o, salida, prop):
    assert mel.connect_material_property(o, salida, prop), (o.get_name(), salida, str(prop))


def escalar(mat, nombre, v, y):
    return crear(mat, unreal.MaterialExpressionScalarParameter, -1100, y, parameter_name=nombre, default_value=v)


def origen(mat, prop):
    n = mel.get_material_property_input_node(mat, prop)
    return (n, mel.get_material_property_input_node_output_name(mat, prop)) if n else None


def codigo(mat, texto, entradas, extras, x, y):
    n = crear(mat, unreal.MaterialExpressionCustom, x, y, code=texto, output_type=S.CMOT_FLOAT3)
    lista = []
    for k in entradas:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", k)
        lista.append(ci)
    n.set_editor_property("inputs", lista)
    salidas = []
    for k, t in extras:
        co = unreal.CustomOutput()
        co.set_editor_property("output_name", k)
        co.set_editor_property("output_type", t)
        salidas.append(co)
    n.set_editor_property("additional_outputs", salidas)
    for k, (o, s) in entradas.items():
        unir(o, s, n, k)
    return n


def ruido(mat, posicion, tam, y, niveles=3):
    """Ruido del motor sobre una textura 3D: tres octavas cuestan tres lecturas."""
    n = crear(mat, unreal.MaterialExpressionNoise, -1100, y, noise_function=unreal.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX3D,
              scale=1.0 / tam, levels=niveles, level_scale=2.7, turbulence=False, output_min=-1.0, output_max=1.0)
    # El nombre de ese pin depende del origen elegido; sin nombre se usa la primera entrada, que es la posicion.
    unir(posicion[0], posicion[1], n, "")
    return n


def posicion_uv(mat, cm, y, vx=0.0, vy=0.0, tiling=1.0):
    uv = crear(mat, unreal.MaterialExpressionTextureCoordinate, -2100, y, u_tiling=tiling, v_tiling=tiling)
    ult = uv
    if vx or vy:
        ult = crear(mat, unreal.MaterialExpressionPanner, -1900, y, speed_x=vx, speed_y=vy)
        unir(uv, "", ult, "Coordinate")
    m = crear(mat, unreal.MaterialExpressionMultiply, -1650, y, const_b=cm)
    unir(ult, "", m, "A")
    cero = crear(mat, unreal.MaterialExpressionConstant, -1650, y + 120, r=0.0)
    a = crear(mat, unreal.MaterialExpressionAppendVector, -1400, y)
    unir(m, "", a, "A")
    unir(cero, "", a, "B")
    return a, ""


def cerrar(mat, nombre):
    mel.recompile_material(mat)
    assert eal.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log("MATERIAL_OK " + nombre)


def detalle(ruta, espacio, tam=110.0, manchas=0.12, varia=0.10, relieve=0.5, cavidad=0.3, escala=1.0, piel=0.0, tono=(1, .5, .4)):
    """espacio: 'mundo' en lo que no se mueve, 'local' en lo que si, 'uv' en lo que se deforma con huesos."""
    assert eal.does_asset_exist(ruta), ruta
    mat = eal.load_asset(ruta)
    if MARCA in [str(n) for n in mel.get_scalar_parameter_names(mat)]:
        unreal.log("MATERIAL_YA " + ruta)
        return
    base = origen(mat, P.MP_BASE_COLOR)
    assert base, ruta
    k = lambda v, y: (crear(mat, unreal.MaterialExpressionConstant, -1100, y, r=v), "")
    plana = lambda: (crear(mat, unreal.MaterialExpressionConstant3Vector, -1100, 1500, constant=unreal.LinearColor(0, 0, 1, 1)), "")
    if espacio == "mundo":
        pos = (crear(mat, unreal.MaterialExpressionWorldPosition, -1400, 1000), "")
    elif espacio == "local":
        pos = (crear(mat, unreal.MaterialExpressionLocalPosition, -1400, 1000), "")
    else:
        pos = posicion_uv(mat, 1500.0, 1000)
    ent = {
        "Base": base,
        "Rugosidad": origen(mat, P.MP_ROUGHNESS) or k(0.5, 1600),
        "Normal": origen(mat, P.MP_NORMAL) or plana(),
        "Metal": origen(mat, P.MP_METALLIC) or k(0.0, 1700),
        "AO": origen(mat, P.MP_AMBIENT_OCCLUSION) or k(1.0, 1800),
        "Ruido": (ruido(mat, pos, tam, 1000), ""),
    }
    for i, (interno, nombre, v) in enumerate([("Manchas", MARCA, manchas), ("RugVaria", "DetalleRugosidad", varia), ("RugEscala", "DetalleRugEscala", escala),
                                              ("Relieve", "DetalleRelieve", relieve), ("Cavidad", "DetalleCavidad", cavidad), ("PielFuerza", "PielFuerza", piel)]):
        ent[interno] = (escalar(mat, nombre, v, 1900 + 90 * i), "")
    ent["TonoCarne"] = (crear(mat, unreal.MaterialExpressionVectorParameter, -1100, 2500, parameter_name="PielTono", default_value=unreal.LinearColor(*tono, 1)), "")
    n = codigo(mat, DETALLE, ent, [("Normales", S.CMOT_FLOAT3), ("Rug", S.CMOT_FLOAT1), ("Carne", S.CMOT_FLOAT3)], -150, 1000)
    # El nombre de la salida principal es "return" en cuanto hay salidas extra.
    poner(n, "return", P.MP_BASE_COLOR)
    poner(n, "Normales", P.MP_NORMAL)
    poner(n, "Rug", P.MP_ROUGHNESS)
    if piel > 0:
        carne(mat, n, "Carne", 0.45)
    cerrar(mat, ruta)


def carne(mat, nodo, salida, opacidad):
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    poner(nodo, salida, P.MP_SUBSURFACE_COLOR)
    poner(crear(mat, unreal.MaterialExpressionConstant, -150, 1500, r=opacidad), "", P.MP_OPACITY)


def agua():
    ruta = "/Game/Minas/M_Agua"
    mat = eal.load_asset(ruta)
    if "OndaAltura" in [str(n) for n in mel.get_scalar_parameter_names(mat)]:
        unreal.log("MATERIAL_YA " + ruta)
        return
    # Mismas velocidades que las dos capas de color. La lamina mide unos 2440 cm por unidad de UV.
    ent = {
        "Base": origen(mat, P.MP_BASE_COLOR),
        "Onda": (ruido(mat, posicion_uv(mat, 2440.0, 1000, .044, .004), 95.0, 1000, 2), ""),
        "Fina": (ruido(mat, posicion_uv(mat, 2440.0, 1400, .116, -.013, 1.71), 60.0, 1400, 2), ""),
        "Altura": (escalar(mat, "OndaAltura", 1.6, 1800), ""),
    }
    n = codigo(mat, ONDAS, ent, [("Normales", S.CMOT_FLOAT3), ("Rug", S.CMOT_FLOAT1), ("Brillo", S.CMOT_FLOAT3)], -150, 1000)
    poner(n, "return", P.MP_BASE_COLOR)
    poner(n, "Normales", P.MP_NORMAL)
    poner(n, "Rug", P.MP_ROUGHNESS)
    poner(n, "Brillo", P.MP_EMISSIVE_COLOR)
    cerrar(mat, ruta)


def piel_personajes(mat):
    """M_Personaje: luz bajo la piel con Piel en 0 por defecto. Solo la suben las instancias de los clientes."""
    if "Piel" in [str(n) for n in mel.get_scalar_parameter_names(mat)]:
        return
    base, metal = origen(mat, P.MP_BASE_COLOR), origen(mat, P.MP_METALLIC)
    tono = crear(mat, unreal.MaterialExpressionVectorParameter, -1100, 2700, parameter_name="PielTono", default_value=unreal.LinearColor(1, .55, .45, 1))
    n = codigo(mat, "return Base * Tono.rgb * Piel * (1.0 - saturate(Metal));",
               {"Base": base, "Metal": metal, "Tono": (tono, ""), "Piel": (escalar(mat, "Piel", 0.0, 2600), "")}, [], -150, 2600)
    carne(mat, n, "", 0.5)


def clientes():
    ruta = "/Game/Personajes/Comun/M_Personaje"
    mat = eal.load_asset(ruta)
    piel_personajes(mat)
    cerrar(mat, ruta)
    for n, v in (("A", .55), ("B", .55), ("VeloA", .9), ("VeloB", .9)):
        mi = eal.load_asset("/Game/Personajes/Comun/MI_Puerto_" + n)
        assert mi, n
        mel.set_material_instance_scalar_parameter_value(mi, "Piel", v)
        mel.update_material_instance(mi)
        assert eal.save_loaded_asset(mi, only_if_is_dirty=False)


def todo():
    D, M = "/Game/Distrito/", "/Game/Minas/"
    # Puerto Madera y nave: desgaste corto. El motor apaga el reflejo planar entre 0,2 y 0,3
    # de rugosidad: el piso (0,78 medido en el juego) baja a 0,28 de media, un reflejo a medias.
    # Con .27 parecia mojado. Juzgalo en interfaz_11 de -PruebaInterfaz: en la 04, sin mover la camara, no sale.
    detalle(D + "Forja/M_Forja", "local", relieve=.22, manchas=.09)
    detalle(D + "Forja/M_ForjaPiso", "mundo", tam=170, relieve=.10, manchas=.14, varia=.05, escala=.36)
    detalle(D + "M_Distrito", "local", relieve=.22, manchas=.09)
    for n in ("BJ_Bitacora", "BJ_Calafate", "BJ_Ceramica", "AL_Carenado", "AL_Darsena", "RM_Patina"):
        detalle(D + "M_" + n, "local", relieve=.20, manchas=.10)
    # Veta-9: roca con grano, estructura con oxido.
    for n in ("M_Minas", "M_E9_Risco", "M_E9_Piso", "M_E9_Colonia"):
        detalle(M + n, "mundo", tam=140, relieve=.9, manchas=.15, varia=.12)
    for carpeta, quita in (("Legado", ()), ("Faro", ()), ("Nacar", ("M_NC_Velo", "M_NC_Fosil", "M_NC_Marfil"))):
        lista = [r.split(".")[0] for r in eal.list_assets(M + carpeta, recursive=False) if r.split("/")[-1].startswith("M_")]
        assert lista, carpeta
        for r in sorted(lista):
            if r.split("/")[-1] not in quita:
                detalle(r, "mundo", tam=140, relieve=.8, manchas=.14, varia=.12)
    # Hongos, orquideas, hueso y fauna dejan pasar algo de luz.
    detalle(M + "Nacar/M_NC_Fosil", "mundo", tam=80, relieve=.35, manchas=.10, piel=.75, tono=(.75, .85, 1))
    detalle(M + "Nacar/M_NC_Marfil", "mundo", tam=120, relieve=.45, manchas=.12, piel=.35, tono=(1, .72, .5))
    detalle("/Game/Fauna/M_Fauna", "uv", tam=40, relieve=.12, manchas=.10, piel=.6, tono=(1, .42, .34))
    detalle(M + "Aracnidos/M_Aracnido", "local", tam=45, relieve=.15, manchas=.10, piel=.4, tono=(1, .38, .26))
    detalle(M + "M_Nahra", "local", tam=60, relieve=.2, manchas=.10, piel=.4, tono=(1, .38, .26))
    agua()
    clientes()
    unreal.log("MATERIALES_FIN")


if __name__ == "__main__":
    todo()
