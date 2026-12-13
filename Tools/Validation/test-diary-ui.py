"""PIE check of the actual desk ray, E key, mouse buttons and page layout."""
import asyncio
import json
from pathlib import Path
import unreal

async def run_diary_ui_validation():
    report = {}
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if editor.get_game_world():
        level.editor_request_end_play()
        await asyncio.sleep(.5)
    level.editor_request_begin_play()
    await asyncio.sleep(1)
    world = editor.get_game_world()
    pc = unreal.GameplayStatics.get_player_controller(world, 0)
    pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
    for widget in unreal.WidgetLibrary.get_all_widgets_of_class(world, unreal.UserWidget, False):
        if widget.get_class().get_name() in ['WBP_JiwuMenu_C', 'WBP_MainMenu110_C']:
            widget.remove_from_parent()
    unreal.GameplayStatics.set_game_paused(world, False)
    pc.reset_ignore_look_input()
    pc.reset_ignore_move_input()
    pc.set_editor_property('bShowMouseCursor', False)
    unreal.WidgetLibrary.set_input_mode_game_only(pc)
    pc.set_view_target_with_blend(pawn, 0)
    diary = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if a.get_class().get_name() == 'DiaryInspection')
    book = diary.get_editor_property('DiaryActor')
    movement = pawn.get_component_by_class(unreal.CharacterMovementComponent)
    movement.set_movement_mode(unreal.MovementMode.MOVE_FLYING)
    pawn.set_actor_location(book.get_actor_location() + unreal.Vector(-120, 0, 45), False, True)
    target = next(c for c in book.get_components_by_class(unreal.BoxComponent) if c.get_name().startswith('DiaryInteraction')).get_world_location()
    camera = unreal.GameplayStatics.get_player_camera_manager(world, 0)
    await asyncio.sleep(.2)
    for _ in range(5):
        desired = unreal.MathLibrary.find_look_at_rotation(camera.get_camera_location(), target)
        delta = unreal.MathLibrary.normalized_delta_rotator(desired, camera.get_camera_rotation())
        current = pc.get_control_rotation()
        pc.set_control_rotation(unreal.Rotator(pitch=current.pitch + delta.pitch, yaw=current.yaw + delta.yaw, roll=current.roll + delta.roll))
        await asyncio.sleep(.08)
        if diary.call_method('IsLookingAtDiary'):
            break
    report['desk_ray_hits_diary'] = diary.call_method('IsLookingAtDiary')
    async def key(name):
        await call_tool('SlateInspectorToolset.SlateInspectorToolset.KeyDown', key=name)
        await asyncio.sleep(.12)
        await call_tool('SlateInspectorToolset.SlateInspectorToolset.KeyUp', key=name)
        await asyncio.sleep(.08)
    unreal.WidgetLibrary.set_focus_to_game_viewport()
    await key('E')
    report['E_opens'] = diary.get_editor_property('ReaderOpen')
    if not report['E_opens']:
        report['diagnostic'] = {'camera': str(camera.get_camera_location()), 'target': str(target)}
    else:
        await call_tool('WidgetFinder.WidgetFinderSubsystem.StartService')
        await asyncio.sleep(.2)
        query = await call_tool('WidgetFinder.WidgetFinderSubsystem.Query', request={'query': 'and(type(SButton),has(text(下一頁)),visible(true),detached(false))', 'limit': 2, 'offset': 0})
        clicked = False
        if query['results']:
            clicked = await call_tool('SlateInspectorToolset.SlateInspectorToolset.Click', ref=query['results'][0]['ref'])
        report['mouse_event_delivered'] = clicked
        if not clicked:
            report['mouse_diagnostic'] = {'matches': query, 'refusal': await call_tool('SlateInspectorToolset.SlateInspectorToolset.LastRefusal')}
        await asyncio.sleep(.15)
        report['mouse_next_page'] = diary.get_editor_property('CurrentPage') == 1
        before = diary.get_editor_property('CurrentPage')
        await key('Right')
        report['keyboard_next_page'] = diary.get_editor_property('CurrentPage') == before + 1
        await key('E')
        await asyncio.sleep(.3)
        report['E_closes_without_reopening'] = not diary.get_editor_property('ReaderOpen')
        report['input_restored'] = not pc.is_look_input_ignored() and not pc.is_move_input_ignored() and not pc.get_editor_property('bShowMouseCursor')
        diary.call_method('OpenDiary')
        await asyncio.sleep(.2)
        unreal.SystemLibrary.execute_console_command(world, 'Shot ShowUI', pc)
        await asyncio.sleep(.3)
        for _ in range(4):
            diary.call_method('NextPage')
            await asyncio.sleep(.08)
        unreal.SystemLibrary.execute_console_command(world, 'Shot ShowUI', pc)
        await asyncio.sleep(.3)
        diary.call_method('NextPage')
        unreal.SystemLibrary.execute_console_command(world, 'Shot ShowUI', pc)
        await asyncio.sleep(.3)
        diary.call_method('CloseDiary')
    report['passed'] = all(v for v in report.values() if isinstance(v, bool))
    Path(r'C:/Users/24132/Documents/Jiwu/Saved/Diary/ui-acceptance.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    level.editor_request_end_play()
    await asyncio.sleep(.4)
    return report
