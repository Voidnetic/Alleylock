#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VFX/LightningStrike.h"
#include "TitleScene.generated.h"

class ACore;
class UCameraComponent;

/**
 * The 3D background of the title screen: a camera low in front of the Red core that drifts slowly, a dark
 * violet night over the level (only for this camera, the map itself is not changed) and lightning striking
 * behind the houses, which lights up the whole scene for a moment. When a player presses play the core is
 * struck and the camera rushes at it, through the keyhole that UTitleScreen draws on top.
 *
 * The game mode spawns it for the title and removes it when hero select begins; nothing to place in the map.
 * It finds the core by itself, so it follows if the bases are moved.
 *
 * OOP: ENCAPSULATION. The game mode only says Spawn() and Enter(); path, grading and storm are private.
 */
UCLASS()
class ALLEYLOCK_API ATitleScene : public AActor
{
	GENERATED_BODY()

public:
	ATitleScene();

	/** Null when the level has no Red core (the title is then shown over the hero's normal view). */
	static ATitleScene* Spawn(UWorld* World);

	/** Play was pressed: strikes the core and flies at it for Duration seconds. */
	void Enter(float Duration);

	/** How brightly lightning lights the screen right now (0 = not at all, 1 = the moment it strikes). */
	float GetFlash() const;

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	/** Distance from the core and height above the floor (cm). Further than 1950 is inside the nearest tower. */
	UPROPERTY(EditDefaultsOnly, Category = "Title|Camera")
	float Distance = 1700.f;

	UPROPERTY(EditDefaultsOnly, Category = "Title|Camera")
	float Height = 140.f;

	/** How far it drifts sideways and back and forth (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Title|Camera")
	FVector2D Drift = FVector2D(190.f, 90.f);

	UPROPERTY(EditDefaultsOnly, Category = "Title|Camera")
	float FieldOfView = 75.f;

	/** The scene is multiplied by this: the night, and the same place lit by lightning. */
	UPROPERTY(EditDefaultsOnly, Category = "Title|Look")
	FLinearColor NightTint = FLinearColor(1.15f, 1.05f, 1.25f);

	UPROPERTY(EditDefaultsOnly, Category = "Title|Look")
	FLinearColor FlashTint = FLinearColor(2.4f, 2.2f, 3.2f);

	/** Shortest and longest wait between two strikes (seconds). */
	UPROPERTY(EditDefaultsOnly, Category = "Title|Lightning")
	FVector2D StrikeInterval = FVector2D(3.f, 6.5f);

	UPROPERTY(EditDefaultsOnly, Category = "Title|Lightning")
	FLightningStrikeSettings StrikeSettings;

	UPROPERTY(EditDefaultsOnly, Category = "Title|Lightning")
	FLinearColor StrikeColour = FLinearColor(0.35f, 0.45f, 1.f);

private:
	void UpdateCamera();

	/** The rings on the floor around towers and cores belong to the fight, not to the title. */
	void SetRingsHidden(bool bHide) const;

	void Strike(const FVector& GroundPoint, float Strength);

	/** Middle of the core's crown; the keyhole is drawn around it. */
	FVector Target = FVector::ZeroVector;
	/** From the core toward the middle of the lane. */
	FVector LaneDirection = FVector::ForwardVector;
	float FloorZ = 0.f;

	float Age = 0.f;
	float NextStrikeAt = 1.1f;
	float StruckAt = -100.f;
	float StrikeStrength = 1.f;
	float EnteredAt = -1.f;
	float EnterDuration = 1.f;
};
