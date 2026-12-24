#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Combat/Damageable.h"
#include "Core/MobaTypes.h"
#include "Core/StatBlock.h"
#include "MobaCharacter.generated.h"

class UHealthComponent;
class UStatusComponent;

/**
 * Abstract base for every unit that walks: heroes and minions.
 *
 * OOP: ABSTRACTION + INHERITANCE.
 *   AMobaCharacter -> AHero   -> ATank, AFighter, AMage, AAssassin   (Hassan)
 *   AMobaCharacter -> AMinion -> ASmallMinion, ABigMinion            (Rayyan)
 * UCLASS(Abstract) means it can't be placed in a level, only its subclasses can.
 *
 * Handles what all units share: a team, stats, health, armor-reduced damage
 * and status effects (stuns, slows, shields...).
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

	/**
	 * Deal damage to Target on this unit's behalf. Every attack, ability and
	 * projectile goes through here, so heroes can override it to add passives
	 * (OOP: POLYMORPHISM). Returns the damage actually dealt.
	 */
	virtual float DealDamage(AActor* Target, float Amount, EDamageKind Kind);

	/** Adds a stun/slow/shield/... to this unit. */
	void ApplyStatus(const FStatusEffect& Effect, AActor* Source);

	/**
	 * Throws this unit to Destination in a low arc that takes AirTime seconds (knockbacks).
	 * It stops at the edge of the walkable floor, so nobody is thrown through a wall or off the map.
	 * Stun the unit too if it shouldn't walk away on landing.
	 */
	void KnockTo(const FVector& Destination, float AirTime);

	/** Alive and not stunned: allowed to move, attack and cast. */
	bool CanAct() const;

	bool IsStunned() const;

	/** Stats.AttackDamage plus any attack buffs. */
	float GetAttackDamage() const;

	/** Seconds since this unit last took damage ("in combat" checks, e.g. no base healing mid-fight). */
	float GetTimeSinceLastDamaged() const;

	/** Gold given to the hero who lands the killing blow. */
	virtual int32 GetGoldBounty() const { return GoldBounty; }

	/** XP shared by nearby enemy heroes when this unit dies. */
	virtual float GetXPBounty() const { return XPBounty; }

	const FStatBlock& GetStats() const { return Stats; }
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }
	UStatusComponent* GetStatusComponent() const { return StatusComponent; }

protected:
	virtual void BeginPlay() override;

	/**
	 * OOP: POLYMORPHISM hook. Subclasses override this to build passives,
	 * e.g. the Tank's passive returns Amount * 0.9f. Called before armor.
	 */
	virtual float ModifyIncomingDamage(float Amount, AActor* Attacker) { return Amount; }

	/**
	 * Called when health reaches 0. Tells the game mode (rewards, respawn).
	 * Heroes wait to respawn, minions get destroyed. Overrides must call Super.
	 */
	virtual void HandleDeath(AActor* Killer);

	/** Called whenever SetTeam changes the team (e.g. to recolour the model). */
	virtual void OnTeamChanged() {}

	/** Replaces the current stats and pushes them into health and movement speed. */
	void ApplyStats(const FStatBlock& NewStats);

	/** Walk speed = MoveSpeed stat x slows/buffs (0 when stunned). Heroes override it to also stop while casting. */
	virtual void RefreshMoveSpeed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStatusComponent> StatusComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Rewards", meta = (ClampMin = "0"))
	int32 GoldBounty = 20;

	UPROPERTY(EditDefaultsOnly, Category = "Rewards", meta = (ClampMin = "0"))
	float XPBounty = 30.f;

	/** Current final stats (after level and items for heroes). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stats")
	FStatBlock Stats;

private:
	UPROPERTY(EditAnywhere, Category = "Team")
	ETeam Team = ETeam::Neutral;

	UFUNCTION()
	void OnHealthDepleted(AActor* Killer);

	/** World time of the last hit taken. Starts far in the past. */
	double LastDamagedTime = -1000.0;
};
