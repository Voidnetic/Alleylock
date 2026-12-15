#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "HeldWeaponComponent.generated.h"

/**
 * A weapon (or any prop) a hero holds in its hand. Add it to a hero Blueprint,
 * set its Static Mesh and Hand Socket, and it attaches itself to that bone or
 * socket of the hero's skeletal mesh, so it follows every animation.
 * Its own Location/Rotation/Scale are then relative to the hand.
 * (A plain Static Mesh component can do this too, but only by picking the
 * parent socket in the editor by hand; this one does it from a property.)
 *
 * OOP: INHERITANCE + POLYMORPHISM. Extends UStaticMeshComponent and overrides
 * its virtual OnRegister(), which the engine calls when the component is set up.
 */
UCLASS(ClassGroup = (Alleylock), meta = (BlueprintSpawnableComponent))
class ALLEYLOCK_API UHeldWeaponComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UHeldWeaponComponent();

	/** Bone or socket of the hero's skeletal mesh to hold the weapon with (e.g. hand_r). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Held Weapon")
	FName HandSocket = TEXT("hand_r");

protected:
	virtual void OnRegister() override;
};
