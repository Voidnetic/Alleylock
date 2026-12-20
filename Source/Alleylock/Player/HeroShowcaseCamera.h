#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "HeroShowcaseCamera.generated.h"

/**
 * The close-up camera of the lobby and hero select screens: it films the
 * player's own hero from the front, so the screens show the real model and
 * its idle animation instead of a picture. The HUD says where on the screen
 * the hero should appear (so it never sits under a panel) and the camera
 * turns to put it there.
 *
 * One per local player, spawned and destroyed by AMobaPlayerController.
 *
 * OOP: INHERITANCE. Reuses everything Unreal's ACameraActor already does
 * (camera component, being a view target) and only adds the framing.
 */
UCLASS()
class ALLEYLOCK_API AHeroShowcaseCamera : public ACameraActor
{
	GENERATED_BODY()

public:
	AHeroShowcaseCamera();

	/**
	 * Moves the camera in front of Hero.
	 * ScreenPosition: where the hero should appear, -1..1 on each axis (0,0 = screen centre, -1 = left / top).
	 * Aspect: width / height of this player's part of the screen.
	 * bOrbit: slowly swing from side to side (lobby).
	 */
	void Frame(const AActor* Hero, const FVector2D& ScreenPosition, float Aspect, bool bOrbit, float DeltaSeconds);

	/** How far in front of the hero the camera stands (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "50"))
	float Distance = 430.f;

	/** Camera height above the middle of the hero's capsule (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase")
	float CameraHeight = 45.f;

	/** The point the camera aims at, above the middle of the capsule (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase")
	float LookHeight = 15.f;

	/** Top-to-bottom view angle in degrees; the side-to-side angle follows the screen shape. */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "10", ClampMax = "90"))
	float VerticalFieldOfView = 34.f;

	/** How far the lobby camera swings to each side of the hero's front (degrees). */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "0", ClampMax = "90"))
	float OrbitSwingDegrees = 28.f;

	/** Seconds for one full swing left, right and back. */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "1"))
	float OrbitPeriod = 16.f;

	/** How quickly the camera glides to a new framing (higher = snappier). */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "0"))
	float SmoothingSpeed = 5.f;

private:
	float OrbitTime = 0.f;

	/** False until the first Frame(), which jumps straight to the shot instead of gliding there. */
	bool bHasFramed = false;

	/** Smoothed screen position, so switching pages glides the hero across instead of jumping. */
	FVector2D CurrentScreenPosition = FVector2D::ZeroVector;
};
