#include "Abilities/Ability.h"
#include "Abilities/BotCast.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "VFX/UltimateBlackoutSubsystem.h"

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
	SpawnCastEffect();
	CastAudio = USfxSubsystem::Play(Hero, CastSound, Hero->GetActorLocation());

	// The caster's screen goes dark around the ultimate. Which heroes and how long: see the subsystem.
	if (UUltimateBlackoutSubsystem* Blackout = bIsUltimate ? GetWorld()->GetSubsystem<UUltimateBlackoutSubsystem>() : nullptr)
	{
		Blackout->OnUltimateCast(*Hero);
	}
	return true;
}

void UAbility::OnOwnerDied()
{
	if (UAudioComponent* Audio = CastAudio.Get(); Audio && bStopCastSoundOnDeath)
	{
		Audio->FadeOut(0.1f, 0.f);
	}
}

void UAbility::SpawnCastEffect() const
{
	AHero* Hero = GetOwnerHero();
	if (!CastEffect || !Hero)
	{
		return;
	}

	// Attached to the capsule, moved down to the feet, so trails and auras follow the hero.
	const float HalfHeight = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAttached(CastEffect, Hero->GetRootComponent(), NAME_None,
		FVector(0.f, 0.f, -HalfHeight), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, /*bAutoDestroy=*/true);
	ConfigureEffect(Effect, GetEffectiveRange());
}

void UAbility::SpawnImpactEffect(const FVector& Location, float EffectRadius) const
{
	AHero* Hero = GetOwnerHero();
	if (!ImpactEffect || !Hero)
	{
		return;
	}

	const FVector Ground = Location - FVector(0.f, 0.f, Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ImpactEffect, Ground, Hero->GetActorRotation());
	ConfigureEffect(Effect, EffectRadius);
}

void UAbility::ConfigureEffect(UNiagaraComponent* Effect, float EffectRadius) const
{
	if (Effect)
	{
		Effect->SetVariableLinearColor(TEXT("Colour"), EffectColour);
		Effect->SetVariableFloat(TEXT("Radius"), EffectRadius);
	}
}

float UAbility::GetCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(0.f, static_cast<float>(CooldownEndTime - World->GetTimeSeconds())) : 0.f;
}

float UAbility::GetCooldownPercent() const
{
	const float CurrentCooldown = GetCurrentCooldown();
	// At most 1: equipping cooldown reduction only shortens the next cooldown, not the one that is running.
	return CurrentCooldown > 0.f ? FMath::Min(1.f, GetCooldownRemaining() / CurrentCooldown) : 0.f;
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
	const AHero* Hero = GetOwnerHero();
	const float ItemReduction = Hero ? Hero->GetStats().CooldownReduction : 0.f;
	return Cooldown * FMath::Max(0.2f, 1.f - CooldownReductionPerRank * GetBonusRanks()) * (1.f - ItemReduction);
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

bool UAbility::ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero || !Cast.Target || Cast.Intent == EBotIntent::Escape)
	{
		return false;
	}
	if (bIsUltimate)
	{
		// Not on a full-health hero who walks away from it, nor on one who is as good as dead. In trouble: always.
		const bool bWorthIt = Cast.TargetHealth > 0.12f && Cast.TargetHealth < 0.8f;
		if (Cast.Intent != EBotIntent::Fight || !(bWorthIt || Cast.MyHealth < 0.35f))
		{
			return false;
		}
	}
	OutAim = Cast.Target->GetActorLocation();
	return FVector::Dist2D(Hero->GetActorLocation(), OutAim) <= GetEffectiveRange();
}

FAbilityAimPreview UAbility::GetAimPreview(const FVector& AimTarget) const
{
	// Default: the range and where the ability would be aimed. Subclasses pick the shapes.
	FAbilityAimPreview Preview;
	Preview.RangeRadius = Range;
	Preview.PathEnd = ClampToRange(AimTarget);
	Preview.TargetCentre = Preview.PathEnd;
	return Preview;
}
