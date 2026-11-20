#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Assassin.generated.h"

/**
 * Assassin: mobile melee burst: dives in, then escapes. Low health, high damage and speed.
 *
 * Week 3/4: override hooks here to build the passive, e.g.
 *   bonus damage against targets below 30% health
 */
UCLASS()
class ALLEYLOCK_API AAssassin : public AHero
{
	GENERATED_BODY()

public:
	AAssassin();
};
