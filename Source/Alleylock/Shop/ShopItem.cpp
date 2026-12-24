#include "Shop/ShopItem.h"

namespace
{
	/** How one stat is written in the shop. */
	struct FStatText
	{
		float FStatBlock::* Stat;
		const TCHAR* Name;
		/** The stat is a share (0.07) shown as a percentage (7%). */
		bool bPercent;
	};

	const FStatText StatTexts[] =
	{
		{ &FStatBlock::DamageBoost,       TEXT("DAMAGE"),             true },
		{ &FStatBlock::AttackDamage,      TEXT("ATTACK DAMAGE"),      false },
		{ &FStatBlock::AbilityPower,      TEXT("ABILITY POWER"),      false },
		{ &FStatBlock::AttackSpeed,       TEXT("ATTACKS / SEC"),      false },
		{ &FStatBlock::CooldownReduction, TEXT("COOLDOWN REDUCTION"), true },
		{ &FStatBlock::LifeSteal,         TEXT("LIFE STEAL"),         true },
		{ &FStatBlock::MaxHealth,         TEXT("MAX HEALTH"),         false },
		{ &FStatBlock::HealthRegen,       TEXT("HEALTH / SEC"),       false },
		{ &FStatBlock::Armor,             TEXT("ARMOR"),              false },
		{ &FStatBlock::MaxMana,           TEXT("MAX MANA"),           false },
		{ &FStatBlock::ManaRegen,         TEXT("MANA / SEC"),         false },
		{ &FStatBlock::MoveSpeed,         TEXT("MOVE SPEED"),         false },
		{ &FStatBlock::AttackRange,       TEXT("ATTACK RANGE"),       false },
	};
}

TArray<FItemEffect> FShopItem::GetEffects() const
{
	TArray<FItemEffect> Buffs;
	TArray<FItemEffect> Downsides;
	for (const FStatText& Line : StatTexts)
	{
		const float Value = Bonus.*Line.Stat * (Line.bPercent ? 100.f : 1.f);
		if (FMath::IsNearlyZero(Value, 0.001f))
		{
			continue;
		}
		const bool bWhole = FMath::IsNearlyEqual(Value, FMath::RoundToFloat(Value), 0.01f);
		FItemEffect& Effect = (Value > 0.f ? Buffs : Downsides).AddDefaulted_GetRef();
		Effect.bBuff = Value > 0.f;
		Effect.Text = FString::Printf(TEXT("%s%s%s %s"), Value > 0.f ? TEXT("+") : TEXT("-"),
			*(bWhole ? FString::FromInt(FMath::RoundToInt(FMath::Abs(Value))) : FString::SanitizeFloat(FMath::RoundToFloat(FMath::Abs(Value) * 100.f) / 100.f)),
			Line.bPercent ? TEXT("%") : TEXT(""), Line.Name);
	}
	Buffs.Append(Downsides);
	return Buffs;
}

FString GetRarityName(EItemRarity Rarity)
{
	switch (Rarity)
	{
	case EItemRarity::Common:    return TEXT("COMMON");
	case EItemRarity::Uncommon:  return TEXT("UNCOMMON");
	case EItemRarity::Rare:      return TEXT("RARE");
	case EItemRarity::Epic:      return TEXT("EPIC");
	case EItemRarity::Legendary: return TEXT("LEGENDARY");
	default:                     return FString();
	}
}

FText GetShopResultText(EShopResult Result)
{
	switch (Result)
	{
	case EShopResult::Success:        return INVTEXT("Done");
	case EShopResult::InvalidItem:    return INVTEXT("No such item");
	case EShopResult::NotInShopRange: return INVTEXT("Go back to your final tower to shop");
	case EShopResult::NotEnoughGold:  return INVTEXT("Not enough gold");
	case EShopResult::AlreadyOwned:   return INVTEXT("You already own that item");
	case EShopResult::LoadoutFull:    return INVTEXT("Loadout full: unequip an item first");
	case EShopResult::NotOwned:       return INVTEXT("You don't own that item");
	default:                          return FText::GetEmpty();
	}
}
