"""Exercise the exact weight/selection callbacks used by Slider and Live Mode."""
from pathlib import Path
import runpy,time,json
ROOT=Path(__file__).resolve().parents[2]
scope=runpy.run_path(str(ROOT/'tools/blendshape_inspector/verify_in_ue.py'))
call=scope['call'];report=scope['report'];expected=scope['values_expected'];setv=scope['setv'];out=ROOT/'.build/blendshape-inspector'
steps=[]
def weight(v):call('d.FaceInspectorWeight.argtypes=[ctypes.c_float]; assert d.FaceInspectorWeight('+repr(v)+')==0')
def live(on):call('d.FaceInspectorLive.argtypes=[ctypes.c_bool]; assert d.FaceInspectorLive('+repr(on)+')==0')
try:
 r=report();assert r['dockable'] and r['windowOpen']
 assert not r['active'] and not r['liveMode']
 weight(.22);assert not report()['active'];steps.append('manual editing does not start override')
 setv(17,.4);expected({'jawOpen':.4});weight(.9);expected({'jawOpen':.4});assert abs(report()['pendingWeight']-.9)<1e-5;steps.append('manual slider retains applied value until Apply')
 live(True);expected({'jawOpen':.9})
 for v in [0,.15,.4,.8,1]:weight(v);expected({'jawOpen':v})
 steps.append('live slider callbacks update evaluated values without Apply')
 call('d.FaceInspectorSelect.argtypes=[ctypes.c_int]; assert d.FaceInspectorSelect(19)==0');expected({'mouthFunnel':1});steps.append('live selection switches and clears previous curve')
 live(False);weight(.3);expected({'mouthFunnel':1});steps.append('live off stops immediate application')
 live(True);expected({'mouthFunnel':.3});call('assert d.FaceInspectorClose()==0');time.sleep(.15);r=report();assert not r['windowOpen'] and not r['liveMode'] and not r['active'] and r['routes']==0 and r['previewComponents']==0;steps.append('closing dock tab restores routes and stops live mode')
 call('assert d.FaceInspectorOpen()==0');r=report();assert r['windowOpen'] and r['dockable'] and not r['active'] and not r['liveMode'];steps.append('tab reopens as dockable and stopped')
 (out/'dock-live-validation.json').write_text(json.dumps({'version':'1.1.0','checks':steps,'after':r},indent=2));print('DOCK_LIVE_MODE_PASS',len(steps),flush=True)
finally:call('assert d.FaceInspectorStop()==0')
