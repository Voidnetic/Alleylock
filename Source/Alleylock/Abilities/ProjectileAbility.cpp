#include "Abilities/ProjectileAbility.h"
#include "Characters/Hero.h"
#include "Combat/Projectile.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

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
	const FVector SpawnLocation = Hero->GetActorLocation() + Direction * (Hero->GetCapsuleComponent()->GetScaledCapsuleRadius() + 20.f);
	Hero->SetActorRotation(Direction.Rotation());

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
	Projectile->Launch(Params);
	return true;
}

FAbilityAimPreview UProjectileAbility::GetAimPreview(const FVector& AimTarget) const
{
	FAbilityAimPreview Preview = Super::GetAimPreview(AimTarget);
	if (const AHero* Hero = GetOwnerHero())
	{
		Preview.AimLineEnd = Hero->GetActorLocation() + GetAimDirection(AimTarget) * Range;
	}
	return Preview;
}
