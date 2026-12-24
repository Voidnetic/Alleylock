#include "Abilities/DashAbility.h"
#include "Abilities/BotCast.h"
#include "Audio/SfxSubsystem.h"
#include "Animation/AnimMontage.h"
#include "Characters/Hero.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NavigationSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"
#include "VFX/AfterimageEffect.h"

bool UDashAbility::Activate(const FVector& AimTarget)
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || World->GetTimerManager().IsTimerActive(DashTimer))
	{
		return false;
	}

	const FVector Destination = ClampToRange(AimTarget);
	Hero->SetActorRotation(GetAimDirection(AimTarget).Rotation());
	if (bTeleport)
	{
		DashDuration = 0.f; // instant
		const FVector Start = Hero->GetActorLocation();
		const FVector StartVelocity = Hero->GetVelocity();
		const FTransform StartMesh = Hero->GetMesh()->GetComponentTransform();
		// TeleportTo nudges the hero out of walls; it fails if there's no room at all.
		if (!Hero->TeleportTo(Destination, Hero->GetActorRotation()))
		{
			return false;
		}
		SpawnTeleportTrail(Start, Hero->GetActorLocation());
		SpawnAfterimages(StartMesh, Hero->GetActorLocation() - Start);
		ContinueMoving(Start, StartVelocity);
		FinishDash();
		return true;
	}

	if (AController* Controller = Hero->GetController())
	{
		Controller->StopMovement();
	}

	// Slide from start to end over a short time, sweeping so walls and enemies stop us (our own minions don't).
	DashStart = Hero->GetActorLocation();
	DashEnd = Destination;
	DashStartTime = World->GetTimeSeconds();
	DashDuration = FVector::Dist(DashStart, DashEnd) / FMath::Max(1.f, DashSpeed);
	Hero->GetCharacterMovement()->StopMovementImmediately();
	IgnoreAllies();

	World->GetTimerManager().SetTimer(DashTimer, FTimerDelegate::CreateUObject(this, &UDashAbility::TickDash), 0.01f, true);
	return true;
}

void UDashAbility::TickDash()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World || !Hero->IsAlive())
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(DashTimer);
			RestoreAllies();
		}
		return;
	}

	const float Alpha = DashDuration > 0.f
		? FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - DashStartTime) / DashDuration), 0.f, 1.f)
		: 1.f;

	FHitResult Hit;
	Hero->SetActorLocation(FMath::Lerp(DashStart, DashEnd, Alpha), /*bSweep=*/true, &Hit);

	if (Alpha >= 1.f || Hit.bBlockingHit)
	{
		World->GetTimerManager().ClearTimer(DashTimer);
		RestoreAllies();
		FinishDash();
	}
}

void UDashAbility::IgnoreAllies()
{
	AHero* Hero = GetOwnerHero();
	GetWorld()->GetTimerManager().ClearTimer(RestoreAlliesTimer);
	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		AMobaCharacter* Ally = *It;
		if (Ally != Hero && Ally->IsAlive() && Ally->GetTeam() == Hero->GetTeam())
		{
			Hero->GetCapsuleComponent()->IgnoreActorWhenMoving(Ally, true);
			Ally->GetCapsuleComponent()->IgnoreActorWhenMoving(Hero, true);
			IgnoredAllies.AddUnique(Ally);
		}
	}
}

void UDashAbility::RestoreAllies()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return;
	}

	for (int32 Index = IgnoredAllies.Num() - 1; Index >= 0; --Index)
	{
		if (AMobaCharacter* Ally = IgnoredAllies[Index].Get())
		{
			const float TouchDistance = Hero->GetSimpleCollisionRadius() + Ally->GetSimpleCollisionRadius();
			if (Hero->IsAlive() && Ally->IsAlive()
				&& FVector::Dist2D(Hero->GetActorLocation(), Ally->GetActorLocation()) <= TouchDistance)
			{
				continue; // still inside each other: check again shortly
			}
			Hero->GetCapsuleComponent()->IgnoreActorWhenMoving(Ally, false);
			Ally->GetCapsuleComponent()->IgnoreActorWhenMoving(Hero, false);
		}
		IgnoredAllies.RemoveAtSwap(Index);
	}

	if (IgnoredAllies.IsEmpty())
	{
		World->GetTimerManager().ClearTimer(RestoreAlliesTimer);
	}
	else if (!World->GetTimerManager().IsTimerActive(RestoreAlliesTimer))
	{
		World->GetTimerManager().SetTimer(RestoreAlliesTimer, FTimerDelegate::CreateUObject(this, &UDashAbility::RestoreAllies), 0.1f, true);
	}
}

void UDashAbility::FinishDash()
{
	AHero* Hero = GetOwnerHero();
	if (Hero && ArrivalMontage && !bTeleport)
	{
		Hero->PlayAnimMontage(ArrivalMontage);
	}

	if (ArrivalHitDelay > 0.f && !bTeleport && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(ArrivalHitTimer, FTimerDelegate::CreateUObject(this, &UDashAbility::HitOnArrival), ArrivalHitDelay, false);
	}
	else
	{
		HitOnArrival();
	}
}

void UDashAbility::HitOnArrival()
{
	AHero* Hero = GetOwnerHero();
	if (!Hero || ArrivalRadius <= 0.f || (ArrivalHitDelay > 0.f && !Hero->CanAct()))
	{
		return; // no hit on this dash, or killed or stunned before the blade came down
	}

	const FVector Center = Hero->GetActorLocation();
	USfxSubsystem::Play(Hero, ImpactSound, Center);
	for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, Center, ArrivalRadius))
	{
		HitTarget(Enemy);
	}
	if (ImpactEffect)
	{
		SpawnImpactEffect(Center, ArrivalRadius);
	}
	else
	{
		DrawDebugCircle(GetWorld(), Center, ArrivalRadius, 32, FColor::Orange, false, 0.4f, 0, 3.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	}
}

void UDashAbility::ContinueMoving(const FVector& Start, const FVector& StartVelocity) const
{
	AHero* Hero = GetOwnerHero();
	UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	Movement->Velocity = StartVelocity; // keep running at the same speed

	AController* Controller = Hero->GetController();
	const UPathFollowingComponent* PathFollowing = Controller ? Controller->FindComponentByClass<UPathFollowingComponent>() : nullptr;
	if (!PathFollowing || PathFollowing->GetStatus() != EPathFollowingStatus::Moving)
	{
		return; // standing still, or walking with a stick / WASD: nothing to pick up again
	}

	const FVector End = Hero->GetActorLocation();
	const FVector Goal = PathFollowing->GetPathDestination();
	const FVector FlatGoal(Goal.X, Goal.Y, End.Z);
	const FVector FlatStart(Start.X, Start.Y, End.Z);
	if (FMath::PointDistToSegment(FlatGoal, FlatStart, End) <= PassedGoalDistance)
	{
		Controller->StopMovement(); // blinked onto or past the goal: don't run back to it
		return;
	}

	// The old path starts from where we were, so ask for a new one from here to the same place.
	Movement->Velocity = (FlatGoal - End).GetSafeNormal() * StartVelocity.Size2D();
	UAIBlueprintHelperLibrary::SimpleMoveToLocation(Controller, Goal);
}

void UDashAbility::SpawnAfterimages(const FTransform& StartMesh, const FVector& Travel) const
{
	const AHero* Hero = GetOwnerHero();
	for (int32 Index = 0; AfterimageClass && Index < AfterimageCount; ++Index)
	{
		// Evenly spaced from the start; the ones nearer the landing spot last longer, so the trail closes up on the hero.
		const float Along = static_cast<float>(Index) / AfterimageCount;
		FTransform Transform = StartMesh;
		Transform.AddToTranslation(Travel * Along);
		AAfterimageEffect::SpawnFrom(AfterimageClass, Hero->GetMesh(), Transform, EffectColour,
			AfterimageDuration * FMath::Lerp(0.6f, 1.f, Along));
	}
}

void UDashAbility::SpawnTeleportTrail(const FVector& Start, const FVector& End) const
{
	AHero* Hero = GetOwnerHero();
	const FVector Path = FVector(End.X - Start.X, End.Y - Start.Y, 0.f);
	if (!TeleportTrailEffect || !Hero || Path.IsNearlyZero())
	{
		return;
	}

	// On the ground under the start point, pointing at the landing spot.
	const FVector Ground = Start - FVector(0.f, 0.f, Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), TeleportTrailEffect, Ground, Path.Rotation()))
	{
		Effect->SetVariableLinearColor(TEXT("Colour"), EffectColour);
		Effect->SetVariableFloat(TEXT("Radius"), Path.Size());
	}
}

FAbilityAimPreview UDashAbility::GetAimPreview(const FVector& AimTarget) const
{
	// Range and landing point from the base class, plus the way there and the circle hit on landing.
	FAbilityAimPreview Preview = Super::GetAimPreview(AimTarget);
	const AHero* Hero = GetOwnerHero();
	const float BodyRadius = Hero ? Hero->GetCapsuleComponent()->GetScaledCapsuleRadius() : 0.f;
	Preview.PathStyle = bTeleport ? EAimPathStyle::Blink : EAimPathStyle::Dash;
	Preview.PathHalfWidth = BodyRadius;
	const bool bHitsOnLanding = ArrivalRadius > 0.f;
	Preview.TargetStyle = bHitsOnLanding ? EAimTargetStyle::Area : EAimTargetStyle::Landing;
	Preview.TargetRadius = bHitsOnLanding ? ArrivalRadius : BodyRadius;
	return Preview;
}

bool UDashAbility::ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const
{
	const AHero* Hero = GetOwnerHero();
	if (!Hero || !Cast.Target)
	{
		return false;
	}
	const FVector From = Hero->GetActorLocation();
	const float Distance = FVector::Dist2D(From, Cast.Target->GetActorLocation());

	if (Cast.Intent == EBotIntent::Escape)
	{
		// Away along the escape route, if there is floor to land on and somebody close enough to run from.
		OutAim = From + (Cast.EscapeTo - From).GetSafeNormal2D() * Range;
		const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		FNavLocation Floor;
		return Distance < 700.f && NavSystem && NavSystem->ProjectPointToNavigation(OutAim, Floor, FVector(60.f, 60.f, 300.f));
	}
	if (Cast.Intent != EBotIntent::Fight || !Cast.bMayDashIn)
	{
		return false;
	}
	if (ArrivalRadius <= 0.f)
	{
		// Pure movement (Blink) is kept for escaping, except to catch someone who is nearly dead.
		OutAim = Cast.Target->GetActorLocation();
		return Cast.TargetHealth < 0.25f && Cast.MyHealth > 0.5f && Distance > Hero->GetStats().AttackRange + 50.f
			&& Distance < Hero->GetStats().AttackRange + Range;
	}
	OutAim = FBotCast::Predict(*Cast.Target, bTeleport ? 0.f : Distance / FMath::Max(1.f, DashSpeed));
	return FVector::Dist2D(From, OutAim) <= Range + ArrivalRadius * 0.7f
		&& !Cast.IsWayBlocked(From, OutAim, Hero->GetSimpleCollisionRadius()); // enemies on the way stop a dash
}
