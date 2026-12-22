#pragma once

#include "CoreMinimal.h"
#include "VFX/FadingMeshEffect.h"
#include "FlurrySlashEffect.generated.h"

/**
 * One slash streak of the Fighter's ultimate: a thin, slightly curved blade of light with a
 * white-hot core and a coloured edge. It snaps out to full length almost at once, flashes,
 * then thins out and fades, all in about 0.13 s, while sliding a little along its own line.
 * Spawned (many at a time) by UBladeFlurryAbility.
 *
 * Material: Content/VFX/Flurry/M_FlurrySlash (additive, unlit; parameters Colour, Opacity,
 * Glow and Bend). The streak runs along the actor's X axis.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Gets the plane, the material, the timing and the clean-up
 * from AFadingMeshEffect and only overrides UpdateEffect() with its own animation.
 */
UCLASS()
class ALLEYLOCK_API AFlurrySlashEffect : public AFadingMeshEffect
{
	GENERATED_BODY()

public:
	AFlurrySlashEffect();

	/** Size (cm) and colour of the streak. Call right after spawning. */
	void Configure(float InLength, float InWidth, const FLinearColor& InColour);

protected:
	virtual void UpdateEffect(float Alpha) override;

	/** Share of the life spent snapping out to full length (the flash). */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Slash", meta = (ClampMin = "0.01", ClampMax = "1"))
	float GrowFraction = 0.25f;

	/** Length it starts at, as a share of the full length. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Slash", meta = (ClampMin = "0", ClampMax = "1"))
	float StartLengthScale = 0.3f;

	/** Width it thins down to at the end, as a share of the full width. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Slash", meta = (ClampMin = "0", ClampMax = "1"))
	float EndWidthScale = 0.35f;

	/** How far it slides along its own line over its life, as a share of its length. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Slash", meta = (ClampMin = "0"))
	float SlideFraction = 0.25f;

	/** Brightness multiplier at the moment of the flash (drops to 1 once fully out). */
	UPROPERTY(EditDefaultsOnly, Category = "Effect|Slash", meta = (ClampMin = "1"))
	float FlashGlow = 2.5f;

private:
	float Length = 300.f;
	float Width = 60.f;
};
