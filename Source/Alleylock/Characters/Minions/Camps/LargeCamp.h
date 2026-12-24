#pragma once

#include "CoreMinimal.h"
#include "Characters/Minions/Camps/NeutralCamp.h"
#include "LargeCamp.generated.h"

/**
 * The large camp: 1 big and 2 small minions, back 30 seconds after the last one dies.
 *
 * OOP: INHERITANCE. Everything a camp does is in ANeutralCamp; this only sets the values.
 */
UCLASS()
class ALLEYLOCK_API ALargeCamp : public ANeutralCamp
{
	GENERATED_BODY()

public:
	ALargeCamp();
};
