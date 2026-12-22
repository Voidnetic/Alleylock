#include "VFX/FlurrySlashEffect.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AFlurrySlashEffect::AFlurrySlashEffect()
{
	Lifetime = 0.13f;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SlashMaterial(TEXT("/Game/VFX/Flurry/M_FlurrySlash.M_FlurrySlash"));
	if (SlashMaterial.Succeeded())
	{
		Material = SlashMaterial.Object;
	}
}

void AFlurrySlashEffect::Configure(float InLength, float InWidth, const FLinearColor& InColour)
{
	Length = FMath::Max(1.f, InLength);
	Width = FMath::Max(1.f, InWidth);
	SetColour(InColour);
	UpdateEffect(FMath::Clamp(GetAge() / Lifetime, 0.f, 1.f));
}

void AFlurrySlashEffect::UpdateEffect(float Alpha)
{
	// 0..1 through the snap-out, then 0..1 through the fade.
	const float GrowAlpha = FMath::Clamp(Alpha / GrowFraction, 0.f, 1.f);
	const float FadeAlpha = FMath::Clamp((Alpha - GrowFraction) / FMath::Max(0.01f, 1.f - GrowFraction), 0.f, 1.f);

	const float LengthScale = FMath::InterpEaseOut(StartLengthScale, 1.f, GrowAlpha, 3.f);
	const float WidthScale = FMath::Lerp(1.f, EndWidthScale, FadeAlpha);

	// The plane is 100 x 100 cm; X is the length of the streak.
	Mesh->SetRelativeScale3D(FVector(Length * LengthScale / 100.f, Width * WidthScale / 100.f, 1.f));
	Mesh->SetRelativeLocation(FVector(Length * SlideFraction * (Alpha - 0.5f), 0.f, 0.f));

	SetMaterialScalar(TEXT("Opacity"), FMath::Square(1.f - FadeAlpha));
	SetMaterialScalar(TEXT("Glow"), FMath::Lerp(FlashGlow, 1.f, GrowAlpha));
}
