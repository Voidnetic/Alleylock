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

	/**
	 * Degrees the whole model leans back while standing idle, to fix an idle
	 * animation that hunches too far forward. 0 = off. Fades out while
	 * moving or playing a montage (attacks, abilities), so those look as authored.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "-30", ClampMax = "30"))
	float IdleTiltBack = 0.f;

	/** At this ground speed (cm/s) the idle tilt is fully gone. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "1"))
	float IdleTiltFadeSpeed = 150.f;

	/** How quickly the tilt follows (higher = snappier). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "0"))
	float IdleTiltInterpSpeed = 8.f;

private:
	/** Leans the mesh back by IdleTiltBack while idle and not playing a montage. */
	void UpdateIdleTilt(float DeltaSeconds);

	/** Current tilt in degrees, eased towards the target each frame. */
	float CurrentIdleTilt = 0.f;

	/** The mesh's rotation in the Blueprint, before any tilt. */
	FQuat BaseMeshRotation = FQuat::Identity;
	bool bHasBaseMeshRotation = false;

	/** Finds the hero this animation belongs to. Returns false if there is none yet. */
	bool FindOwningHero();

	/** The hero this animation belongs to (empty in the editor preview). */
	UPROPERTY(Transient)
	TObjectPtr<AHero> OwningHero;
};
