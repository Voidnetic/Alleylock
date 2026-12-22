#include "Abilities/StatusAbility.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotify_TeamEffect.h"
#include "Characters/Hero.h"
#include "Characters/MobaCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "VFX/AimPreviewSubsystem.h"
#include "VFX/TeamVisibleEffect.h"

UStatusAbility::UStatusAbility()
{
	bApplyStatus = true;
}

float UStatusAbility::GetReach() const
{
	const AHero* Hero = GetOwnerHero();
	return Hero ? Range + Hero->GetCapsuleComponent()->GetScaledCapsuleRadius() : Range;
}

AMobaCharacter* UStatusAbility::FindTarget(const FVector& AimTarget) const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return nullptr;
	}

	// Prefer the enemy closest to where you aimed, as long as it's in range.
	const float Reach = GetReach();
	AMobaCharacter* Target = MobaQuery::FindNearestEnemy<AMobaCharacter>(Hero, AimTarget, AimSnapRadius);
	if (!Target || FVector::Dist2D(Hero->GetActorLocation(), Target->GetActorLocation()) > Reach)
	{
		Target = MobaQuery::FindNearestEnemy<AMobaCharacter>(Hero, Hero->GetActorLocation(), Reach);
	}
	return Target;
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
			if (UAimPreviewSubsystem* Preview = GetWorld()->GetSubsystem<UAimPreviewSubsystem>())
			{
				Preview->ShowWarning(*Hero, *this, GetAimPreview(AimTarget), 0.5f, /*bFollowHero=*/true);
			}
		}
		return true;
	}

	AMobaCharacter* Target = FindTarget(AimTarget);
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
	FAbilityAimPreview Preview;
	const AHero* Hero = GetOwnerHero();
	if (!Hero)
	{
		return Preview;
	}

	if (bTargetSelf)
	{
		// Buffs and shields on yourself: a ring around the hero...
		Preview.TargetStyle = EAimTargetStyle::Aura;
		Preview.TargetCentre = Hero->GetActorLocation();

		// ...or, if the montage leaves a cloud behind (Smoke Veil), how big that cloud is.
		if (const UAnimMontage* Montage = Hero->GetAbilityMontage(this))
		{
			for (const FAnimNotifyEvent& Event : Montage->Notifies)
			{
				if (const UAnimNotify_TeamEffect* Cloud = Cast<UAnimNotify_TeamEffect>(Event.Notify))
				{
					Preview.TargetRadius = FMath::Max(Preview.TargetRadius, Cloud->Radius);
				}
			}
		}
		return Preview;
	}

	// On an enemy: the range, plus the one that would be hit (nothing if nobody is close enough).
	Preview.RangeRadius = GetReach();
	if (const AMobaCharacter* Target = FindTarget(AimTarget))
	{
		Preview.TargetStyle = EAimTargetStyle::LockOn;
		Preview.TargetCentre = Target->GetActorLocation();
		Preview.TargetRadius = Target->GetCapsuleComponent()->GetScaledCapsuleRadius();
	}
	return Preview;
}
