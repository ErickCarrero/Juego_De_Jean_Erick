"""Pone el escalar Penumbra (vale 1) al final de la luz de los materiales de los cinco personajes. Saldo Final lo baja a oscuras.
No cambia el aspecto en ningun otro sitio y no repite lo ya puesto. Lo hace tambien MaterialFilo.cerrar al rehacer un material.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa> -AllowCommandletRendering -dx11. Al final: PENUMBRA_OK puestos=N
"""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import unreal
import MaterialFilo as F

LISTA = """Filo/Ronin/M_FiloAnime Filo/Ronin/M_FiloLinea Filo/Efectos/M_SedaFilo Filo/Efectos/M_VientoFilo
Eclipse/Trazo/M_ArcherAnime Eclipse/Trazo/M_ArcherLinea Eclipse/M_AuraCenit Eclipse/M_MantoViento Eclipse/M_VeloViento Siro/M_FlechaUmbral Archer/Efectos/M_FocoUmbral
Vado/M_VadoAnime Vado/M_VadoLinea Vado/M_VadoNiebla
Brasa/M_BrasaAnime Brasa/M_BrasaLinea Brasa/M_BrasaLlamas Brasa/M_BrasaFuego
Giro/M_GiroAnime Giro/M_GiroLinea Giro/M_GiroNiebla Giro/M_GiroRayo Giro/Daga/M_DaggerAura Giro/Daga/M_DaggerEnergy""".split()
puestos = 0
for n in LISTA:
    m = unreal.load_asset("/Game/Personajes/" + n)
    if not isinstance(m, unreal.Material):
        unreal.log_warning("PENUMBRA_FALTA " + n)
    elif F.penumbra(m):
        F.mel.recompile_material(m)
        assert F.eal.save_loaded_asset(m, only_if_is_dirty=False), n
        puestos += 1
        unreal.log("PENUMBRA " + n)
    else:
        unreal.log("PENUMBRA_IGUAL " + n)
unreal.log("PENUMBRA_OK puestos=%d" % puestos)
