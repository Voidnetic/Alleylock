#include "VFX/UltimateBlackoutCameraModifier.h"
#include "VFX/UltimateBlackoutSubsystem.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void UUltimateBlackoutCameraModifier::Setup(UMaterialInterface* BlackoutMaterial)
{
	BlackoutMID = BlackoutMaterial ? UMaterialInstanceDynamic::Create(BlackoutMaterial, this) : nullptr;
}

bool UUltimateBlackoutCameraModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	const bool bStop = Super::ModifyCamera(DeltaTime, InOutPOV); // also runs ModifyPostProcess()

	const APlayerController* Controller = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	const UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	if (const UUltimateBlackoutSubsystem* Blackout = World ? World->GetSubsystem<UUltimateBlackoutSubsystem>() : nullptr)
	{
		InOutPOV.Location = Blackout->GetZoomedLocation(Controller, InOutPOV.Location, InOutPOV.Rotation);
	}
	return bStop;
}

void UUltimateBlackoutCameraModifier::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings)
{
	PostProcessBlendWeight = 0.f;

	const APlayerController* Controller = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	const UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	const UUltimateBlackoutSubsystem* Blackout = World ? World->GetSubsystem<UUltimateBlackoutSubsystem>() : nullptr;
	const float Amount = Blackout ? Blackout->GetAmount(Controller) : 0.f;
	if (!BlackoutMID || Amount <= 0.f)
	{
		return;
	}

	BlackoutMID->SetScalarParameterValue(TEXT("Amount"), Amount);
	PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, BlackoutMID));

	// Slowest the engine allows (F-stops per second): over a few seconds that is no visible change.
	PostProcessSettings.bOverride_AutoExposureSpeedUp = true;
	PostProcessSettings.AutoExposureSpeedUp = 0.02f;
	PostProcessSettings.bOverride_AutoExposureSpeedDown = true;
	PostProcessSettings.AutoExposureSpeedDown = 0.02f;
	PostProcessBlendWeight = 1.f;
}
