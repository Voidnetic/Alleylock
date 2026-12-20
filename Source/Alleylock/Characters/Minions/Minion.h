#pragma once

#include "CoreMinimal.h"
#include "Characters/MobaCharacter.h"
#include "Minion.generated.h"

class AStructure;
class AMinionProjectile;

/**
 * A lane minion. Spawned in waves by AMinionWaveSpawner next to its team's
 * active tower, then walks down the alley toward the enemy team's active
 * structure (tower, then the next tower once that one falls, then the core).
 * Driven by an AMinionAIController, never by a player: the controller picks
 * a target (enemy minions first, then enemy heroes, then the tower) and
 * calls TryAttack(), which fires a homing AMinionProjectile at the minion's
 * attack speed.
 *
 * OOP: INHERITANCE. AMobaCharacter -> AMinion -> ASmallMinion, ABigMinion.
 *      Gets team, health, armor, damage and status effects from AMobaCharacter,
 *      so towers, heroes and abilities hit minions with the same code as heroes.
 * OOP: ABSTRACTION. UCLASS(Abstract): only the concrete minions are spawned.
 * OOP: POLYMORPHISM. GetBodyComponent() is pure virtual-style: each minion
 *      says which component is its model (a static mesh for the small one,
 *      the skeletal mesh for the big one) and the shared hover code bobs it.
 *      HandleDeath() is overridden to remove the body after a moment.
 *      PerformAttack() is virtual, so a future minion type can attack differently
 *      (e.g. a melee swing) while the controller still just calls TryAttack().
 */
UCLASS(Abstract)
class ALLEYLOCK_API AMinion : public AMobaCharacter
{
	GENERATED_BODY()

public:
	AMinion();

	virtual void Tick(float DeltaSeconds) override;

	/** Where this minion is heading: the enemy team's active structure, or null if it has none left. */
	AStructure* GetLaneGoal() const;

	/** How far from a target's edge the minion stops walking: just inside its attack range. */
	float GetStopDistance() const;

	/** Distance between this minion's edge and Target's edge (a structure's edge is its hit box). */
	float GetEdgeDistanceTo(const AActor* Target) const;

	/** Target is within attack range, plus Leeway (cm). */
	bool IsInAttackRange(const AActor* Target, float Leeway = 0.f) const;

	/** Enemies this close (centre to centre) get its attention. */
	float GetAggroRange() const { return AggroRange; }

	/** Extra range a target may drift past while the minion is already shooting it. */
	float GetAttackRangeLeeway() const { return AttackRangeLeeway; }

	/**
	 * Faces Target and shoots it if the attack is ready (attack speed allows) and it is in range.
	 * Returns true if it fired. The controller calls this every think while it stands in range.
	 */
	bool TryAttack(AActor* Target);

protected:
	virtual void BeginPlay() override;
	virtual void HandleDeath(AActor* Killer) override;

	/** The model to bob up and down. Each minion type returns its own. */
	virtual USceneComponent* GetBodyComponent() const PURE_VIRTUAL(AMinion::GetBodyComponent, return nullptr;);

	/** Health, damage, attack speed, range and walk speed. Set by each minion type. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion")
	FStatBlock BaseStats;

	/** Stops this far short of the goal's attack range edge, so it ends up comfortably in range. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion", meta = (ClampMin = "0"))
	float StopInsideRange = 50.f;

	/** Fires one shot at Target. Virtual so other minion types can attack their own way. */
	virtual void PerformAttack(AActor* Target);

	/** Notices enemies within this distance and goes after them (cm, centre to centre). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Attack", meta = (ClampMin = "0"))
	float AggroRange = 900.f;

	UPROPERTY(EditDefaultsOnly, Category = "Minion|Attack")
	TSubclassOf<AMinionProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, Category = "Minion|Attack", meta = (ClampMin = "1"))
	float ProjectileSpeed = 1600.f;

	/** Size of the shot (1 = the 30 cm default ball). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Attack", meta = (ClampMin = "0.05"))
	float ProjectileScale = 0.7f;

	/** Where the shot leaves from, relative to the minion (forward, right, up, in cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Attack")
	FVector MuzzleOffset = FVector(50.f, 0.f, 20.f);

	/** Keeps shooting a target that drifts this far past attack range, so it doesn't stop-start at the edge (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Attack", meta = (ClampMin = "0"))
	float AttackRangeLeeway = 75.f;

	/** Seconds the body stays after death before it is removed. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion", meta = (ClampMin = "0"))
	float CorpseTime = 1.5f;

	/** How far the model floats up and down (cm). Both minion models hover. 0 = no bob. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Hover", meta = (ClampMin = "0"))
	float HoverBobHeight = 6.f;

	/** Up-and-down cycles per second. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Hover", meta = (ClampMin = "0"))
	float HoverBobSpeed = 0.8f;

private:
	/** The body's resting spot (from the Blueprint/constructor), bobbed around in Tick. */
	FVector BodyRestLocation = FVector::ZeroVector;

	/** Random start of the bob, so a wave doesn't bob in lockstep. */
	float HoverPhase = 0.f;

	/** World time when the next shot is allowed. */
	double NextAttackTime = 0.0;
};
