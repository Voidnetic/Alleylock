#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Fighter.generated.h"

/**
 * Fighter (Bruiser): durable melee duelist with steady damage. Best health growth.
 *
 *   Passive  Bloodthirst - basic attacks heal for 12% of the damage dealt
 *   Q        Lunge       - dash that hits enemies where it lands
 *   W        Cleave      - area around self
 *   E        Battle Cry  - attack damage buff on self
 *   R        Decimate    - vanish, 20 slashes around the cast point in 2 s, reappear with a big slash
 */
UCLASS()
class ALLEYLOCK_API AFighter : public AHero
{
	GENERATED_BODY()

public:
	AFighter();

protected:
	virtual void OnBasicAttackHit(AActor* Target, float DamageDealt) override;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Passive", meta = (ClampMin = "0"))
	float LifeStealFraction = 0.12f;
};
