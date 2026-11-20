#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Mage.generated.h"

/**
 * Mage: ranged burst damage. Low health, high ability power.
 *
 * Week 3/4: override hooks here to build the passive, e.g.
 *   bonus ability damage, or mana back when an ability hits
 */
UCLASS()
class ALLEYLOCK_API AMage : public AHero
{
	GENERATED_BODY()

public:
	AMage();
};
