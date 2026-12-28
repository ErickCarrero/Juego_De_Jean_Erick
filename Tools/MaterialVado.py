"""Acabado de Vado: el dibujo de MaterialFilo.py con luz de cobre, la niebla del traje y el fondo de los portales.

Crea M_VadoAnime, MI_VadoAnime, M_VadoLinea, M_VadoNiebla y M_VadoPortal en /Game/Personajes/Vado. No cambia nada de Filo
ni de Archer. Lo usa Arte/Vado/ImportarVado.py.
"""
import unreal
import MaterialFilo as F

CARPETA = "/Game/Personajes/Vado"

# Ruido suave por senos: sin texturas y con el mismo resultado en DX11 y DX12.
RUIDO = """
float3 q = P * %s + float3(0, 0, -Tiempo * %s);
q += 0.9 * sin(q.yzx * 1.3 + Tiempo * 0.31);
q += 0.5 * sin(q.zxy * 2.1 - Tiempo * 0.23);
float ru = 0.5 + 0.25 * (sin(q.x) * sin(q.y + 1.7) + sin(q.y * 1.7 + 0.6) * sin(q.z * 1.5)) ;
"""

# Tres tonos de borde duro. El rojo de vertice es la opacidad de cada jiron.
NIEBLA = """
float3 E = normalize(Camara);
float3 N = normalize(Normal);
float3 Izq = normalize(cross(float3(0, 0, 1), E) + 0.0001);
float3 P = Mundo - Origen;
""" + RUIDO % ("0.11", "1.6") + """
float s = dot(N, normalize(float3(0, 0, 0.60) + Izq * 0.62 + E * 0.35)) + (ru - 0.5) * 0.9;
float3 col = Honda.rgb;
col = lerp(col, Media.rgb, step(-0.35, s));
col = lerp(col, Base.rgb, step(0.15, s));
col = lerp(col, Clara.rgb, step(0.80, s));
""" + F.TONO + """
return col * float3(0.92, 0.88, 0.72) * Exposicion;
"""

VELO = """
float3 P = Mundo - Origen;
""" + RUIDO % ("0.11", "1.6") + """
float f = abs(dot(normalize(Normal), normalize(Camara))) + (ru - 0.5) * 0.55;
float a = saturate(V.r * smoothstep(0.18, 0.80, f) * Opacidad);
return a.xxx;
"""

PORTAL = """
float2 c = UV - 0.5;
float r = length(c) * 2.0;
float a = atan2(c.y, c.x) + (1.0 - r) * 2.2 + Tiempo * 0.35;
float3 P = float3(cos(a) * r, sin(a) * r, 0.0) * 6.0;
""" + RUIDO % ("1.0", "0.5") + """
float3 col = Honda.rgb;
col = lerp(col, Media.rgb, step(0.46, ru));
col = lerp(col, Base.rgb, step(0.58, ru));
col = lerp(col, Clara.rgb, step(0.70, ru));
col = lerp(col, Clara.rgb, step(0.95, r));
""" + F.TONO + """
return col * Brillo * Exposicion;
"""


def _cambia(texto, *pares):
    for a, b in pares:
        assert a in texto, a
        texto = texto.replace(a, b)
    return texto


# Como en la lamina aprobada (luz solo donde la forma mira a la lampara): mas superficie en sombra, sombra honda casi negra y tinta gruesa.
DIBUJO = _cambia(F.DIBUJO, ("smoothstep(0.50 - w, 0.50 + w, s)", "smoothstep(0.97 - w, 0.97 + w, s)"), ("smoothstep(0.86 - w, 0.86 + w, s)", "smoothstep(1.12 - w, 1.12 + w, s)"), ("smoothstep(0.24 - w, 0.24 + w, s)", "smoothstep(0.77 - w, 0.77 + w, s)"),
                 ("col = lerp(col, c * som * som, honda * 0.75);", "col = lerp(col, c * som * float3(0.32, 0.29, 0.42), honda);"),
                 # Medido contra la lamina con la luz del motor: el laton, la capa y el conjunto salian mas claros y azules.
                 ("col = lerp(col, oro, metal);", "col = lerp(col, oro * 0.62, metal);"),
                 ("col *= Claridad;", "col *= Claridad * float3(0.80, 0.74, 0.61) * lerp(1.0, 0.66, saturate((c.g - 2.0 * c.r) * 12.0));"))


def _nodo(mat, e, clave, clase, y, **p):
    n = F.mel.create_material_expression(mat, clase, -900, y)
    for k, v in p.items():
        n.set_editor_property(k, v)
    e[clave] = (n, "")


def _sale(n, prop):
    assert F.mel.connect_material_property(n, "", prop), prop


def crear():
    U = unreal
    antes, F.CARPETA = F.CARPETA, CARPETA
    try:
        tx = {k: (F.eal.load_asset(CARPETA + "/T_Vado_" + n), t) for k, n, t in (("Color", "Color", "COLOR"), ("Masc", "Mascara", "MASKS"), ("Luz", "Luz", "MASKS"))}
        assert all(t for t, _ in tx.values())
        esc = {"Pintado": 0.45, "BordeCorte": 0.79, "BordeFuerza": 0.80, "Claridad": 1.0, "Ojos": 2.5, "Curva": 1.6, "Parpadeo": 0.0, "Cerrar": 0.0}
        col = {"Sombra": (0.42, 0.37, 0.45), "SombraPiel": (0.42, 0.37, 0.45), "Borde": (0.95, 0.46, 0.16), "Tibio": (0.060, 0.030, 0.016), "Reflejo": (0.05, 0.24, 0.27)}
        mat, e, codigo = F.material("M_VadoAnime", tx, esc, col, True)
        _sale(codigo(DIBUJO, ["Color", "Masc", "Luz", "V", "Camara", "Normal", "Vista", "Exposicion", "Tiempo"] + list(esc) + list(col), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(mat)
        mi = F.instancia(CARPETA + "/MI_VadoAnime", mat)

        lin, e, codigo = F.material("M_VadoLinea", {k: tx[k] for k in ("Color", "Luz")}, {"Curva": 1.6, "Pixeles": 2.0, "Tope": 0.75}, {}, False)
        _sale(codigo(F.TINTA, ["Color", "Luz", "Exposicion", "Curva"], -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        _sale(codigo(F.GROSOR, ["Vista", "Normal", "V", "Pixeles", "Tope"], -300, 500), U.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        F.cerrar(lin)

        tonos = {"Honda": (0.275, 0.058, 0.019), "Media": (0.480, 0.170, 0.065), "Base": (0.720, 0.360, 0.165), "Clara": (0.860, 0.650, 0.400)}
        nie, e, codigo = F.material("M_VadoNiebla", {}, {"Curva": 1.6, "Opacidad": 1.0}, tonos, False)
        nie.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT)
        _nodo(nie, e, "Origen", U.MaterialExpressionObjectPositionWS, 1600)
        _sale(codigo(NIEBLA, ["Mundo", "Origen", "Camara", "Normal", "Tiempo", "Exposicion", "Curva"] + list(tonos), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        velo = codigo(VELO, ["Mundo", "Origen", "Camara", "Normal", "Tiempo", "V", "Opacidad"], -300, 500)
        rojo = F.mel.create_material_expression(nie, U.MaterialExpressionComponentMask, -100, 500)
        for k in "rgba":
            rojo.set_editor_property(k, k == "r")
        assert F.mel.connect_material_expressions(velo, "", rojo, "")
        _sale(rojo, U.MaterialProperty.MP_OPACITY)
        F.cerrar(nie)

        tonos = {"Honda": (0.003, 0.028, 0.047), "Media": (0.006, 0.112, 0.138), "Base": (0.014, 0.292, 0.279), "Clara": (0.275, 0.871, 0.716)}
        por, e, codigo = F.material("M_VadoPortal", {}, {"Curva": 1.6, "Brillo": 1.4}, tonos, True)
        _nodo(por, e, "UV", U.MaterialExpressionTextureCoordinate, 1600)
        _sale(codigo(PORTAL, ["UV", "Tiempo", "Exposicion", "Curva", "Brillo"] + list(tonos), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(por)
        return dict(Vado=mi, Linea=lin, Niebla=nie, Portal=por)
    finally:
        F.CARPETA = antes


if __name__ == "__main__":
    crear()
    unreal.log("VADO_MATERIALES_OK")
