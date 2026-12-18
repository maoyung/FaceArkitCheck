import unreal

def setup_reference():
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if not world or world.get_name() != 'L_ARKitReferenceTest':
        return
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    camera = next((a for a in actors if isinstance(a, unreal.CameraActor)), None)
    if camera:
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(camera.get_actor_location(), camera.get_actor_rotation())
    unreal.SystemLibrary.execute_console_command(world, 'FaceCap.BlendshapeInspector')
    unreal.log('Reference view ready')

setup_reference()

