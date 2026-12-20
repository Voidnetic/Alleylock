#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MobaTypes.h"
#include "TowerLaser.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UPrimitiveComponent;

/**
 * The short laser a tower fires at its target. A thin glowing beam from the
 * tower to the target that stays on the target for a moment and thins out.
 *
 * Its colour depends on whose screen it is on, not on the tower's team:
 * players on the tower's team see FriendlyColour (blue), everyone else sees
 * EnemyColour (red). It holds two beams and hides the wrong one from each
 * local player, so in split-screen each half sees its own colour.
 *
 * OOP: ENCAPSULATION. Callers only use the static Spawn(); the two beams,
 * which player sees which, following the target and fading stay inside.
 */
UCLASS()
class ALLEYLOCK_API ATowerLaser : public AActor
{
	GENERATED_BODY()

public:
	ATowerLaser();

	/**
	 * Fires a laser from Start to Target for a tower on Team.
	 * @param Material   needs a vector parameter "Colour" (M_TowerLaser).
	 * @param Duration   seconds the beam stays visible.
	 * @param Thickness  beam width at the start (cm); it thins to nothing over Duration.
	 */
	static ATowerLaser* Spawn(UWorld* World, ETeam Team, const FVector& Start, AActor* Target, UMaterialInterface* Material,
		const FLinearColor& FriendlyColour, const FLinearColor& EnemyColour, float Duration, float Thickness);

	virtual void Tick(float DeltaSeconds) override;

	/**
	 * For a pair of team-coloured parts: each local player sees Friendly if they are on Team,
	 * otherwise Enemy (the other part goes on that player's hidden list). Safe to call again.
	 */
	static void ShowPerViewer(UWorld* World, ETeam Team, UPrimitiveComponent* Friendly, UPrimitiveComponent* Enemy);

	/** Takes both parts off every player's hidden list (call before they are destroyed). */
	static void ClearPerViewer(UWorld* World, UPrimitiveComponent* Friendly, UPrimitiveComponent* Enemy);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Seen by players on the tower's team. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FriendlyBeam;

	/** Seen by everyone else. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EnemyBeam;

private:
	/** Stretches both beams from Start to the target's current position. */
	void UpdateBeams();

	ETeam Team = ETeam::Neutral;
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	TWeakObjectPtr<AActor> Target;
	float Duration = 0.2f;
	float Thickness = 8.f;
	float Age = 0.f;
};
