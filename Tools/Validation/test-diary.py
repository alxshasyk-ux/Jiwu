"""Official-MCP PIE acceptance: diary content, close gate, input, and clue order."""
import asyncio
import json
from pathlib import Path
import unreal

async def run_diary_validation():
    report = {'checks': [], 'orders': []}
    output = Path(r'C:/Users/24132/Documents/Jiwu/Saved/Diary/acceptance.json')
    def check(value, name):
        report['checks'].append({'name': name, 'passed': bool(value)})
        if not value:
            raise AssertionError(name)
    def completed(manager, key):
        return key in [str(v) for v in manager.get_editor_property('CompletedIDs')]
    async def key(name):
        await call_tool('SlateInspectorToolset.SlateInspectorToolset.KeyDown', key=name)
        await asyncio.sleep(.09)
        await call_tool('SlateInspectorToolset.SlateInspectorToolset.KeyUp', key=name)
        await asyncio.sleep(.06)
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    try:
        if editor.get_game_world():
            level.editor_request_end_play()
            await asyncio.sleep(.5)
        for order in ['diary_then_notice', 'notice_then_diary']:
            level.editor_request_begin_play()
            await asyncio.sleep(1)
            world = editor.get_game_world()
            check(world is not None, order + ': PIE world')
            pc = unreal.GameplayStatics.get_player_controller(world, 0)
            pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
            check(pc is not None and pawn is not None, order + ': player')
            # This test targets inspection, so bypass the unrelated title menu
            # only in this temporary PIE world. No menu assets are changed.
            for widget in unreal.WidgetLibrary.get_all_widgets_of_class(world, unreal.UserWidget, False):
                if widget.get_class().get_name() in ['WBP_JiwuMenu_C', 'WBP_MainMenu110_C']:
                    widget.remove_from_parent()
            unreal.GameplayStatics.set_game_paused(world, False)
            pc.reset_ignore_look_input()
            pc.reset_ignore_move_input()
            pc.set_editor_property('bShowMouseCursor', False)
            unreal.WidgetLibrary.set_input_mode_game_only(pc)
            pc.set_view_target_with_blend(pawn, 0)
            actors = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            diary = next(a for a in actors if a.get_class().get_name() == 'DiaryInspection')
            manager = diary.get_editor_property('TaskManager')
            notice = next(a for a in actors if a.get_class().get_name() == 'BP_LoopClueNote_C')
            manager.loop_entered(2)
            check(not completed(manager, 'L2_DiaryViewed'), order + ': starts incomplete')
            async def inspect_notice():
                notice.call_method('Interact')
                await asyncio.sleep(.1)
                check(completed(manager, 'L2_MissingInfoViewed'), order + ': notice recorded')
                notice.call_method('Interact')
                await asyncio.sleep(.1)
            if order == 'notice_then_diary':
                await inspect_notice()
                check(not completed(manager, 'L2_DiaryViewed'), 'notice does not finish unread diary')
            check(diary.call_method('OpenDiary'), order + ': opens')
            check(diary.get_editor_property('ReadPageMask') == 1, order + ': only first page read')
            diary.call_method('CloseDiary')
            check(not completed(manager, 'L2_DiaryViewed'), order + ': early close stays incomplete')
            check(not pc.is_look_input_ignored() and not pc.is_move_input_ignored(), order + ': early-close input restored')
            check(diary.call_method('OpenDiary'), order + ': reopens')
            dates = ['1997年6月18日　星期三', '1997年6月25日　星期三', '1997年7月7日　星期一', '1997年7月10日　星期四', '1997年7月11日　星期五']
            bodies = []
            for index, date in enumerate(dates):
                check(diary.call_method('GetPageDate') == date, order + ': date ' + str(index + 1))
                bodies.append(diary.call_method('GetPageBody'))
                if index < 4:
                    diary.call_method('NextPage')
            check(len(set(bodies)) == 5 and all(bodies), order + ': five distinct written entries')
            check(bodies[4].endswith('千萬不要忘記。'), order + ': supplied final sentence retained')
            check(diary.get_editor_property('ReadPageMask') == 31, order + ': all five visited')
            check(not completed(manager, 'L2_DiaryViewed'), order + ': reading alone does not complete')
            diary.call_method('NextPage')
            check(diary.call_method('GetPageBody') == '' and diary.call_method('GetPageDate') == '', order + ': following page blank')
            flips = diary.get_editor_property('PageFlipCount')
            diary.call_method('NextPage')
            check(diary.get_editor_property('PageFlipCount') == flips, order + ': no sound at last-page boundary')
            diary.call_method('PreviousPage')
            check(diary.get_editor_property('PageFlipCount') == flips + 1, order + ': reverse turn triggers sound')
            check(len(diary.get_editor_property('PageSounds')) == 3, order + ': three page-rustle assets linked')
            diary.call_method('CloseDiary')
            check(completed(manager, 'L2_DiaryViewed') and diary.get_editor_property('TaskRecorded'), order + ': completion on exit')
            check(not pc.is_look_input_ignored() and not pc.is_move_input_ignored() and not pc.get_editor_property('bShowMouseCursor'), order + ': gameplay input and cursor restored')
            before = list(manager.get_editor_property('CompletedIDs'))
            check(diary.call_method('OpenDiary'), order + ': opens completed diary')
            diary.call_method('CloseDiary')
            check(list(manager.get_editor_property('CompletedIDs')) == before, order + ': no duplicate completion')
            if order == 'diary_then_notice':
                await inspect_notice()
            check(completed(manager, 'L2_DiaryViewed') and completed(manager, 'L2_MissingInfoViewed'), order + ': both clues complete')
            report['orders'].append(order)
            if order == 'notice_then_diary':
                check(diary.call_method('OpenDiary'), 'preview opens')
                await asyncio.sleep(.3)
                unreal.SystemLibrary.execute_console_command(world, 'Shot ShowUI', pc)
                await asyncio.sleep(.4)
            level.editor_request_end_play()
            await asyncio.sleep(.5)
        report['passed'] = True
    except Exception as error:
        report['passed'] = False
        report['error'] = repr(error)
    output.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    return report
