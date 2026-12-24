#pragma once

#include "CoreMinimal.h"
#include "Characters/Minions/Camps/NeutralCamp.h"
#include "MediumCamp.generated.h"

/**
 * The medium camp: 1 big minion, back 20 seconds after it dies.
 *
 * OOP: INHERITANCE. Everything a camp does is in ANeutralCamp; this only sets the values.
 */
UCLASS()
class ALLEYLOCK_API AMediumCamp : public ANeutralCamp
{
	GENERATED_BODY()

public:
	AMediumCamp();
};
