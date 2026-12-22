#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "AreaAbility.generated.h"

class ARockEruption;

/**
 * Hits every enemy inside a circle, either around the hero or at the aim
 * point. An optional Delay shows a warning circle first, so it can be dodged.
 *
 * With bLine it hits a straight line from the hero toward the aim point instead,
 * one step after another (the Tank's Seismic Slam). Either shape can also throw
 * rocks out of the ground (RockClass).
 */
UCLASS()
class ALLEYLOCK_API UAreaAbility : public UAbility
{
	GENERATED_BODY()

public:
	/** Around the hero: the circle's radius. At the aim point: cast range plus radius. Line: its length. */
	virtual float GetEffectiveRange() const override
	{
		return bLine ? LineLength : (bCenteredOnSelf ? Radius : Range + Radius);
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area", meta = (ClampMin = "0"))
	float Radius = 300.f;

	/** true = circle around the hero, false = circle at the aim point (within Range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area")
	bool bCenteredOnSelf = false;

	/** Seconds between casting and the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area", meta = (ClampMin = "0"))
	float Delay = 0.f;

	// ---- Line shape (instead of the circle) ----

	/** true = hit a line from the hero toward the aim point; Radius and Centered On Self are ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area|Line")
	bool bLine = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area|Line", meta = (EditCondition = "bLine", ClampMin = "1"))
	float LineLength = 700.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area|Line", meta = (EditCondition = "bLine", ClampMin = "1"))
	float LineWidth = 200.f;

	/** The line is hit in this many steps, nearest first (one rock per step). An enemy is only hit once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area|Line", meta = (EditCondition = "bLine", ClampMin = "1"))
	int32 LineSteps = 6;

	/** Seconds between one step and the next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area|Line", meta = (EditCondition = "bLine", ClampMin = "0.01"))
	float LineStepInterval = 0.05f;

	// ---- Effects ----

	/**
	 * The visuals come from effect notifies in the hero's montage for this ability
	 * (timed to the animation), so don't spawn Impact Effect or the debug circle here.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects")
	bool bEffectsInMontage = false;

	/** Rocks that burst out of the ground: along the line, or in a ring for a circle. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects|Rocks")
	TSubclassOf<ARockEruption> RockClass;

	/** Number of rocks in the ring (a line has one per step). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects|Rocks", meta = (ClampMin = "1"))
	int32 RingRockCount = 12;

	/** Where the ring of rocks stands, as a share of Radius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects|Rocks", meta = (ClampMin = "0", ClampMax = "1"))
	float RingRadiusShare = 0.75f;

	/** Size of the rocks (1 = as set in the rock's Blueprint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects|Rocks", meta = (ClampMin = "0.1"))
	float RockScale = 1.f;

	/** The area that gets hit: the line, the circle around the hero, or the circle at the aim point. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	void Detonate(FVector Center);

	/** Starts the line: the first step now, the rest LineStepInterval apart. */
	void StartLine();

	/** One step of the line: hits enemies on that stretch and raises its rock. */
	void HitNextLineStep();

	/** Raises one rock on the floor under Location, leaning toward Facing. */
	void SpawnRock(const FVector& Location, const FVector& Facing) const;

	FTimerHandle LineTimer;
	FVector LineStart = FVector::ZeroVector;
	FVector LineDirection = FVector::ForwardVector;
	int32 LineStepsDone = 0;

	/** Enemies this line has already hit, so nobody is hit by two steps. */
	TArray<TWeakObjectPtr<AActor>> LineHits;
};
