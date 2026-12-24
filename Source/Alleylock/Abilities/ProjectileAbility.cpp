#include "Abilities/ProjectileAbility.h"
#include "Abilities/BotCast.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Combat/Projectile.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

UProjectileAbility::UProjectileAbility()
{
	ProjectileClass = AProjectile::StaticClass();
}

bool UProjectileAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !ProjectileClass)
	{
		return false;
	}

	const FVector Direction = GetAimDirection(AimTarget);
	Hero->SetActorRotation(Direction.Rotation());

	const float Delay = GetReleaseDelay();
	if (Delay <= 0.f)
	{
		return LaunchProjectile(Direction);
	}

	// The cast goes off now (mana, cooldown, montage); the projectile follows when the hand comes round.
	World->GetTimerManager().SetTimer(ReleaseTimer,
		FTimerDelegate::CreateUObject(this, &UProjectileAbility::ReleaseDelayedProjectile, Direction), Delay, false);
	return true;
}

float UProjectileAbility::GetReleaseDelay() const
{
	const AHero* Hero = GetOwnerHero();
	const UAnimMontage* Montage = Hero ? Hero->GetAbilityMontage(this) : nullptr;
	if (!Montage || ReleasePoint <= 0.f)
	{
		return 0.f;
	}
	// Real seconds the montage takes at its own speed (RateScale), times how far in the bolt leaves.
	return Montage->GetPlayLength() / FMath::Max(0.01f, Montage->RateScale) * ReleasePoint;
}

float UProjectileAbility::GetCastLockDuration() const
{
	const float Delay = GetReleaseDelay();
	return Delay > 0.f ? FMath::Max(Super::GetCastLockDuration(), Delay + 0.1f) : Super::GetCastLockDuration();
}

void UProjectileAbility::ReleaseDelayedProjectile(FVector Direction)
{
	const AHero* Hero = GetOwnerHero();
	if (Hero && Hero->IsAlive())
	{
		LaunchProjectile(Direction);
	}
}

float UProjectileAbility::GetLaunchOffset() const
{
	const AHero* Hero = GetOwnerHero();
	return Hero ? Hero->GetCapsuleComponent()->GetScaledCapsuleRadius() + 20.f : 0.f;
}

bool UProjectileAbility::LaunchProjectile(FVector Direction)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !ProjectileClass)
	{
		return false;
	}

	const FVector SpawnLocation = Hero->GetActorLocation() + Direction * GetLaunchOffset();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Hero;
	SpawnParams.Instigator = Hero;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AProjectile* Projectile = World->SpawnActor<AProjectile>(ProjectileClass, SpawnLocation, Direction.Rotation(), SpawnParams);
	if (!Projectile)
	{
		return false;
	}

	FProjectileLaunchParams Params;
	Params.Attacker = Hero;
	Params.Direction = Direction;
	Params.Speed = ProjectileSpeed;
	Params.MaxRange = Range;
	Params.Damage = CalculateDamage();
	Params.Kind = EDamageKind::Ability;
	Params.bApplyStatus = bApplyStatus;
	Params.Status = GetScaledStatus();
	Params.HitSound = ImpactSound;
	USfxSubsystem::Play(Hero, ReleaseSound, SpawnLocation);
	Projectile->Launch(Params);
	return true;
}

FAbilityAimPreview UProjectileAbility::GetAimPreview(const FVector& AimTarget) const
{
	// No range circle: the lane itself already ends where the projectile does.
	FAbilityAimPreview Preview;
	const AHero* Hero = GetOwnerHero();
	if (Hero && ProjectileClass)
	{
		Preview.PathStyle = EAimPathStyle::Lane;
		Preview.PathHalfWidth = ProjectileClass->GetDefaultObject<AProjectile>()->GetCollisionRadius();
		Preview.PathEnd = Hero->GetActorLocation() + GetAimDirection(AimTarget) * (GetLaunchOffset() + Range);
	}
	return Preview;
}

bool UProjectileAbility::ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const
{
	if (!Super::ChooseBotAim(Cast, OutAim))
	{
		return false;
	}
	if (Cast.Intent == EBotIntent::Farm && bApplyStatus)
	{
		return false; // the Tank's stun is for heroes
	}
	// Aim where the target will be when the shot gets there, unless a minion would catch it.
	const FVector From = GetOwnerHero()->GetActorLocation();
	const float Flight = GetReleaseDelay() + FVector::Dist2D(From, OutAim) / FMath::Max(1.f, ProjectileSpeed);
	OutAim = FBotCast::Predict(*Cast.Target, Flight);
	return !Cast.IsWayBlocked(From, OutAim, /*HalfWidth=*/40.f);
}
