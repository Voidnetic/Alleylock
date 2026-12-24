#pragma once

#include "CoreMinimal.h"
#include "Shop/ShopItem.h"

/**
 * The 25 items the shop sells: five of each rarity, from 1,000 to 5,000 gold.
 *
 * Every effect helps any hero: damage is a share of all damage (not attack damage or ability power,
 * which only some heroes use).
 */
namespace ItemCatalogue
{
	/** All items in shop order, with their pictures. Only call it in a constructor: it uses ConstructorHelpers. */
	TArray<FShopItem> Build();
}
