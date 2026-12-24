#include "Characters/Minions/MinionAIController.h"
#include "Characters/Hero.h"
#include "Characters/Minions/Minion.h"
#include "Core/MobaQuery.h"
#include "Alleylock.h"
#include "Game/MobaGameMode.h"
#include "NavigationSystem.h"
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
	// Random first delay so a whole wave doesn't think on the same frame.
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &AMinionAIController::Think, ThinkInterval, /*bLoop=*/true,
		FMath::FRandRange(0.f, ThinkInterval));
}

void AMinionAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Minion.Reset();
	Target.Reset();
	MoveGoal.Reset();
	Super::OnUnPossess();
}

void AMinionAIController::Halt()
{
	if (MoveGoal.IsValid() || GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		StopMovement();
	}
	MoveGoal.Reset();
}

void AMinionAIController::MoveTowards(AActor* Goal, const AMinion* MyMinion)
{
	// Already heading there: let it walk (a moving target is followed automatically).
	if (Goal == MoveGoal.Get() && GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}
	// Acceptance radius is measured from the goal's edge (capsule, or a structure's hit box), like attack range.
	EPathFollowingRequestResult::Type Result = MoveToActor(Goal, MyMinion->GetStopDistance(),
		/*bStopOnOverlap=*/true, /*bUsePathfinding=*/true, /*bCanStrafe=*/false);

	// A structure's hit box cuts a hole in the nav mesh, so its centre can be too far from walkable ground
	// for the path search to find. Then walk to the nearest walkable spot on our side of it instead;
	// Think() stops the minion as soon as it is in attack range.
	const AStructure* GoalStructure = Cast<AStructure>(Goal);
	if (Result == EPathFollowingRequestResult::Failed && GoalStructure)
	{
		const FVector Approach = GoalStructure->GetApproachPoint(MyMinion->GetActorLocation(), MyMinion->GetSimpleCollisionRadius());
		Result = MoveToLocation(Approach, /*AcceptanceRadius=*/10.f,
			/*bStopOnOverlap=*/true, /*bUsePathfinding=*/true, /*bProjectDestinationToNavigation=*/false,
			/*bCanStrafe=*/false);
	}
	MoveGoal = Result == EPathFollowingRequestResult::RequestSuccessful ? Goal : nullptr;

	// Usually means there is no nav mesh under the minion or the goal: rebuild paths (Build > Build Paths).
	if (Result == EPathFollowingRequestResult::Failed && !bReportedMoveFailure)
	{
		bReportedMoveFailure = true;
		const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		FNavLocation Unused;
		const bool bOnNavMesh = NavSystem && NavSystem->ProjectPointToNavigation(MyMinion->GetActorLocation(), Unused);
		UE_LOG(LogAlleylock, Warning, TEXT("%s can't move to %s: no path (nav data: %s, minion on nav mesh: %s)"),
			*MyMinion->GetName(), *GetNameSafe(Goal),
			NavSystem && NavSystem->GetDefaultNavDataInstance() ? TEXT("yes") : TEXT("no"),
			bOnNavMesh ? TEXT("yes") : TEXT("no"));
	}
}

bool AMinionAIController::IsWorthFighting(const AMinion& MyMinion, const AMinion& Other)
{
	if (Other.GetTeam() != ETeam::Camp)
	{
		return true;
	}
	const AMinionAIController* Brain = Cast<AMinionAIController>(Other.GetController());
	const AActor* ItsTarget = Brain ? Brain->GetTarget() : nullptr;
	return ItsTarget && IDamageable::GetTeamOf(ItsTarget) == MyMinion.GetTeam();
}

bool AMinionAIController::IsStillValidTarget(const AMinion* MyMinion, const AActor* Candidate) const
{
	if (!MobaQuery::CanTarget(MyMinion, Candidate))
	{
		return false;
	}
	// A structure is only worth shooting while it can take damage (the front one).
	if (const AStructure* Structure = Cast<AStructure>(Candidate))
	{
		return Structure->IsActive();
	}
	// A camp minion that went home (or turned to someone else) is left alone.
	const AMinion* OtherMinion = Cast<AMinion>(Candidate);
	if (OtherMinion && !IsWorthFighting(*MyMinion, *OtherMinion))
	{
		return false;
	}
	const float DistSq = FVector::DistSquared2D(MyMinion->GetActorLocation(), Candidate->GetActorLocation());
	return DistSq <= FMath::Square(MyMinion->GetAggroRange()) || MyMinion->IsInAttackRange(Candidate);
}

AActor* AMinionAIController::ChooseTarget(AMinion* MyMinion) const
{
	AActor* Current = Target.Get();
	const bool bCurrentIsUnit = Current && !Current->IsA<AStructure>();

	// Stick with a hero or minion until it dies or gets away.
	if (bCurrentIsUnit && IsStillValidTarget(MyMinion, Current))
	{
		return Current;
	}

	const FVector Here = MyMinion->GetActorLocation();
	const float Aggro = MyMinion->GetAggroRange();

	// 1) The other team's minions.
	if (AMinion* EnemyMinion = MobaQuery::FindNearestEnemy<AMinion>(MyMinion, Here, Aggro,
		[](const AMinion& Other) { return Other.GetTeam() != ETeam::Camp; }))
	{
		return EnemyMinion;
	}

	// 2) Enemy heroes.
	if (AHero* EnemyHero = MobaQuery::FindNearestEnemy<AHero>(MyMinion, Here, Aggro))
	{
		return EnemyHero;
	}

	// 3) Camp minions, but only ones attacking this side.
	if (AMinion* CampMinion = MobaQuery::FindNearestEnemy<AMinion>(MyMinion, Here, Aggro,
		[MyMinion](const AMinion& Other) { return Other.GetTeam() == ETeam::Camp && IsWorthFighting(*MyMinion, Other); }))
	{
		return CampMinion;
	}

	// 4) The enemy's active structure, once it is close (measured to its edge, since it is big).
	AStructure* Goal = MyMinion->GetLaneGoal();
	if (Goal && IsStillValidTarget(MyMinion, Goal) && MyMinion->GetEdgeDistanceTo(Goal) <= Aggro)
	{
		return Goal;
	}
	return nullptr;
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
		Halt();
		Target.Reset();
		State = EMinionState::Idle;
		return;
	}

	// Stunned: the stun already stopped it; keep the target for when it wakes up.
	if (!MyMinion->CanAct())
	{
		MoveGoal.Reset();
		State = EMinionState::Idle;
		return;
	}

	AActor* NewTarget = ChooseTarget(MyMinion);
	Target = NewTarget;

	if (NewTarget)
	{
		// Leeway once already shooting, so it doesn't stop-start when the target shuffles at the edge.
		const float Leeway = State == EMinionState::Attacking ? MyMinion->GetAttackRangeLeeway() : 0.f;
		if (MyMinion->IsInAttackRange(NewTarget, Leeway))
		{
			Halt();
			State = EMinionState::Attacking;
			MyMinion->TryAttack(NewTarget);
		}
		else
		{
			State = EMinionState::Chasing;
			MoveTowards(NewTarget, MyMinion);
		}
		return;
	}

	ActWithoutTarget(MyMinion);
}

void AMinionAIController::ActWithoutTarget(AMinion* MyMinion)
{
	if (AStructure* Goal = MyMinion->GetLaneGoal())
	{
		State = EMinionState::Marching;
		MoveTowards(Goal, MyMinion);
	}
	else
	{
		Halt();
		State = EMinionState::Idle;
	}
}
