#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/MobaTypes.h"
#include "Ability.generated.h"

class AHero;

/**
 * Abstract base for every hero ability.
 *
 * OOP: ABSTRACTION + POLYMORPHISM. The hero holds TArray<UAbility*> and calls
 * Ability->TryActivate(Aim) without knowing which ability it is. Each of the
 * four subclasses implements Activate() differently:
 *     UProjectileAbility  - fires a skillshot
 *     UDashAbility        - dash or blink
 *     UAreaAbility        - hits everything in a circle
 *     UStatusAbility      - stun/slow/shield/buff/poison on one unit or yourself
 * A concrete ability (e.g. the Mage's "Arc Bolt") is just one of these
 * objects with its own settings, made in the hero's constructor.
 *
 * OOP: TEMPLATE METHOD. TryActivate() does the shared checks (alive, not
 * stunned, off cooldown, enough mana), calls the virtual Activate(), then
 * spends mana and starts the cooldown only if Activate() succeeded.
 *
 * OOP: ENCAPSULATION. The cooldown timer is private; read it with
 * GetCooldownRemaining(). The tuning values below are public settings,
 * like a Blueprint's Details panel.
 *
 * Note: in Unreal a UObject class can't have a true "= 0" pure virtual
 * method, so Activate() uses PURE_VIRTUAL, which does the same job.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class ALLEYLOCK_API UAbility : public UObject
{
	GENERATED_BODY()

public:
	/** Runs the shared checks, then the ability. Returns true if it went off. */
	bool TryActivate(const FVector& AimTarget);

	bool IsReady() const { return GetCooldownRemaining() <= 0.f; }
	float GetCooldownRemaining() const;
	/** 1 = just used, 0 = ready (for cooldown overlays on the HUD). */
	float GetCooldownPercent() const;

	/** The hero that owns this ability (its Outer object). */
	AHero* GetOwnerHero() const;

	/** UObjects don't know their world by default; ours uses the hero's. */
	virtual UWorld* GetWorld() const override;

	// ---- Settings ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText AbilityName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float Cooldown = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float ManaCost = 50.f;

	/** How far from the hero it can reach (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float Range = 800.f;

	/** Damage = BaseDamage + AttackDamage * AttackDamageRatio + AbilityPower * AbilityPowerRatio */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Damage")
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Damage")
	float AttackDamageRatio = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Damage")
	float AbilityPowerRatio = 0.f;

	/** Status put on every unit this ability hits (or on yourself for self-buffs). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status")
	bool bApplyStatus = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status", meta = (EditCondition = "bApplyStatus"))
	FStatusEffect Status;

protected:
	/** The ability itself. Return false if it couldn't go off (no mana or cooldown is used). */
	virtual bool Activate(const FVector& AimTarget) PURE_VIRTUAL(UAbility::Activate, return false;);

	/** Damage from the formula above, using the hero's current stats. */
	float CalculateDamage() const;

	/** Damage + status on one target. Shared by all ability types. */
	void HitTarget(AActor* Target) const;

	/** Flat direction from the hero toward the aim point. */
	FVector GetAimDirection(const FVector& AimTarget) const;

	/** The aim point, pulled in to at most Range from the hero, at the hero's height. */
	FVector ClampToRange(const FVector& AimTarget) const;

private:
	double CooldownEndTime = 0.0;
};
