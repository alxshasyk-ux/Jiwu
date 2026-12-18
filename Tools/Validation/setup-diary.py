"""Run inside Unreal via its official Python/MCP tool after building PhoneStoryRuntime."""
import unreal

editor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = editor.get_all_level_actors()
book = next(a for a in actors if a.get_actor_label() == 'BP_Diary')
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
inspection.set_editor_property('LoopManager', next(a for a in actors if a.get_class().get_name() == 'BP_LoopManager_C'))
inspection.set_editor_property('TaskID', 'L4_DiaryViewed')
inspection.set_editor_property('bUseNativeInteraction', True)
def style(name):
    return unreal.load_asset('/Game/Gameplay/Diary/Style08/' + name)
inspection.set_editor_property('PageTextures', [style(f'T_DiaryPage_{i}') for i in (1,2,3,4,5,'Blank')])
inspection.set_editor_property('SimplifiedPages', [style(f'T_DiarySimple_{i}') for i in range(1,6)])
for key in ('Paper','Ink'):
    inspection.set_editor_property(key+'Material', style('MI_Diary08_'+key))
for key in ('BookBase','Rings','Backdrop'):
    inspection.set_editor_property(key+'Texture', unreal.load_asset('/Game/Gameplay/Diary/UI/Realistic/T_Diary'+key))
book.skeletal_mesh.set_material(0,style('MI_Diary08_Cover'))
book.skeletal_mesh.set_material(1,style('MI_Diary08_Edges'))
inspection.set_editor_property('HandwritingFont', font)
inspection.set_editor_property('PaperTexture', unreal.load_asset('/Game/Gameplay/Diary/UI/T_DiaryPaper'))
inspection.set_editor_property('PageSounds', [unreal.load_asset(f'/Game/Gameplay/Diary/Audio/S_DiaryPageTurn_{i:02}') for i in (1, 2, 3)])
optional = [k for k in manager.get_editor_property('OptionalTaskIDs') if str(k)!='L2_DiaryViewed']
if 'L4_DiaryViewed' not in map(str, optional):
    optional.append('L4_DiaryViewed')
manager.set_editor_property('OptionalTaskIDs', optional)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
editor.set_selected_level_actors([book])
print('Diary installed:', inspection.get_path_name(), 'target:', book.get_path_name())
