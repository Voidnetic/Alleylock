#pragma once

#include "CoreMinimal.h"
#include "Structures/Structure.h"
#include "Tower.generated.h"

/**
 * A lane tower. Each team has four (outer, middle, inner, base gate); only
 * the one closest to mid can be damaged (see AStructure::IsActive).
 *
 * Attacking enemies in range comes later; for now it is a damageable,
 * team-owned objective.
 *
 * OOP: INHERITANCE. Gets team, health, the "enemies only" and "front tower
 * only" damage rules from AStructure; only sets its own defaults here.
 */
UCLASS()
class ALLEYLOCK_API ATower : public AStructure
{
	GENERATED_BODY()

public:
	ATower();
};
