"""Materiales de las dagas de Giro: hoja y nucleo (M_DaggerEnergy), aura (M_DaggerAura) y cinta de la estela (M_DaggerTrail_Ribbon).

Los tres son Unlit y comparten EnergyColor y PanSpeed. UV0: V va de la base (0) a la punta (1) de la hoja; en la cinta U va a lo largo
y V a lo ancho. El rojo de vertice vale 1 en el lomo de cada cara y 0 en los filos.

La hoja nunca esta quieta: unas ondas suben de la guarda a la punta (nada en el nucleo, hasta 2 cm en la punta), los bordes se deshilachan
y unos pulsos claros la recorren. Fase y Brio los mueve el juego, como en MaterialGiro.py.

Ajuste pasa EmissiveIntensity (12 azul, 20 dorado) a la exposicion del juego: con el valor crudo la hoja sale blanca y deslumbra.
El cambio de azul a dorado lo hace UDagasGiro (Source/JeanErick/DagasGiro.cpp) con una instancia por daga, para no mezclar a dos Giros.
"""
import os
import unreal
import MaterialFilo as F
import MaterialVado as V
from MaterialGiro import RUIDO, local, onda

CARPETA = "/Game/Personajes/Giro/Daga"
AZUL = (0.0, 0.65, 1.0)

# Ruido de celdas (Voronoi): la distancia entre las dos celdas mas cercanas dibuja grietas finas, como un rayo.
GRIETAS = """
float2 q = UVMovil * Escala;
float2 c0 = floor(q), f0 = q - c0;
float d1 = 9.0, d2 = 9.0;
for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x)
{
    float2 o = float2(x, y);
    float2 k = c0 + o; k -= 289.0 * floor(k / 289.0);
    float2 h = frac(sin(float2(dot(k, float2(127.1, 311.7)), dot(k, float2(269.5, 183.3)))) * 43758.5453);
    float d = length(o + h - f0);
    if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
}
float grieta = 1.0 - smoothstep(0.03, 0.16, d2 - d1);
"""

# Dos tonos planos con corte duro. El blanco va por el lomo y por las grietas; el color, por los bordes.
HOJA = RUIDO + GRIETAS.replace("Escala", "float2(3.0, 5.0)") + """
float pulso = smoothstep(0.50, 0.85, Ruido.d2(float2(UV.y * 4.0 - reloj_e * PanSpeed * 1.3, 3.0)));
float centro = smoothstep(0.60, 0.70, V.r + (grieta - 0.45) * 0.34 + pulso * 0.22);
float vibra = 1.0 + 0.16 * (Ruido.d2(float2(reloj_e * 5.0, 9.0)) - 0.5) + 0.22 * pulso;
float3 col = lerp(EnergyColor.rgb, float3(1.0, 1.0, 1.0), centro);
return col * EmissiveIntensity * lerp(1.0, 0.72, (1.0 - centro) * (1.0 - grieta)) * vibra * Ajuste * Exposicion;
"""
# Los filos se comen a mordiscos que suben. El nucleo y la base quedan enteros.
MORDISCO = RUIDO + """
float come = Ruido.d2(float2(UV.x * 9.0, UV.y * 16.0 - reloj_e * PanSpeed * 3.0));
return (V.r + 0.10 - come * 0.22 * smoothstep(11.0, 18.0, Local.z)).xxx;
"""
# Dos octavas que viajan a la punta: el vaiven grande y el chispeo. Abajo, el nucleo late y tiembla en su hueco.
OSCILA = RUIDO + """
float v = saturate((Local.z - 11.0) / 31.5);
float a = v * (0.35 + 0.65 * v) * Amplitud * (1.0 + 0.5 * Brio);
float3 d = Ruido.v(v * 2.2 - reloj_e * PanSpeed * 0.75, Desfase) * 0.85 + Ruido.v(v * 9.0 - reloj_e * PanSpeed * 2.4, Desfase + 41.0) * 0.40;
float3 o = float3(d.x, d.y * 0.55, 0.0) * a;
if (Local.z < 10.9)
    o = (Local - float3(0.0, 0.0, 8.6)) * 0.14 * sin(reloj_e * 5.2) * smoothstep(10.9, 10.2, Local.z) + Ruido.v(reloj_e * 3.5, 5.0) * 0.16;
return TransformLocalVectorToWorld(Parameters, o);
"""

AURA = "return EnergyColor.rgb * EmissiveIntensity * Ajuste * Exposicion;"
VELO_AURA = RUIDO + GRIETAS.replace("Escala", "float2(4.0, 6.0)") + """
float sube = Ruido.d2(float2(UV.y * 5.0 - reloj_e * PanSpeed * 1.6, UV.x * 4.0));
return (saturate(Fresnel) * lerp(0.35, 1.0, saturate(grieta + smoothstep(0.55, 0.9, sube))) * Opacidad).xxx;
"""

CINTA = "return Particula.rgb * lerp(Particula.rgb / max(max(Particula.r, Particula.g), max(Particula.b, 0.001)), float3(1.0, 1.0, 1.0), smoothstep(0.80, 0.97, UV.y)) * Ajuste * Exposicion;"
# La punta deja el trazo mas vivo; hacia la guarda se deshace en hebras.
VELO_CINTA = RUIDO + GRIETAS.replace("Escala", "float2(3.0, 4.0)") + """
// El borde ondula en vez de ir recto.
float yy = UV.y + (Ruido.d2(float2(UV.x * 7.0 - reloj_e * 5.0, 2.0)) - 0.5) * 0.22 + 0.06;
float ancho = smoothstep(0.0, 0.85, yy) * (1.0 - smoothstep(0.95, 1.0, yy));
float hebra = saturate(ancho * 0.55 + grieta * ancho * 0.75);
return (saturate(hebra) * Alfa * Opacidad).xxx;
"""


def _movil(m, e, eje):
    """Panner de verdad sobre las UV: Tiempo por PanSpeed, hacia la punta (o hacia atras en la cinta)."""
    U = unreal
    V._nodo(m, e, "UV", U.MaterialExpressionTextureCoordinate, 1700)
    V._nodo(m, e, "Reloj", U.MaterialExpressionMultiply, 1800)
    V._nodo(m, e, "UVMovil", U.MaterialExpressionPanner, 1900, speed_x=-1.0 if eje == "x" else 0.0, speed_y=-1.0 if eje == "y" else 0.0)
    for a, b, pin in (("Tiempo", "Reloj", "A"), ("PanSpeed", "Reloj", "B"), ("UV", "UVMovil", "Coordinate"), ("Reloj", "UVMovil", "Time")):
        assert F.mel.connect_material_expressions(e[a][0], "", e[b][0], pin), (a, b, pin)


def _opacidad(m, codigo, texto, entradas):
    _rojo(codigo(texto, entradas, -300, 500), m, unreal.MaterialProperty.MP_OPACITY)


def _rojo(velo, m, propiedad):
    rojo = F.mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -100, 500)
    for k in "rgba":
        rojo.set_editor_property(k, k == "r")
    assert F.mel.connect_material_expressions(velo, "", rojo, "")
    V._sale(rojo, propiedad)


def crear():
    U = unreal
    emisivo = U.MaterialProperty.MP_EMISSIVE_COLOR
    antes, F.CARPETA = F.CARPETA, CARPETA
    try:
        esc = {"EmissiveIntensity": 12.0, "PanSpeed": 2.5, "Ajuste": 0.11, "Amplitud": 1.7, "Desfase": 1.0, "Fase": 0.0, "Brio": 0.0}
        mueve = ["Local", "Tiempo", "Fase", "Brio", "PanSpeed", "Amplitud", "Desfase"]
        m, e, codigo = F.material("M_DaggerEnergy", {}, esc, {"EnergyColor": AZUL}, False)
        m.set_editor_property("blend_mode", U.BlendMode.BLEND_MASKED)
        m.set_editor_property("opacity_mask_clip_value", 0.02)
        _movil(m, e, "y")
        local(m, e)
        onda(m, codigo, OSCILA, mueve)
        _rojo(codigo(MORDISCO, ["V", "UV", "Local", "Tiempo", "Fase", "PanSpeed"], -300, 500), m, U.MaterialProperty.MP_OPACITY_MASK)
        V._sale(codigo(HOJA, ["V", "UV", "Tiempo", "Fase", "PanSpeed", "UVMovil", "EnergyColor", "EmissiveIntensity", "Ajuste", "Exposicion"], -300, 0), emisivo)
        F.cerrar(m)

        a, e, codigo = F.material("M_DaggerAura", {}, dict(esc, Power=2.2, Opacidad=0.80, Amplitud=2.3, Desfase=1.6), {"EnergyColor": AZUL}, True)
        a.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT)
        a.set_editor_property("enable_responsive_aa", True)
        _movil(a, e, "y")
        local(a, e)
        onda(a, codigo, OSCILA, mueve)
        V._nodo(a, e, "Fresnel", U.MaterialExpressionFresnel, 2000, base_reflect_fraction=0.0)
        assert F.mel.connect_material_expressions(e["Power"][0], "", e["Fresnel"][0], "ExponentIn")
        V._sale(codigo(AURA, ["EnergyColor", "EmissiveIntensity", "Ajuste", "Exposicion"], -300, 0), emisivo)
        _opacidad(a, codigo, VELO_AURA, ["UV", "Tiempo", "Fase", "PanSpeed", "UVMovil", "Fresnel", "Opacidad"])
        F.cerrar(a)

        # El color y el multiplicador por 10 llegan de FX_Dagger_Trail.
        t, e, codigo = F.material("M_DaggerTrail_Ribbon", {}, {"PanSpeed": 5.0, "Ajuste": 0.13, "Opacidad": 0.9, "Fase": 0.0}, {}, True)
        t.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT)
        t.set_editor_property("enable_responsive_aa", True)
        t.set_editor_property("used_with_niagara_ribbons", True)
        _movil(t, e, "x")
        V._nodo(t, e, "Particula", U.MaterialExpressionParticleColor, 2000)
        e["Alfa"] = (e["Particula"][0], "A")
        V._sale(codigo(CINTA, ["Particula", "UV", "Ajuste", "Exposicion"], -300, 0), emisivo)
        _opacidad(t, codigo, VELO_CINTA, ["Tiempo", "Fase", "UVMovil", "UV", "Alfa", "Opacidad"])
        F.cerrar(t)
        return dict(Energia=m, Aura=a, Cinta=t)
    finally:
        F.CARPETA = antes


if __name__ == "__main__":
    crear()
    unreal.log("DAGA_MATERIALES_OK")
    # Borrarla dentro del editor y rehacerla con el mismo nombre lo tumba al guardar: se quita el archivo antes de que la cargue.
    viejo = os.path.join(unreal.SystemLibrary.get_project_directory(), "Content", "Personajes", "Giro", "Daga", "FX_Dagger_Trail.uasset")
    if os.path.exists(viejo):
        os.remove(viejo)
    informe = unreal.ConstructorEstelaDaga.construir_estela_daga()
    for linea in informe.splitlines():
        unreal.log("DAGA_ESTELA " + linea)
    assert "ERROR" not in informe, "revisa DAGA_ESTELA"
    unreal.log("DAGA_ESTELA_OK")
