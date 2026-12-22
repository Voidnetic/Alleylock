#include "Abilities/BladeFlurryAbility.h"
#include "Characters/Hero.h"
#include "Components/CapsuleComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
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

	// A streak at a random spot inside the circle, random direction, anywhere from flat to near-vertical.
	const float Distance = Radius * SlashSpread * FMath::Sqrt(FMath::FRand()); // sqrt: even spread over the disc
	const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * Distance;
	const float Length = FMath::FRandRange(SlashLengthMin, FMath::Max(SlashLengthMin, SlashLengthMax));
	const float Elevation = FMath::FRandRange(-SlashMaxElevation, SlashMaxElevation);
	// Steep slashes go higher so their lower tip doesn't dip into the floor.
	const float MinHeight = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Elevation))) * Length * 0.5f + 15.f;
	const float Height = FMath::Max(FMath::FRandRange(SlashHeightMin, SlashHeightMax), MinHeight);
	const FVector Location(CastCentre.X + Offset.X, CastCentre.Y + Offset.Y, GroundZ + Height);
	const FRotator Rotation = MakeSlashRotation(Location, Elevation, FMath::FRandRange(0.f, 360.f));
	SpawnSlashEffect(Location, Rotation, Length, SlashWidth, SlashLifetime);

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

		// Two big slashes crossing in an X over the centre: running across the screen, one rising, one falling.
		const float FinalHeight = FMath::Max(90.f, FMath::Sin(FMath::DegreesToRadians(FinalSlashElevation)) * FinalSlashLength * 0.5f + 15.f);
		const FVector Location(CastCentre.X, CastCentre.Y, GroundZ + FinalHeight);
		float Yaw = FMath::FRandRange(0.f, 180.f);
		if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(World, 0))
		{
			Yaw = Camera->GetCameraRotation().Yaw + 90.f;
		}
		SpawnSlashEffect(Location, MakeSlashRotation(Location, FinalSlashElevation, Yaw), FinalSlashLength, FinalSlashWidth, FinalSlashLifetime);
		SpawnSlashEffect(Location, MakeSlashRotation(Location, -FinalSlashElevation, Yaw), FinalSlashLength, FinalSlashWidth, FinalSlashLifetime);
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

FRotator UBladeFlurryAbility::MakeSlashRotation(const FVector& Location, float Elevation, float Yaw) const
{
	// The line the streak runs along (the effect's X axis).
	const FVector Along = FRotator(Elevation, Yaw, 0.f).Vector();

	// Spin the flat plane around that line so its face points at the camera as much as it can.
	FVector ToView = FVector::UpVector;
	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0))
	{
		ToView = (Camera->GetCameraLocation() - Location).GetSafeNormal();
	}
	if (FMath::Abs(FVector::DotProduct(Along, ToView)) > 0.98f)
	{
		return Along.Rotation(); // pointing almost straight at the camera: any spin looks the same
	}
	return FRotationMatrix::MakeFromXZ(Along, ToView).Rotator();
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
		Preview.TargetStyle = EAimTargetStyle::Area;
		Preview.TargetCentre = Hero->GetActorLocation();
		Preview.TargetRadius = Radius;
	}
	return Preview;
}
