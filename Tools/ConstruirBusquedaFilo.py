"""Ejecutar con -run=pythonscript -SoloBusquedaFilo, sin alterar controles ni montajes."""
import unreal

assert 'SoloBusquedaFilo' in unreal.SystemLibrary.get_command_line()
informe = unreal.ConstructorAnimFilo.construir_animacion_filo()
if 'FIN errores=0' not in informe or 'ABP_Filo compilado: errores=0' not in informe:
    raise RuntimeError(informe)

lib = unreal.EditorAssetLibrary
base = '/Game/Personajes/Filo/Animacion'
assert lib.save_directory(base + '/Busqueda', only_if_is_dirty=False, recursive=True)
assert lib.save_asset(base + '/ABP_Filo', only_if_is_dirty=False)
unreal.log('FILO_MM_GUARDADO')
