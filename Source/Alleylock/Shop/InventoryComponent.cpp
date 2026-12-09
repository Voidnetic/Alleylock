#include "Shop/InventoryComponent.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UInventoryComponent::AddItem(const FShopItem& Item)
{
	if (IsFull())
	{
		return false;
	}
	Items.Add(Item);
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::RemoveItem(FName ItemId, FShopItem& OutRemoved)
{
	// Remove the most recently bought copy.
	const int32 Index = Items.FindLastByPredicate([ItemId](const FShopItem& Item) { return Item.Id == ItemId; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutRemoved = Items[Index];
	Items.RemoveAt(Index);
	OnInventoryChanged.Broadcast();
	return true;
}

int32 UInventoryComponent::CountOf(FName ItemId) const
{
	int32 Count = 0;
	for (const FShopItem& Item : Items)
	{
		if (Item.Id == ItemId)
		{
			++Count;
		}
	}
	return Count;
}

FStatBlock UInventoryComponent::GetTotalBonus() const
{
	FStatBlock Total;
	for (const FShopItem& Item : Items)
	{
		Total += Item.Bonus; // operator overloading
	}
	return Total;
}
