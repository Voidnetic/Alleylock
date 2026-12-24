#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BushVolume.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/**
 * One patch of tall grass, like the brush in League of Legends. A hero whose
 * centre is inside it can't be seen by the enemy (UStealthSubsystem decides
 * who sees whom; this class only knows where the grass is).
 *
 * The grass is planted by this actor to fill Patch Size, so the grass you see
 * and the area that hides you are always the same: change Patch Size, move or
 * rotate the actor and both follow. Nothing in it has collision, so heroes walk
 * through and clicks and ability aim reach the floor.
 *
 * To add one: drag Bush Volume (C++ Classes > Alleylock > Stealth) onto the
 * floor. The actor's position is the middle of the patch, at floor height.
 *
 * OOP: ENCAPSULATION. The box and the grass are private; other code only asks Contains().
 * OOP: COMPOSITION. A bush has a box (the area) and an instanced mesh (all its
 *      grass plants, drawn together so a full patch stays cheap).
 */
UCLASS()
class ALLEYLOCK_API ABushVolume : public AActor
{
	GENERATED_BODY()

public:
	ABushVolume();

	/** True if Location is in the patch (measured flat, with room above and below for jumps and slopes). */
	bool Contains(const FVector& Location) const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Length (X) and width (Y) of the patch in cm: the grass and the hiding area. */
	UPROPERTY(EditAnywhere, Category = "Bush", meta = (ClampMin = "50"))
	FVector2D PatchSize = FVector2D(1000.f, 400.f);

	/** Height of the hiding area above the floor (cm). */
	UPROPERTY(EditAnywhere, Category = "Bush", meta = (ClampMin = "50"))
	float AreaHeight = 300.f;

	UPROPERTY(EditAnywhere, Category = "Bush|Grass")
	TObjectPtr<UStaticMesh> GrassMesh;

	/** Drawn instead of the model's own material, which goes almost black in the moonlight. Empty = the model's own. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass")
	TObjectPtr<UMaterialInterface> GrassMaterial;

	/** Average height of the plants (cm). A hero is about 190 tall. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass", meta = (ClampMin = "1"))
	float GrassHeight = 150.f;

	/** How much plants differ in height: 0.15 = up to 15% taller or shorter. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass", meta = (ClampMin = "0", ClampMax = "0.9"))
	float HeightVariation = 0.15f;

	/** Width of a plant compared to its height (1 = the model's own shape). */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass", meta = (ClampMin = "0.1"))
	float WidthScale = 1.15f;

	/** Distance between plants (cm). Smaller = thicker grass. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass", meta = (ClampMin = "15"))
	float PlantSpacing = 32.f;

	/** How far plants stray from their even grid, as a share of Plant Spacing. 0 = perfectly straight rows. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass", meta = (ClampMin = "0", ClampMax = "0.5"))
	float Scatter = 0.35f;

	/** Plants lean up to this many degrees in a random direction, so the patch looks full from above. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass", meta = (ClampMin = "0", ClampMax = "45"))
	float MaxLean = 14.f;

	/** Patches with the same seed and size look exactly the same. */
	UPROPERTY(EditAnywhere, Category = "Bush|Grass")
	int32 RandomSeed = 1;

private:
	/** Sizes the box and plants the grass again from the settings above. */
	void Rebuild();

	/** The hiding area. No collision: UStealthSubsystem asks Contains() instead. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Area;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Grass;
};
