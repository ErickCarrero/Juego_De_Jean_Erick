"""Acabado de anime de Filo: M_FiloAnime (dibujo) y M_FiloLinea (tinta del contorno).

Lo usa ImportarRonin.py. No toca M_Personaje, que sigue siendo el de Archer.

El personaje no recibe la luz del nivel: lleva su propia luz calida, siempre arriba a la izquierda de la camara, como
en la portada. Dos sombras de borde duro, borde calido, oro por bandas y parpadeo. El color final compensa la
exposicion y la curva de cine para que en pantalla salga el color pintado.
"""
import unreal

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
CARPETA = "/Game/Personajes/Filo/Ronin"

# Color de pantalla -> luz de escena, para que la curva de cine devuelva lo pintado.
TONO = """
// Medido con una carta de grises dentro del juego: ln(luz) = 0.79 ln(p / (1 - p)) - 1.48
float3 pant = clamp(col, 0.0002, 0.94);
col = 0.228 * pow(pant / (1.0 - pant), 0.79) * Curva;
"""

DIBUJO = """
float3 E = normalize(Camara);
float3 N = normalize(Normal);
float3 Izq = normalize(cross(float3(0, 0, 1), E) + 0.0001);
float piel = Luz.g, pelo = Masc.a, metal = Masc.b;
float3 c = Color;

// Parpadeo: el parpado baja por la altura pintada dentro del ojo (Luz.b).
float reloj = Tiempo / 4.1;
float t = frac(reloj) * 4.1;
float cierre = max(Cerrar, 1.0 - saturate((abs(t - 0.16) - 0.035) / 0.075));
if (frac(floor(reloj) * 0.381) > 0.62) cierre = max(cierre, 1.0 - saturate((abs(t - 0.50) - 0.03) / 0.07));
float alto = Luz.b;
float ojo = step(0.06, alto);
float lim = lerp(1.25, 0.16, cierre * Parpadeo);
float tapado = ojo * step(lim, alto);
c = lerp(c, float3(0.262, 0.054, 0.040), tapado);
c = lerp(c, float3(0.004, 0.002, 0.005), ojo * step(lim - 0.17, alto) * (1.0 - tapado) * step(0.01, cierre * Parpadeo));
float brillo = Luz.r * (1.0 - tapado);

// Luz principal pegada a la camara, con la sombra pintada decidiendo por donde se quiebra.
float ao = V.r;
float3 K = normalize(float3(0, 0, 0.60) + Izq * 0.62 + E * 0.50);
float s = dot(N, K) * 0.5 + 0.5;
s += (Masc.r - 0.5) * lerp(Pintado, 0.30, piel) + (saturate(ao * 1.25) - 0.85) * 0.42;
float w = max(0.010, fwidth(s) * 0.75);
float claro = smoothstep(0.50 - w, 0.50 + w, s);
float honda = 1.0 - smoothstep(0.24 - w, 0.24 + w, s);
float alta = smoothstep(0.86 - w, 0.86 + w, s);
float3 som = lerp(Sombra.rgb, SombraPiel.rgb, piel);
float3 col = c * lerp(som, float3(1, 1, 1), claro);
col = lerp(col, c * som * som, honda * 0.75);
float permite = Masc.g;
col *= 1.0 + alta * (1.0 - piel) * permite * 0.25;
// Linea rojiza en el corte de la sombra sobre la piel.
col += piel * c * float3(0.55, 0.05, 0.0) * smoothstep(0.42, 0.5, s) * (1.0 - claro);

// Oro: bandas duras segun el reflejo.
float3 R = reflect(-E, N);
float b = R.z * 0.62 + dot(R, Izq) * 0.52 + (Masc.r - 0.5) * 0.7;
float wb = max(0.012, fwidth(b) * 0.75);
float3 oro = c * float3(0.36, 0.20, 0.24);
oro = lerp(oro, c * 0.92, smoothstep(-0.20 - wb, -0.20 + wb, b));
oro = lerp(oro, c * 1.35 + float3(0.10, 0.06, 0.01), smoothstep(0.34 - wb, 0.34 + wb, b));
oro = lerp(oro, float3(1.0, 0.90, 0.62), smoothstep(0.80 - wb, 0.80 + wb, b));
col = lerp(col, oro, metal);

// Aro de luz del pelo, partido por mechones.
float h = dot(N, normalize(float3(0, 0, 0.75) + E * 0.55 + Izq * 0.25)) + (Masc.r - 0.5) * 0.16;
col += pelo * float3(0.020, 0.030, 0.110) * smoothstep(0.84, 0.86, h) * (1.0 - smoothstep(0.93, 0.95, h));

// Borde calido a la izquierda y arriba, en dos pasos y roto por el brochazo; reflejo violeta a la derecha.
float f = 1.0 - abs(dot(N, E)) + (Masc.r - 0.5) * 0.34;
float wf = max(0.012, fwidth(f) * 0.75);
float dentro = V.b;
float libre = (1.0 - dentro) * (1.0 - Luz.b) * permite * BordeFuerza;
// Solo donde la superficie de verdad se va de lado; si no, la normal suavizada pinta manchas planas.
float3 Ng = normalize(cross(ddx(Vista), ddy(Vista)) + 0.000001);
libre *= smoothstep(0.22, 0.42, 1.0 - abs(dot(Ng, E)));
float haciaLuz = smoothstep(0.10, 0.22, dot(N, normalize(Izq * 0.85 + float3(0, 0, 0.45)))) * smoothstep(0.35, 0.6, ao) * libre;
float haciaFondo = smoothstep(0.35, 0.5, dot(N, -Izq)) * smoothstep(0.45, 0.7, ao) * libre;
col = lerp(col, c * 0.9 + Tibio.rgb, smoothstep(BordeCorte - 0.22 - wf, BordeCorte - 0.22 + wf, f) * haciaLuz * 0.75);
col = lerp(col, Borde.rgb * (0.62 + 0.38 * saturate(c * 3.0)), smoothstep(BordeCorte - wf, BordeCorte + wf, f) * haciaLuz);
col = lerp(col, c * 0.8 + Reflejo.rgb * 0.22, smoothstep(BordeCorte - 0.12 - wf, BordeCorte - 0.12 + wf, f) * haciaFondo * 0.7);
col = lerp(col, Reflejo.rgb, smoothstep(BordeCorte + 0.08 - wf, BordeCorte + 0.08 + wf, f) * haciaFondo * 0.85);

col *= lerp(float3(1, 1, 1), float3(0.40, 0.33, 0.48), dentro);
col *= Claridad;
""" + TONO + """
return (col * (1.0 + brillo * Ojos)) * Exposicion;
"""

TINTA = """
float3 col = Color * lerp(float3(0.10, 0.075, 0.13), float3(0.20, 0.09, 0.08), Luz.g) + float3(0.0012, 0.0008, 0.002);
""" + TONO + """
return col * Exposicion;
"""

GROSOR = """
// Grosor en pixeles a 1080p, con tope para que de lejos no engorde.
float d = length(Vista);
float px = 2.0 * d / (View.ViewToClip[0][0] * View.ViewSizeAndInvSize.x) * View.ViewSizeAndInvSize.y / 1080.0;
return normalize(Normal) * V.g * clamp(Pixeles * px, 0.05, Tope);
"""


def abrir(ruta, clase, fabrica):
    if eal.does_asset_exist(ruta):
        return eal.load_asset(ruta)
    carpeta, nombre = ruta.rsplit("/", 1)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(nombre, carpeta, clase, fabrica)


def material(nombre, texturas, escalares, colores, dos_caras):
    mat = abrir(CARPETA + "/" + nombre, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", dos_caras)
    for uso in ("used_with_skeletal_mesh", "used_with_morph_targets"):
        mat.set_editor_property(uso, True)
    e = {}

    def nodo(clave, clase, y, salida="", **p):
        n = mel.create_material_expression(mat, clase, -900, y)
        for k, v in p.items():
            n.set_editor_property(k, v)
        e[clave] = (n, salida)
    y = -600
    for k, (t, tipo) in texturas.items():
        nodo(k, unreal.MaterialExpressionTextureSampleParameter2D, y, "RGBA" if tipo == "MASKS" else "RGB", parameter_name=k, texture=t, sampler_type=getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + tipo))
        y += 260
    for k, v in escalares.items():
        nodo(k, unreal.MaterialExpressionScalarParameter, y, parameter_name=k, default_value=v)
        y += 90
    for k, v in colores.items():
        nodo(k, unreal.MaterialExpressionVectorParameter, y, parameter_name=k, default_value=unreal.LinearColor(*v, 1.0))
        y += 190
    M = unreal
    nodo("V", M.MaterialExpressionVertexColor, y)
    nodo("Camara", M.MaterialExpressionCameraVectorWS, y + 150)
    nodo("Exposicion", M.MaterialExpressionEyeAdaptationInverse, y + 250)
    nodo("Tiempo", M.MaterialExpressionTime, y + 350)
    nodo("Mundo", M.MaterialExpressionWorldPosition, y + 550)
    nodo("Ojo", M.MaterialExpressionCameraPositionWS, y + 650)
    nodo("Vista", M.MaterialExpressionSubtract, y + 600)
    assert mel.connect_material_expressions(e["Mundo"][0], "", e["Vista"][0], "A") and mel.connect_material_expressions(e["Ojo"][0], "", e["Vista"][0], "B")
    nodo("Normal", M.MaterialExpressionPixelNormalWS if dos_caras else M.MaterialExpressionVertexNormalWS, y + 450)

    def codigo(texto, entradas, x, y):
        n = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, x, y)
        n.set_editor_property("code", texto)
        n.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        l = []
        for k in entradas:
            ci = unreal.CustomInput()
            ci.set_editor_property("input_name", k)
            l.append(ci)
        n.set_editor_property("inputs", l)
        for k in entradas:
            assert mel.connect_material_expressions(e[k][0], e[k][1], n, k), (nombre, k)
        return n
    return mat, e, codigo


def penumbra(mat):
    """Ultimo paso de la luz: un escalar que vale 1 y que Saldo Final baja a oscuras (PlanetaSaldo.cpp). Devuelve si lo ha puesto."""
    P = unreal.MaterialProperty.MP_EMISSIVE_COLOR
    fin = mel.get_material_property_input_node(mat, P)
    if fin is None or fin.get_editor_property("desc") == "Penumbra":
        return False
    salida = mel.get_material_property_input_node_output_name(mat, P)
    por = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 60, 0)
    por.set_editor_property("desc", "Penumbra")
    esc = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -120, 160)
    esc.set_editor_property("parameter_name", "Penumbra")
    esc.set_editor_property("default_value", 1.0)
    assert mel.connect_material_expressions(fin, salida, por, "A")
    assert mel.connect_material_expressions(esc, "", por, "B")
    assert mel.connect_material_property(por, "", P)
    return True


def cerrar(mat):
    penumbra(mat)
    mel.recompile_material(mat)
    assert eal.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def instancia(ruta, padre, escalares=None, colores=None):
    mi = abrir(ruta, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.clear_all_material_instance_parameters(mi)
    mel.set_material_instance_parent(mi, padre)
    for k, v in (escalares or {}).items():
        assert mel.set_material_instance_scalar_parameter_value(mi, k, v) or True
    mel.update_material_instance(mi)
    assert eal.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


def crear():
    tx = {k: (eal.load_asset(CARPETA + "/T_Ronin_" + n), t) for k, n, t in (("Color", "Color", "COLOR"), ("Masc", "Mascara", "MASKS"), ("Luz", "Luz", "MASKS"))}
    assert all(t for t, _ in tx.values())
    esc = {"Pintado": 0.62, "BordeCorte": 0.77, "BordeFuerza": 0.95, "Claridad": 1.0, "Ojos": 0.5, "Curva": 1.6, "Parpadeo": 1.0, "Cerrar": 0.0}
    col = {"Sombra": (0.62, 0.50, 0.68), "SombraPiel": (0.56, 0.30, 0.29), "Borde": (0.90, 0.36, 0.07), "Tibio": (0.075, 0.026, 0.012), "Reflejo": (0.20, 0.08, 0.42)}
    mat, e, codigo = material("M_FiloAnime", tx, esc, col, True)
    n = codigo(DIBUJO, ["Color", "Masc", "Luz", "V", "Camara", "Normal", "Vista", "Exposicion", "Tiempo"] + list(esc) + list(col), -300, 0)
    assert mel.connect_material_property(n, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    cerrar(mat)
    mi = instancia("/Game/Personajes/Comun/MI_Filo", mat)
    lin, e, codigo = material("M_FiloLinea", {k: tx[k] for k in ("Color", "Luz")}, {"Curva": 1.6, "Pixeles": 1.25, "Tope": 0.42}, {}, False)
    n = codigo(TINTA, ["Color", "Luz", "Exposicion", "Curva"], -300, 0)
    assert mel.connect_material_property(n, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    n = codigo(GROSOR, ["Vista", "Normal", "V", "Pixeles", "Tope"], -300, 500)
    assert mel.connect_material_property(n, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    cerrar(lin)
    return mi, lin


if __name__ == "__main__":
    crear()
    unreal.log("FILO_ANIME_OK")
