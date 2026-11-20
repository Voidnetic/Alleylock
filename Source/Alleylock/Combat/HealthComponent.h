#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeath, AActor*, Killer);

/**
 * Health for anything that can die: heroes, minions, towers, the core.
 *
 * OOP: COMPOSITION. Characters and structures *have* a health component
 * instead of each re-implementing health.
 *
 * OOP: ENCAPSULATION. CurrentHealth is private; it only changes through
 * ApplyDamage() / Heal(), which guarantee 0 <= health <= max.
 *
 * OOP: OBSERVER PATTERN. Other objects subscribe to OnHealthChanged (health
 * bars) and OnDeath (gold/XP, respawn) without this class knowing about them.
 */
UCLASS(ClassGroup = (Alleylock), meta = (BlueprintSpawnableComponent))
class ALLEYLOCK_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	/** Removes health. Returns how much was actually removed. Fires OnDeath when it reaches 0. */
	float ApplyDamage(float Amount, AActor* Attacker);

	/** Adds health, never above max. Returns how much was actually healed. */
	float Heal(float Amount);

	/** Changes max health. If bKeepRatio, a hero at 50% stays at 50% (used on level-up / items). */
	void SetMaxHealth(float NewMaxHealth, bool bKeepRatio = true);

	/** Brings a dead owner back at full health (hero respawn). */
	void Revive();

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return bIsDead; }

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnDeath OnDeath;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	float CurrentHealth = 0.f;

	bool bIsDead = false;

	void BroadcastHealthChanged();
};
