#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Core/MobaTypes.h"
#include "Damageable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UDamageable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything that can be hit: heroes, minions, towers, the core.
 *
 * OOP: INTERFACE. Heroes/minions (AMobaCharacter) and towers/cores (AStructure)
 * have no common parent except AActor, but all of them implement this, so one
 * piece of attack code can damage any of them:
 *
 *     if (IDamageable* Target = Cast<IDamageable>(HitActor))
 *         Target->ReceiveDamage(50.f, this);
 *
 * Shared contract between Hassan and Rayyan, so change it together.
 *
 * Note: it is called ReceiveDamage, not TakeDamage, because AActor already
 * has a virtual TakeDamage() with different parameters, and reusing the name
 * would hide the engine's version.
 */
class ALLEYLOCK_API IDamageable
{
	GENERATED_BODY()

public:
	/**
	 * Deal damage to this object.
	 * @param Amount    Raw damage before armor and passives.
	 * @param Attacker  Who caused it (the hero/minion/tower, not the projectile). Gets kill credit.
	 * @return          Damage actually dealt after all reductions.
	 */
	virtual float ReceiveDamage(float Amount, AActor* Attacker) = 0;

	virtual ETeam GetTeam() const = 0;

	virtual bool IsAlive() const = 0;

	/** Team of any actor; Neutral if it does not implement IDamageable. */
	static ETeam GetTeamOf(const AActor* Actor);

	/** True if both actors are damageable and on opposing teams. */
	static bool AreEnemies(const AActor* A, const AActor* B);
};
