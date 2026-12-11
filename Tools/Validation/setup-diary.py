"""Run inside Unreal via its official Python/MCP tool after building PhoneStoryRuntime."""
import unreal

editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = editor.get_all_level_actors()
book = next(a for a in actors if a.get_actor_label() == 'SK_Diary_1997')
manager = next(a for a in actors if a.get_class().get_name() == 'BP_TeamGameTaskManager_C')
font = unreal.load_asset('/Game/Gameplay/Diary/UI/Fonts/F_DiaryHandwriting')
face = unreal.load_asset('/Game/Gameplay/Diary/UI/Fonts/LXGWWenKaiTC-Regular')
assert unreal.DiaryInspection.configure_handwriting_font(font, face)
assert unreal.EditorAssetLibrary.save_loaded_asset(font)

inspection = next((a for a in actors if a.get_class().get_name() == 'DiaryInspection'), None)
if not inspection:
    inspection = editor.spawn_actor_from_class(unreal.DiaryInspection, book.get_actor_location())
inspection.set_actor_label('Diary_1997_Inspection')
inspection.set_folder_path('Gameplay/Diary')
inspection.set_editor_property('DiaryActor', book)
inspection.set_editor_property('TaskManager', manager)
inspection.set_editor_property('TaskID', 'L2_DiaryViewed')
inspection.set_editor_property('HandwritingFont', font)
inspection.set_editor_property('PaperTexture', unreal.load_asset('/Game/Gameplay/Diary/UI/T_DiaryPaper'))
inspection.set_editor_property('PageSounds', [unreal.load_asset(f'/Game/Gameplay/Diary/Audio/S_DiaryPageTurn_{i:02}') for i in (1, 2, 3)])
optional = list(manager.get_editor_property('OptionalTaskIDs'))
if 'L2_DiaryViewed' not in map(str, optional):
    optional.append('L2_DiaryViewed')
    manager.set_editor_property('OptionalTaskIDs', optional)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
editor.set_selected_level_actors([book])
print('Diary installed:', inspection.get_path_name(), 'target:', book.get_path_name())
