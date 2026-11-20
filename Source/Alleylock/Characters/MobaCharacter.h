#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Combat/Damageable.h"
#include "Core/MobaTypes.h"
#include "Core/StatBlock.h"
#include "MobaCharacter.generated.h"

class UHealthComponent;

/**
 * Abstract base for every unit that walks: heroes and minions.
 *
 * OOP: ABSTRACTION + INHERITANCE.
 *   AMobaCharacter -> AHero   -> ATank, AFighter, AMage, AAssassin   (Hassan)
 *   AMobaCharacter -> AMinion -> AMeleeMinion, ARangedMinion         (Rayyan)
 * UCLASS(Abstract) means it can't be placed in a level, only its subclasses can.
 *
 * Handles what all units share: a team, stats, health and armor-reduced damage.
 */
UCLASS(Abstract)
class ALLEYLOCK_API AMobaCharacter : public ACharacter, public IDamageable
{
	GENERATED_BODY()

public:
	AMobaCharacter();

	// ---- IDamageable ----
	virtual float ReceiveDamage(float Amount, AActor* Attacker) override;
	virtual ETeam GetTeam() const override { return Team; }
	virtual bool IsAlive() const override;

	void SetTeam(ETeam NewTeam);

	const FStatBlock& GetStats() const { return Stats; }
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

protected:
	virtual void BeginPlay() override;

	/**
	 * OOP: POLYMORPHISM hook. Subclasses override this to build passives,
	 * e.g. the Tank could return Amount * 0.85f. Called before armor.
	 */
	virtual float ModifyIncomingDamage(float Amount, AActor* Attacker) { return Amount; }

	/** Called when health reaches 0. Heroes wait to respawn, minions get destroyed. */
	virtual void HandleDeath(AActor* Killer);

	/** Called whenever SetTeam changes the team (e.g. to recolour the model). */
	virtual void OnTeamChanged() {}

	/** Replaces the current stats and pushes them into health and movement speed. */
	void ApplyStats(const FStatBlock& NewStats);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	/** Current final stats (after level and items for heroes). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
	FStatBlock Stats;

private:
	UPROPERTY(EditAnywhere, Category = "Team")
	ETeam Team = ETeam::Neutral;

	UFUNCTION()
	void OnHealthDepleted(AActor* Killer);
};
