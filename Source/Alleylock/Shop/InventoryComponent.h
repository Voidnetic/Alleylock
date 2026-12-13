#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/StatBlock.h"
#include "Shop/ShopItem.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

/**
 * The items a player owns (up to MaxSlots, 6 by default).
 *
 * Sits on AMobaPlayerState, not on the hero, so items are kept when the
 * hero dies. It only stores items: the shop rules (price, being in base)
 * are checked by AMobaGameMode before it calls AddItem / RemoveItem.
 *
 * OOP: ENCAPSULATION. The item list is private. It can only grow through
 * AddItem(), which refuses when the inventory is full.
 *
 * OOP: COMPOSITION. The player state *has an* inventory component.
 *
 * OOP: OBSERVER. OnInventoryChanged tells the player state (which updates
 * the hero's stats) and any UI that the items changed.
 */
UCLASS(ClassGroup = (Moba), meta = (BlueprintSpawnableComponent))
class ALLEYLOCK_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	/** Adds a copy of Item. Returns false (and adds nothing) if the inventory is full. */
	bool AddItem(const FShopItem& Item);

	/** Removes one copy of the item with this Id. Returns false if none is owned. */
	bool RemoveItem(FName ItemId, FShopItem& OutRemoved);

	/** How many copies of this item are owned. */
	int32 CountOf(FName ItemId) const;

	bool IsFull() const { return Items.Num() >= MaxSlots; }
	int32 GetMaxSlots() const { return MaxSlots; }
	const TArray<FShopItem>& GetItems() const { return Items; }

	/** All owned items' bonuses added together (uses FStatBlock::operator+=). */
	FStatBlock GetTotalBonus() const;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 MaxSlots = 6;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Inventory")
	TArray<FShopItem> Items;
};
