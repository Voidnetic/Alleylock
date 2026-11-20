#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Tank.generated.h"

/**
 * Tank: very durable, low damage, controls the enemy. Highest health and armor.
 *
 * Week 3/4: override hooks here to build the passive, e.g.
 *   virtual float ModifyIncomingDamage(float Amount, AActor* Attacker) override; // take less damage
 */
UCLASS()
class ALLEYLOCK_API ATank : public AHero
{
	GENERATED_BODY()

public:
	ATank();
};
