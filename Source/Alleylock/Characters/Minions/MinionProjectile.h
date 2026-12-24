#pragma once

#include "CoreMinimal.h"
#include "Combat/Projectile.h"
#include "MinionProjectile.generated.h"

class UMaterialInterface;

/**
 * A minion's shot: a small glowing ball in its team's colour (blue / red, peach for camps)
 * that homes in on one target.
 *
 * Against a tower or core it homes in on the structure's hit box at its base
 * instead of the actor's origin, because the core's model (and so its origin)
 * floats high above the box that actually takes hits.
 *
 * OOP: INHERITANCE. Reuses all of AProjectile (flying, homing, hitting only
 * its target, dealing damage through the shooter) and only adds the colour
 * and where to aim.
 */
UCLASS()
class ALLEYLOCK_API AMinionProjectile : public AProjectile
{
	GENERATED_BODY()

public:
	AMinionProjectile();

	/** Launches it at Target (homing) and colours it for the shooter's team. */
	void LaunchAt(AActor* Shooter, AActor* Target, float Damage, float Speed, ETeam Team);

protected:
	/** Needs a vector parameter "Colour" and a scalar "Glow" (the tower laser material has both). */
	UPROPERTY(EditDefaultsOnly, Category = "Minion Shot")
	TObjectPtr<UMaterialInterface> GlowMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Minion Shot")
	FLinearColor BlueColour = FLinearColor(0.1f, 0.4f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "Minion Shot")
	FLinearColor RedColour = FLinearColor(1.f, 0.08f, 0.05f);

	/** Shots of the neutral camps' minions. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion Shot")
	FLinearColor CampColour = FLinearColor(1.f, 0.45f, 0.2f);

	UPROPERTY(EditDefaultsOnly, Category = "Minion Shot", meta = (ClampMin = "0"))
	float Glow = 8.f;
};
