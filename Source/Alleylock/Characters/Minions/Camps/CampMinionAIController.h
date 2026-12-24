#pragma once

#include "CoreMinimal.h"
#include "Characters/Minions/MinionAIController.h"
#include "CampMinionAIController.generated.h"

class ANeutralCamp;

/**
 * The brain of a minion that lives in an ANeutralCamp. It chases, shoots and
 * handles stuns exactly like a lane minion, but asks its camp who to attack,
 * and with nobody to fight it walks back to its own spot in the camp instead
 * of marching down the lane.
 *
 * OOP: POLYMORPHISM. The base class's Think() calls the virtual ChooseTarget()
 *      and ActWithoutTarget(); only those two differ, so ASmallMinion and
 *      ABigMinion work in a camp without a line of change.
 */
UCLASS()
class ALLEYLOCK_API ACampMinionAIController : public AMinionAIController
{
	GENERATED_BODY()

public:
	ACampMinionAIController(const FObjectInitializer& ObjectInitializer);

	virtual void Tick(float DeltaSeconds) override;

	/** Tells it where it lives. HomeSpot is on the floor. */
	void SetCamp(ANeutralCamp* InCamp, const FVector& HomeSpot, const FRotator& HomeFacing);

protected:
	virtual AActor* ChooseTarget(AMinion* MyMinion) const override;
	virtual void ActWithoutTarget(AMinion* MyMinion) override;

	/** Close enough to its spot to count as home (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion AI", meta = (ClampMin = "1"))
	float HomeTolerance = 60.f;

	/** How fast it turns back to face the way it stood, once home (degrees per second). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion AI", meta = (ClampMin = "1"))
	float HomeTurnSpeed = 240.f;

private:
	TWeakObjectPtr<ANeutralCamp> Camp;
	FVector Home = FVector::ZeroVector;
	FRotator Facing = FRotator::ZeroRotator;

	/** Standing on its spot with nothing to do: Tick turns it to Facing. */
	bool bAtHome = false;
};
