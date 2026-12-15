#include "Abilities/AreaAbility.h"
#include "Characters/Hero.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool UAreaAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return false;
	}

	const FVector Center = bCenteredOnSelf ? Hero->GetActorLocation() : ClampToRange(AimTarget);
	if (!bCenteredOnSelf)
	{
		Hero->SetActorRotation(GetAimDirection(AimTarget).Rotation());
	}

	if (Delay > 0.f)
	{
		// Warning circle, then the hit.
		DrawDebugCircle(World, Center, Radius, 32, FColor::Yellow, false, Delay, 0, 2.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &UAreaAbility::Detonate, Center), Delay, false);
	}
	else
	{
		Detonate(Center);
	}
	return true;
}

void UAreaAbility::Detonate(FVector Center)
{
	AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return;
	}

	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, Center, Radius))
	{
		HitTarget(Enemy);
	}
	if (bEffectsInMontage)
	{
		// The montage's effect notify plays the visuals in time with the animation.
	}
	else if (ImpactEffect)
	{
		SpawnImpactEffect(Center, Radius);
	}
	else
	{
		// No effect set (heroes still on placeholders): show the hit area.
		DrawDebugCircle(GetWorld(), Center, Radius, 32, FColor::Red, false, 0.4f, 0, 4.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	}
}

FAbilityAimPreview UAreaAbility::GetAimPreview(const FVector& AimTarget) const
{
	FAbilityAimPreview Preview;
	if (bCenteredOnSelf)
	{
		// Hits around the hero: only that circle matters.
		if (const AHero* Hero = GetOwnerHero())
		{
			Preview.TargetCentre = Hero->GetActorLocation();
			Preview.TargetRadius = Radius;
		}
		return Preview;
	}

	Preview = Super::GetAimPreview(AimTarget);
	Preview.TargetCentre = Preview.AimLineEnd;
	Preview.TargetRadius = Radius;
	return Preview;
}
