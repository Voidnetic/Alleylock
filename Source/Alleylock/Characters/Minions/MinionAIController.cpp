#include "Characters/Minions/MinionAIController.h"
#include "Characters/Minions/Minion.h"
#include "Game/MobaGameMode.h"
#include "Navigation/PathFollowingComponent.h"
#include "Structures/Structure.h"
#include "TimerManager.h"

AMinionAIController::AMinionAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void AMinionAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	Minion = Cast<AMinion>(InPawn);
	// Small random offset so a whole wave doesn't think on the same frame.
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &AMinionAIController::Think, ThinkInterval, /*bLoop=*/true,
		FMath::FRandRange(0.f, ThinkInterval));
}

void AMinionAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Minion.Reset();
	CurrentGoal.Reset();
	Super::OnUnPossess();
}

void AMinionAIController::Think()
{
	AMinion* MyMinion = Minion.Get();
	if (!MyMinion || !MyMinion->IsAlive())
	{
		return;
	}

	// Stand still outside a match (hero select, or once someone has won).
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && !GameMode->IsMatchInProgress())
	{
		StopMovement();
		CurrentGoal.Reset();
		return;
	}

	if (!MyMinion->CanAct()) // stunned
	{
		CurrentGoal.Reset(); // re-issue the move once the stun ends
		return;
	}

	AStructure* Goal = MyMinion->GetLaneGoal();
	if (!Goal)
	{
		StopMovement();
		CurrentGoal.Reset();
		return;
	}

	// Already heading there: let it walk.
	if (Goal == CurrentGoal.Get() && GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}

	// Acceptance radius is measured from the goal's edge (its blocker), like a hero's attack range.
	const EPathFollowingRequestResult::Type Result = MoveToActor(Goal, MyMinion->GetStopDistance(),
		/*bStopOnOverlap=*/true, /*bUsePathfinding=*/true, /*bCanStrafe=*/false);
	CurrentGoal = Result == EPathFollowingRequestResult::Failed ? nullptr : Goal;
}
