import json
from pathlib import Path
await call_tool('EditorToolset.EditorAppToolset.StartPIE')
await asyncio.sleep(1)
w=unreal.EditorLevelLibrary.get_game_world()
unreal.GameplayStatics.set_game_paused(w,False)
a=unreal.GameplayStatics.get_all_actors_of_class(w,unreal.load_class(None,'/Script/PhoneStoryRuntime.DiaryInspection'))[0]
pc=unreal.GameplayStatics.get_player_controller(w,0)
pc.reset_ignore_look_input()
pc.reset_ignore_move_input()
assert a.call_method('OpenDiary')
await asyncio.sleep(.2)
reader=unreal.WidgetLibrary.get_all_widgets_of_class(w,unreal.load_class(None,'/Script/PhoneStoryRuntime.DiaryReader'),False)[0]
image=unreal.find_object(reader,'WidgetTree.DiaryPageImageA')
def texture():
 return str(image.get_editor_property('brush').get_editor_property('resource_object').get_name())
report={'before':texture()}
await call_tool('SlateInspectorToolset.SlateInspectorToolset.PressKey',key='T')
report['after_t']=texture()
await call_tool('SlateInspectorToolset.SlateInspectorToolset.PressKey',key='T')
report['after_second_t']=texture()
report['t_switches']=report['after_t']=='T_DiarySimple_1' and report['after_second_t']==report['before']
report['scroll_down_handled']=await call_tool('SlateInspectorToolset.SlateInspectorToolset.Scroll',ref='w_1',params={'ticks':-1})
await asyncio.sleep(.6)
report['scroll_down_page']=a.get_editor_property('CurrentPage')
report['scroll_up_handled']=await call_tool('SlateInspectorToolset.SlateInspectorToolset.Scroll',ref='w_1',params={'ticks':1})
await asyncio.sleep(.6)
report['scroll_up_page']=a.get_editor_property('CurrentPage')
await call_tool('SlateInspectorToolset.SlateInspectorToolset.PressKey',key='Escape')
await asyncio.sleep(.2)
report['escape_closes']=not a.get_editor_property('ReaderOpen')
report['pie_still_running']=await call_tool('EditorToolset.EditorAppToolset.IsPIERunning')
pc=unreal.GameplayStatics.get_player_controller(w,0)
report['input_restored']=not pc.is_look_input_ignored() and not pc.is_move_input_ignored()
await call_tool('EditorToolset.EditorAppToolset.StopPIE')
Path('C:/Users/24132/Documents/Jiwu/Saved/Validation/diary-input-fix.json').write_text(json.dumps(report,indent=2))
report

