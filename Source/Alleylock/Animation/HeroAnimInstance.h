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
 * It also tilts the whole mesh slightly forward while the hero runs (and
 * back when backpedalling), so no extra node is needed in the AnimGraph.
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

	/** Current forward lean in degrees (negative = leaning back). Read-only, in case the AnimGraph wants it. */
	UPROPERTY(BlueprintReadOnly, Category = "Hero|Animation|Lean")
	float LeanAngle = 0.f;

	/** Forward lean in degrees at full run speed. 0 turns the lean off. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Lean", meta = (ClampMin = "0", ClampMax = "30"))
	float MaxLeanAngle = 8.f;

	/** How quickly the lean follows speed changes. Higher = snappier. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation|Lean", meta = (ClampMin = "0"))
	float LeanInterpSpeed = 6.f;

private:
	/** Finds the hero and remembers the mesh's normal rotation. Returns false if there is no hero yet. */
	bool FindOwningHero();

	/** Tilts the mesh by LeanAngle on top of its normal rotation (pivots at the feet). */
	void UpdateLean(float DeltaSeconds);

	/** The mesh's rotation set in AHero's constructor, before any lean. */
	FQuat BaseMeshRotation = FQuat::Identity;
	bool bHasBaseMeshRotation = false;

	/** The hero this animation belongs to (empty in the editor preview). */
	UPROPERTY(Transient)
	TObjectPtr<AHero> OwningHero;
};
