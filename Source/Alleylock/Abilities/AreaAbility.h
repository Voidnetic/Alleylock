#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "AreaAbility.generated.h"

/**
 * Hits every enemy inside a circle, either around the hero or at the aim
 * point. An optional Delay shows a warning circle first, so it can be dodged.
 */
UCLASS()
class ALLEYLOCK_API UAreaAbility : public UAbility
{
	GENERATED_BODY()

public:
	/** Around the hero: the circle's radius. At the aim point: cast range plus radius. */
	virtual float GetEffectiveRange() const override { return bCenteredOnSelf ? Radius : Range + Radius; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area", meta = (ClampMin = "0"))
	float Radius = 300.f;

	/** true = circle around the hero, false = circle at the aim point (within Range). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area")
	bool bCenteredOnSelf = false;

	/** Seconds between casting and the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Area", meta = (ClampMin = "0"))
	float Delay = 0.f;

	/**
	 * The visuals come from effect notifies in the hero's montage for this ability
	 * (timed to the animation), so don't spawn Impact Effect or the debug circle here.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects")
	bool bEffectsInMontage = false;

	/** The circle that gets hit: around the hero, or at the aim point inside the range. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	void Detonate(FVector Center);
};
