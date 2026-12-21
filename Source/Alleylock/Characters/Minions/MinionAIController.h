#pragma once

#include "CoreMinimal.h"
#include "DetourCrowdAIController.h"
#include "MinionAIController.generated.h"

class AMinion;

/** What a minion is doing right now. */
UENUM(BlueprintType)
enum class EMinionState : uint8
{
	Idle,       // outside a match, stunned, or nothing left to attack
	Marching,   // no enemy near: walking to the enemy's active structure
	Chasing,    // has a target but it is out of range: walking to it
	Attacking   // target in range: standing still and shooting
};

/**
 * The brain of every minion. Every ThinkInterval it:
 *   1. picks a target within the minion's aggro range, in priority order:
 *      enemy minions, then enemy heroes, then the enemy's active structure.
 *      It keeps a hero or minion target until it dies or leaves aggro range,
 *      but drops a structure as soon as a unit shows up.
 *   2. walks to it until in attack range, then stands still and calls
 *      AMinion::TryAttack() (which shoots at the minion's attack speed);
 *   3. with no target, walks on toward the enemy's active structure.
 * It stands still outside a match (hero select, after the win).
 *
 * Uses Unreal's crowd avoidance (ADetourCrowdAIController) so a wave walks
 * around its own teammates instead of pushing into them.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Derives from Unreal's AI controller and
 *      overrides OnPossess()/OnUnPossess(); the minion only talks to "its controller".
 * OOP: STATE MACHINE. Think() works out one EMinionState and acts on it.
 */
UCLASS()
class ALLEYLOCK_API AMinionAIController : public ADetourCrowdAIController
{
	GENERATED_BODY()

public:
	AMinionAIController(const FObjectInitializer& ObjectInitializer);

	EMinionState GetMinionState() const { return State; }

	/** What it is attacking or chasing (null while marching). */
	AActor* GetTarget() const { return Target.Get(); }

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Seconds between decisions. Lower = shots land closer to the exact attack speed. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion AI", meta = (ClampMin = "0.05"))
	float ThinkInterval = 0.1f;

	/** Extra gap (cm) past a structure's hit box when picking a walkable spot to march to. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion AI", meta = (ClampMin = "0"))
	float GoalSearchPadding = 50.f;

	/** How far (cm) around that spot to look for walkable ground. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion AI")
	FVector GoalSearchExtent = FVector(300.f, 300.f, 500.f);

private:
	void Think();

	/** Keeps the current target if still worth it, otherwise picks a new one by priority. Null if nothing is near. */
	AActor* ChooseTarget(AMinion* MyMinion) const;

	/** True if Candidate is still a fair target: a living enemy within aggro range (or attack range + leeway). */
	bool IsStillValidTarget(const AMinion* MyMinion, const AActor* Candidate) const;

	/** Walks to Goal until within the minion's stop distance of its edge. Doesn't re-issue an identical order. */
	void MoveTowards(AActor* Goal, const AMinion* MyMinion);

	/** A walkable spot just outside Goal's footprint, on the minion's side (for structures, whose centre is off the nav mesh). */
	FVector GetReachablePointNear(const AActor* Goal, const AMinion* MyMinion) const;

	void Halt();

	TWeakObjectPtr<AMinion> Minion;

	TWeakObjectPtr<AActor> Target;

	/** The actor the current move order is heading for. */
	TWeakObjectPtr<AActor> MoveGoal;

	EMinionState State = EMinionState::Idle;

	FTimerHandle ThinkTimer;

	/** So a failed move is reported once per minion, not every think. */
	bool bReportedMoveFailure = false;
};
