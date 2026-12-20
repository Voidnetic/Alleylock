#pragma once

#include "CoreMinimal.h"
#include "Characters/Minions/Minion.h"
#include "SmallMinion.generated.h"

class UStaticMeshComponent;

/**
 * The common minion: a small hovering drone with low health and a quick,
 * weak ranged shot. Every wave has two or three of them.
 *
 * Its model is a static mesh (no skeleton), so it uses its own Body component
 * and hides the skeletal mesh every ACharacter has.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Only sets its stats and model, and
 * overrides GetBodyComponent() to hand AMinion its static mesh.
 */
UCLASS()
class ALLEYLOCK_API ASmallMinion : public AMinion
{
	GENERATED_BODY()

public:
	ASmallMinion();

protected:
	virtual USceneComponent* GetBodyComponent() const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Body;
};
