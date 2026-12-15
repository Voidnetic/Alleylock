#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Engine/World.h"

bool UAbility::TryActivate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	if (!Hero || !IsLearned() || !Hero->CanAct() || !IsReady() || Hero->GetMana() < ManaCost)
	{
		return false;
	}

	if (!Activate(AimTarget)) // virtual: each subclass does its own thing
	{
		return false;
	}

	Hero->TrySpendMana(ManaCost);
	CooldownEndTime = GetWorld()->GetTimeSeconds() + GetCurrentCooldown();
	return true;
}

float UAbility::GetCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(0.f, static_cast<float>(CooldownEndTime - World->GetTimeSeconds())) : 0.f;
}

float UAbility::GetCooldownPercent() const
{
	const float CurrentCooldown = GetCurrentCooldown();
	return CurrentCooldown > 0.f ? GetCooldownRemaining() / CurrentCooldown : 0.f;
}

int32 UAbility::GetRankLimitForLevel(int32 HeroLevel) const
{
	if (HeroLevel < FirstRankLevel)
	{
		return 0;
	}
	return FMath::Clamp(1 + (HeroLevel - FirstRankLevel) / FMath::Max(1, LevelsPerRank), 1, MaxRank);
}

int32 UAbility::GetLevelRequiredForRank(int32 InRank) const
{
	return FirstRankLevel + (FMath::Max(1, InRank) - 1) * LevelsPerRank;
}

bool UAbility::CanRankUp(int32 HeroLevel) const
{
	return Rank < MaxRank && Rank < GetRankLimitForLevel(HeroLevel);
}

bool UAbility::RankUp(int32 HeroLevel)
{
	if (!CanRankUp(HeroLevel))
	{
		return false;
	}
	++Rank;
	return true;
}

float UAbility::GetCurrentCooldown() const
{
	return Cooldown * FMath::Max(0.2f, 1.f - CooldownReductionPerRank * GetBonusRanks());
}

FStatusEffect UAbility::GetScaledStatus() const
{
	FStatusEffect Scaled = Status;
	if (Scaled.Type == EStatusType::Stun)
	{
		Scaled.Duration += StunDurationPerRank * GetBonusRanks();
	}
	else
	{
		Scaled.Magnitude *= 1.f + StatusGrowthPerRank * GetBonusRanks();
		if (Scaled.Type == EStatusType::Slow)
		{
			Scaled.Magnitude = FMath::Min(Scaled.Magnitude, 0.8f); // never a near-root
		}
	}
	return Scaled;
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
	const float RankOneDamage = BaseDamage
		+ Hero->GetAttackDamage() * AttackDamageRatio
		+ Hero->GetStats().AbilityPower * AbilityPowerRatio;
	return RankOneDamage * (1.f + DamageGrowthPerRank * GetBonusRanks());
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
			Character->ApplyStatus(GetScaledStatus(), Hero);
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

FAbilityAimPreview UAbility::GetAimPreview(const FVector& AimTarget) const
{
	// Default: the range, and a line to where the ability would be aimed.
	FAbilityAimPreview Preview;
	Preview.RangeRadius = Range;
	Preview.bShowAimLine = true;
	Preview.AimLineEnd = ClampToRange(AimTarget);
	return Preview;
}
