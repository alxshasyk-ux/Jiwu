"""PIE acceptance for the rebuilt diary in /Game/Maps/Loop4/test.

Drives the real player interaction: look at BP_Diary, see the project's interaction
prompt, press E, turn pages, exit and verify task bookkeeping. The loop manager's
FourthLoopMap tag is removed only in the editor memory so PIE does not jump to hzl.
"""
import asyncio
import json
from pathlib import Path
import unreal


async def key(name, hold=0.12):
    await call_tool('SlateInspectorToolset.SlateInspectorToolset.KeyDown', key=name)
    await asyncio.sleep(hold)
    await call_tool('SlateInspectorToolset.SlateInspectorToolset.KeyUp', key=name)
    await asyncio.sleep(0.08)


async def run_diary_native_acceptance():
    report = {'checks': [], 'orders': []}
    output = Path(r'C:/Users/24132/Documents/Jiwu/Saved/Diary/acceptance-native.json')

    def check(value, name):
        report['checks'].append({'name': name, 'passed': bool(value)})
        if not value:
            raise AssertionError(name)

    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    es = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    lm = next(a for a in es.get_all_level_actors() if a.get_class().get_name() == 'BP_LoopManager_C')
    saved_tags = [str(t) for t in lm.get_editor_property('tags')]
    test_tags = [t for t in saved_tags if t != 'FourthLoopMap']
    dates = ['1997年6月18日　星期三', '1997年6月25日　星期三', '1997年7月7日　星期一',
             '1997年7月10日　星期四', '1997年7月11日　星期五']
    try:
        if editor.get_game_world():
            level.editor_request_end_play()
            await asyncio.sleep(0.8)
        for order in ['diary_then_notice', 'notice_then_diary']:
            lm.set_editor_property('tags', [str(t) for t in test_tags])
            level.editor_request_begin_play()
            await asyncio.sleep(1.6)
            world = editor.get_game_world()
            check(world is not None and 'UEDPIE_0_test' in world.get_path_name(), order + ': PIE stays in test map')
            lm.set_editor_property('tags', list(saved_tags))
            pc = unreal.GameplayStatics.get_player_controller(world, 0)
            pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
            check(pc and pawn, order + ': player')
            for w in unreal.WidgetLibrary.get_all_widgets_of_class(world, unreal.UserWidget, False):
                if w.get_class().get_name() in ('WBP_JiwuMenu_C', 'WBP_MainMenu110_C'):
                    w.remove_from_parent()
            unreal.GameplayStatics.set_game_paused(world, False)
            pc.reset_ignore_look_input()
            pc.reset_ignore_move_input()
            pc.set_editor_property('bShowMouseCursor', False)
            unreal.WidgetLibrary.set_input_mode_game_only(pc)
            pc.set_view_target_with_blend(pawn, 0)
            actors = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            diary = next(a for a in actors if a.get_class().get_name() == 'DiaryInspection')
            manager = diary.get_editor_property('TaskManager')
            book = diary.get_editor_property('DiaryActor')
            notice = next(a for a in actors if a.get_class().get_name() == 'BP_LoopClueNote_C')
            manager.loop_entered(2)
            await asyncio.sleep(0.1)

            def completed(key_name):
                return key_name in [str(v) for v in manager.get_editor_property('CompletedIDs')]

            check(not completed('L2_DiaryViewed'), order + ': diary starts incomplete')
            check(not diary.get_editor_property('ReaderOpen'), order + ': reader starts closed')

            movement = pawn.get_component_by_class(unreal.CharacterMovementComponent)
            movement.set_movement_mode(unreal.MovementMode.MOVE_FLYING)
            pawn.set_actor_location(book.get_actor_location() + unreal.Vector(-120, 0, 45), False, True)
            await asyncio.sleep(0.35)
            box = next(c for c in book.get_components_by_class(unreal.BoxComponent)
                       if c.get_name().startswith('DiaryInteraction'))
            target = box.get_world_location()
            camera = unreal.GameplayStatics.get_player_camera_manager(world, 0)
            for _ in range(8):
                desired = unreal.MathLibrary.find_look_at_rotation(camera.get_camera_location(), target)
                delta = unreal.MathLibrary.normalized_delta_rotator(desired, camera.get_camera_rotation())
                cur = pc.get_control_rotation()
                pc.set_control_rotation(unreal.Rotator(pitch=cur.pitch + delta.pitch,
                                                       yaw=cur.yaw + delta.yaw,
                                                       roll=cur.roll + delta.roll))
                await asyncio.sleep(0.1)
                if diary.call_method('IsLookingAtDiary'):
                    break
            check(diary.call_method('IsLookingAtDiary'), order + ': looking at diary')
            await asyncio.sleep(0.4)
            prompt = next((w for w in unreal.WidgetLibrary.get_all_widgets_of_class(world, unreal.UserWidget, False)
                           if w.get_class().get_name() == 'WBP_InteractPrompt_C'), None)
            check(prompt is not None and prompt.is_visible(), order + ': interaction prompt visible near diary')

            if order == 'notice_then_diary':
                notice.call_method('Interact')
                await asyncio.sleep(0.15)
                check(completed('L2_MissingInfoViewed'), order + ': notice recorded')
                notice.call_method('Interact')
                await asyncio.sleep(0.15)
                check(not completed('L2_DiaryViewed'), order + ': notice does not finish unread diary')

            unreal.WidgetLibrary.set_focus_to_game_viewport()
            await key('E')
            await asyncio.sleep(0.45)
            check(bool(diary.get_editor_property('ReaderOpen')), order + ': E opens diary')
            check(int(diary.get_editor_property('ReadPageMask')) == 1, order + ': only first page read')

            await key('E')
            await asyncio.sleep(0.35)
            check(not diary.get_editor_property('ReaderOpen'), order + ': E closes diary')
            check(not completed('L2_DiaryViewed'), order + ': early close stays incomplete')
            check(not pc.is_look_input_ignored() and not pc.is_move_input_ignored(),
                  order + ': early-close input restored')

            await asyncio.sleep(0.35)
            unreal.WidgetLibrary.set_focus_to_game_viewport()
            await key('E')
            await asyncio.sleep(0.45)
            check(bool(diary.get_editor_property('ReaderOpen')), order + ': reopens')
            check(int(diary.get_editor_property('CurrentPage')) == 0, order + ': reopens on first page')

            # keyboard flip, then back
            await key('Right')
            await asyncio.sleep(0.6)
            check(int(diary.get_editor_property('CurrentPage')) == 1, order + ': Right turns to page 2')
            check(int(diary.get_editor_property('PageFlipCount')) == 1, order + ': keyboard turn counts a flip')
            await key('Left')
            await asyncio.sleep(0.6)
            check(int(diary.get_editor_property('CurrentPage')) == 0, order + ': Left returns to page 1')

            bodies = []
            for index, date in enumerate(dates):
                check(diary.call_method('GetPageDate') == date, order + ': date ' + str(index + 1))
                bodies.append(str(diary.call_method('GetPageBody')))
                if index < 4:
                    diary.call_method('NextPage')
                    await asyncio.sleep(0.55)
            check(len(set(bodies)) == 5 and all(bodies), order + ': five distinct written entries')
            check(bodies[4].endswith('千萬不要忘記。'), order + ': supplied final sentence retained')
            check(int(diary.get_editor_property('ReadPageMask')) == 31, order + ': all five visited')
            check(not completed('L2_DiaryViewed'), order + ': reading alone does not complete')

            flips = int(diary.get_editor_property('PageFlipCount'))
            diary.call_method('NextPage')
            await asyncio.sleep(0.55)
            check(diary.call_method('GetPageBody') == '' and diary.call_method('GetPageDate') == '',
                  order + ': the page after July 11 is blank')
            diary.call_method('NextPage')
            await asyncio.sleep(0.1)
            check(int(diary.get_editor_property('PageFlipCount')) == flips + 1,
                  order + ': no turn past the blank page')
            diary.call_method('PreviousPage')
            await asyncio.sleep(0.55)
            check(int(diary.get_editor_property('PageFlipCount')) == flips + 2,
                  order + ': reverse turn triggers a flip and sound')
            check(len(diary.get_editor_property('PageSounds')) == 3,
                  order + ': three page-rustle assets linked')

            await key('E')
            await asyncio.sleep(0.45)
            check(not diary.get_editor_property('ReaderOpen'), order + ': E closes after reading')
            check(completed('L2_DiaryViewed') and diary.get_editor_property('TaskRecorded'),
                  order + ': completion recorded on exit')
            check(not pc.is_look_input_ignored() and not pc.is_move_input_ignored()
                  and not pc.get_editor_property('bShowMouseCursor'),
                  order + ': gameplay input and cursor restored')

            before = list(manager.get_editor_property('CompletedIDs'))
            await asyncio.sleep(0.35)
            unreal.WidgetLibrary.set_focus_to_game_viewport()
            await key('E')
            await asyncio.sleep(0.45)
            check(bool(diary.get_editor_property('ReaderOpen')), order + ': opens completed diary')
            diary.call_method('CloseDiary')
            await asyncio.sleep(0.25)
            check(list(manager.get_editor_property('CompletedIDs')) == before,
                  order + ': no duplicate completion')
            if order == 'diary_then_notice':
                notice.call_method('Interact')
                await asyncio.sleep(0.15)
                check(completed('L2_MissingInfoViewed'), order + ': notice recorded after diary')
                notice.call_method('Interact')
                await asyncio.sleep(0.15)
            check(completed('L2_DiaryViewed') and completed('L2_MissingInfoViewed'),
                  order + ': both clues complete')
            report['orders'].append(order)
            level.editor_request_end_play()
            await asyncio.sleep(0.8)
        report['passed'] = True
    except Exception as error:
        report['passed'] = False
        report['error'] = repr(error)
        try:
            if editor.get_game_world():
                level.editor_request_end_play()
                await asyncio.sleep(0.6)
        except Exception:
            pass
    finally:
        try:
            lm.set_editor_property('tags', list(saved_tags))
        except Exception:
            pass
        output.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    return report
