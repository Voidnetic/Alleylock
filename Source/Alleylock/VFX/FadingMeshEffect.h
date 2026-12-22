#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FadingMeshEffect.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Base for short-lived glowing effects made of one flat plane with an emissive material
 * (the Fighter's ultimate slashes and its ground ring). Spawned from C++, animates itself
 * every frame and removes itself when its Lifetime is over. No Niagara needed, so it stays
 * very light even with many on screen.
 *
 * The material needs a vector parameter "Colour" and a scalar parameter "Opacity"
 * (M_FlurrySlash / M_FlurryRing in Content/VFX/Flurry).
 *
 * OOP: ABSTRACTION + TEMPLATE METHOD. Tick() works out how far through its life the effect is
 * (Alpha, 0 to 1) and calls the virtual UpdateEffect(Alpha); each subclass only decides how it
 * looks at that moment (AFlurrySlashEffect stretches, flashes and thins out, AFlurryRingEffect
 * fades in, holds and fades out). The timing and clean-up stay here.
 */
UCLASS(Abstract)
class ALLEYLOCK_API AFadingMeshEffect : public AActor
{
	GENERATED_BODY()

public:
	AFadingMeshEffect();

	/** Sets the material's "Colour" parameter. */
	void SetColour(const FLinearColor& NewColour);

	/** Seconds before the effect removes itself (call right after spawning to change the default). */
	void SetLifetime(float Seconds);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** How the effect looks at Alpha (0 = just spawned, 1 = about to be removed). */
	virtual void UpdateEffect(float Alpha) PURE_VIRTUAL(AFadingMeshEffect::UpdateEffect, );

	/** Sets a scalar parameter on this effect's own material instance. */
	void SetMaterialScalar(FName Name, float Value);

	/** Seconds since it was spawned. */
	float GetAge() const { return Age; }

	/** Fixed root at the spawn point. The mesh hangs off it so subclasses can move/scale the mesh
	 * relative to where the effect was spawned (moving a root component would move it in world space). */
	UPROPERTY(VisibleAnywhere, Category = "Effect")
	TObjectPtr<USceneComponent> Root;

	/** A flat 100 x 100 cm plane, facing up, centred on the actor. */
	UPROPERTY(VisibleAnywhere, Category = "Effect")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	TObjectPtr<UMaterialInterface> Material;

	UPROPERTY(EditDefaultsOnly, Category = "Effect", meta = (ClampMin = "0.01"))
	float Lifetime = 0.15f;

private:
	UMaterialInstanceDynamic* GetDynamicMaterial();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;

	float Age = 0.f;
};
