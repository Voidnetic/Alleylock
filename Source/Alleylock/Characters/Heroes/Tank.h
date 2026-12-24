#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Tank.generated.h"

/**
 * Tank: very durable, low damage, controls the enemy. Highest health and armor.
 *
 *   Passive  Plated       - takes 10% less damage from everything
 *   Q        Seismic Slam - area around self: damage + 40% slow
 *   W        Iron Skin    - shield on self
 *   E        Grapple Bolt - skillshot: damage + 1s stun
 *   R        Earthshatter - slam that throws enemies through three growing rings of rocks
 */
UCLASS()
class ALLEYLOCK_API ATank : public AHero
{
	GENERATED_BODY()

public:
	ATank();

protected:
	virtual float ModifyIncomingDamage(float Amount, AActor* Attacker) override;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Passive", meta = (ClampMin = "0", ClampMax = "1"))
	float DamageReduction = 0.1f;
};
