#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Engine/World.h"

bool UAbility::TryActivate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	if (!Hero || !Hero->CanAct() || !IsReady() || Hero->GetMana() < ManaCost)
	{
		return false;
	}

	if (!Activate(AimTarget)) // virtual: each subclass does its own thing
	{
		return false;
	}

	Hero->TrySpendMana(ManaCost);
	CooldownEndTime = GetWorld()->GetTimeSeconds() + Cooldown;
	return true;
}

float UAbility::GetCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(0.f, static_cast<float>(CooldownEndTime - World->GetTimeSeconds())) : 0.f;
}

float UAbility::GetCooldownPercent() const
{
	return Cooldown > 0.f ? GetCooldownRemaining() / Cooldown : 0.f;
}

AHero* UAbility::GetOwnerHero() const
{
	return GetTypedOuter<AHero>();
}

UWorld* UAbility::GetWorld() const
{
	// The class default object has no hero and therefore no world.
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	const AHero* Hero = GetOwnerHero();
	return Hero ? Hero->GetWorld() : nullptr;
}

float UAbility::CalculateDamage() const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return 0.f;
	}
	return BaseDamage
		+ Hero->GetAttackDamage() * AttackDamageRatio
		+ Hero->GetStats().AbilityPower * AbilityPowerRatio;
}

void UAbility::HitTarget(AActor* Target) const
{
	AHero* Hero = GetOwnerHero();
	if (!Hero || !Target)
	{
		return;
	}

	const float Damage = CalculateDamage();
	if (Damage > 0.f)
	{
		Hero->DealDamage(Target, Damage, EDamageKind::Ability);
	}

	if (bApplyStatus)
	{
		if (AMobaCharacter* Character = Cast<AMobaCharacter>(Target))
		{
			Character->ApplyStatus(Status, Hero);
		}
	}
}

FVector UAbility::GetAimDirection(const FVector& AimTarget) const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return FVector::ForwardVector;
	}
	const FVector Direction = (AimTarget - Hero->GetActorLocation()).GetSafeNormal2D();
	return Direction.IsNearlyZero() ? Hero->GetActorForwardVector() : Direction;
}

FVector UAbility::ClampToRange(const FVector& AimTarget) const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return AimTarget;
	}
	const FVector Origin = Hero->GetActorLocation();
	const float Distance = FMath::Min(FVector::Dist2D(Origin, AimTarget), Range);
	return Origin + GetAimDirection(AimTarget) * Distance;
}
