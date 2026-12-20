#pragma once

#include "CoreMinimal.h"
#include "Characters/Minions/Minion.h"
#include "BigMinion.generated.h"

class UAnimationAsset;

/**
 * The heavy minion: more health and a slow, hard-hitting ranged shot.
 * Comes in every other wave (1 big + 2 small).
 *
 * Its model is skeletal, so it uses the character's own Mesh and loops
 * IdleAnimation on it (no Animation Blueprint needed yet).
 *
 * OOP: INHERITANCE + POLYMORPHISM. Only sets its stats and model, and
 * overrides GetBodyComponent() to hand AMinion the skeletal mesh.
 */
UCLASS()
class ALLEYLOCK_API ABigMinion : public AMinion
{
	GENERATED_BODY()

public:
	ABigMinion();

protected:
	virtual void BeginPlay() override;
	virtual USceneComponent* GetBodyComponent() const override;

	/** Looped on the model the whole time. */
	UPROPERTY(EditDefaultsOnly, Category = "Minion|Animation")
	TObjectPtr<UAnimationAsset> IdleAnimation;
};
