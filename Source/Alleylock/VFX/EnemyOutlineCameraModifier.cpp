#include "VFX/EnemyOutlineCameraModifier.h"
#include "VFX/TeamVisibleEffect.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace EnemyOutline
{
	const FName EnemyStencilParam(TEXT("EnemyStencil"));
	const FName ColourParam(TEXT("Colour"));
	const FName ThicknessParam(TEXT("Thickness"));
	const FName OpacityParam(TEXT("Opacity"));
}

void UEnemyOutlineCameraModifier::Setup(UMaterialInterface* OutlineMaterial, const FLinearColor& Colour, float Thickness, float Opacity, uint8 InBlueStencil, uint8 InRedStencil)
{
	BlueStencil = InBlueStencil;
	RedStencil = InRedStencil;
	OutlineMID = OutlineMaterial ? UMaterialInstanceDynamic::Create(OutlineMaterial, this) : nullptr;
	if (OutlineMID)
	{
		OutlineMID->SetVectorParameterValue(EnemyOutline::ColourParam, Colour);
		OutlineMID->SetScalarParameterValue(EnemyOutline::ThicknessParam, Thickness);
		OutlineMID->SetScalarParameterValue(EnemyOutline::OpacityParam, Opacity);
	}
}

uint8 UEnemyOutlineCameraModifier::StencilFor(ETeam Team) const
{
	switch (Team)
	{
	case ETeam::Blue: return BlueStencil;
	case ETeam::Red:  return RedStencil;
	default:          return 0;
	}
}

void UEnemyOutlineCameraModifier::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings)
{
	PostProcessBlendWeight = 0.f;

	const APlayerController* Controller = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	if (!OutlineMID || !Controller)
	{
		return;
	}

	// The title screen's camera shows the scene as it is.
	if (Controller->GetPawn() && Controller->GetViewTarget() != Controller->GetPawn())
	{
		return;
	}

	// Outline whoever is against this screen's player. A player with no team yet (hero select) sees none.
	const uint8 EnemyStencil = StencilFor(GetOpposingTeam(ATeamVisibleEffect::GetViewerTeam(Controller)));
	if (EnemyStencil == 0)
	{
		return;
	}

	OutlineMID->SetScalarParameterValue(EnemyOutline::EnemyStencilParam, EnemyStencil);
	PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, OutlineMID));
	PostProcessBlendWeight = 1.f;
}
