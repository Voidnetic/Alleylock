#pragma once

#include "CoreMinimal.h"
#include "Core/StatBlock.h"
#include "ShopItem.generated.h"

/**
 * What happened when a player tried to buy or sell, so the UI can say why it failed.
 */
UENUM(BlueprintType)
enum class EShopResult : uint8
{
	Success,
	InvalidItem,
	NotInShopRange,
	NotEnoughGold,
	InventoryFull,
	NotOwned
};

/**
 * One item in the shop: a name, a price and the stats it adds.
 *
 * Items are plain stat bundles: the hero's total item bonus is all its
 * items' Bonus blocks added together with FStatBlock::operator+=.
 * The six items for sale are listed in AMobaGameMode's constructor
 * (and can be edited in a Blueprint child of the game mode).
 */
USTRUCT(BlueprintType)
struct ALLEYLOCK_API FShopItem
{
	GENERATED_BODY()

	FShopItem() = default;

	FShopItem(FName InId, const FText& InDisplayName, const FText& InDescription, int32 InCost)
		: Id(InId), DisplayName(InDisplayName), Description(InDescription), Cost(InCost)
	{
	}

	/** Unique key used to find the item in an inventory (e.g. "IronBlade"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	/** Short text shown in the shop, e.g. "+15 attack damage". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	int32 Cost = 0;

	/** Stats added to the hero while the item is owned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FStatBlock Bonus;
};

/** Player-facing text for a failed buy/sell. */
inline FText GetShopResultText(EShopResult Result)
{
	switch (Result)
	{
	case EShopResult::Success:        return INVTEXT("Done");
	case EShopResult::InvalidItem:    return INVTEXT("No such item");
	case EShopResult::NotInShopRange: return INVTEXT("Go back to your base to shop");
	case EShopResult::NotEnoughGold:  return INVTEXT("Not enough gold");
	case EShopResult::InventoryFull:  return INVTEXT("Inventory full (6 items) - sell one first");
	case EShopResult::NotOwned:       return INVTEXT("You don't own that item");
	default:                          return FText::GetEmpty();
	}
}
