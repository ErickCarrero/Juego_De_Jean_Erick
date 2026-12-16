# Vuelve a llenar /Game/Datos/Armas/DA_Katana_Filo con los valores actuales de UKitFilo::LlenarKatana
# (tiempos, dano, sonidos). OJO: pisa los ajustes hechos a mano en el editor sobre ese asset.
#   UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=<ruta completa>/Tools/ActualizarKatana.py
import unreal

ARMA = "/Game/Datos/Armas/DA_Katana_Filo"
EAL = unreal.EditorAssetLibrary

if not EAL.does_asset_exist(ARMA):
    unreal.log_warning("Katana: " + ARMA + " no existe; corre Tools/ImportarCombate.py para crearla")
else:
    arma = EAL.load_asset(ARMA)
    unreal.KitFilo.llenar_katana(arma)
    EAL.save_loaded_asset(arma, False)
    ligero = arma.get_editor_property("combo_ligero")
    pesado = arma.get_editor_property("combo_pesado")
    unreal.log("Katana: actualizada; ligero dur=" + ", ".join("%.2f" % p.get_editor_property("duracion") for p in ligero)
               + " pesado dur=" + ", ".join("%.2f" % p.get_editor_property("duracion") for p in pesado))
