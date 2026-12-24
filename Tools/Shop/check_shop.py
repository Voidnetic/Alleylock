"""Checks the shop's data and the item rules without playing. Changes and saves nothing.

UnrealEditor-Cmd.exe Alleylock.uproject -run=pythonscript -script="<this file>" -unattended -nop4 -nosplash -stdout
Log lines start with SHOPCHECK.
"""
import unreal


def say(text):
    unreal.log_warning("SHOPCHECK: " + str(text))


mode_class = unreal.EditorAssetLibrary.load_blueprint_class("/Game/Game/BP_MobaGameMode")
mode = unreal.get_default_object(mode_class)
items = mode.get_editor_property("shop_items")
rarities = {}
for item in items:
    rarity = item.get_editor_property("rarity")
    rarities[rarity] = rarities.get(rarity, 0) + 1
    icon = item.get_editor_property("icon")
    bonus = item.get_editor_property("bonus")
    stats = {name: round(bonus.get_editor_property(name), 3) for name in (
        "max_health", "max_mana", "armor", "attack_speed", "move_speed", "health_regen", "mana_regen",
        "cooldown_reduction", "damage_boost", "life_steal") if abs(bonus.get_editor_property(name)) > 1e-4}
    expected = "T_Item_" + str(item.get_editor_property("id"))
    say("%s | %d | %s | %s | icon %s" % (item.get_editor_property("id"), item.get_editor_property("cost"), rarity.name, stats,
        "ok" if icon and icon.get_name() == expected else "MISSING"))
costs = [item.get_editor_property("cost") for item in items]
say("%d items, per rarity %s, prices %d to %d, rising: %s" % (len(items), sorted(rarities.values()), min(costs), max(costs), costs == sorted(costs)))
for name in ("passive_gold_per_second", "sell_refund_ratio", "shop_radius"):
    say("%s = %s" % (name, mode.get_editor_property(name)))
