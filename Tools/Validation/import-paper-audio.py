task = unreal.AssetImportTask()
task.set_editor_properties(dict(filename='C:/Users/24132/Downloads/freesound_community-rattling-bones-105394.mp3', destination_path='/Game/Gameplay/PaperFigures/Audio', destination_name='S_PaperHead_Rattle', automated=True, save=True))
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
objects = task.get_objects()
for sound in objects:
    sound.set_editor_property('looping', True)
    unreal.EditorAssetLibrary.save_loaded_asset(sound)
[(s.get_path_name(), s.get_editor_property('duration')) for s in objects]
