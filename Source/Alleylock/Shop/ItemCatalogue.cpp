#include "Shop/ItemCatalogue.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FStatBlock& AddItem(TArray<FShopItem>& Items, EItemRarity Rarity, const TCHAR* Id, const TCHAR* Name, int32 Cost, const TCHAR* Description)
	{
		FShopItem& Item = Items.AddDefaulted_GetRef();
		Item.Id = Id;
		Item.DisplayName = FText::FromString(Name);
		Item.Description = FText::FromString(Description);
		Item.Rarity = Rarity;
		Item.Cost = Cost;
		// Drawn by Tools/Shop/make_icons.js, imported by Tools/Shop/import_icons.py.
		ConstructorHelpers::FObjectFinder<UTexture2D> Icon(*FString::Printf(TEXT("/Game/UI/ItemIcons/T_Item_%s.T_Item_%s"), Id, Id));
		Item.Icon = Icon.Object;
		return Item.Bonus;
	}
}

// How the numbers were balanced: every stat has a value in gold, and an item gives a little more value than it
// costs the rarer it is (common 1.0x, uncommon 1.1x, rare 1.15x, epic 1.25x, legendary 1.4x its price).
//     1% damage 200     1% life steal 200    1% cooldown reduction 167    0.01 attacks / s 65
//     1 armor 67        1 max health 6.5     1 health / s 200             1 mana / s 150
//     1 max mana 2      1 move speed 31      (a downside counts the same, but negative)
TArray<FShopItem> ItemCatalogue::Build()
{
	TArray<FShopItem> Items;
	Items.Reserve(25);

	// ---- Common: one small bonus
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Common, TEXT("SparkCell"), TEXT("Spark Cell"), 1000, TEXT("Still holds a charge. Mostly."));
		B.CooldownReduction = 0.06f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Common, TEXT("AlleyRunners"), TEXT("Alley Runners"), 1100, TEXT("Worn soles, quick feet."));
		B.MoveSpeed = 35.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Common, TEXT("ScrapPlating"), TEXT("Scrap Plating"), 1200, TEXT("Bolted together from what the drones left behind."));
		B.Armor = 18.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Common, TEXT("VitalStim"), TEXT("Vital Stim"), 1300, TEXT("One sharp sting, then you feel unbreakable."));
		B.MaxHealth = 200.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Common, TEXT("HonedShard"), TEXT("Honed Shard"), 1400, TEXT("Small, but it finds the gaps."));
		B.DamageBoost = 0.07f;
	}

	// ---- Uncommon: one or two bonuses
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Uncommon, TEXT("MenderCoil"), TEXT("Mender Coil"), 1700, TEXT("Hums quietly while it stitches you up."));
		B.HealthRegen = 7.f;
		B.ManaRegen = 3.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Uncommon, TEXT("QuickdrawGrips"), TEXT("Quickdraw Grips"), 1800, TEXT("Strike first. Then strike again."));
		B.AttackSpeed = 0.2f;
		B.MoveSpeed = 15.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Uncommon, TEXT("ManaBattery"), TEXT("Mana Battery"), 1900, TEXT("Condensed moonlight in a crystal case."));
		B.MaxMana = 200.f;
		B.ManaRegen = 4.f;
		B.CooldownReduction = 0.06f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Uncommon, TEXT("LeechFang"), TEXT("Leech Fang"), 2000, TEXT("It drinks so that you can stand."));
		B.LifeSteal = 0.07f;
		B.MaxHealth = 100.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Uncommon, TEXT("RiotVest"), TEXT("Riot Vest"), 2100, TEXT("Made for standing in the middle of the lane."));
		B.Armor = 22.f;
		B.MaxHealth = 120.f;
	}

	// ---- Rare: two bigger bonuses, sometimes a small downside
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Rare, TEXT("PhaseBoots"), TEXT("Phase Boots"), 2400, TEXT("Half a step ahead of your own shadow."));
		B.MoveSpeed = 50.f;
		B.CooldownReduction = 0.07f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Rare, TEXT("HeartReactor"), TEXT("Heart Reactor"), 2550, TEXT("A second heart that never skips a beat."));
		B.MaxHealth = 300.f;
		B.HealthRegen = 5.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Rare, TEXT("OverclockChip"), TEXT("Overclock Chip"), 2700, TEXT("Runs hot. Runs very fast."));
		B.CooldownReduction = 0.14f;
		B.ManaRegen = 5.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Rare, TEXT("RazorFan"), TEXT("Razor Fan"), 2850, TEXT("Six blades and no safe side to hold it by."));
		B.DamageBoost = 0.12f;
		B.AttackSpeed = 0.2f;
		B.Armor = -8.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Rare, TEXT("BulwarkShield"), TEXT("Bulwark Shield"), 3000, TEXT("Heavy enough to stop a tower shot."));
		B.Armor = 36.f;
		B.MaxHealth = 220.f;
		B.MoveSpeed = -12.f;
	}

	// ---- Epic: strong bonuses, downsides on the greediest ones
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Epic, TEXT("VampireSignet"), TEXT("Vampire Signet"), 3300, TEXT("The house is gone. The hunger is not."));
		B.LifeSteal = 0.1f;
		B.DamageBoost = 0.07f;
		B.MaxHealth = 110.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Epic, TEXT("StormGauntlets"), TEXT("Storm Gauntlets"), 3450, TEXT("Every punch arrives with its own thunder."));
		B.AttackSpeed = 0.4f;
		B.DamageBoost = 0.11f;
		B.Armor = -8.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Epic, TEXT("ChronoLens"), TEXT("Chrono Lens"), 3600, TEXT("Look through it and the wait is already over."));
		B.CooldownReduction = 0.19f;
		B.MaxMana = 200.f;
		B.ManaRegen = 6.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Epic, TEXT("TitanCore"), TEXT("Titan Core"), 3750, TEXT("Torn out of something that did not want to fall."));
		B.MaxHealth = 500.f;
		B.Armor = 32.f;
		B.MoveSpeed = -22.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Epic, TEXT("GhostCloak"), TEXT("Ghost Cloak"), 3900, TEXT("Light as smoke, and about as good at stopping a blade."));
		B.MoveSpeed = 80.f;
		B.DamageBoost = 0.1f;
		B.CooldownReduction = 0.08f;
		B.MaxHealth = -150.f;
	}

	// ---- Legendary: several big bonuses at once
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Legendary, TEXT("PhoenixHeart"), TEXT("Phoenix Heart"), 4200, TEXT("Burns forever, and so do you."));
		B.MaxHealth = 500.f;
		B.HealthRegen = 10.f;
		B.Armor = 10.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Legendary, TEXT("AlleyAegis"), TEXT("Alley Aegis"), 4400, TEXT("The lock that has never been opened."));
		B.Armor = 65.f;
		B.MaxHealth = 350.f;
		B.HealthRegen = 5.f;
		B.DamageBoost = -0.07f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Legendary, TEXT("InfinityKey"), TEXT("Infinity Key"), 4600, TEXT("Opens every door, as often as you like."));
		B.CooldownReduction = 0.22f;
		B.MaxMana = 300.f;
		B.ManaRegen = 8.f;
		B.DamageBoost = 0.05f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Legendary, TEXT("CrimsonReaver"), TEXT("Crimson Reaver"), 4800, TEXT("It takes back everything the lane took from you."));
		B.DamageBoost = 0.18f;
		B.LifeSteal = 0.14f;
		B.AttackSpeed = 0.25f;
		B.Armor = -18.f;
	}
	{
		FStatBlock& B = AddItem(Items, EItemRarity::Legendary, TEXT("AlleyCrown"), TEXT("Alley Crown"), 5000, TEXT("One lane. One ruler."));
		B.DamageBoost = 0.11f;
		B.MaxHealth = 250.f;
		B.Armor = 15.f;
		B.CooldownReduction = 0.08f;
		B.MoveSpeed = 25.f;
	}
	return Items;
}
