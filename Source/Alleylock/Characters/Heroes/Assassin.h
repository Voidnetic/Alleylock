#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Assassin.generated.h"

/**
 * Assassin: mobile melee burst; dives in, then escapes. Low health, high damage and speed.
 *
 *   Passive  Execute       - 25% more damage to targets below 40% health
 *   Q        Shadow Strike - dash that hits enemies where it lands
 *   W        Venom         - poison the nearest enemy in melee range
 *   E        Smoke Veil    - 40% move speed boost on self
 *   R        Hellrend      - charges, then a long thin wall of fire that burns whoever touches it
 */
UCLASS()
class ALLEYLOCK_API AAssassin : public AHero
{
	GENERATED_BODY()

public:
	AAssassin();

protected:
	virtual float ModifyOutgoingDamage(float Amount, AActor* Target, EDamageKind Kind) override;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Passive", meta = (ClampMin = "0", ClampMax = "1"))
	float ExecuteHealthThreshold = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Passive", meta = (ClampMin = "1"))
	float ExecuteDamageMultiplier = 1.25f;
};
