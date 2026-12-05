#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/MobaTypes.h"
#include "StatusComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnStatusesChanged);

/**
 * Keeps track of the status effects on one unit (stuns, slows, shields,
 * damage over time, buffs) and counts down their timers.
 *
 * OOP: COMPOSITION + ENCAPSULATION. Every AMobaCharacter has one. The list of
 * active effects is private; other classes only ask questions like
 * IsStunned() or GetMoveSpeedMultiplier().
 */
UCLASS(ClassGroup = (Alleylock), meta = (BlueprintSpawnableComponent))
class ALLEYLOCK_API UStatusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStatusComponent();

	/** Adds an effect. Source gets the credit for damage over time. */
	void ApplyStatus(const FStatusEffect& Effect, AActor* Source);

	/** Removes everything (on death / respawn). */
	void ClearAll();

	bool IsStunned() const;

	/** 0 when stunned, below 1 when slowed, above 1 when speed-buffed. */
	float GetMoveSpeedMultiplier() const;

	/** Sum of all active attack buffs. */
	float GetBonusAttackDamage() const;

	/** Total shield left. */
	float GetShield() const;

	/** Shields soak up damage first. Returns the damage that gets through. */
	float AbsorbDamage(float Damage);

	/** Fired whenever an effect starts or ends (the owner refreshes its speed). */
	FOnStatusesChanged OnStatusesChanged;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FActiveStatus
	{
		FStatusEffect Effect;
		float TimeLeft = 0.f;
		float ShieldLeft = 0.f;      // only for Shield
		float TimeSinceDamage = 0.f; // only for DamageOverTime
		TWeakObjectPtr<AActor> Source;
	};

	TArray<FActiveStatus> ActiveStatuses;

	/** Damage over time is dealt in chunks this often (seconds). */
	static constexpr float DamageTickInterval = 0.5f;
};
