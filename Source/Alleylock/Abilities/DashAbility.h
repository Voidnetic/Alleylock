#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "DashAbility.generated.h"

class AAfterimageEffect;
class AMobaCharacter;
class UAnimMontage;

/**
 * Moves the hero quickly toward the aim point (up to Range).
 * bTeleport = instant blink that keeps the hero's speed and move order. Otherwise a fast dash that stops at walls and enemies,
 * but passes through the hero's own minions.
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
	 * Dashes only: played the moment the dash ends, taking over from the ability's montage. The way there
	 * is not always equally long (aim point, walls, enemies), so a strike on arrival needs its own montage.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash", meta = (EditCondition = "!bTeleport"))
	TObjectPtr<UAnimMontage> ArrivalMontage;

	/** Dashes only: seconds from the end of the dash until the hit, to line it up with the blade in Arrival Montage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash", meta = (EditCondition = "!bTeleport", ClampMin = "0"))
	float ArrivalHitDelay = 0.f;

	/** Dashes only: seconds the hero stays put after the dash, so the strike can finish. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash", meta = (EditCondition = "!bTeleport", ClampMin = "0"))
	float ArrivalLockDuration = 0.f;

	/**
	 * Teleports only: a trail from where the hero was to where they landed (e.g. the Mage's Blink).
	 * Spawned at the start, on the ground, facing the landing spot. It gets User.Colour and
	 * User.Radius = the distance travelled, so the effect draws along +X for that far.
	 * Leave empty for none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "bTeleport"))
	TObjectPtr<UNiagaraSystem> TeleportTrailEffect;

	/** Teleports only: glowing copies of the hero left between the start and the landing spot. Empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "bTeleport"))
	TSubclassOf<AAfterimageEffect> AfterimageClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "bTeleport", ClampMin = "0", ClampMax = "8"))
	int32 AfterimageCount = 3;

	/** Seconds the last afterimage takes to fade (the first ones go sooner). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "bTeleport", ClampMin = "0.01"))
	float AfterimageDuration = 0.4f;

	/** Teleports only: if the blink passes this close (cm) to where the hero was walking, the walk is finished. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Dash", meta = (EditCondition = "bTeleport", ClampMin = "0"))
	float PassedGoalDistance = 100.f;

	/** See UAbility::ChooseBotAim. */
	virtual bool ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const override;

	/** Range, the dash path, and the circle hit on landing. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

	/** At least as long as the dash (and the strike after it), so walking input can't fight the slide. */
	virtual float GetCastLockDuration() const override { return FMath::Max(CastLockDuration, DashDuration + ArrivalLockDuration); }

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	void TickDash();
	void FinishDash();

	/** Hits everyone within ArrivalRadius of the hero. */
	void HitOnArrival();

	/** Lets the hero and living units on its own team move through each other, so they can't block the dash. */
	void IgnoreAllies();

	/** After the dash: makes each ally solid again once the hero no longer stands inside it (so nobody gets shoved). */
	void RestoreAllies();

	/** Plays TeleportTrailEffect on the ground from Start to End (hero capsule centres). */
	void SpawnTeleportTrail(const FVector& Start, const FVector& End) const;

	/** After a teleport: same speed as before, and carry on to wherever the hero was walking. */
	void ContinueMoving(const FVector& Start, const FVector& StartVelocity) const;

	/** Leaves AfterimageCount copies of the hero along Travel, starting at StartMesh. */
	void SpawnAfterimages(const FTransform& StartMesh, const FVector& Travel) const;

	FTimerHandle DashTimer;
	FTimerHandle ArrivalHitTimer;
	FTimerHandle RestoreAlliesTimer;
	TArray<TWeakObjectPtr<AMobaCharacter>> IgnoredAllies;
	FVector DashStart = FVector::ZeroVector;
	FVector DashEnd = FVector::ZeroVector;
	double DashStartTime = 0.0;
	float DashDuration = 0.f;
};
