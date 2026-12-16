# Combate (Fase 3): importa los sonidos de Arte/Sonidos/Combate a /Game/Audio/Combate y crea el arma
# editable /Game/Datos/Armas/DA_Katana_Filo con los valores de UKitFilo::LlenarKatana.
# Despues de esto, la katana se ajusta en el editor (tiempos, dano, alcance, sonidos, sacudida) sin compilar.
# Si DA_Katana_Filo ya existe NO se toca (para no pisar tus ajustes); borralo a mano para regenerarlo.
#   UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=Tools/ImportarCombate.py
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
SONIDOS = os.path.join(PROYECTO, "Arte", "Sonidos", "Combate")
DESTINO_AUDIO = "/Game/Audio/Combate"
ARMA = "/Game/Datos/Armas/DA_Katana_Filo"
EAL = unreal.EditorAssetLibrary
herramientas = unreal.AssetToolsHelpers.get_asset_tools()

# ---------------------------------------------------------------- sonidos
tareas = []
for archivo in sorted(os.listdir(SONIDOS)):
    if not archivo.lower().endswith(".wav"):
        continue
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(SONIDOS, archivo))
    t.set_editor_property("destination_path", DESTINO_AUDIO)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("automated", True)
    t.set_editor_property("save", True)
    tareas.append(t)
herramientas.import_asset_tasks(tareas)
for t in tareas:
    unreal.log("Combate: importado " + ", ".join(str(p) for p in t.get_editor_property("imported_object_paths")))

# ---------------------------------------------------------------- arma
if EAL.does_asset_exist(ARMA):
    unreal.log("Combate: " + ARMA + " ya existe, no se toca")
else:
    fabrica = unreal.DataAssetFactory()
    fabrica.set_editor_property("data_asset_class", unreal.DatosArmaJE)
    carpeta, nombre = ARMA.rsplit("/", 1)
    arma = herramientas.create_asset(nombre, carpeta, unreal.DatosArmaJE, fabrica)
    unreal.KitFilo.llenar_katana(arma)
    EAL.save_loaded_asset(arma)
    unreal.log("Combate: creado " + ARMA)
