#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "StatusAbility.generated.h"

/**
 * Puts a status effect (the Status setting) on yourself or on one enemy:
 * shields and buffs on yourself, stuns/slows/poison on an enemy.
 * When targeting an enemy it picks the one nearest the aim point within Range,
 * and does nothing (no mana or cooldown spent) if there isn't one.
 */
UCLASS()
class ALLEYLOCK_API UStatusAbility : public UAbility
{
	GENERATED_BODY()

public:
	UStatusAbility();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status")
	bool bTargetSelf = true;

protected:
	virtual bool Activate(const FVector& AimTarget) override;
};
