"""Renders moments of the title screen (ATitleScene + UTitleScreen) the countdown (UMatchCountdown), the tower popup (UTowerAnnouncement) and the escape menu (UEscapeMenu) into PNGs, without Play-In-Editor.

UnrealEditor.exe Alleylock.uproject -ExecCmds="py <this file>" -RenderOffscreen -unattended -nosplash
Opens garden_lane in its own hidden editor, never saves, writes Saved/TitlePreview/*.png and quits.
Slate (text) doesn't exist in commandlets, so it can't be run as one.
"""
import math
import os
import unreal

OUT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()) + "TitlePreview"
ENTER = 1.6
FORMAT = unreal.TextureRenderTargetFormat.RTF_RGBA8  # not _SRGB: the canvas writes screen colours directly
BLACK = unreal.LinearColor(0, 0, 0, 1)
LOCK_HEIGHT = 0.37
# name, width, height, age, seconds since the press, lightning flash
SHOTS = [
    ("_plain", 1600, 900, 0.0, -1.0, 0.0),  # no grade and no title: should match the editor viewport
    ("_plain22", 1600, 900, 0.0, -1.0, 0.0),
    ("idle", 1600, 900, 6.0, -1.0, 0.0),
    ("letters_on", 1600, 900, 1.35, -1.0, 0.8),
    ("click", 1600, 900, 10.6, 0.6, 0.3),
    ("open1", 1600, 900, 11.0, 1.0, 0.05),
    ("open2", 1600, 900, 11.2, 1.3, 0.0),
    ("end", 1600, 900, 11.6, 1.59, 0.0),
    ("split_half", 800, 900, 6.0, -1.0, 0.0),
    # countdown: age = seconds since the match started
    ("count_3", 1600, 900, -2.93, -1.0, 0.0),
    ("count_2", 1600, 900, -1.6, -1.0, 0.0),
    ("count_1", 1600, 900, -0.75, -1.0, 0.0),
    ("count_fight", 1600, 900, 0.18, -1.0, 0.0),
    ("count_split", 800, 900, -1.6, -1.0, 0.0),
    # tower popup: age = seconds since it appeared
    ("tower_enemy_land", 1600, 900, 0.16, -1.0, 0.0),
    ("tower_enemy_crack", 1600, 900, 0.45, -1.0, 0.0),
    ("tower_enemy", 1600, 900, 1.5, -1.0, 0.0),
    ("tower_own", 1600, 900, 1.5, -1.0, 0.0),
    ("tower_own_split", 800, 900, 0.6, -1.0, 0.0),
    # escape menu: what it shows is in ESCAPE
    ("escape_volume", 1600, 900, 0.0, -1.0, 0.0),
    ("escape_restart", 1600, 900, 0.0, -1.0, 0.0),
    ("escape_exit", 1600, 900, 0.0, -1.0, 0.0),
    ("escape_split", 800, 900, 0.0, -1.0, 0.0),
    ("escape_waiting", 800, 900, 0.0, -1.0, 0.0),
]
ONLY = os.environ.get("PREVIEW_ONLY", "")  # e.g. "escape": just the shots whose name starts with it
SHOTS = [shot for shot in SHOTS if shot[0].startswith(ONLY)]
FRAMES_PER_SHOT = 8
ROW = unreal.EscapeMenuRow
ESCAPE = {
    "escape_volume": dict(selected=ROW.VOLUME, volume=0.65),
    "escape_restart": dict(selected=ROW.RESTART, volume=0.4, muted=True, debugging=True, confirm=True),
    "escape_exit": dict(selected=ROW.EXIT, volume=0.65, confirm=True),
    "escape_split": dict(selected=ROW.RESUME, volume=1.0, gamepad=True),
    "escape_waiting": dict(waiting=True),
}

lib = unreal.RenderingLibrary
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/Maps/garden_lane")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
cores = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.Core)]
cores.sort(key=lambda a: a.get_actor_location().x)
blue, red = cores[0].get_actor_location(), cores[-1].get_actor_location()  # Blue is at the low end of X
lane = unreal.Vector(blue.x - red.x, blue.y - red.y, 0).normal()
floor = red.z - 650.0

defaults = unreal.get_default_object(unreal.TitleScene)
camera = defaults.get_component_by_class(unreal.CameraComponent)
night, flash_tint = defaults.get_editor_property("night_tint"), defaults.get_editor_property("flash_tint")
grab = actors.spawn_actor_from_class(unreal.SceneCapture2D, red)
capture = grab.capture_component2d
capture.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
capture.set_editor_property("capture_every_frame", False)
capture.set_editor_property("always_persist_rendering_state", True)
for actor in actors.get_all_level_actors():
    if isinstance(actor, unreal.Structure):
        for mesh in actor.get_components_by_class(unreal.StaticMeshComponent):
            if mesh.get_name().endswith("Ring"):
                mesh.set_visibility(False)
title = unreal.new_object(unreal.TitleScreen)
countdown = unreal.new_object(unreal.MatchCountdown)
tower = unreal.new_object(unreal.TowerAnnouncement)
escape = unreal.new_object(unreal.EscapeMenu)
bolts = []
state = {"frame": -60, "target": None}


def aim(width, height, press):
    rush = max(0.0, min(press / ENTER, 1.0)) ** 3
    start = unreal.Vector(red.x + lane.x * 1700, red.y + lane.y * 1700, floor + 140)
    end = red + lane * 350
    place = start + (end - start) * rush
    fov = 75 + 30 * rush
    look = unreal.MathLibrary.find_look_at_rotation(place, red)
    half = math.tan(math.radians(fov / 2)) * height / width
    look.pitch -= math.degrees(math.atan((1 - 2 * LOCK_HEIGHT) * half))
    grab.set_actor_location_and_rotation(place, look, False, False)
    capture.set_editor_property("fov_angle", fov)


def tick(_):
    state["frame"] += 1
    frame = state["frame"]
    if frame < 0:
        return
    index, step = divmod(frame, FRAMES_PER_SHOT)
    if index >= len(SHOTS):
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()
        return
    name, width, height, age, press, flash = SHOTS[index]
    if step == 0:
        state["target"] = lib.create_render_target2d(world, width, height, FORMAT, BLACK, False)
        if name != "_plain":
            state["target"].set_editor_property("target_gamma", 2.2)
        capture.set_editor_property("texture_target", state["target"])
        look = camera.get_editor_property("post_process_settings").copy()
        k = min(flash, 1.0)
        look.set_editor_property("scene_color_tint", unreal.LinearColor(
            night.r + (flash_tint.r - night.r) * k, night.g + (flash_tint.g - night.g) * k, night.b + (flash_tint.b - night.b) * k, 1))
        if name.startswith(("_plain", "count", "tower", "escape")):
            look = unreal.PostProcessSettings()
        capture.set_editor_property("post_process_settings", look)
        aim(width, height, press)
        if name.startswith(("count", "tower", "escape")):
            grab.set_actor_location_and_rotation(unreal.Vector(-20900, 45905, 5300), unreal.Rotator(0, -55, 0), False, False)
            capture.set_editor_property("fov_angle", 90)
        for bolt in bolts:
            actors.destroy_actor(bolt)
        bolts.clear()
        if flash > 0.2:
            spot = unreal.Vector(red.x - lane.x * 3000, red.y - lane.y * 3000 + 1700, floor)
            bolt = actors.spawn_actor_from_class(unreal.LightningStrike, spot)
            bolt.configure(defaults.get_editor_property("strike_settings"), defaults.get_editor_property("strike_colour"))
            bolt.show_at(0.09)
            bolts.append(bolt)
    capture.capture_scene()
    if step == FRAMES_PER_SHOT - 1:
        picture = lib.create_render_target2d(world, width, height, FORMAT, BLACK, False)
        canvas, size, context = lib.begin_draw_canvas_to_render_target(world, picture)
        canvas.draw_texture(state["target"], unreal.Vector2D(0, 0), unreal.Vector2D(width, height), unreal.Vector2D(0, 0),
                            unreal.Vector2D(1, 1), unreal.LinearColor(1, 1, 1, 1), unreal.BlendMode.BLEND_OPAQUE)
        if name.startswith("count"):
            countdown.draw(canvas, age, 3)
        elif name.startswith("tower"):
            tower.draw(canvas, age, "own" in name, 0 if name == "tower_own" else 2)
        elif name.startswith("escape"):
            view = unreal.EscapeMenuView()
            for key, value in ESCAPE[name].items():
                view.set_editor_property(key, value)
            escape.draw(canvas, view)
        elif not name.startswith("_plain"):
            title.draw(canvas, age, press, ENTER, flash)
        lib.end_draw_canvas_to_render_target(world, context)
        lib.export_render_target(world, picture, OUT, name + ".png")
        unreal.log_warning("TITLEPREVIEW: " + name)


handle = unreal.register_slate_post_tick_callback(tick)
