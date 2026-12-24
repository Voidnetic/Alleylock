#include "Abilities/BladeFlurryAbility.h"
#include "Abilities/BotCast.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Components/CapsuleComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "VFX/FlurryRingEffect.h"
#include "VFX/FlurrySlashEffect.h"
#include "VFX/UltimateBlackoutSubsystem.h"

UBladeFlurryAbility::UBladeFlurryAbility()
{
	SlashEffectClass = AFlurrySlashEffect::StaticClass();
	RingEffectClass = AFlurryRingEffect::StaticClass();
	Range = Radius;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TearMaterial(TEXT("/Game/VFX/UltimateBlackout/M_ScreenTear.M_ScreenTear"));
	if (TearMaterial.Succeeded())
	{
		ScreenTearMaterial = TearMaterial.Object;
	}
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
	USfxSubsystem::Play(Hero, StepSound, CastCentre);
	DamageEnemiesInRadius(CalculateDamage()); // Base Damage + ratios, scaled by rank

	const float Progress = static_cast<float>(SlashesDone - 1) / FMath::Max(1, SlashCount - 1);
	for (int32 Index = 0; Index < StreaksPerSlash; ++Index)
	{
		SpawnRandomStreak(FMath::Lerp(SlashStartScale, SlashEndScale, Progress));
	}
	ShakeCamera(SlashShake, 0.1f);

	if (SlashesDone >= SlashCount)
	{
		World->GetTimerManager().ClearTimer(SlashTimer);
	}
}

void UBladeFlurryAbility::SpawnRandomStreak(float SizeScale) const
{
	// Random direction, anywhere from flat to near-vertical.
	const float Distance = Radius * SlashSpread * FMath::Sqrt(FMath::FRand()); // sqrt: even spread over the disc
	const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * Distance;
	const float Length = FMath::FRandRange(SlashLengthMin, FMath::Max(SlashLengthMin, SlashLengthMax)) * SizeScale;
	const float Elevation = FMath::FRandRange(-SlashMaxElevation, SlashMaxElevation);
	// Steep slashes go higher so their lower tip doesn't dip into the floor.
	const float MinHeight = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Elevation))) * Length * 0.5f + 15.f;
	const float Height = FMath::Max(FMath::FRandRange(SlashHeightMin, SlashHeightMax), MinHeight);
	const FVector Location(CastCentre.X + Offset.X, CastCentre.Y + Offset.Y, GroundZ + Height);
	const FRotator Rotation = MakeSlashRotation(Location, Elevation, FMath::FRandRange(0.f, 360.f));
	SpawnSlashEffect(Location, Rotation, Length, SlashWidth * SizeScale, SlashLifetime);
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
		USfxSubsystem::Play(Hero, ImpactSound, CastCentre);
		PlayFinishingSlash();
		SpawnImpactEffect(CastCentre, Radius); // none by default: the slash is the finish
		ShakeCamera(FinalShake, 0.45f);
	}
}

void UBladeFlurryAbility::PlayFinishingSlash() const
{
	const AHero* Hero = GetOwnerHero();
	APlayerController* Caster = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr; // null for a bot
	UScreenTearCameraModifier::Play(Caster, ScreenTearMaterial, ScreenTear, EffectColour);

	// The same cut in the world, for everyone else. It lies flat to the camera so it lines up with the tear.
	const APlayerCameraManager* Camera = Caster ? Caster->PlayerCameraManager.Get() : UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
	if (!Camera)
	{
		return;
	}
	const FRotationMatrix View(Camera->GetCameraRotation());
	const float Angle = FMath::DegreesToRadians(ScreenTear.Angle);
	const FVector Along = View.GetUnitAxis(EAxis::Y) * FMath::Cos(Angle) + View.GetUnitAxis(EAxis::Z) * FMath::Sin(Angle);

	// Move it toward the camera until its low end clears the floor (at most 40% of the way there).
	const FVector ToCamera = Camera->GetCameraLocation() - CastCentre;
	const float Distance = ToCamera.Size();
	const FVector Direction = ToCamera.GetSafeNormal();
	const float LowEnd = CastCentre.Z - FMath::Abs(Along.Z) * FinalSlashLength * 0.5f;
	const float Lift = FMath::Max(0.f, GroundZ + 20.f - LowEnd);
	const FVector Location = CastCentre + Direction * FMath::Min(Lift / FMath::Max(0.1f, Direction.Z), Distance * 0.4f);

	SpawnSlashEffect(Location, FRotationMatrix::MakeFromXZ(Along, -View.GetUnitAxis(EAxis::X)).Rotator(),
		FinalSlashLength, FinalSlashWidth, FinalSlashLifetime);
}

void UBladeFlurryAbility::ShakeCamera(float Strength, float Seconds) const
{
	const AHero* Hero = GetOwnerHero();
	const UWorld* World = GetWorld();
	if (UUltimateBlackoutSubsystem* Blackout = Hero && World ? World->GetSubsystem<UUltimateBlackoutSubsystem>() : nullptr)
	{
		Blackout->ShakeCamera(*Hero, Strength, Seconds);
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
		if (HitStreakLength > 0.f)
		{
			const FVector Location = Enemy->GetActorLocation();
			const FRotator Rotation = MakeSlashRotation(Location, FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(0.f, 360.f));
			SpawnSlashEffect(Location, Rotation, HitStreakLength, SlashWidth, SlashLifetime);
		}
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

bool UBladeFlurryAbility::ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const
{
	// It lasts two seconds around one spot: from the edge the target just walks out.
	return Super::ChooseBotAim(Cast, OutAim) && FVector::Dist2D(GetOwnerHero()->GetActorLocation(), OutAim) <= Radius * 0.65f;
}
