#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/StatBlock.h"
#include "Shop/ShopItem.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

/**
 * The items a player owns: the loadout (up to MaxSlots equipped items, 5 by default) and the
 * ones that are owned but not equipped. Only equipped items give their stats.
 *
 * Sits on AMobaPlayerState, not on the hero, so items are kept when the
 * hero dies. It only stores items: the shop rules (price, being at the final
 * tower) are checked by AMobaGameMode before it calls anything here.
 *
 * OOP: ENCAPSULATION. The item lists are private. They only change through
 * the functions below, which make sure that nothing is owned twice and that
 * the loadout never has more than MaxSlots items.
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

	/** Adds Item, equipped if a slot is free. Returns false (and adds nothing) if it is already owned. */
	bool AddItem(const FShopItem& Item);

	/** Removes the item with this Id, equipped or not. Returns false if it isn't owned. */
	bool RemoveItem(FName ItemId, FShopItem& OutRemoved);

	/** Moves an owned item into the first free slot. False if it isn't waiting to be equipped or no slot is free. */
	bool EquipItem(FName ItemId);

	/** Takes an item out of the loadout; it stays owned. False if it isn't equipped. */
	bool UnequipItem(FName ItemId);

	bool IsEquipped(FName ItemId) const { return FindSlot(ItemId) != INDEX_NONE; }
	bool OwnsItem(FName ItemId) const;

	bool IsLoadoutFull() const { return FindFreeSlot() == INDEX_NONE; }

	/** The loadout: always MaxSlots entries, empty ones have no Id. An item keeps its slot when others are removed. */
	const TArray<FShopItem>& GetSlots() const { return Slots; }

	/** Owned but not equipped. */
	const TArray<FShopItem>& GetStoredItems() const { return Stored; }

	/** The bonuses of all equipped items added together (uses FStatBlock::operator+=). */
	FStatBlock GetTotalBonus() const;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

protected:
	virtual void OnRegister() override;

	UPROPERTY(EditDefaultsOnly, Category = "Inventory", meta = (ClampMin = "1", ClampMax = "5"))
	int32 MaxSlots = 5;

private:
	int32 FindSlot(FName ItemId) const;
	int32 FindFreeSlot() const;
	int32 FindStored(FName ItemId) const;

	UPROPERTY(VisibleInstanceOnly, Category = "Inventory")
	TArray<FShopItem> Slots;

	UPROPERTY(VisibleInstanceOnly, Category = "Inventory")
	TArray<FShopItem> Stored;
};
