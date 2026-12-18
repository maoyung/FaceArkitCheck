"""Run from UE Python, or: py D:/___/FaceArkitCheck/tools/blendshape_inspector/open_in_ue.py"""
import ctypes,json
from pathlib import Path
import unreal
project=Path(unreal.Paths.project_plugins_dir())/'FaceCapBlendshapeInspector/Binaries/Win64/UnrealEditor-FaceCapBlendshapeInspector.dll'
manifest=project.parent/'UnrealEditor.modules'
if manifest.exists():project=project.parent/json.loads(manifest.read_text(encoding='utf-8-sig'))['Modules']['FaceCapBlendshapeInspector']
path=project
if not path.exists():raise RuntimeError('找不到 ARKit 52 檢視器 DLL：'+str(path))
# Keep a reference for this editor session. The window also retains its native code.
_facecap_inspector_dll=ctypes.WinDLL(str(path))
if hasattr(_facecap_inspector_dll,'FaceInspectorCloseLegacyWindow'):_facecap_inspector_dll.FaceInspectorCloseLegacyWindow()
_facecap_inspector_dll.FaceInspectorOpen.restype=ctypes.c_int
assert _facecap_inspector_dll.FaceInspectorOpen()==0
print('FACECAP_INSPECTOR_OPENED')
