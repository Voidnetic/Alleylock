#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "DashAbility.generated.h"

/**
 * Moves the hero quickly toward the aim point (up to Range).
 * bTeleport = instant blink. Otherwise a fast dash that stops at walls/units.
 * If ArrivalRadius > 0, enemies near the landing spot are hit.
 */
UCLASS()
class ALLEYLOCK_API UDashAbility : public UAbility
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash")
	bool bTeleport = false;

	/** cm per second (ignored for teleports). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash", meta = (EditCondition = "!bTeleport"))
	float DashSpeed = 2200.f;

	/** Radius around the landing spot that gets hit. 0 = no damage (pure movement). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash")
	float ArrivalRadius = 0.f;

	/**
	 * Teleports only: a trail from where the hero was to where they landed (e.g. the Mage's Blink).
	 * Spawned at the start, on the ground, facing the landing spot. It gets User.Colour and
	 * User.Radius = the distance travelled, so the effect draws along +X for that far.
	 * Leave empty for none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "bTeleport"))
	TObjectPtr<UNiagaraSystem> TeleportTrailEffect;

	/** Range, the dash path, and the circle hit on landing. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

	/** At least as long as the dash, so walking input can't fight the slide. */
	virtual float GetCastLockDuration() const override { return FMath::Max(CastLockDuration, DashDuration); }

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	void TickDash();
	void FinishDash();

	/** Plays TeleportTrailEffect on the ground from Start to End (hero capsule centres). */
	void SpawnTeleportTrail(const FVector& Start, const FVector& End) const;

	FTimerHandle DashTimer;
	FVector DashStart = FVector::ZeroVector;
	FVector DashEnd = FVector::ZeroVector;
	double DashStartTime = 0.0;
	float DashDuration = 0.f;
};
