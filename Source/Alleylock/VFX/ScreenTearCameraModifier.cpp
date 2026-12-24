#include "VFX/ScreenTearCameraModifier.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void UScreenTearCameraModifier::Play(APlayerController* Player, UMaterialInterface* Material, const FScreenTearSettings& InSettings, const FLinearColor& Colour)
{
	APlayerCameraManager* Camera = Player && Player->IsLocalController() ? Player->PlayerCameraManager.Get() : nullptr;
	if (!Camera || !Material)
	{
		return;
	}

	UCameraModifier* Existing = Camera->FindCameraModifierByClass(StaticClass());
	UScreenTearCameraModifier* Tear = Cast<UScreenTearCameraModifier>(Existing ? Existing : Camera->AddNewCameraModifier(StaticClass()));
	if (!Tear)
	{
		return;
	}

	if (!Tear->TearMID || Tear->TearMID->Parent != Material)
	{
		Tear->TearMID = UMaterialInstanceDynamic::Create(Material, Tear);
	}
	Tear->Settings = InSettings;
	Tear->Age = 0.f;
	Tear->bPlaying = true;
	Tear->TearMID->SetScalarParameterValue(TEXT("Angle"), FMath::DegreesToRadians(InSettings.Angle));
	Tear->TearMID->SetScalarParameterValue(TEXT("GapWidth"), InSettings.GapWidth);
	Tear->TearMID->SetScalarParameterValue(TEXT("Slide"), InSettings.Slide);
	Tear->TearMID->SetVectorParameterValue(TEXT("Colour"), Colour);
}

void UScreenTearCameraModifier::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings)
{
	PostProcessBlendWeight = 0.f;
	if (!bPlaying || !TearMID)
	{
		return;
	}

	Age += DeltaTime;
	if (Age >= Settings.GetTotalTime())
	{
		bPlaying = false;
		return;
	}

	// Cut -> open -> hold -> close -> scar. Each is 0 to 1 through its own part.
	const float OpenStart = Settings.CutTime;
	const float CloseStart = OpenStart + Settings.OpenTime + Settings.HoldTime;
	const float ScarStart = CloseStart + Settings.CloseTime;
	const float Cut = FMath::Clamp(Age / Settings.CutTime, 0.f, 1.f);
	const float Open = FMath::Clamp((Age - OpenStart) / Settings.OpenTime, 0.f, 1.f);
	const float Close = FMath::Clamp((Age - CloseStart) / Settings.CloseTime, 0.f, 1.f);
	const float Scar = FMath::Clamp((Age - ScarStart) / Settings.ScarTime, 0.f, 1.f);

	// Rips open fast and settles; slams shut faster and faster.
	const float Split = FMath::InterpEaseOut(0.f, 1.f, Open, 3.f) * (1.f - FMath::InterpEaseIn(0.f, 1.f, Close, 3.f));
	const float FlashFade = Age < OpenStart ? 0.f : FMath::Square(1.f - FMath::Clamp((Age - OpenStart) / 0.2f, 0.f, 1.f));

	TearMID->SetScalarParameterValue(TEXT("Sweep"), Cut);
	TearMID->SetScalarParameterValue(TEXT("Split"), Split);
	TearMID->SetScalarParameterValue(TEXT("Glow"), FMath::Square(1.f - Scar));
	TearMID->SetScalarParameterValue(TEXT("Flash"), Settings.Flash * FlashFade);

	PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, TearMID));
	PostProcessBlendWeight = 1.f;
}
