#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "ProjectileAbility.generated.h"

class AProjectile;

/** Fires a skillshot toward the aim point. Hits the first enemy in its path. */
UCLASS()
class ALLEYLOCK_API UProjectileAbility : public UAbility
{
	GENERATED_BODY()

public:
	UProjectileAbility();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Projectile")
	float ProjectileSpeed = 1800.f;

	/** Swap for a Blueprint child of AProjectile to give it a custom look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Projectile")
	TSubclassOf<AProjectile> ProjectileClass;

	/** The projectile always flies its full range, so the line goes all the way out. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

protected:
	virtual bool Activate(const FVector& AimTarget) override;
};
