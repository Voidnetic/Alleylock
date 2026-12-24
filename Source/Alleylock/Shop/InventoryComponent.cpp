#include "Shop/InventoryComponent.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::OnRegister()
{
	Super::OnRegister();
	Slots.SetNum(FMath::Max(1, MaxSlots));
}

int32 UInventoryComponent::FindSlot(FName ItemId) const
{
	return ItemId.IsNone() ? INDEX_NONE : Slots.IndexOfByPredicate([ItemId](const FShopItem& Item) { return Item.Id == ItemId; });
}

int32 UInventoryComponent::FindFreeSlot() const
{
	return Slots.IndexOfByPredicate([](const FShopItem& Item) { return Item.IsEmpty(); });
}

int32 UInventoryComponent::FindStored(FName ItemId) const
{
	return Stored.IndexOfByPredicate([ItemId](const FShopItem& Item) { return Item.Id == ItemId; });
}

bool UInventoryComponent::OwnsItem(FName ItemId) const
{
	return IsEquipped(ItemId) || FindStored(ItemId) != INDEX_NONE;
}

bool UInventoryComponent::AddItem(const FShopItem& Item)
{
	if (Item.IsEmpty() || OwnsItem(Item.Id))
	{
		return false;
	}
	if (const int32 Free = FindFreeSlot(); Free != INDEX_NONE)
	{
		Slots[Free] = Item;
	}
	else
	{
		Stored.Add(Item);
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::RemoveItem(FName ItemId, FShopItem& OutRemoved)
{
	if (const int32 Slot = FindSlot(ItemId); Slot != INDEX_NONE)
	{
		OutRemoved = Slots[Slot];
		Slots[Slot] = FShopItem();
	}
	else if (const int32 Index = FindStored(ItemId); Index != INDEX_NONE)
	{
		OutRemoved = Stored[Index];
		Stored.RemoveAt(Index);
	}
	else
	{
		return false;
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::EquipItem(FName ItemId)
{
	const int32 Index = FindStored(ItemId);
	const int32 Free = FindFreeSlot();
	if (Index == INDEX_NONE || Free == INDEX_NONE)
	{
		return false;
	}
	Slots[Free] = Stored[Index];
	Stored.RemoveAt(Index);
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::UnequipItem(FName ItemId)
{
	const int32 Slot = FindSlot(ItemId);
	if (Slot == INDEX_NONE)
	{
		return false;
	}
	Stored.Add(Slots[Slot]);
	Slots[Slot] = FShopItem();
	OnInventoryChanged.Broadcast();
	return true;
}

FStatBlock UInventoryComponent::GetTotalBonus() const
{
	FStatBlock Total;
	for (const FShopItem& Item : Slots)
	{
		Total += Item.Bonus; // operator overloading; an empty slot adds nothing
	}
	return Total;
}
