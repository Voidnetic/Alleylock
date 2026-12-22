#pragma once

#include "CoreMinimal.h"
#include "VFX/FadingMeshEffect.h"
#include "FlurryRingEffect.generated.h"

/**
 * Faint glowing circle on the floor that shows the area of the Fighter's ultimate while
 * the slashes are going on. Grows in quickly, pulses gently, and fades out at the end.
 * Spawned by UBladeFlurryAbility for the length of the flurry.
 *
 * Material: Content/VFX/Flurry/M_FlurryRing (additive, unlit; parameters Colour, Opacity).
 *
 * OOP: INHERITANCE + POLYMORPHISM. Same base as AFlurrySlashEffect (AFadingMeshEffect),
 * a different UpdateEffect().
 */
UCLASS()
class ALLEYLOCK_API AFlurryRingEffect : public AFadingMeshEffect
{
	GENERATED_BODY()

public:
	AFlurryRingEffect();

	/** Radius (cm), colour and how long it stays. Call right after spawning. */
	void Configure(float InRadius, const FLinearColor& InColour, float Duration);

protected:
	virtual void UpdateEffect(float Alpha) override;

	/** Brightness while fully shown (it is meant to be faint). */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Ring", meta = (ClampMin = "0"))
	float MaxOpacity = 0.6f;

	/** Share of the life spent growing and fading in. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Ring", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float FadeInFraction = 0.08f;

	/** Share of the life spent fading out at the end. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Ring", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float FadeOutFraction = 0.12f;

	/** How much the brightness pulses (0 = steady). */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Ring", meta = (ClampMin = "0", ClampMax = "1"))
	float PulseAmount = 0.25f;

	/** Pulses per second. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Ring", meta = (ClampMin = "0"))
	float PulseRate = 5.f;

private:
	float Radius = 450.f;
};
