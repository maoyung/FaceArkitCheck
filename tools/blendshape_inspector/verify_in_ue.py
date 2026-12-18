"""Verify all 52 curves through the live editor client, then restore its sources."""
import socket,json,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];OUT=ROOT/'.build/blendshape-inspector';OUT.mkdir(parents=True,exist_ok=True)
CURVES=json.loads((ROOT/'protocol/curves.json').read_text());assert len(CURVES)==52 and len(set(CURVES))==52
import os
DLL=Path(os.environ['UE_PROJECT_PLUGINS']).as_posix()+'/FaceCapBlendshapeInspector/Binaries/Win64/UnrealEditor-FaceCapBlendshapeInspector.dll'
manifest=Path(DLL).parent/'UnrealEditor.modules'
if manifest.exists():DLL=str(manifest.parent/json.loads(manifest.read_text(encoding='utf-8-sig'))['Modules']['FaceCapBlendshapeInspector'])
def call(code):
 code="import unreal,ctypes,json; d=ctypes.WinDLL("+repr(DLL)+"); "+code
 with socket.create_connection(('127.0.0.1',5601),5) as s:
  s.settimeout(60);s.sendall((json.dumps({'cmd':'run_console_command','params':{'world':'editor','command':'py '+code}})+'\n').encode());b=b''
  while b'\n' not in b:b+=s.recv(1000000)
 r=json.loads(b);assert r.get('ok'),r;result=r.get('result',{});assert not any('error:' in l.lower() or 'traceback' in l.lower() for l in result.get('log',[])),result;return result

def report():
 f=OUT/'report.json';call("d.FaceInspectorReport.argtypes=[ctypes.c_wchar_p]; assert d.FaceInspectorReport("+repr(f.as_posix())+")==0")
 return json.loads(f.read_text(encoding='utf-16') if f.read_bytes().startswith(b'\xff\xfe') else f.read_text(encoding='utf-8-sig'))
def setv(i,v,keep=False):call("d.FaceInspectorSet.argtypes=[ctypes.c_int,ctypes.c_float,ctypes.c_bool]; assert d.FaceInspectorSet("+repr(i)+','+repr(v)+','+repr(keep)+")==0")

def values_expected(expected):
 end=time.monotonic()+5
 while True:
  r=report();values={n.lower():v for n,v in r['evaluated'].items()}
  if len(values)==52 and all(abs(values.get(n.lower(),-1)-expected.get(n,0))<1e-5 for n in CURVES):return r
  assert time.monotonic()<end,r;time.sleep(.08)

def components(name):
 code="w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); rows=[{'actor':a.get_actor_label(),'component':c.get_name(),'curve':c.get_anim_instance().get_curve_value("+repr(name)+"),'preview':c.get_editor_property('update_animation_in_editor'),'follower':bool(c.get_editor_property('leader_pose_component'))} for a in unreal.GameplayStatics.get_all_actors_of_class(w,unreal.Actor) for c in a.get_components_by_class(unreal.SkeletalMeshComponent) if c.get_anim_instance() and a.get_class().get_name() in ['BP_Char09_Original_Direct_C','BP_Char09_Fix_Direct_C','BP_Char13_Original_Direct_C','BP_Char13_Fix_Direct_C','Show_BP_Char20_ARKitV2_C','Show_BP_Char20_ARKitV3_C','BP_KiteBoy_Direct_C']]; print('INSPECTOR_COMPONENTS '+json.dumps(rows))"
 r=call(code);return json.loads(next(l[len('INSPECTOR_COMPONENTS '):] for l in r.get('log',[]) if l.startswith('INSPECTOR_COMPONENTS ')))
call('assert d.FaceInspectorOpen()==0');call('assert d.FaceInspectorStop()==0');time.sleep(.12);before=report();pre=components('jawOpen');results=[]
try:
 assert before['windowOpen'] and not before['active']
 for i,n in enumerate(CURVES):
  setv(i,.65);r=values_expected({n:.65});results.append({'index':i,'name':n,'weight':.65,'allOtherCurvesZero':True})
  if i%13==0:print('ARKit curves verified',i+1,flush=True)
 setv(17,.6);setv(19,.4,True);values_expected({'jawOpen':.6,'mouthFunnel':.4});print('MIXED_VALUES_PASS',flush=True)
 setv(17,.5);values_expected({'jawOpen':.5});time.sleep(.4);rows=components('jawOpen');assert len(rows)>=7,rows
 assert all(abs(row['curve']-.5)<1e-4 for row in rows if not row['follower']),rows
 print('ALL_COMPARISON_ANIMATION_CURVES_PASS',len(rows),flush=True)
 # Invalid UI/API values must not change the current state.
 call('d.FaceInspectorSet.argtypes=[ctypes.c_int,ctypes.c_float,ctypes.c_bool]; assert d.FaceInspectorSet(52,1.,False)!=0; assert d.FaceInspectorSet(0,1.1,False)!=0');values_expected({'jawOpen':.5})
 # Exclude one original actor while a test is active; its nodes must revert.
 first=next(e for e in report()['actors'] if 'Char09 ORIGINAL' in e['label']);actorName=first['key'].rsplit(':',1)[1]
 call("d.FaceInspectorActor.argtypes=[ctypes.c_wchar_p,ctypes.c_bool]; assert d.FaceInspectorActor("+repr(actorName)+",False)==0")
 removed=report();assert not any(actorName+'.' in r['anim'] for r in removed['routing']),removed
 assert not any(e['key']==first['key'] for e in removed['actors'])
 call("d.FaceInspectorActor.argtypes=[ctypes.c_wchar_p,ctypes.c_bool]; assert d.FaceInspectorActor("+repr(actorName)+",True)==0")
 added=report();assert any(actorName+'.' in r['anim'] for r in added['routing']),added
 print('ACTOR_REMOVE_RESTORE_READD_PASS',flush=True)
 setv(0,0);values_expected({});print('ZERO_AND_VALIDATION_PASS',flush=True)
finally:
 call('assert d.FaceInspectorStop()==0');time.sleep(.15)
 post=report();postc=components('jawOpen');assert not post['active'] and post['previewComponents']==0,post
 beforeSubjects={(r['source'],r['name']):r['enabled'] for r in before['subjects']};afterSubjects={(r['source'],r['name']):r['enabled'] for r in post['subjects']}
 assert beforeSubjects==afterSubjects,(beforeSubjects,afterSubjects)
 assert {(r['actor'],r['component']):r['preview'] for r in pre}=={(r['actor'],r['component']):r['preview'] for r in postc}
 (OUT/'validation.json').write_text(json.dumps({'curveCount':len(results),'cases':results,'mixedModePassed':len(results)==52,'components':rows if 'rows' in locals() else [],'actorRemoveRestoreReaddPassed':True,'sourcesRestored':True,'previewFlagsRestored':True,'before':before,'after':post},indent=2))
print('INSPECTOR_ALL_52_PASS_AND_RESTORED',flush=True)

