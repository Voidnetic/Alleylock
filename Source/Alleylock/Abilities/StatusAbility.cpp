#include "Abilities/StatusAbility.h"
#include "Characters/Hero.h"
#include "Characters/MobaCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "VFX/TeamVisibleEffect.h"

UStatusAbility::UStatusAbility()
{
	bApplyStatus = true;
}

bool UStatusAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return false;
	}

	if (bTargetSelf)
	{
		Hero->ApplyStatus(GetScaledStatus(), Hero);
		if (!CastEffect && !bEffectsInMontage) // the cast effect (an aura) replaces this placeholder
		{
			DrawDebugCylinder(GetWorld(), Hero->GetActorLocation() - FVector(0, 0, 90), Hero->GetActorLocation() + FVector(0, 0, 90),
				60.f, 16, FColor::Green, false, 0.5f);
		}
		return true;
	}

	// Prefer the enemy closest to where you aimed, as long as it's in range.
	const float Reach = Range + Hero->GetCapsuleComponent()->GetScaledCapsuleRadius();
	AMobaCharacter* Target = MobaQuery::FindNearestEnemy<AMobaCharacter>(Hero, AimTarget, AimSnapRadius);
	if (!Target || FVector::Dist2D(Hero->GetActorLocation(), Target->GetActorLocation()) > Reach)
	{
		Target = MobaQuery::FindNearestEnemy<AMobaCharacter>(Hero, Hero->GetActorLocation(), Reach);
	}
	if (!Target)
	{
		return false;
	}

	Hero->SetActorRotation((Target->GetActorLocation() - Hero->GetActorLocation()).GetSafeNormal2D().Rotation());
	HitTarget(Target);
	if (TargetMarkEffect)
	{
		// Float the mark over the target's head, sized to the target.
		const float HalfHeight = Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const float MarkSize = 2.f * HalfHeight * TargetMarkSizeRatio;
		const FVector MarkLocation = Target->GetActorLocation() + FVector(0.f, 0.f, HalfHeight + TargetMarkHeadGap + MarkSize * 0.5f);
		if (ATeamVisibleEffect* Mark = ATeamVisibleEffect::Spawn(GetWorld(), Hero->GetTeam(), TargetMarkEffect, nullptr,
			FTransform(MarkLocation), GetScaledStatus().Duration, TargetMarkDelay, Target, /*FadeOutTime=*/0.f))
		{
			Mark->SetFloatParameter(TEXT("User.Size"), MarkSize);
		}
	}
	if (ImpactEffect)
	{
		SpawnImpactEffect(Target->GetActorLocation(), 80.f);
	}
	else if (!bEffectsInMontage)
	{
		DrawDebugLine(GetWorld(), Hero->GetActorLocation(), Target->GetActorLocation(), FColor::Purple, false, 0.5f, 0, 3.f);
	}
	return true;
}

FAbilityAimPreview UStatusAbility::GetAimPreview(const FVector& AimTarget) const
{
	if (bTargetSelf)
	{
		// Buffs and shields on yourself: just a ring around the hero.
		FAbilityAimPreview Preview;
		if (const AHero* Hero = GetOwnerHero())
		{
			Preview.TargetCentre = Hero->GetActorLocation();
			Preview.TargetRadius = 80.f;
		}
		return Preview;
	}

	// On an enemy: the range, plus the circle it searches for a target in.
	FAbilityAimPreview Preview = Super::GetAimPreview(AimTarget);
	Preview.TargetCentre = Preview.AimLineEnd;
	Preview.TargetRadius = AimSnapRadius;
	return Preview;
}
