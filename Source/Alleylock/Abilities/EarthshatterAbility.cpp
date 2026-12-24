#include "Abilities/EarthshatterAbility.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "VFX/UltimateBlackoutSubsystem.h"

void UEarthshatterAbility::Detonate(FVector Center)
{
	Super::Detonate(Center); // the slam: damage and stun inside Radius, then PlayHitEffects()

	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || RingDistances.IsEmpty())
	{
		return;
	}

	SlamCentre = Center;
	RingsDone = 0;
	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, SlamCentre, Radius))
	{
		ThrowTo(Enemy, RingDistances[0]);
	}
	World->GetTimerManager().SetTimer(RingTimer, this, &UEarthshatterAbility::EruptNextRing, RingInterval, true);
}

void UEarthshatterAbility::PlayHitEffects(const FVector& Center)
{
	SpawnImpactEffect(Center, Radius); // none by default: the rocks are the effect
	ShakeCamera(SlamShake, 0.35f);
}

void UEarthshatterAbility::EruptNextRing()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return;
	}

	const int32 Index = RingsDone++;
	const bool bLastRing = RingsDone >= RingDistances.Num();
	if (bLastRing)
	{
		World->GetTimerManager().ClearTimer(RingTimer);
	}
	if (!RingDistances.IsValidIndex(Index))
	{
		return;
	}

	SpawnRing(Index);
	USfxSubsystem::Play(Hero, StepSound, SlamCentre);
	ShakeCamera(RingShake, 0.25f);

	const float Damage = CalculateDamage() * RingDamageShare;
	const float InnerEdge = GetRingEdge(Index - 1);
	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, SlamCentre, GetRingEdge(Index)))
	{
		if (Index > 0 && FVector::Dist2D(SlamCentre, Enemy->GetActorLocation()) <= InnerEdge)
		{
			continue; // the rings have already passed it (e.g. a wall stopped the throw)
		}

		Hero->DealDamage(Enemy, Damage, EDamageKind::Ability);
		if (AMobaCharacter* Unit = Cast<AMobaCharacter>(Enemy))
		{
			Unit->ApplyStatus(FStatusEffect(EStatusType::Stun, 0.f, RingStun), Hero);
		}
		if (!bLastRing)
		{
			ThrowTo(Enemy, RingDistances[Index + 1]);
		}
	}
}

void UEarthshatterAbility::ThrowTo(AActor* Target, float Distance) const
{
	AMobaCharacter* Unit = Cast<AMobaCharacter>(Target);
	if (!Unit)
	{
		return; // structures don't move
	}

	FVector Outward = (Unit->GetActorLocation() - SlamCentre).GetSafeNormal2D();
	if (Outward.IsNearlyZero())
	{
		Outward = GetOwnerHero()->GetActorForwardVector();
	}
	FVector Destination = SlamCentre + Outward * Distance;
	Destination.Z = Unit->GetActorLocation().Z;

	// Lands a moment before the ring there bursts out.
	Unit->KnockTo(Destination, RingInterval * 0.8f);
}

void UEarthshatterAbility::SpawnRing(int32 Index) const
{
	const float Distance = RingDistances[Index];
	const float Progress = RingDistances.Num() > 1 ? static_cast<float>(Index) / (RingDistances.Num() - 1) : 1.f;
	const float Size = FMath::Lerp(FirstRingRockSize, LastRingRockSize, Progress);
	const int32 Count = FMath::Max(3, FMath::RoundToInt32(UE_TWO_PI * Distance / (RockSpacing * Size)));

	// The inner rings wait for the last one, so all of them stand together before they sink.
	const float ExtraHold = RingInterval * (RingDistances.Num() - 1 - Index);
	for (int32 Rock = 0; Rock < Count; ++Rock)
	{
		const FVector Outward = FRotator(0.f, 360.f * Rock / Count, 0.f).Vector();
		SpawnRock(SlamCentre + Outward * Distance, Outward, Size, ExtraHold);
	}
}

float UEarthshatterAbility::GetRingEdge(int32 Index) const
{
	return RingDistances.IsValidIndex(Index) ? RingDistances[Index] + RingReach : 0.f;
}

FAbilityAimPreview UEarthshatterAbility::GetAimPreview(const FVector& AimTarget) const
{
	FAbilityAimPreview Preview = Super::GetAimPreview(AimTarget); // the slam's circle round the hero
	if (!RingDistances.IsEmpty())
	{
		Preview.RangeRadius = Radius; // the inner circle: stand in it and you get the slam and every ring
		Preview.TargetRadius = GetRingEdge(RingDistances.Num() - 1);
	}
	return Preview;
}

void UEarthshatterAbility::ShakeCamera(float Strength, float Seconds) const
{
	const AHero* Hero = GetOwnerHero();
	const UWorld* World = GetWorld();
	if (UUltimateBlackoutSubsystem* Blackout = Hero && World ? World->GetSubsystem<UUltimateBlackoutSubsystem>() : nullptr)
	{
		Blackout->ShakeCamera(*Hero, Strength, Seconds);
	}
}
