#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "HeroShowcaseCamera.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * The close-up camera of the lobby and hero select screens: it films the
 * player's own hero from the front, so the screens show the real model and
 * its idle animation instead of a picture. The HUD says where on the screen
 * the hero should appear (so it never sits under a panel) and the camera
 * turns to put it there.
 *
 * It also carries a small stage that hides the level behind the hero: a dark
 * backdrop wall, a dark floor with a glowing ring round the hero's feet, a
 * rim light in the hero's theme colour behind it and a soft key light in
 * front. Everything is built from Unreal's basic shapes, so no art is needed;
 * a nicer material can be set in Stage Material later.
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

	/** How much of the screen's height the hero's model fills (0.6 = 60%). The camera moves back or forward to match. */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "0.2", ClampMax = "1"))
	float FillHeight = 0.6f;

	/** The model's measured height is trusted only between these multiples of the capsule's height; otherwise the capsule is framed. */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "0.1"))
	float MinBodyScale = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "0.1"))
	float MaxBodyScale = 1.8f;

	/** How far in front of the hero the camera stands (cm) when the hero has no mesh to measure. */
	UPROPERTY(EditAnywhere, Category = "Showcase", meta = (ClampMin = "50"))
	float Distance = 430.f;

	/** Camera height above the middle of the hero's model (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase")
	float CameraHeight = 30.f;

	/** The point the camera aims at, above the middle of the model (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase")
	float LookHeight = 5.f;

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

	// ---- Stage ----

	/** Hide the level behind the hero with a dark backdrop, floor and coloured lights. */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage")
	bool bShowStage = true;

	/** Material for the backdrop and floor. Needs a colour parameter called "Color" (Unreal's BasicShapeMaterial has one). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UMaterialInterface> StageMaterial;

	/** Backdrop wall colour (sRGB). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage")
	FLinearColor BackdropColour = FLinearColor(FColor(22, 28, 44));

	/** Floor colour (sRGB). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage")
	FLinearColor FloorColour = FLinearColor(FColor(14, 18, 30));

	/** How far behind the hero the backdrop wall stands (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage", meta = (ClampMin = "100"))
	float BackdropDistance = 380.f;

	/** Radius of the glowing ring round the hero's feet (cm). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage", meta = (ClampMin = "20"))
	float RingRadius = 150.f;

	/** Brightness of the coloured light behind the hero (candelas). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage", meta = (ClampMin = "0"))
	float RimLightIntensity = 300.f;

	/** Brightness of the soft light in front of the hero (candelas). */
	UPROPERTY(EditAnywhere, Category = "Showcase|Stage", meta = (ClampMin = "0"))
	float KeyLightIntensity = 120.f;

protected:
	virtual void BeginPlay() override;

private:
	/** Puts the stage pieces round the hero for this frame's camera position. */
	void PlaceStage(const AActor* Hero, const FVector& Eye, const FRotator& View, float HalfHorizontal, float HalfVertical);

	UPROPERTY(VisibleAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UStaticMeshComponent> Backdrop;

	UPROPERTY(VisibleAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UStaticMeshComponent> Floor;

	/** A coloured disc with the floor-coloured Pad on top of it, so only its edge shows: a ring. */
	UPROPERTY(VisibleAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY(VisibleAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UStaticMeshComponent> Pad;

	UPROPERTY(VisibleAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UPointLightComponent> RimLight;

	UPROPERTY(VisibleAnywhere, Category = "Showcase|Stage")
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	/** False when the stage material has no "Color" parameter (the stage would be plain white). */
	bool bStageReady = false;

	float OrbitTime = 0.f;

	/** Smoothed distance from the hero, so swapping to a bigger hero glides the camera back. */
	float CurrentDistance = 0.f;
	bool bHasDistance = false;

	/** False until the first Frame(), which jumps straight to the shot instead of gliding there. */
	bool bHasFramed = false;

	/** Smoothed screen position, so switching pages glides the hero across instead of jumping. */
	FVector2D CurrentScreenPosition = FVector2D::ZeroVector;
};
