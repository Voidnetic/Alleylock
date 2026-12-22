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
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "-60", ClampMax = "60"))
	float IdleTiltBack = 0.f;

	/**
	 * Same as IdleTiltBack, but sideways: degrees the whole model leans to its
	 * own right while standing idle (negative = to its left), for an idle
	 * animation that stands crooked. 0 = off.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "-60", ClampMax = "60"))
	float IdleTiltSide = 0.f;

	/**
	 * Degrees the whole model turns about the vertical axis while standing idle
	 * (positive = to its right, negative = to its left), for an idle animation
	 * that stands turned sideways. From the top-down camera a turned body looks
	 * rotated on screen. 0 = off.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "-90", ClampMax = "90"))
	float IdleTurn = 0.f;

	/** At this ground speed (cm/s) the idle tilt is fully gone. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "1"))
	float IdleTiltFadeSpeed = 150.f;

	/** How quickly the tilt follows (higher = snappier). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Idle Tilt", meta = (ClampMin = "0"))
	float IdleTiltInterpSpeed = 8.f;

	/**
	 * Once a basic attack has landed (the attack lock is over), walking away blends out the rest of
	 * the swing so the legs run instead of sliding in the follow-through pose. The sword wave /
	 * shot is already out by then, so nothing gameplay-wise is cut.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Basic Attack")
	bool bCancelAttackFollowThroughOnMove = true;

	/** Seconds to blend from the swing back to running when it is cancelled. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Basic Attack", meta = (EditCondition = "bCancelAttackFollowThroughOnMove", ClampMin = "0"))
	float AttackCancelBlendTime = 0.15f;

private:
	/** Blends out the basic attack montage if the hero has started moving after the swing landed. */
	void UpdateAttackFollowThrough();

	/** The montage playing during the latest attack lock: that's the basic attack swing. */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> AttackSwingMontage;

	/** Leans / turns the mesh by IdleTiltBack, IdleTiltSide and IdleTurn while idle and not playing a montage. */
	void UpdateIdleTilt(float DeltaSeconds);

	/** How much of the idle tilt is applied right now (0..1), eased towards the target each frame. */
	float CurrentIdleAmount = 0.f;

	/** The mesh's rotation in the Blueprint, before any tilt. */
	FQuat BaseMeshRotation = FQuat::Identity;
	bool bHasBaseMeshRotation = false;

	/** Finds the hero this animation belongs to. Returns false if there is none yet. */
	bool FindOwningHero();

	/** The hero this animation belongs to (empty in the editor preview). */
	UPROPERTY(Transient)
	TObjectPtr<AHero> OwningHero;
};
