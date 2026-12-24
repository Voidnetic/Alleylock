#pragma once

#include "CoreMinimal.h"
#include "Characters/Minions/Camps/NeutralCamp.h"
#include "SmallCamp.generated.h"

/**
 * The small camp: 3 small minions, back 15 seconds after the last one dies.
 *
 * OOP: INHERITANCE. Everything a camp does is in ANeutralCamp; this only sets the values.
 */
UCLASS()
class ALLEYLOCK_API ASmallCamp : public ANeutralCamp
{
	GENERATED_BODY()

public:
	ASmallCamp();
};
