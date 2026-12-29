"""Acabado de Brasa: el dibujo de MaterialFilo.py con grietas que se encienden segun el Calor, y el fuego de sus efectos.

Crea M_BrasaAnime, MI_BrasaAnime, M_BrasaLinea, M_BrasaLlamas (chimeneas y suelas) y M_BrasaFuego (efectos) en
/Game/Personajes/Brasa. No cambia nada de Filo, Archer, Vado ni Giro. Lo usa Arte/Brasa/ImportarBrasa.py.

Calor (0 a 1): cuantas grietas se ven y cuanto brillan. Blanco (0 a 1): estado al rojo blanco.
"""
import unreal
import MaterialFilo as F
import MaterialVado as V

CARPETA = "/Game/Personajes/Brasa"

# T_Brasa_Calor: R = 1 - 4 x distancia a la grieta, G = orden en que aparecen, B = brillo propio (brasas y ojos).
GRIETAS = """
float d = (1.0 - Luz.r) * 0.25;
float umbral = 0.60 - 0.24 * Calor;
float sale = smoothstep(umbral - 0.03, umbral + 0.04, Luz.g);
float ancho = 0.012 + 0.022 * Calor + 0.010 * Blanco;
float linea = (1.0 - smoothstep(ancho * 0.7, ancho * 1.35, d)) * sale;
float halo = (1.0 - smoothstep(0.0, 0.20 + 0.10 * Calor, d)) * sale;
float vivo = saturate(max(0.0, Calor - 0.12) * 2.4) * (0.90 + 0.10 * sin(Tiempo * 5.0 + Mundo.z * 0.05));
float3 lava = lerp(float3(1.0, 0.42, 0.04), float3(1.0, 0.90, 0.62), max(Blanco, Calor * 0.45));
col += float3(0.75, 0.13, 0.010) * halo * vivo * (0.30 + 0.45 * Blanco);
col = lerp(col, lava, linea * saturate(vivo * 1.3));
float propio = smoothstep(0.3, 0.5, Luz.b);
col = lerp(col, Color * (0.75 + 0.55 * Calor) + 0.10 * Blanco, propio);
brillo = linea * vivo * (1.0 + Blanco) + propio * (0.35 + 0.9 * Calor);
"""

DIBUJO = V._cambia(
    F.DIBUJO,
    ("float piel = Luz.g,", "float piel = 0.0,"), ("float alto = Luz.b;", "float alto = 0.0;"), ("float brillo = Luz.r * (1.0 - tapado);", "float brillo = 0.0;"),
    ("(1.0 - Luz.b) * permite", "permite"),
    # La armadura es casi blanca: mas superficie en sombra para que se lea el volumen.
    ("smoothstep(0.50 - w, 0.50 + w, s)", "smoothstep(0.66 - w, 0.66 + w, s)"), ("smoothstep(0.86 - w, 0.86 + w, s)", "smoothstep(1.02 - w, 1.02 + w, s)"),
    ("smoothstep(0.24 - w, 0.24 + w, s)", "smoothstep(0.42 - w, 0.42 + w, s)"),
    ("col *= Claridad;", "col *= Claridad;" + GRIETAS))

TINTA = V._cambia(F.TINTA, ("Luz.g)", "0.0 * Luz.g)"))

LLAMAS = """
float3 col = Color;
float onda = 0.92 + 0.08 * sin(Tiempo * 11.0 + Mundo.z * 0.16);
col = lerp(col, float3(1.0, 0.86, 0.52), 0.55 * Blanco);
""" + F.TONO + """
return col * onda * (1.25 + 0.9 * Calor) * Exposicion;
"""

# Efectos: el rojo de vertice es el calor, en cuatro bandas duras. Queda baja de 1 a 0 y consume la pieza desde lo mas frio.
FUEGO = """
float3 P = Mundo * 0.045;
float ru = 0.5 + 0.25 * (sin(P.x * 2.1 + Tiempo * 3.0) * sin(P.y * 1.7) + sin(P.z * 2.6 - Tiempo * 9.0) * sin(P.x + 1.3));
float h = saturate(V.r + (ru - 0.5) * 0.35 + 0.35 * Blanco);
float3 col = float3(0.17, 0.012, 0.004);
col = lerp(col, float3(0.78, 0.085, 0.008), step(0.16, h));
col = lerp(col, float3(1.0, 0.33, 0.020), step(0.40, h));
col = lerp(col, float3(1.0, 0.74, 0.22), step(0.68, h));
col = lerp(col, float3(1.0, 0.95, 0.78), step(0.92, h));
""" + F.TONO + """
return col * Brillo * Exposicion;
"""
CONSUME = """
float3 P = Mundo * 0.11;
float ru = 0.5 + 0.25 * (sin(P.x * 2.1) * sin(P.y * 1.7 + 0.4) + sin(P.z * 2.6 - Tiempo * 6.0) * sin(P.x + 1.3));
return step(1.0 - Queda * 1.6, V.r * 0.6 + ru * 0.55).xxx;
"""


def crear():
    U = unreal
    antes, F.CARPETA = F.CARPETA, CARPETA
    try:
        tx = {k: (F.eal.load_asset(CARPETA + "/T_Brasa_" + n), t) for k, n, t in (("Color", "Color", "COLOR"), ("Masc", "Mascara", "MASKS"), ("Luz", "Calor", "LINEAR_COLOR"))}
        assert all(t for t, _ in tx.values())
        esc = {"Pintado": 0.50, "BordeCorte": 0.79, "BordeFuerza": 0.75, "Claridad": 0.92, "Ojos": 1.0, "Curva": 1.6, "Parpadeo": 0.0, "Cerrar": 0.0, "Calor": 0.0, "Blanco": 0.0}
        col = {"Sombra": (0.50, 0.40, 0.46), "SombraPiel": (0.50, 0.40, 0.46), "Borde": (1.0, 0.62, 0.30), "Tibio": (0.060, 0.022, 0.008), "Reflejo": (0.10, 0.10, 0.30)}
        mat, e, codigo = F.material("M_BrasaAnime", tx, esc, col, True)
        V._sale(codigo(DIBUJO, ["Color", "Masc", "Luz", "V", "Camara", "Normal", "Vista", "Exposicion", "Tiempo", "Mundo"] + list(esc) + list(col), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(mat)
        mi = F.instancia(CARPETA + "/MI_BrasaAnime", mat)

        lin, e, codigo = F.material("M_BrasaLinea", {k: tx[k] for k in ("Color", "Luz")}, {"Curva": 1.6, "Pixeles": 1.7, "Tope": 0.65}, {}, False)
        V._sale(codigo(TINTA, ["Color", "Luz", "Exposicion", "Curva"], -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        V._sale(codigo(F.GROSOR, ["Vista", "Normal", "V", "Pixeles", "Tope"], -300, 500), U.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        F.cerrar(lin)

        lla, e, codigo = F.material("M_BrasaLlamas", {"Color": tx["Color"]}, {"Curva": 1.6, "Calor": 0.0, "Blanco": 0.0}, {}, True)
        V._sale(codigo(LLAMAS, ["Color", "Tiempo", "Mundo", "Exposicion", "Curva", "Calor", "Blanco"], -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(lla)

        fue, e, codigo = F.material("M_BrasaFuego", {}, {"Curva": 1.6, "Brillo": 1.7, "Queda": 1.0, "Blanco": 0.0}, {}, True)
        fue.set_editor_property("blend_mode", U.BlendMode.BLEND_MASKED)
        V._sale(codigo(FUEGO, ["V", "Mundo", "Tiempo", "Exposicion", "Curva", "Brillo", "Blanco"], -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        velo = codigo(CONSUME, ["V", "Mundo", "Tiempo", "Queda"], -300, 500)
        rojo = F.mel.create_material_expression(fue, U.MaterialExpressionComponentMask, -100, 500)
        for k in "rgba":
            rojo.set_editor_property(k, k == "r")
        assert F.mel.connect_material_expressions(velo, "", rojo, "")
        V._sale(rojo, U.MaterialProperty.MP_OPACITY_MASK)
        F.cerrar(fue)
        return dict(Brasa=mi, Linea=lin, Fuego=lla, Efecto=fue)
    finally:
        F.CARPETA = antes


if __name__ == "__main__":
    crear()
    unreal.log("BRASA_MATERIALES_OK")
