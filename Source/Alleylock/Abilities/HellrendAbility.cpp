#include "Abilities/HellrendAbility.h"
#include "Audio/SfxSubsystem.h"
#include "Animation/HeldWeaponComponent.h"
#include "Characters/Hero.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "VFX/UltimateBlackoutSubsystem.h"

UHellrendAbility::UHellrendAbility()
{
	bLine = true;
	LineLength = 1400.f;
	LineWidth = 120.f;
	LineSteps = 14;
	LineStepInterval = 0.02f;
	Delay = 0.8f;
	CastLockDuration = 1.35f; // charge, strike, and a moment with the sword in the ground
}

bool UHellrendAbility::Activate(const FVector& AimTarget)
{
	// Fixes the line, shows the warning and calls StartLine() after Delay.
	if (!Super::Activate(AimTarget))
	{
		return false;
	}

	const AHero* Hero = GetOwnerHero();
	GetWorld()->GetTimerManager().ClearTimer(WallTimer);

	FFireWallSettings Look = Fire;
	Look.RaceTime = LineSteps * LineStepInterval; // the flames arrive together with the damage
	Wall = AFireWall::Spawn(GetWorld(), FindFloorAlongLine(), Look, EffectColour, Delay, Hero->FindComponentByClass<UHeldWeaponComponent>());
	return true;
}

void UHellrendAbility::StartLine()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !Hero->IsAlive())
	{
		if (Wall.IsValid())
		{
			Wall->Destroy(); // died while charging
		}
		return;
	}

	Super::StartLine(); // the eruption: damage and burn, one step after another
	USfxSubsystem::Play(Hero, BurnSound, LineStart + LineDirection * LineLength * 0.4f);

	const float RaceTime = LineSteps * LineStepInterval;
	WallEndTime = World->GetTimeSeconds() + Fire.BurnTime;
	World->GetTimerManager().SetTimer(WallTimer, this, &UHellrendAbility::BurnEnemiesInWall, WallCheckInterval, true, RaceTime + WallCheckInterval);

	if (UUltimateBlackoutSubsystem* Blackout = World->GetSubsystem<UUltimateBlackoutSubsystem>())
	{
		Blackout->ShakeCamera(*Hero, StrikeShake, 0.45f);
	}
}

void UHellrendAbility::BurnEnemiesInWall()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return;
	}
	if (World->GetTimeSeconds() >= WallEndTime)
	{
		World->GetTimerManager().ClearTimer(WallTimer);
		return;
	}

	const FVector LineEnd = LineStart + LineDirection * LineLength;
	for (AMobaCharacter* Enemy : MobaQuery::FindEnemiesInRadius<AMobaCharacter>(Hero, (LineStart + LineEnd) * 0.5f, (LineLength + LineWidth) * 0.5f))
	{
		FVector Location = Enemy->GetActorLocation();
		Location.Z = LineStart.Z; // flat distance, like the eruption
		if (!LineHits.Contains(Enemy) && FMath::PointDistToSegment(Location, LineStart, LineEnd) <= LineWidth * 0.5f)
		{
			LineHits.Add(Enemy);
			Enemy->ApplyStatus(GetScaledStatus(), Hero);
		}
	}
}

TArray<FVector> UHellrendAbility::FindFloorAlongLine() const
{
	// The fire starts at the sword's tip, a little in front of her.
	constexpr int32 Pieces = 14;
	constexpr float FirstDistance = 80.f;
	TArray<FVector> Points;
	for (int32 Index = 0; Index <= Pieces; ++Index)
	{
		const float Distance = FMath::Lerp(FirstDistance, LineLength, static_cast<float>(Index) / Pieces);
		Points.Add(FindGround(LineStart + LineDirection * Distance));
	}
	return Points;
}
