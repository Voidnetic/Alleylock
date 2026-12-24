#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RockEruption.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * One rock that bursts out of the ground, stays a moment and sinks back (the Tank's Q and R).
 * Purely visual: no collision and no damage, the ability that spawns it does the hitting.
 * Spawn it at floor height; it animates and removes itself.
 *
 * Make a Blueprint child to pick the rock mesh and tune the size and timing (BP_TankRock).
 *
 * OOP: ENCAPSULATION. The ability only calls Erupt(); how the rock moves is private to this class.
 */
UCLASS()
class ALLEYLOCK_API ARockEruption : public AActor
{
	GENERATED_BODY()

public:
	ARockEruption();

	/** Starts the eruption. SizeScale multiplies Height (1 = as set in the Blueprint); ExtraHold = seconds added to HoldTime. */
	void Erupt(float SizeScale = 1.f, float ExtraHold = 0.f);

protected:
	virtual void Tick(float DeltaSeconds) override;

	/** Stays on the floor; the mesh moves up and down relative to it. */
	UPROPERTY(VisibleAnywhere, Category = "Rock")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Rock")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** How tall the rock is (cm), whatever size the mesh was imported at. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock", meta = (ClampMin = "1"))
	float Height = 150.f;

	/** Share of the rock that stays under the floor, so its base never shows. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock", meta = (ClampMin = "0", ClampMax = "0.9"))
	float BuriedShare = 0.15f;

	/** Each rock's size varies by up to this share, so they don't look copied. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock", meta = (ClampMin = "0", ClampMax = "0.9"))
	float SizeVariation = 0.15f;

	/** Degrees the rock leans along the direction it was spawned facing. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock", meta = (ClampMin = "-60", ClampMax = "60"))
	float LeanAngle = 15.f;

	/** Seconds to burst out of the floor. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock|Timing", meta = (ClampMin = "0.01"))
	float RiseTime = 0.12f;

	/** Seconds it stays up. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock|Timing", meta = (ClampMin = "0"))
	float HoldTime = 0.6f;

	/** Seconds to sink back into the floor. */
	UPROPERTY(EditDefaultsOnly, Category = "Rock|Timing", meta = (ClampMin = "0.01"))
	float SinkTime = 0.35f;

private:
	/** Raised = 0: fully under the floor, 1: fully out. */
	void SetRaised(float Raised);

	/** Mesh position when fully out, and how far down it has to go to be hidden. */
	FVector RaisedLocation = FVector::ZeroVector;
	float HiddenDepth = 0.f;

	float Age = 0.f;
	bool bErupting = false;
};
