import json
from pathlib import Path
w = unreal.EditorLevelLibrary.get_game_world()
unreal.GameplayStatics.set_game_paused(w, False)
a = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.load_class(None, '/Script/PhoneStoryRuntime.ThreeLoopPresentation'))[0]
m = a.get_editor_property('loop_manager')
pawn = unreal.GameplayStatics.get_player_pawn(w, 0)
audio = [c for c in a.get_components_by_class(unreal.AudioComponent) if c.get_name() == 'PaperHeadTurnAudio'][0]
paper = a.get_editor_property('paper_man')
base = paper.get_actor_location()
report = {'initial_silent': not audio.is_playing()}
m.call_method('EnterLoop', (3,))
pawn.set_actor_location(base + unreal.Vector(400, 300, 0), False, True)
await asyncio.sleep(0.25)
report['turning_plays'] = audio.is_playing()
report['turning_yaw'] = a.get_editor_property('head_yaw')
await asyncio.sleep(5)
report['settled_silent'] = not audio.is_playing()
pawn.set_actor_location(base + unreal.Vector(-400, 300, 0), False, True)
await asyncio.sleep(0.25)
report['turning_again_plays'] = audio.is_playing()
m.call_method('EnterLoop', (2,))
await asyncio.sleep(0.15)
report['other_round_silent'] = not audio.is_playing()
await call_tool('EditorToolset.EditorAppToolset.StopPIE')
Path('C:/Users/24132/Documents/Jiwu/Saved/Validation/paper-audio.json').write_text(json.dumps(report, indent=2))
report


