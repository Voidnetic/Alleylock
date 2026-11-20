#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Fighter.generated.h"

/**
 * Fighter: durable melee duelist with steady damage. Best health growth per level.
 *
 * Week 3/4: override hooks here to build the passive, e.g.
 *   OnBasicAttackHit() override -> heal a bit on every hit
 */
UCLASS()
class ALLEYLOCK_API AFighter : public AHero
{
	GENERATED_BODY()

public:
	AFighter();
};
