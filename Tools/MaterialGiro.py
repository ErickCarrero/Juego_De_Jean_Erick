"""Acabado de Giro: el dibujo de MaterialFilo.py con tambores que se encienden, la nube de la melena y el relampago.

Nada de lo encendido esta quieto: el brillo corre por el cuerpo y los rayos ondulan entre sus dos extremos. Fase y Brio los mueve el juego
(Giro.inl): Fase adelanta el reloj sin saltos y Brio (0 a 1) da mas amplitud al correr. No hay parpadeos de golpe.

Crea M_GiroAnime, MI_GiroAnime, M_GiroLinea, M_GiroNiebla y M_GiroRayo en /Game/Personajes/Giro. No cambia nada de Filo,
Archer ni Vado. Lo usa Arte/Giro/ImportarGiro.py.

Carga (0 a 6): tambores encendidos. Dorado (0 a 1): el azul pasa a oro a maxima velocidad. Ficha: brillo en la pantalla de personajes, 0 en la partida.
"""
import unreal
import MaterialFilo as F
import MaterialVado as V

CARPETA = "/Game/Personajes/Giro"

# Ruido suave para los nodos Custom. Ruido.d1(x), d2(x, y) y d3(p) van de 0 a 1; el periodo evita que se degrade con el reloj alto.
RUIDO = """
struct FRuido
{
    float h(float2 p) { p -= 289.0 * floor(p / 289.0); return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453); }
    float d2(float2 p)
    {
        float2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + float2(1, 1)), f.x), f.y);
    }
    float d3(float3 p) { float z = floor(p.z), f = p.z - z; f = f * f * (3.0 - 2.0 * f); return lerp(d2(p.xy + z * 37.0), d2(p.xy + (z + 1.0) * 37.0), f); }
    float3 v(float x, float s) { return float3(d2(float2(x, s)), d2(float2(x, s + 11.0)), d2(float2(x, s + 23.0))) * 2.0 - 1.0; }
} Ruido;
float reloj_e = Tiempo + Fase;
"""

# Luz: R encendido, G numero de tambor entre 6, B dibujo del parche. Lo encendido no lleva sombra: sale el color pintado.
LUCES = """
float tambor = Luz.g;
float apaga = step(0.05, tambor) * step(Carga / 6.0 + 0.05, tambor);
float3 vivo = lerp(Color, OroVivo.rgb, Dorado * (1.0 - Luz.b));
vivo = lerp(vivo, lerp(float3(0.011, 0.015, 0.030), float3(0.392, 0.087, 0.028), Luz.b), apaga);
// Sale del pecho y corre hacia manos, cabeza y pies.
float lejos = length((Local - float3(0.0, 8.0, 158.0)) * float3(1.0, 1.0, 0.8));
float corre = Ruido.d2(float2(lejos * 0.075 - reloj_e * 2.6, Ruido.d3(Local * 0.07) * 3.0));
float fino = Ruido.d3(Local * 0.30 + float3(0.0, 0.0, reloj_e * 1.7));
float flujo = smoothstep(0.28, 0.80, corre * 0.75 + fino * 0.25);
// Entre onda y onda baja a un azul (u oro) mas hondo, no a gris.
float3 fluye = lerp(vivo * lerp(float3(0.22, 0.74, 1.0), float3(1.0, 0.76, 0.35), Dorado), lerp(vivo, float3(0.95, 0.97, 0.97), 0.50 + 0.2 * Brio), flujo);
vivo = lerp(fluye, vivo, max(apaga, Luz.b));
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

# Donde va cada vertice dentro de su rayo (g, de 0 a 1) y que semilla lleva. Modo: 1 los del cuerpo (verde y azul de vertice),
# 0 los sueltos (100 cm a lo largo de X) y 2 lo que no debe moverse, como el doble de Imagen y los anillos.
TRAZO = RUIDO + """
float g = Modo > 0.5 ? V.g : saturate(Local.x / 100.0);
float s = Modo > 0.5 ? floor(V.b * 255.0 + 0.5) * 1.37 : floor(frac(dot(Origen, float3(0.131, 0.217, 0.173))) * 211.0);
"""
# Los extremos quedan clavados y el resto ondula: una onda larga que avanza y un temblor fino encima.
ONDA = TRAZO + """
if (Modo > 1.5) return float3(0.0, 0.0, 0.0);
float ancla = sin(3.14159 * g);
float3 d = Ruido.v(g * 2.6 - reloj_e * 2.4, s) * 0.75 + Ruido.v(g * 9.0 - reloj_e * 6.0, s + 47.0) * 0.30;
d *= ancla * (1.0 + Brio * 0.8);
return Modo > 0.5 ? d * 2.6 : TransformLocalVectorToWorld(Parameters, float3(0.0, d.yz * 5.0));
"""

# Dos capas: nucleo casi blanco y halo. Pulsos claros recorren el rayo, y cada uno se enciende y se apaga despacio a su aire.
RAYO = TRAZO + """
float3 col = lerp(lerp(Halo.rgb, Nucleo.rgb, V.r), lerp(HaloOro.rgb, NucleoOro.rgb, V.r), Dorado);
""" + F.TONO + """
float pulso = smoothstep(0.45, 0.85, Ruido.d2(float2(g * 5.0 - reloj_e * 4.2, s + 71.0)));
return col * Brillo * (Modo > 1.5 ? 0.92 : lerp(0.68, 1.30, pulso)) * Exposicion;
"""
VELO_RAYO = TRAZO + """
float vive = Modo > 0.5 && Modo < 1.5 ? lerp(smoothstep(0.22, 0.52, Ruido.d2(float2(reloj_e * 0.9, s + 5.0))), 1.0, Brio * 0.5) : 1.0;
float hilo = Modo > 1.5 ? 1.0 : lerp(0.62, 1.0, Ruido.d2(float2(g * 7.0 - reloj_e * 5.0, s + 13.0)));
return (saturate(V.r * 0.50 + 0.45) * Opacidad * vive * hilo).xxx;
"""


def local(m, e):
    """Posicion sin animar. En el pixel solo se puede leer pasada desde el vertice."""
    V._nodo(m, e, "LocalV", unreal.MaterialExpressionPreSkinnedPosition, 2100)
    V._nodo(m, e, "Local", unreal.MaterialExpressionVertexInterpolator, 2200)
    assert F.mel.connect_material_expressions(e["LocalV"][0], "", e["Local"][0], "")


def onda(m, codigo, texto, entradas):
    """WPO: el mismo codigo, con la posicion leida en el vertice."""
    n = codigo(texto.replace("Local", "LocalV").replace("TransformLocalVVector", "TransformLocalVector"), ["LocalV" if k == "Local" else k for k in entradas], -300, 900)
    V._sale(n, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


def crear():
    U = unreal
    antes, F.CARPETA = F.CARPETA, CARPETA
    try:
        tx = {k: (F.eal.load_asset(CARPETA + "/T_Giro_" + n), t) for k, n, t in (("Color", "Color", "COLOR"), ("Masc", "Mascara", "MASKS"), ("Luz", "Luz", "MASKS"))}
        assert all(t for t, _ in tx.values())
        esc = {"Pintado": 0.45, "BordeCorte": 0.79, "BordeFuerza": 0.80, "Claridad": 1.0, "Ojos": 0.0, "Curva": 1.6, "Parpadeo": 0.0, "Cerrar": 0.0, "Carga": 1.0, "Dorado": 0.0, "Ficha": 0.0, "Fase": 0.0, "Brio": 0.0}
        col = {"Sombra": (0.66, 0.50, 0.44), "SombraPiel": (0.66, 0.50, 0.44), "Borde": (0.55, 0.78, 1.0), "Tibio": (0.020, 0.040, 0.080), "Reflejo": (0.05, 0.20, 0.55), "OroVivo": (1.0, 0.738, 0.074)}
        mat, e, codigo = F.material("M_GiroAnime", tx, esc, col, True)
        local(mat, e)
        V._sale(codigo(RUIDO + DIBUJO, ["Local", "Color", "Masc", "Luz", "V", "Camara", "Normal", "Vista", "Exposicion", "Tiempo"] + list(esc) + list(col), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(mat)
        mi = F.instancia(CARPETA + "/MI_GiroAnime", mat)

        lin, e, codigo = F.material("M_GiroLinea", {k: tx[k] for k in ("Color", "Luz")}, {"Curva": 1.6, "Pixeles": 2.0, "Tope": 0.75}, {}, False)
        V._sale(codigo(TINTA, ["Color", "Luz", "Exposicion", "Curva"], -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
        V._sale(codigo(F.GROSOR, ["Vista", "Normal", "V", "Pixeles", "Tope"], -300, 500), U.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        F.cerrar(lin)

        def velado(nombre, dibujo, entradas, opaco, entradas_op, escalares, tonos, mueve=None):
            m, e, codigo = F.material(nombre, {}, escalares, tonos, False)
            m.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT)
            m.set_editor_property("enable_responsive_aa", True)   # sin esto el antialias deja un fantasma detras de lo que ondula
            V._nodo(m, e, "Origen", U.MaterialExpressionObjectPositionWS, 1600)
            local(m, e)
            V._sale(codigo(dibujo, entradas + list(tonos), -300, 0), U.MaterialProperty.MP_EMISSIVE_COLOR)
            velo = codigo(opaco, entradas_op, -300, 500)
            rojo = F.mel.create_material_expression(m, U.MaterialExpressionComponentMask, -100, 500)
            for k in "rgba":
                rojo.set_editor_property(k, k == "r")
            assert F.mel.connect_material_expressions(velo, "", rojo, "")
            V._sale(rojo, U.MaterialProperty.MP_OPACITY)
            if mueve:
                onda(m, codigo, mueve, ["V", "Local", "Origen", "Tiempo", "Fase", "Brio", "Modo"])
            return F.cerrar(m)

        nie = velado("M_GiroNiebla", V._cambia(V.NIEBLA, ("return col * float3(0.92, 0.88, 0.72) * Exposicion;", "return col * Exposicion;")),
                     ["Mundo", "Origen", "Camara", "Normal", "Tiempo", "Exposicion", "Curva"], V.VELO, ["Mundo", "Origen", "Camara", "Normal", "Tiempo", "V", "Opacidad"],
                     {"Curva": 1.6, "Opacidad": 1.0}, {"Honda": (0.020, 0.030, 0.107), "Media": (0.068, 0.109, 0.332), "Base": (0.238, 0.366, 0.745), "Clara": (0.791, 0.871, 1.0)})
        ray = velado("M_GiroRayo", RAYO, ["V", "Local", "Origen", "Tiempo", "Fase", "Modo", "Exposicion", "Curva", "Brillo", "Dorado"], VELO_RAYO, ["V", "Local", "Origen", "Tiempo", "Fase", "Brio", "Modo", "Opacidad"],
                     {"Curva": 1.6, "Opacidad": 1.0, "Brillo": 1.1, "Dorado": 0.0, "Fase": 0.0, "Brio": 0.0, "Modo": 1.0},
                     {"Halo": (0.050, 0.337, 1.0), "Nucleo": (0.905, 0.973, 1.0), "HaloOro": (1.0, 0.381, 0.010), "NucleoOro": (1.0, 0.922, 0.578)}, ONDA)
        return dict(Giro=mi, Linea=lin, Niebla=nie, Rayo=ray)
    finally:
        F.CARPETA = antes


if __name__ == "__main__":
    crear()
    unreal.log("GIRO_MATERIALES_OK")
