"""Acabado de Giro: el dibujo de MaterialFilo.py con tambores que se encienden, la nube de la melena y el relampago.

Crea M_GiroAnime, MI_GiroAnime, M_GiroLinea, M_GiroNiebla y M_GiroRayo en /Game/Personajes/Giro. No cambia nada de Filo,
Archer ni Vado. Lo usa Arte/Giro/ImportarGiro.py.

Carga (0 a 6): tambores encendidos. Dorado (0 a 1): el azul pasa a oro a maxima velocidad. Ficha: brillo en la pantalla de personajes, 0 en la partida.
"""
import unreal
import MaterialFilo as F
import MaterialVado as V

CARPETA = "/Game/Personajes/Giro"

# Luz: R encendido, G numero de tambor entre 6, B dibujo del parche. Lo encendido no lleva sombra: sale el color pintado.
LUCES = """
float tambor = Luz.g;
float apaga = step(0.05, tambor) * step(Carga / 6.0 + 0.05, tambor);
float3 vivo = lerp(Color, OroVivo.rgb, Dorado * (1.0 - Luz.b));
vivo = lerp(vivo, lerp(float3(0.011, 0.015, 0.030), float3(0.392, 0.087, 0.028), Luz.b), apaga);
col = lerp(col, vivo, Luz.r);
brillo = Luz.r * (1.0 - apaga) * (1.0 - Luz.b);
"""

DIBUJO = V._cambia(
    F.DIBUJO,
    ("float piel = Luz.g,", "float piel = 0.0,"), ("float alto = Luz.b;", "float alto = 0.0;"), ("(1.0 - Luz.b) * permite", "(1.0 - Luz.r) * permite"),
    # Mas superficie en sombra, como en la lamina aprobada.
    ("smoothstep(0.50 - w, 0.50 + w, s)", "smoothstep(0.93 - w, 0.93 + w, s)"), ("smoothstep(0.86 - w, 0.86 + w, s)", "smoothstep(1.12 - w, 1.12 + w, s)"),
    ("smoothstep(0.24 - w, 0.24 + w, s)", "smoothstep(0.70 - w, 0.70 + w, s)"),
    ("col = lerp(col, c * som * som, honda * 0.75);", "col = lerp(col, c * float3(0.38, 0.28, 0.32), honda);"),
    ("col = lerp(col, oro, metal);", "col = lerp(col, oro * 0.80, metal);"),
    # La pantalla de personajes no aplica el tono de la partida: alli sale el color pintado.
    ("0.79) * Curva;", "0.79) * Curva;\ncol = Ficha > 0.0 ? pintada * Ficha : col;"), ("float3 pant =", "float3 pintada = col;\nfloat3 pant ="),
    ("col *= Claridad;", "col *= Claridad * float3(0.80, 0.74, 0.72);" + LUCES))

TINTA = V._cambia(F.TINTA, ("Luz.g)", "0.0 * Luz.g)"))

# Dos capas: nucleo casi blanco y halo. Salta de brillo a tirones, como un rayo.
RAYO = """
float3 col = lerp(lerp(Halo.rgb, Nucleo.rgb, V.r), lerp(HaloOro.rgb, NucleoOro.rgb, V.r), Dorado);
""" + F.TONO + """
float paso = floor(Tiempo * 14.0);
float salto = frac(sin(paso * 12.9898 + dot(floor((Mundo - Origen) / 40.0), float3(3.1, 5.7, 1.9))) * 43758.5453);
return col * Brillo * lerp(0.70, 1.15, salto) * Exposicion;
"""


def crear():
    U = unreal
    antes, F.CARPETA = F.CARPETA, CARPETA
    try:
        tx = {k: (F.eal.load_asset(CARPETA + "/T_Giro_" + n), t) for k, n, t in (("Color", "Color", "COLOR"), ("Masc", "Mascara", "MASKS"), ("Luz", "Luz", "MASKS"))}
        assert all(t for t, _ in tx.values())
        esc = {"Pintado": 0.45, "BordeCorte": 0.79, "BordeFuerza": 0.80, "Claridad": 1.0, "Ojos": 0.0, "Curva": 1.6, "Parpadeo": 0.0, "Cerrar": 0.0, "Carga": 1.0, "Dorado": 0.0, "Ficha": 0.0}
        col = {"Sombra": (0.66, 0.50, 0.44), "SombraPiel": (0.66, 0.50, 0.44), "Borde": (0.55, 0.78, 1.0), "Tibio": (0.020, 0.040, 0.080), "Reflejo": (0.05, 0.20, 0.55), "OroVivo": (1.0, 0.738, 0.074)}
        mat, e, codigo = F.material("M_GiroAnime", tx, esc, col, True)
        V._sale(codigo(DIBUJO, ["Color", "Masc", "Luz", "V", "Camara", "Normal", "Vista", "Exposicion", "Tiempo"] + list(esc) + list(col), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(mat)
        mi = F.instancia(CARPETA + "/MI_GiroAnime", mat)

        lin, e, codigo = F.material("M_GiroLinea", {k: tx[k] for k in ("Color", "Luz")}, {"Curva": 1.6, "Pixeles": 2.0, "Tope": 0.75}, {}, False)
        V._sale(codigo(TINTA, ["Color", "Luz", "Exposicion", "Curva"], -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        V._sale(codigo(F.GROSOR, ["Vista", "Normal", "V", "Pixeles", "Tope"], -300, 500), U.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        F.cerrar(lin)

        def velado(nombre, dibujo, entradas, opaco, entradas_op, escalares, tonos):
            m, e, codigo = F.material(nombre, {}, escalares, tonos, False)
            m.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT)
            V._nodo(m, e, "Origen", U.MaterialExpressionObjectPositionWS, 1600)
            V._sale(codigo(dibujo, entradas + list(tonos), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
            velo = codigo(opaco, entradas_op, -300, 500)
            rojo = F.mel.create_material_expression(m, U.MaterialExpressionComponentMask, -100, 500)
            for k in "rgba":
                rojo.set_editor_property(k, k == "r")
            assert F.mel.connect_material_expressions(velo, "", rojo, "")
            V._sale(rojo, U.MaterialProperty.MP_OPACITY)
            return F.cerrar(m)

        nie = velado("M_GiroNiebla", V._cambia(V.NIEBLA, ("return col * float3(0.92, 0.88, 0.72) * Exposicion;", "return col * Exposicion;")),
                     ["Mundo", "Origen", "Camara", "Normal", "Tiempo", "Exposicion", "Curva"], V.VELO, ["Mundo", "Origen", "Camara", "Normal", "Tiempo", "V", "Opacidad"],
                     {"Curva": 1.6, "Opacidad": 1.0}, {"Honda": (0.020, 0.030, 0.107), "Media": (0.068, 0.109, 0.332), "Base": (0.238, 0.366, 0.745), "Clara": (0.791, 0.871, 1.0)})
        ray = velado("M_GiroRayo", RAYO, ["V", "Mundo", "Origen", "Tiempo", "Exposicion", "Curva", "Brillo", "Dorado"], "return (saturate(V.r * 0.50 + 0.45) * Opacidad).xxx;", ["V", "Opacidad"],
                     {"Curva": 1.6, "Opacidad": 1.0, "Brillo": 1.1, "Dorado": 0.0},
                     {"Halo": (0.050, 0.337, 1.0), "Nucleo": (0.905, 0.973, 1.0), "HaloOro": (1.0, 0.381, 0.010), "NucleoOro": (1.0, 0.922, 0.578)})
        return dict(Giro=mi, Linea=lin, Niebla=nie, Rayo=ray)
    finally:
        F.CARPETA = antes


if __name__ == "__main__":
    crear()
    unreal.log("GIRO_MATERIALES_OK")
