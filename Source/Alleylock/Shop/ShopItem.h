#pragma once

#include "CoreMinimal.h"
#include "Core/StatBlock.h"
#include "ShopItem.generated.h"

class UTexture2D;

/**
 * What happened when a player tried to buy, sell, equip or unequip, so the UI can say why it failed.
 */
UENUM(BlueprintType)
enum class EShopResult : uint8
{
	Success,
	InvalidItem,
	NotInShopRange,
	NotEnoughGold,
	AlreadyOwned,
	LoadoutFull,
	NotOwned
};

/** From cheap and simple to expensive and strong. */
UENUM(BlueprintType)
enum class EItemRarity : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic,
	Legendary
};

/** One line of an item's description, e.g. "+7% DAMAGE". */
struct FItemEffect
{
	FString Text;

	/** False for a downside. */
	bool bBuff = true;
};

/**
 * One item in the shop: a name, a rarity, a price, a picture and the stats it changes.
 *
 * Items are plain stat bundles: the hero's total item bonus is the Bonus blocks of all
 * equipped items added together with FStatBlock::operator+=. A negative number in the
 * Bonus is a downside. The effect texts are made from the numbers (GetEffects), so the
 * shop can never show something else than what the item does.
 * The 25 items for sale are listed in ItemCatalogue.cpp.
 */
USTRUCT(BlueprintType)
struct ALLEYLOCK_API FShopItem
{
	GENERATED_BODY()

	/** Unique key used to find the item in an inventory (e.g. "SparkCell"). None = an empty slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	/** One sentence of flavour under the effects. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EItemRarity Rarity = EItemRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 Cost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> Icon;

	/** Stats added to the hero while the item is equipped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FStatBlock Bonus;

	bool IsEmpty() const { return Id.IsNone(); }

	/** What the item does, one line per stat it changes: first the bonuses, then the downsides. */
	TArray<FItemEffect> GetEffects() const;
};

/** Player-facing name of a rarity, in capitals. */
ALLEYLOCK_API FString GetRarityName(EItemRarity Rarity);

/** Player-facing text for a failed shop action. */
ALLEYLOCK_API FText GetShopResultText(EShopResult Result);
