#include "Abilities/AreaAbility.h"
#include "Abilities/BotCast.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Components/CapsuleComponent.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "VFX/AimPreviewSubsystem.h"
#include "VFX/RockEruption.h"

bool UAreaAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return false;
	}

	// Delayed hits first show where they will land, to everybody, so they can be dodged.
	UAimPreviewSubsystem* Preview = World->GetSubsystem<UAimPreviewSubsystem>();
	if (Delay > 0.f && Preview)
	{
		Preview->ShowWarning(*Hero, *this, GetAimPreview(AimTarget), Delay);
	}

	if (bLine)
	{
		// The line is fixed at the cast: it stays where it was aimed even if the enemy moves.
		LineStart = Hero->GetActorLocation();
		LineDirection = GetAimDirection(AimTarget);
		Hero->SetActorRotation(LineDirection.Rotation());
		World->GetTimerManager().ClearTimer(LineTimer);

		if (Delay > 0.f)
		{
			World->GetTimerManager().SetTimer(LineTimer, this, &UAreaAbility::StartLine, Delay, false);
		}
		else
		{
			StartLine();
		}
		return true;
	}

	const FVector Center = bCenteredOnSelf ? Hero->GetActorLocation() : ClampToRange(AimTarget);
	if (!bCenteredOnSelf)
	{
		Hero->SetActorRotation(GetAimDirection(AimTarget).Rotation());
	}

	if (Delay > 0.f)
	{
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &UAreaAbility::Detonate, Center), Delay, false);
	}
	else
	{
		Detonate(Center);
	}
	return true;
}

void UAreaAbility::Detonate(FVector Center)
{
	AHero* Hero = GetOwnerHero();
	// A hit that belongs to the animation (a kick) doesn't land if the hero died during the wind-up.
	if (!Hero || (bEffectsInMontage && !Hero->IsAlive()))
	{
		return;
	}

	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, Center, Radius))
	{
		HitTarget(Enemy);
	}

	USfxSubsystem::Play(Hero, ImpactSound, Center);
	PlayHitEffects(Center); // virtual: subclasses can show something else
}

void UAreaAbility::PlayHitEffects(const FVector& Center)
{
	if (RockClass)
	{
		for (int32 Index = 0; Index < RingRockCount; ++Index)
		{
			const FVector Outward = FRotator(0.f, 360.f * Index / RingRockCount, 0.f).Vector();
			SpawnRock(Center + Outward * Radius * RingRadiusShare, Outward);
		}
	}

	if (bEffectsInMontage)
	{
		// The montage's effect notify plays the visuals in time with the animation.
	}
	else if (ImpactEffect)
	{
		SpawnImpactEffect(Center, Radius);
	}
	else if (!RockClass)
	{
		// No effect set (heroes still on placeholders): show the hit area.
		DrawDebugCircle(GetWorld(), Center, Radius, 32, FColor::Red, false, 0.4f, 0, 4.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	}
}

void UAreaAbility::StartLine()
{
	LineStepsDone = 0;
	LineHits.Reset();
	USfxSubsystem::Play(GetOwnerHero(), ImpactSound, LineStart);
	HitNextLineStep();

	UWorld* World = GetWorld();
	if (World && LineStepsDone < LineSteps)
	{
		World->GetTimerManager().SetTimer(LineTimer, this, &UAreaAbility::HitNextLineStep, FMath::Max(0.01f, LineStepInterval), true);
	}
}

void UAreaAbility::HitNextLineStep()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return;
	}

	// The stretch of the line this step covers.
	const float StepLength = LineLength / FMath::Max(1, LineSteps);
	const FVector From = LineStart + LineDirection * StepLength * LineStepsDone;
	const FVector To = From + LineDirection * StepLength;
	++LineStepsDone;
	if (LineStepsDone >= LineSteps)
	{
		World->GetTimerManager().ClearTimer(LineTimer);
	}

	const FVector Middle = (From + To) * 0.5f;
	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, Middle, (StepLength + LineWidth) * 0.5f))
	{
		// Flat distance to the stretch, so height differences do not matter.
		FVector Location = Enemy->GetActorLocation();
		Location.Z = LineStart.Z;
		if (FMath::PointDistToSegment(Location, From, To) <= LineWidth * 0.5f && !LineHits.Contains(Enemy))
		{
			LineHits.Add(Enemy);
			HitTarget(Enemy);
		}
	}

	SpawnRock(Middle, LineDirection);
	USfxSubsystem::Play(Hero, StepSound, Middle);
}

void UAreaAbility::SpawnRock(const FVector& Location, const FVector& Facing, float SizeShare, float ExtraHold) const
{
	const AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !RockClass)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ARockEruption* Rock = World->SpawnActor<ARockEruption>(RockClass, FindGround(Location), Facing.Rotation(), Params))
	{
		Rock->Erupt(RockScale * SizeShare, ExtraHold);
	}
}

FVector UAreaAbility::FindGround(const FVector& Location) const
{
	const AHero* Hero = GetOwnerHero();
	const UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return Location;
	}

	const float HalfHeight = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FVector Ground = Location - FVector(0.f, 0.f, HalfHeight);
	FHitResult Hit;
	if (World->LineTraceSingleByObjectType(Hit, Location, Location - FVector(0.f, 0.f, HalfHeight * 3.f),
		FCollisionObjectQueryParams(ECC_WorldStatic)) && !Hit.bStartPenetrating)
	{
		Ground.Z = Hit.ImpactPoint.Z;
	}
	return Ground;
}

FAbilityAimPreview UAreaAbility::GetAimPreview(const FVector& AimTarget) const
{
	FAbilityAimPreview Preview;
	if (bLine)
	{
		// Always the full length, whichever way it is aimed.
		if (const AHero* Hero = GetOwnerHero())
		{
			Preview.PathStyle = EAimPathStyle::Lane;
			Preview.PathHalfWidth = LineWidth * 0.5f;
			Preview.PathEnd = Hero->GetActorLocation() + GetAimDirection(AimTarget) * LineLength;
		}
		return Preview;
	}
	if (bCenteredOnSelf)
	{
		// Hits around the hero: only that circle matters.
		if (const AHero* Hero = GetOwnerHero())
		{
			Preview.TargetStyle = EAimTargetStyle::Area;
			Preview.TargetCentre = Hero->GetActorLocation();
			Preview.TargetRadius = Radius;
		}
		return Preview;
	}

	Preview = Super::GetAimPreview(AimTarget);
	Preview.TargetStyle = EAimTargetStyle::Area;
	Preview.TargetRadius = Radius;
	return Preview;
}

bool UAreaAbility::ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero || !Cast.Target)
	{
		return false;
	}
	const FVector From = Hero->GetActorLocation();
	const bool bAroundSelf = bCenteredOnSelf && !bLine;
	const FVector WillBe = FBotCast::Predict(*Cast.Target, FMath::Max(Delay, 0.2f));

	if (Cast.Intent == EBotIntent::Escape)
	{
		// Slow or stun whoever is right behind.
		OutAim = bAroundSelf ? From : WillBe;
		return !bIsUltimate && bApplyStatus && FVector::Dist2D(From, WillBe) <= GetEffectiveRange() * (bAroundSelf ? 0.8f : 0.5f);
	}
	if (!Super::ChooseBotAim(Cast, OutAim))
	{
		return false;
	}
	if (Cast.Intent == EBotIntent::Farm)
	{
		// A structure is worth it by itself, minions only two or more at a time.
		OutAim = bAroundSelf ? From : Cast.Target->GetActorLocation();
		return Cast.bTargetIsStructure || Cast.CountMinions(OutAim, bLine ? LineWidth * 0.5f : Radius * 0.9f) >= 2;
	}
	// The hero has to be inside when it lands, not only now.
	OutAim = WillBe;
	return FVector::Dist2D(From, WillBe) <= GetEffectiveRange() * (bAroundSelf ? 0.9f : 1.f);
}
