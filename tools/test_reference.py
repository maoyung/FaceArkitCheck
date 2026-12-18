import unreal, ctypes, time
from pathlib import Path

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
assert (root/'FaceArkitCheck.uproject').exists()
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
dll = ctypes.WinDLL(str(root/'Plugins/FaceCapBlendshapeInspector/Binaries/Win64/UnrealEditor-FaceCapBlendshapeInspector.dll'))
assert dll.FaceInspectorOpen() == 0
assert dll.FaceInspectorSet(17, ctypes.c_float(0), False) == 0
dll.FaceInspectorLive(True)
samples = iter([0.35, 1.0, 0.0])
target = 0.0
deadline = time.monotonic()+12

def tick(dt):
    global target, deadline
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        if not world:
            assert time.monotonic() < deadline, 'PIE startup timeout'
            return
        head = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if a.get_class().get_name() == 'BP_ARKitReferenceHead_C')
        mesh = head.get_component_by_class(unreal.SkeletalMeshComponent)
        value = mesh.get_anim_instance().get_curve_value('jawOpen')
        if abs(value-target) > 0.001:
            if time.monotonic() < deadline:
                return
            dll.FaceInspectorReport(str(root/'Saved/report.json'))
            raise RuntimeError((target, value))
        unreal.log('JawOpen sample %s' % value)
        target = next(samples, None)
        if target is not None:
            deadline = time.monotonic()+12
            assert dll.FaceInspectorWeight(ctypes.c_float(target)) == 0
            return
        unreal.log('FACEARKIT_LIVE_PASS')
    finally:
        import sys
        if target is None or sys.exc_info()[0]:
            unreal.unregister_slate_post_tick_callback(handle)
            dll.FaceInspectorLive(False)
            dll.FaceInspectorStop()
            level.editor_request_end_play()
            unreal.EditorPythonScripting.set_keep_python_script_alive(False)

handle = unreal.register_slate_post_tick_callback(tick)
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
level.editor_play_simulate()
