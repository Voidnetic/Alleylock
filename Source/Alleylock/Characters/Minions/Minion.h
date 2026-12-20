#pragma once

#include "CoreMinimal.h"
#include "Characters/MobaCharacter.h"
#include "Minion.generated.h"

class AStructure;

/**
 * A lane minion. Spawned in waves by AMinionWaveSpawner next to its team's
 * active tower, then walks down the alley toward the enemy team's active
 * structure (tower, then the next tower once that one falls, then the core).
 * Driven by an AMinionAIController, never by a player.
 *
 * OOP: INHERITANCE. AMobaCharacter -> AMinion -> ASmallMinion, ABigMinion.
 *      Gets team, health, armor, damage and status effects from AMobaCharacter,
 *      so towers, heroes and abilities hit minions with the same code as heroes.
 * OOP: ABSTRACTION. UCLASS(Abstract): only the concrete minions are spawned.
 * OOP: POLYMORPHISM. GetBodyComponent() is pure virtual-style: each minion
 *      says which component is its model (a static mesh for the small one,
 *      the skeletal mesh for the big one) and the shared hover code bobs it.
 *      HandleDeath() is overridden to remove the body after a moment.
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

	/** Distance from the goal's edge at which the minion stops walking (it will shoot from here once attacking is added). */
	float GetStopDistance() const;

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
};
