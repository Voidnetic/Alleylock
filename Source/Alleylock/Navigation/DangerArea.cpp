#include "Navigation/DangerArea.h"
#include "AI/NavigationModifier.h"
#include "AI/Navigation/NavigationRelevantData.h"
#include "Combat/Damageable.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "NavigationData.h"

UDangerAreaComponent::UDangerAreaComponent()
{
	bAttachToOwnersRoot = false; // the owner's root doesn't affect navigation itself
}

void UDangerAreaComponent::Mark(TSubclassOf<UNavArea> InArea, float InRadius, float InFloorZ)
{
	Area = InArea;
	Radius = InRadius;
	FloorZ = InFloorZ;
	CalcAndCacheBounds();
	RefreshNavigationModifiers();
}

void UDangerAreaComponent::Clear()
{
	if (Area)
	{
		Area = nullptr;
		RefreshNavigationModifiers();
	}
}

void UDangerAreaComponent::GetNavigationData(FNavigationRelevantData& Data) const
{
	const AActor* Owner = GetOwner();
	if (Owner && Area && Radius > 0.f)
	{
		// The cylinder stands on the point it is given.
		const FVector Foot(Owner->GetActorLocation().X, Owner->GetActorLocation().Y, FloorZ - HalfHeight);
		Data.Modifiers.Add(FAreaNavModifier(Radius, 2.f * HalfHeight, FTransform(Foot), Area));
	}
}

void UDangerAreaComponent::CalcAndCacheBounds() const
{
	const FVector Location = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	const float Size = FMath::Max(Radius, 1.f);
	Bounds = FBox::BuildAABB(FVector(Location.X, Location.Y, Area ? FloorZ : Location.Z), FVector(Size, Size, HalfHeight));
	bBoundsInitialized = true;
}

UBotPathFilter::UBotPathFilter()
{
	bInstantiateForQuerier = true; // the costs depend on the team of whoever asks
}

void UBotPathFilter::InitializeFilter(const ANavigationData& NavData, const UObject* Querier, FNavigationQueryFilter& Filter) const
{
	Super::InitializeFilter(NavData, Querier, Filter);

	const AController* Controller = Cast<AController>(Querier);
	const ETeam Team = IDamageable::GetTeamOf(Controller ? Controller->GetPawn() : nullptr);
	const auto SetCost = [&NavData, &Filter](const UClass* AreaClass, float Cost)
	{
		const int32 AreaId = NavData.GetAreaID(AreaClass);
		if (AreaId != INDEX_NONE)
		{
			Filter.SetAreaCost(static_cast<uint8>(AreaId), Cost);
		}
	};
	SetCost(UNavArea_BlueTower::StaticClass(), Team == ETeam::Red ? DangerCost : 1.f);
	SetCost(UNavArea_RedTower::StaticClass(), Team == ETeam::Blue ? DangerCost : 1.f);
	SetCost(UNavArea_Camp::StaticClass(), CampCost);
}
