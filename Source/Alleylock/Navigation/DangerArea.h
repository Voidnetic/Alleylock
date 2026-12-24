#pragma once

#include "CoreMinimal.h"
#include "Core/MobaTypes.h"
#include "NavAreas/NavArea.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "NavRelevantComponent.h"
#include "DangerArea.generated.h"

/**
 * Labels on the nav mesh for ground where something shoots at you. For everybody
 * else this is ordinary floor (cost 1), so players' click-to-move and the
 * minions walk exactly as before. Only the bot asks for paths with
 * UBotPathFilter, which makes the dangerous labels expensive.
 */
UCLASS()
class ALLEYLOCK_API UNavArea_BlueTower : public UNavArea
{
	GENERATED_BODY()
};

UCLASS()
class ALLEYLOCK_API UNavArea_RedTower : public UNavArea
{
	GENERATED_BODY()
};

UCLASS()
class ALLEYLOCK_API UNavArea_Camp : public UNavArea
{
	GENERATED_BODY()
};

/**
 * Paints a circle around its owner onto the nav mesh as one of the areas above:
 * a structure its shooting range, a camp its peach circle. Paints nothing until
 * the owner calls Mark() at the start of the game, so the saved map isn't changed.
 *
 * OOP: COMPOSITION. Structures and camps both *have* one; neither knows how paths are found.
 * OOP: POLYMORPHISM. Overrides the engine's GetNavigationData() and CalcAndCacheBounds().
 */
UCLASS()
class ALLEYLOCK_API UDangerAreaComponent : public UNavRelevantComponent
{
	GENERATED_BODY()

public:
	UDangerAreaComponent();

	/** Labels the floor within Radius of the owner. FloorZ = height of that floor. */
	void Mark(TSubclassOf<UNavArea> InArea, float InRadius, float InFloorZ);

	/** Ordinary floor again (the tower fell). */
	void Clear();

	virtual void GetNavigationData(FNavigationRelevantData& Data) const override;
	virtual void CalcAndCacheBounds() const override;

private:
	UPROPERTY(Transient)
	TSubclassOf<UNavArea> Area;

	float Radius = 0.f;
	float FloorZ = 0.f;

	/** The label reaches this far above and below the floor (cm). */
	static constexpr float HalfHeight = 300.f;
};

/**
 * How the bot judges a route: every metre inside an enemy tower's range counts
 * as DangerCost metres, every metre inside a camp's circle as CampCost. The nav mesh
 * then finds the way round by itself, and still goes straight through when that
 * is the only way or the destination is in there.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Overrides the engine's InitializeFilter(), which
 * the path search calls with the controller that is asking; its team decides which towers are the enemy's.
 */
UCLASS()
class ALLEYLOCK_API UBotPathFilter : public UNavigationQueryFilter
{
	GENERATED_BODY()

public:
	UBotPathFilter();

	/** 1 = doesn't care about enemy towers. Higher = takes a longer way round. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "1"))
	float DangerCost = 6.f;

	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "1"))
	float CampCost = 5.f;

protected:
	virtual void InitializeFilter(const ANavigationData& NavData, const UObject* Querier, FNavigationQueryFilter& Filter) const override;
};
