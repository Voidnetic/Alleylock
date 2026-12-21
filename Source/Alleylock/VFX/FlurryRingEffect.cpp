#include "VFX/FlurryRingEffect.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AFlurryRingEffect::AFlurryRingEffect()
{
	Lifetime = 2.f;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RingMaterial(TEXT("/Game/VFX/Flurry/M_FlurryRing.M_FlurryRing"));
	if (RingMaterial.Succeeded())
	{
		Material = RingMaterial.Object;
	}
}

void AFlurryRingEffect::Configure(float InRadius, const FLinearColor& InColour, float Duration)
{
	Radius = FMath::Max(1.f, InRadius);
	SetLifetime(Duration);
	SetColour(InColour);
	UpdateEffect(FMath::Clamp(GetAge() / Lifetime, 0.f, 1.f));
}

void AFlurryRingEffect::UpdateEffect(float Alpha)
{
	const float FadeIn = FMath::Clamp(Alpha / FadeInFraction, 0.f, 1.f);
	const float FadeOut = FMath::Clamp((1.f - Alpha) / FadeOutFraction, 0.f, 1.f);

	// Grows from 85% to full size as it fades in.
	const float Size = Radius * 2.f / 100.f * FMath::InterpEaseOut(0.85f, 1.f, FadeIn, 2.f);
	Mesh->SetRelativeScale3D(FVector(Size, Size, 1.f));

	const float Pulse = 1.f + PulseAmount * FMath::Sin(GetAge() * PulseRate * 2.f * PI);
	SetMaterialScalar(TEXT("Opacity"), MaxOpacity * FadeIn * FadeOut * Pulse);
}
