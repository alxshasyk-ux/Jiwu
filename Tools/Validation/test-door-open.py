import unreal,json,time,traceback
from pathlib import Path
out = Path(__file__).resolve().parents[2] / 'Saved' / 'Validation'
out.mkdir(parents=True, exist_ok=True)
s={'stage':0,'begin':time.monotonic()};r={'passes':[]}
def finish():
 (out/'door-open-test.json').write_text(json.dumps(r,indent=2),encoding='utf8');unreal.SystemLibrary.quit_editor()
def tick(dt):
 try:
  now=time.monotonic()
  if now-s['begin']>80:r['timeout']=s['stage'];finish();return
  if s['stage']==0:unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play();s['stage']=1;s['wait']=now;return
  w=unreal.EditorLevelLibrary.get_game_world()
  if not w:return
  pawn=unreal.GameplayStatics.get_player_pawn(w,0)
  if not pawn:return
  by={a.get_actor_label():a for a in unreal.GameplayStatics.get_all_actors_of_class(w,unreal.Actor)};route=by['LoopRoute_Door2_Door3_Door'];source=by['Door2'];door=by['Door'];lm=by['BP_LoopManager'];pc=unreal.GameplayStatics.get_player_controller(w,0)
  if s['stage']==1:
   if now-s['wait']<1.5:return
   s['loop']=lm.get_editor_property('CurrentLoop');h=pawn.get_component_by_class(unreal.CapsuleComponent).get_scaled_capsule_half_height()
   pawn.set_actor_location(source.get_actor_location()+unreal.Vector(130,0,h+2),False,True)
   pc.set_ignore_look_input(True);pc.set_control_rotation(unreal.Rotator(yaw=180))
   source.call_method('SetDoorLocked',args=(False,));source.call_method('SetDoorOpen',args=(True,));s['stage']=2;s['wait']=now;return
  if s['stage']==2:
   if now-s['wait']<1:return
   s['result']={'before':s['loop'],'door2_open_does_not_advance':lm.get_editor_property('CurrentLoop')==s['loop']};s['stage']=3
  if s['stage']==3:
   if not route.get_editor_property('HasTeleported'):pawn.add_movement_input(unreal.Vector(-1,0,0),.8,True);return
   s['result']['teleport_does_not_advance']=lm.get_editor_property('CurrentLoop')==s['loop'];s['stage']=4;s['wait']=now;return
  if s['stage']==4:
   if now-s['wait']<.4:return
   assert not door.get_editor_property('bLocked')
   # Use actual interaction rather than setting the new round directly.
   door.call_method('interact');s['stage']=5;s['wait']=now;return
  if s['stage']==5:
   if now-s['wait']<.2:return
   s['result']['after_open']=lm.get_editor_property('CurrentLoop');s['result']['advance_on_open']=lm.get_editor_property('CurrentLoop')==s['loop']+1;s['stage']=6;s['wait']=now;return
  if s['stage']==6:
   if now-s['wait']<1:return
   s['result']['stays_one_advance']=lm.get_editor_property('CurrentLoop')==s['loop']+1
   door.call_method('SetDoorOpen',args=(False,));door.call_method('SetDoorLocked',args=(False,));door.call_method('SetDoorOpen',args=(True,));s['stage']=7;s['wait']=now;return
  if s['stage']==7:
   if now-s['wait']<.4:return
   s['result']['reopen_without_new_pass_no_double']=lm.get_editor_property('CurrentLoop')==s['loop']+1;r['passes'].append(s['result'])
   if len(r['passes'])<2:s['stage']=1;s['wait']=now;return
   r['passed']=all(p['door2_open_does_not_advance'] and p['teleport_does_not_advance'] and p['advance_on_open'] and p['stays_one_advance'] and p['reopen_without_new_pass_no_double'] for p in r['passes']);finish()
 except:r['error']=traceback.format_exc();finish()
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Maps/hzl')
handle=unreal.register_slate_post_tick_callback(tick)

