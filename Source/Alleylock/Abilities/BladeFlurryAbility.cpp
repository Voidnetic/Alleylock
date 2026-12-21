#include "Abilities/BladeFlurryAbility.h"
#include "Characters/Hero.h"
#include "Components/CapsuleComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"
#include "VFX/FlurryRingEffect.h"
#include "VFX/FlurrySlashEffect.h"

UBladeFlurryAbility::UBladeFlurryAbility()
{
	SlashEffectClass = AFlurrySlashEffect::StaticClass();
	RingEffectClass = AFlurryRingEffect::StaticClass();
	Range = Radius;
}

bool UBladeFlurryAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || bFlurryActive)
	{
		return false;
	}

	bFlurryActive = true;
	SlashesDone = 0;
	CastCentre = Hero->GetActorLocation();
	GroundZ = CastCentre.Z - Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	// Vanish: no movement, no collision, hidden (hidden actors can't be targeted, see MobaQuery::IsValidEnemy).
	Hero->ClearAttackTarget();
	if (AController* Controller = Hero->GetController())
	{
		Controller->StopMovement();
	}
	UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	Movement->StopMovementImmediately();
	Movement->DisableMovement();
	Hero->SetActorEnableCollision(false);
	Hero->SetActorHiddenInGame(true);

	// A stun on yourself for the flurry: no other abilities, basic attacks or move orders until it ends.
	Hero->ApplyStatus(FStatusEffect(EStatusType::Stun, 0.f, Duration), Hero);

	if (bShowRing && RingEffectClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector RingLocation(CastCentre.X, CastCentre.Y, GroundZ + 3.f);
		if (AFlurryRingEffect* Ring = World->SpawnActor<AFlurryRingEffect>(RingEffectClass, RingLocation, FRotator::ZeroRotator, Params))
		{
			Ring->Configure(Radius, EffectColour, Duration);
		}
	}

	// First slash right away, then evenly spaced; the hero comes back after Duration.
	const float Interval = Duration / FMath::Max(1, SlashCount);
	PerformSlash();
	if (SlashesDone < SlashCount)
	{
		World->GetTimerManager().SetTimer(SlashTimer, FTimerDelegate::CreateUObject(this, &UBladeFlurryAbility::PerformSlash), Interval, true);
	}
	World->GetTimerManager().SetTimer(FinishTimer, FTimerDelegate::CreateUObject(this, &UBladeFlurryAbility::FinishFlurry), Duration, false);
	return true;
}

void UBladeFlurryAbility::PerformSlash()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !Hero->IsAlive() || SlashesDone >= SlashCount)
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(SlashTimer);
		}
		return;
	}

	++SlashesDone;
	DamageEnemiesInRadius(CalculateDamage()); // Base Damage + ratios, scaled by rank

	// A streak at a random spot inside the circle, random direction, leaning a little out of flat.
	const float Distance = Radius * SlashSpread * FMath::Sqrt(FMath::FRand()); // sqrt: even spread over the disc
	const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * Distance;
	const FVector Location(CastCentre.X + Offset.X, CastCentre.Y + Offset.Y, GroundZ + FMath::FRandRange(SlashHeightMin, SlashHeightMax));
	const FRotator Rotation(FMath::FRandRange(-SlashMaxTilt, SlashMaxTilt), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(-SlashMaxTilt, SlashMaxTilt));
	SpawnSlashEffect(Location, Rotation, FMath::FRandRange(SlashLengthMin, FMath::Max(SlashLengthMin, SlashLengthMax)), SlashWidth, SlashLifetime);

	if (SlashesDone >= SlashCount)
	{
		World->GetTimerManager().ClearTimer(SlashTimer);
	}
}

void UBladeFlurryAbility::FinishFlurry()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	bFlurryActive = false;
	if (World)
	{
		World->GetTimerManager().ClearTimer(SlashTimer);
	}
	if (!Hero)
	{
		return;
	}

	// Actor-level collision isn't reset by Respawn, so always give it back.
	Hero->SetActorEnableCollision(true);
	if (!Hero->IsAlive())
	{
		return; // died mid-flurry (e.g. poison): stay hidden, Respawn brings the hero back
	}

	// Reappear where it was cast.
	Hero->SetActorLocation(CastCentre, false, nullptr, ETeleportType::TeleportPhysics);
	Hero->SetActorHiddenInGame(false);
	Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	if (bFinalHit)
	{
		const float RankScale = 1.f + DamageGrowthPerRank * FMath::Max(0, GetRank() - 1);
		const float FinalDamage = (FinalHitBaseDamage + Hero->GetAttackDamage() * FinalHitAttackDamageRatio) * RankScale;
		DamageEnemiesInRadius(FinalDamage);

		// Two big slashes crossing over the centre.
		const FVector Location(CastCentre.X, CastCentre.Y, GroundZ + 90.f);
		const float Yaw = FMath::FRandRange(0.f, 180.f);
		SpawnSlashEffect(Location, FRotator(8.f, Yaw, 0.f), FinalSlashLength, FinalSlashWidth, FinalSlashLifetime);
		SpawnSlashEffect(Location, FRotator(-8.f, Yaw + 90.f, 0.f), FinalSlashLength, FinalSlashWidth, FinalSlashLifetime);
	}
}

void UBladeFlurryAbility::DamageEnemiesInRadius(float Damage) const
{
	AHero* Hero = GetOwnerHero();
	if (!Hero || Damage <= 0.f)
	{
		return;
	}
	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, CastCentre, Radius))
	{
		Hero->DealDamage(Enemy, Damage, EDamageKind::Ability); // passives and armor apply as usual
	}
}

AFlurrySlashEffect* UBladeFlurryAbility::SpawnSlashEffect(const FVector& Location, const FRotator& Rotation, float Length, float Width, float Life) const
{
	UWorld* World = GetWorld();
	if (!World || !SlashEffectClass)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFlurrySlashEffect* Slash = World->SpawnActor<AFlurrySlashEffect>(SlashEffectClass, Location, Rotation, Params);
	if (Slash)
	{
		Slash->SetLifetime(Life);
		Slash->Configure(Length, Width, EffectColour);
	}
	return Slash;
}

FAbilityAimPreview UBladeFlurryAbility::GetAimPreview(const FVector& AimTarget) const
{
	// Hits around the hero: only that circle matters.
	FAbilityAimPreview Preview;
	if (const AHero* Hero = GetOwnerHero())
	{
		Preview.TargetCentre = Hero->GetActorLocation();
		Preview.TargetRadius = Radius;
	}
	return Preview;
}
