"""Acabado de Archer: el dibujo de MaterialFilo.py con luz fria, plata y ojos encendidos. No cambia nada de Filo.

Crea M_ArcherAnime, M_ArcherLinea y MI_ArcherAnime en /Game/Personajes/Eclipse/Trazo. Lo usa Arte/Archer/Trazo/ImportarArcher.py.
"""
import unreal
import MaterialFilo as F

CARPETA = "/Game/Personajes/Eclipse/Trazo"


def _cambia(texto, *pares):
    for a, b in pares:
        assert a in texto, a
        texto = texto.replace(a, b)
    return texto


DIBUJO = _cambia(F.DIBUJO, ("float3(0.36, 0.20, 0.24)", "float3(0.26, 0.24, 0.40)"), ("float3(0.10, 0.06, 0.01)", "float3(0.05, 0.05, 0.11)"),
                 ("float3(1.0, 0.90, 0.62)", "float3(0.72, 0.72, 0.86)"))
TINTA = _cambia(F.TINTA, ("float3(0.0012, 0.0008, 0.002)", "float3(0.0008, 0.0006, 0.0025)"))


def crear():
    antes, F.CARPETA = F.CARPETA, CARPETA
    try:
        tx = {k: (F.eal.load_asset(CARPETA + "/T_Archer_" + n), t) for k, n, t in (("Color", "Color", "COLOR"), ("Masc", "Mascara", "MASKS"), ("Luz", "Luz", "MASKS"))}
        assert all(t for t, _ in tx.values())
        esc = {"Pintado": 0.62, "BordeCorte": 0.77, "BordeFuerza": 0.95, "Claridad": 1.0, "Ojos": 4.0, "Curva": 1.6, "Parpadeo": 0.0, "Cerrar": 0.0}
        col = {"Sombra": (0.56, 0.52, 0.70), "SombraPiel": (0.56, 0.52, 0.70), "Borde": (0.40, 0.33, 0.74), "Tibio": (0.022, 0.018, 0.075), "Reflejo": (0.30, 0.07, 0.46)}
        mat, e, codigo = F.material("M_ArcherAnime", tx, esc, col, True)
        n = codigo(DIBUJO, ["Color", "Masc", "Luz", "V", "Camara", "Normal", "Vista", "Exposicion", "Tiempo"] + list(esc) + list(col), -300, 0)
        assert F.mel.connect_material_property(n, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        F.cerrar(mat)
        mi = F.instancia(CARPETA + "/MI_ArcherAnime", mat)
        lin, e, codigo = F.material("M_ArcherLinea", {k: tx[k] for k in ("Color", "Luz")}, {"Curva": 1.6, "Pixeles": 1.25, "Tope": 0.42}, {}, False)
        n = codigo(TINTA, ["Color", "Luz", "Exposicion", "Curva"], -300, 0)
        assert F.mel.connect_material_property(n, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        n = codigo(F.GROSOR, ["Vista", "Normal", "V", "Pixeles", "Tope"], -300, 500)
        assert F.mel.connect_material_property(n, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        F.cerrar(lin)
        return mi, lin
    finally:
        F.CARPETA = antes


if __name__ == "__main__":
    crear()
    unreal.log("ARCHER_ANIME_OK")
