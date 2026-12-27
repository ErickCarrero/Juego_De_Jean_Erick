import unreal as u
from pathlib import Path
folder=Path(__file__).resolve().parent
lib=u.EditorAssetLibrary
sc=lib.load_asset('/Game/Audio/Pulido/SC_Efectos')
assert sc
for name in ('Barrena','Fractura'):
    task=u.AssetImportTask()
    task.filename=str(folder/(name+'.wav'))
    task.destination_path='/Game/Audio/Sondeo'
    task.automated=True
    task.replace_existing=True
    task.save=False
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave=lib.load_asset(task.destination_path+'/'+name)
    assert wave and abs(wave.get_editor_property('duration')-(60 if name=='Barrena' else 5))<.1
    wave.set_editor_property('sound_class_object',sc)
    wave.set_editor_property('priority',1.5)
    wave.set_editor_property('virtualization_mode',u.VirtualizationMode.PLAY_WHEN_SILENT)
    assert lib.save_loaded_asset(wave,False)
u.log('SONDEO_AUDIO_OK')
