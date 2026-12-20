#pragma once

#include "CoreMinimal.h"
#include "DetourCrowdAIController.h"
#include "MinionAIController.generated.h"

class AMinion;
class AStructure;

/**
 * The brain of every minion. For now it only walks: every ThinkInterval it
 * looks up the enemy team's active structure and walks to just inside the
 * minion's attack range of it. When that tower falls the next one becomes
 * active and the minion carries on to it. It stands still outside a match
 * (hero select, after the win). Picking targets and shooting come next.
 *
 * Uses Unreal's crowd avoidance (ADetourCrowdAIController) so a wave walks
 * around its own teammates instead of pushing into them.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Derives from Unreal's AI controller and
 * overrides OnPossess()/OnUnPossess(); the minion only talks to "its controller".
 */
UCLASS()
class ALLEYLOCK_API AMinionAIController : public ADetourCrowdAIController
{
	GENERATED_BODY()

public:
	AMinionAIController(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Seconds between decisions. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion AI", meta = (ClampMin = "0.05"))
	float ThinkInterval = 0.25f;

private:
	void Think();

	/** The minion this controller drives. */
	TWeakObjectPtr<AMinion> Minion;

	/** The structure the current move order is heading for. */
	TWeakObjectPtr<AStructure> CurrentGoal;

	FTimerHandle ThinkTimer;
};
