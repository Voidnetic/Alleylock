#include "Abilities/DashAbility.h"
#include "Characters/Hero.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"

bool UDashAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || World->GetTimerManager().IsTimerActive(DashTimer))
	{
		return false;
	}

	const FVector Destination = ClampToRange(AimTarget);
	Hero->SetActorRotation(GetAimDirection(AimTarget).Rotation());
	if (AController* Controller = Hero->GetController())
	{
		Controller->StopMovement();
	}

	if (bTeleport)
	{
		DashDuration = 0.f; // instant
		// TeleportTo nudges the hero out of walls; it fails if there's no room at all.
		if (!Hero->TeleportTo(Destination, Hero->GetActorRotation()))
		{
			return false;
		}
		FinishDash();
		return true;
	}

	// Slide from start to end over a short time, sweeping so walls stop us.
	DashStart = Hero->GetActorLocation();
	DashEnd = Destination;
	DashStartTime = World->GetTimeSeconds();
	DashDuration = FVector::Dist(DashStart, DashEnd) / FMath::Max(1.f, DashSpeed);
	Hero->GetCharacterMovement()->StopMovementImmediately();

	World->GetTimerManager().SetTimer(DashTimer, FTimerDelegate::CreateUObject(this, &UDashAbility::TickDash), 0.01f, true);
	return true;
}

void UDashAbility::TickDash()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !Hero->IsAlive())
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(DashTimer);
		}
		return;
	}

	const float Alpha = DashDuration > 0.f
		? FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - DashStartTime) / DashDuration), 0.f, 1.f)
		: 1.f;

	FHitResult Hit;
	Hero->SetActorLocation(FMath::Lerp(DashStart, DashEnd, Alpha), /*bSweep=*/true, &Hit);

	if (Alpha >= 1.f || Hit.bBlockingHit)
	{
		World->GetTimerManager().ClearTimer(DashTimer);
		FinishDash();
	}
}

void UDashAbility::FinishDash()
{
	AHero* Hero = GetOwnerHero();
	if (!Hero || ArrivalRadius <= 0.f)
	{
		return;
	}

	const FVector Center = Hero->GetActorLocation();
	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, Center, ArrivalRadius))
	{
		HitTarget(Enemy);
	}
	if (ImpactEffect)
	{
		SpawnImpactEffect(Center, ArrivalRadius);
	}
	else
	{
		DrawDebugCircle(GetWorld(), Center, ArrivalRadius, 32, FColor::Orange, false, 0.4f, 0, 3.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	}
}

FAbilityAimPreview UDashAbility::GetAimPreview(const FVector& AimTarget) const
{
	// Range and path from the base class, plus the circle hit on landing.
	FAbilityAimPreview Preview = Super::GetAimPreview(AimTarget);
	Preview.TargetCentre = Preview.AimLineEnd;
	Preview.TargetRadius = ArrivalRadius;
	return Preview;
}
