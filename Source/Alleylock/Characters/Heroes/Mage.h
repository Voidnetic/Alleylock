#pragma once

#include "CoreMinimal.h"
#include "Characters/Hero.h"
#include "Mage.generated.h"

/**
 * Mage: ranged burst damage. Low health, high ability power. Ranged basic attack.
 *
 *   Passive  Siphon       - regain 15 mana whenever an ability damages an enemy
 *   Q        Arc Bolt     - fast skillshot
 *   W        Static Field - delayed area at the aim point: damage + 30% slow
 *   E        Blink        - short teleport
 *   R        Thunderstorm - six small lightning bolts around her, then a grand one at the aim point
 */
UCLASS()
class ALLEYLOCK_API AMage : public AHero
{
	GENERATED_BODY()

public:
	AMage();

protected:
	virtual void OnAbilityHit(AActor* Target, float DamageDealt) override;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Passive", meta = (ClampMin = "0"))
	float ManaPerAbilityHit = 15.f;
};
