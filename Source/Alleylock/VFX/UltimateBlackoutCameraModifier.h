#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "UltimateBlackoutCameraModifier.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Draws the ultimate blackout on one player's screen. Each frame it asks
 * UUltimateBlackoutSubsystem how dark that player's screen should be and runs
 * the blackout material with that amount. One per camera, so in split-screen
 * only the caster's half goes dark.
 *
 * It also moves that player's view closer to the caster (the subsystem says
 * where to), and holds the camera's auto-exposure still meanwhile. Otherwise the
 * camera would react to the black screen by brightening the units more and more.
 *
 * OOP: INHERITANCE. UCameraModifier -> UUltimateBlackoutCameraModifier.
 * OOP: POLYMORPHISM. Overrides ModifyPostProcess(), like UEnemyOutlineCameraModifier,
 *      and ModifyCamera() for the zoom.
 */
UCLASS()
class ALLEYLOCK_API UUltimateBlackoutCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	/** Material to use. Called by the subsystem right after it adds the modifier. */
	void Setup(UMaterialInterface* BlackoutMaterial);

	virtual bool ModifyCamera(float DeltaTime, struct FMinimalViewInfo& InOutPOV) override;

protected:
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BlackoutMID;
};
