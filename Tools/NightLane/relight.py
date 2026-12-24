"""Night lighting of garden_lane: moon, sky light, sky picture and a fixed exposure.

UnrealEditor.exe Alleylock.uproject -ExecCmds="py <this file>" -RenderOffscreen -unattended -nosplash
Renders each look in LOOKS to Saved/NightLane/*.png without saving. Set the environment variable
NIGHT_SAVE=<look name> (with every other editor closed) to write that look into the map and its sky material.
"""
import os
import unreal

LEVEL = "/Game/Maps/garden_lane"
SKY = "/Game/Maps/Materials/MI_Sky_MoonlitNight_Wrapped"
# moon intensity, moon colour (0-255), sky light intensity, sky light colour, sky picture brightness, exposure (lower = brighter)
LOOKS = {
    "night": (3.4, (95, 135, 255), 3.0, (115, 150, 255), 0.45, 0.9),
    "day": (3.5, (255, 255, 255), 4.0, (255, 255, 255), 1.0, None),  # how the map was before; None = automatic exposure
}
VIEWS = {
    "play": (unreal.Vector(-20900, 45905, 5300), unreal.Rotator(0, -55, 0), 90),
    "lane": (unreal.Vector(-22700, 46500, 4600), unreal.Rotator(0, -8, -8), 90),
}
W, H, FRAMES = 1100, 620, 14
OUT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()) + "NightLane"
save = os.environ.get("NIGHT_SAVE")

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
levels.load_level(LEVEL)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
everything = actors.get_all_level_actors()
sun = [a for a in everything if isinstance(a, unreal.DirectionalLight)][0].light_component
sky = [a for a in everything if isinstance(a, unreal.SkyLight)][0].light_component
volume = [a for a in everything if a.get_actor_label() == "PostProcess_Garden"][0]
material = unreal.load_asset(SKY)


def apply(look):
    moon, moon_colour, ambient, ambient_colour, picture, exposure = LOOKS[look]
    sun.set_editor_property("intensity", moon)
    sun.set_editor_property("light_color", unreal.Color(r=moon_colour[0], g=moon_colour[1], b=moon_colour[2], a=255))
    sky.set_editor_property("intensity", ambient)
    sky.set_editor_property("light_color", unreal.Color(r=ambient_colour[0], g=ambient_colour[1], b=ambient_colour[2], a=255))
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(material, "Brightness", picture)
    settings = volume.settings.copy()
    for name in ("auto_exposure_min_brightness", "auto_exposure_max_brightness"):
        settings.set_editor_property("override_" + name, exposure is not None)
        if exposure is not None:
            settings.set_editor_property(name, exposure)  # equal = the camera never adapts, so night stays night
    volume.set_editor_property("settings", settings)


def finish():
    unreal.SystemLibrary.quit_editor()


if save:
    apply(save)
    ok = unreal.EditorAssetLibrary.save_loaded_asset(material, False) and levels.save_current_level()
    unreal.log_warning("NIGHT: saved %s: %s" % (save, ok))
    finish()
else:
    for path, x, y in (("/Game/Heros/Mage/BP_Mage", -20600, 45700), ("/Game/Heros/Assassin/BP_Assassin", -20300, 46150)):
        body = unreal.get_default_object(unreal.EditorAssetLibrary.load_blueprint_class(path)).mesh  # the model only: placed heroes show a capsule until play
        actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(x, y, 4035), unreal.Rotator(0, 0, 90))
        actor.skeletal_mesh_component.set_skinned_asset_and_update(body.get_skinned_asset())
        actor.set_actor_scale3d(body.get_editor_property("relative_scale3d"))
    grab = actors.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(0, 0, 0))
    capture = grab.capture_component2d
    capture.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    capture.set_editor_property("capture_every_frame", False)
    capture.set_editor_property("always_persist_rendering_state", True)
    jobs = [(look, view) for look in LOOKS for view in VIEWS]
    state = {"frame": -50, "target": None}

    def tick(_):
        state["frame"] += 1
        if state["frame"] < 0:
            return
        index, step = divmod(state["frame"], FRAMES)
        if index >= len(jobs):
            unreal.unregister_slate_post_tick_callback(handle)
            finish()
            return
        look, view = jobs[index]
        if step == 0:
            apply(look)
            place, turn, fov = VIEWS[view]
            grab.set_actor_location_and_rotation(place, turn, False, False)
            capture.set_editor_property("fov_angle", fov)
            target = unreal.RenderingLibrary.create_render_target2d(world, W, H, unreal.TextureRenderTargetFormat.RTF_RGBA8, unreal.LinearColor(0, 0, 0, 1), False)
            target.set_editor_property("target_gamma", 2.2)
            state["target"] = target
            capture.set_editor_property("texture_target", target)
        capture.capture_scene()
        if step == FRAMES - 1:
            unreal.RenderingLibrary.export_render_target(world, state["target"], OUT, "%s_%s.png" % (look, view))
            unreal.log_warning("NIGHT: %s %s" % (look, view))

    handle = unreal.register_slate_post_tick_callback(tick)
