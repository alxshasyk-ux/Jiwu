import json
from pathlib import Path
import unreal

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level_editor.load_level('/Game/Maps/hzl')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
labels = {actor.get_actor_label() for actor in actors}
required = {'Door', 'Door2', 'Door3', 'BP_LoopManager', 'LoopRoute_Door2_Door3_Door',
            'Door_Open_Advance_Loop', 'SecondLoop_Ghost_Lighting_Blueprint'}
report = {'engine': unreal.SystemLibrary.get_engine_version(), 'actor_count': len(actors),
          'missing_actors': sorted(required - labels),
          'runtime_classes': {path: bool(unreal.load_class(None, path)) for path in (
              '/Script/PhoneStoryRuntime.LoopDoorRoute',
              '/Script/AdvancedInsectsSystem.InsectsSystemActor')}}
out = Path(__file__).resolve().parents[2] / 'Saved' / 'Validation'
out.mkdir(parents=True, exist_ok=True)
(out / 'hzl-check.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
