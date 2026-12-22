#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AfterimageEffect.generated.h"

class UPoseableMeshComponent;
class USkeletalMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * A glowing copy of a hero frozen in the pose they were in, which fades out and removes itself.
 * The Mage's Blink leaves a few of these between where she was and where she landed.
 *
 * Material: Content/VFX/Blink/M_Afterimage (additive, unlit; parameters Colour, Opacity).
 *
 * OOP: ENCAPSULATION. UDashAbility only calls SpawnFrom(); the pose copy, the material and the
 * fade are private to this class.
 */
UCLASS()
class ALLEYLOCK_API AAfterimageEffect : public AActor
{
	GENERATED_BODY()

public:
	AAfterimageEffect();

	/** Leaves a copy of Source, in its current pose, at MeshTransform. It fades out over Duration seconds. */
	static AAfterimageEffect* SpawnFrom(TSubclassOf<AAfterimageEffect> Class, USkeletalMeshComponent* Source,
		const FTransform& MeshTransform, const FLinearColor& Colour, float Duration);

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Effect")
	TObjectPtr<UPoseableMeshComponent> Body;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	TObjectPtr<UMaterialInterface> Material;

	/** Brightness when it appears. */
	UPROPERTY(EditDefaultsOnly, Category = "Effect", meta = (ClampMin = "0"))
	float StartOpacity = 0.8f;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;

	float Lifetime = 0.3f;
	float Age = 0.f;
};
