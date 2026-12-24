"""Renders pictures of the shop (UShopMenu) into Saved/ShopPreview/*.png, without Play-In-Editor.

UnrealEditor.exe Alleylock.uproject /Engine/Maps/Entry -ExecCmds="py <this file>" -RenderOffscreen -unattended -nosplash
Runs in its own hidden editor on an empty map, never saves, and quits when done.
Slate (text) doesn't exist in commandlets, so it can't be run as one.
"""
import os
import unreal

GAMMA = float(os.environ.get("PREVIEW_GAMMA", "0"))  # 2.2 = as a viewport would show it; 0 = the numbers as they are drawn
OUT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()) + "ShopPreview"
FORMAT = unreal.TextureRenderTargetFormat.RTF_RGBA8  # not _SRGB: the canvas writes screen colours directly
GROUND = unreal.LinearColor(0.16, 0.2, 0.24, 1)
lib = unreal.RenderingLibrary
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
mode = unreal.get_default_object(unreal.EditorAssetLibrary.load_blueprint_class("/Game/Game/BP_MobaGameMode"))
items = list(mode.get_editor_property("shop_items"))
index = {str(item.get_editor_property("id")): i for i, item in enumerate(items)}
menu = unreal.new_object(unreal.ShopMenu)


def flight(item, slot, age):
    result = unreal.ShopFlight()
    result.set_editor_property("item", index[item])
    result.set_editor_property("slot", slot)
    result.set_editor_property("age", age)
    return result


# name, width, height, equipped, what else the view shows
SHOTS = [
    ("start", 1920, 1080, [], dict(gold=500, selected=index["SparkCell"])),
    ("buy", 1920, 1080, ["HonedShard", "", "LeechFang"], dict(gold=5230, selected=index["AlleyCrown"], hovered_button=unreal.ShopButton.USE)),
    ("downside", 1920, 1080, ["CrimsonReaver", "AlleyAegis", "InfinityKey", "PhoenixHeart", "GhostCloak"],
     dict(gold=12000, selected=index["AlleyAegis"], stored=["RazorFan"], sell_price=2200)),
    ("flight", 1920, 1080, ["HonedShard", "RazorFan"], dict(gold=300, selected=index["RazorFan"], flights=[flight("RazorFan", 1, 0.25)],
                                                          message="Bought Razor Fan", message_age=0.25, sell_price=1425)),
    ("opening", 1920, 1080, ["HonedShard"], dict(gold=2000, selected=index["LeechFang"], openness=0.6, age=0.18, selected_age=0.18)),
    ("split", 960, 1080, ["ChronoLens", "RazorFan"], dict(gold=1500, selected=index["ManaBattery"], gamepad=True, message="Not enough gold", message_age=1.0, message_good=False)),
    ("small", 1280, 720, ["TitanCore"], dict(gold=1500, selected=index["TitanCore"], sell_price=1875)),
    ("prompt", 1920, 1080, None, False),
    ("prompt_split", 960, 1080, None, True),
]
FRAMES_PER_SHOT = 3  # letters are drawn into the font atlas the first time they are asked for
state = {"frame": -40}


def tick(_):
    state["frame"] += 1
    if state["frame"] < 0:
        return
    shot, step = divmod(state["frame"], FRAMES_PER_SHOT)
    if shot >= len(SHOTS):
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()
        return
    name, width, height, equipped, extra = SHOTS[shot]
    picture = lib.create_render_target2d(world, width, height, FORMAT, GROUND, False)
    if GAMMA:
        picture.set_editor_property("target_gamma", GAMMA)
    lib.clear_render_target2d(world, picture, GROUND)
    canvas, size, context = lib.begin_draw_canvas_to_render_target(world, picture)
    if equipped is None:
        menu.draw_prompt(canvas, 1.0, 0.5, height - 220.0, extra)
    else:
        view = unreal.ShopMenuView()
        view.set_editor_property("items", items)
        slots = [items[index[item]] if item else unreal.ShopItem() for item in equipped]
        view.set_editor_property("slots", slots + [unreal.ShopItem() for _ in range(5 - len(slots))])
        for key, value in extra.items():
            view.set_editor_property(key, value)
        menu.draw(canvas, view)
    lib.end_draw_canvas_to_render_target(world, context)
    if step == FRAMES_PER_SHOT - 1:
        lib.export_render_target(world, picture, OUT, name + ".png")
        unreal.log_warning("SHOPPREVIEW: " + name)


handle = unreal.register_slate_post_tick_callback(tick)
