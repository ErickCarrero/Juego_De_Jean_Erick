# Nave (Fase 5): importa los sonidos de Arte/Sonidos/Nave a /Game/Audio/Nave.
# El zumbido de fondo (S_Nave_Zumbido) queda en bucle. Si un sonido no existe, la nave funciona igual, sin el.
#   UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=Tools/ImportarNave.py
import os
import unreal

PROYECTO = unreal.SystemLibrary.get_project_directory()
SONIDOS = os.path.join(PROYECTO, "Arte", "Sonidos", "Nave")
DESTINO = "/Game/Audio/Nave"
EAL = unreal.EditorAssetLibrary
herramientas = unreal.AssetToolsHelpers.get_asset_tools()

tareas = []
for archivo in sorted(os.listdir(SONIDOS)):
    if not archivo.lower().endswith(".wav"):
        continue
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(SONIDOS, archivo))
    t.set_editor_property("destination_path", DESTINO)
    t.set_editor_property("replace_existing", True)
    t.set_editor_property("automated", True)
    t.set_editor_property("save", True)
    tareas.append(t)
herramientas.import_asset_tasks(tareas)
for t in tareas:
    unreal.log("Nave: importado " + ", ".join(str(p) for p in t.get_editor_property("imported_object_paths")))

zumbido = DESTINO + "/S_Nave_Zumbido"
if EAL.does_asset_exist(zumbido):
    s = EAL.load_asset(zumbido)
    s.set_editor_property("looping", True)
    EAL.save_loaded_asset(s)
    unreal.log("Nave: zumbido en bucle")
unreal.log("NAVE_IMPORT_FIN")
