#include "Characters/Minions/Camps/CampMinionAIController.h"
#include "Characters/Minions/Camps/NeutralCamp.h"
#include "Characters/Minions/Minion.h"
#include "Navigation/PathFollowingComponent.h"

ACampMinionAIController::ACampMinionAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ACampMinionAIController::SetCamp(ANeutralCamp* InCamp, const FVector& HomeSpot, const FRotator& HomeFacing)
{
	Camp = InCamp;
	Home = HomeSpot;
	Facing = HomeFacing;
}

void ACampMinionAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AMinion* MyMinion = Cast<AMinion>(GetPawn());
	if (bAtHome && MyMinion && MyMinion->CanAct() && GetMinionState() == EMinionState::Idle)
	{
		MyMinion->SetActorRotation(FMath::RInterpConstantTo(MyMinion->GetActorRotation(), Facing, DeltaSeconds, HomeTurnSpeed));
	}
}

AActor* ACampMinionAIController::ChooseTarget(AMinion* MyMinion) const
{
	return Camp.IsValid() ? Camp->ChooseTargetFor(*MyMinion, GetTarget()) : nullptr;
}

void ACampMinionAIController::ActWithoutTarget(AMinion* MyMinion)
{
	bAtHome = !Camp.IsValid() || FVector::Dist2D(MyMinion->GetActorLocation(), Home) <= HomeTolerance;
	if (bAtHome)
	{
		Halt();
		State = EMinionState::Idle;
		return;
	}

	State = EMinionState::Returning;
	const bool bAlreadyWalkingHome = !MoveGoal.IsValid() && GetMoveStatus() == EPathFollowingStatus::Moving
		&& FVector::Dist2D(GetPathFollowingComponent()->GetPathDestination(), Home) <= HomeTolerance;
	if (!bAlreadyWalkingHome)
	{
		MoveGoal.Reset(); // no longer following an actor
		MoveToLocation(Home, /*AcceptanceRadius=*/HomeTolerance * 0.5f, /*bStopOnOverlap=*/false, /*bUsePathfinding=*/true,
			/*bProjectDestinationToNavigation=*/true, /*bCanStrafe=*/false);
	}
}
