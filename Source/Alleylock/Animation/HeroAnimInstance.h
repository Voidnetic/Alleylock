#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HeroAnimInstance.generated.h"

class AHero;

/**
 * Base class for every hero's Animation Blueprint. Each frame it reads the
 * hero it belongs to and copies what the AnimGraph needs (speed, dead,
 * stunned) into simple variables, so the Blueprint never talks to gameplay
 * code directly. Attacks, abilities and death play as montages from AHero;
 * the AnimGraph only needs a Slot 'DefaultSlot' node for them.
 *
 * OOP: INHERITANCE. UAnimInstance -> UHeroAnimInstance -> each hero's ABP_ Blueprint.
 * OOP: ENCAPSULATION. The values are read-only to Blueprints; only this class sets them.
 */
UCLASS()
class ALLEYLOCK_API UHeroAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	/** Ground speed in cm/s. Drives the Idle / Walk / Run blend space. */
	UPROPERTY(BlueprintReadOnly, Category = "Hero|Animation")
	float Speed = 0.f;

	/** True while Speed is above MovingThreshold. Handy for an Idle <-> Move state machine. */
	UPROPERTY(BlueprintReadOnly, Category = "Hero|Animation")
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hero|Animation")
	bool bIsDead = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hero|Animation")
	bool bIsStunned = false;

	/** Below this speed the hero counts as standing still. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation")
	float MovingThreshold = 5.f;

private:
	/** Finds the hero this animation belongs to. Returns false if there is none yet. */
	bool FindOwningHero();

	/** The hero this animation belongs to (empty in the editor preview). */
	UPROPERTY(Transient)
	TObjectPtr<AHero> OwningHero;
};
