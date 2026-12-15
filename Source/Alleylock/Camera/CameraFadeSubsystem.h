#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CameraFadeSubsystem.generated.h"

class APawn;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class UTexture;

/** One mesh that is (or was just) between a camera and its hero, with what we need to put it back. */
USTRUCT()
struct FFadedMesh
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<UStaticMeshComponent> Mesh;

	/** The mesh's own materials, restored once it is fully visible again. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials;

	/** See-through copies shown while faded, one per material slot. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FadeMaterials;

	/** How far through the fade it is: 0 = solid, 1 = fully faded. Eased before it becomes opacity. */
	float Progress = 0.f;

	/** Still in the way this frame? */
	bool bBlocking = false;
};

/**
 * Fades walls and props that stand between a player's camera and their hero,
 * so the hero is never hidden. Works for every local player (split screen)
 * and every control scheme, with no setup: Unreal creates one per game world.
 *
 * Each frame it sweeps spheres from each camera to its hero, to the ground
 * around the hero on the camera's side, and to the ground under the camera
 * (the bottom of the screen). Any static mesh they touch gets its materials
 * swapped for a see-through copy that eases in; once nothing blocks anymore
 * it eases back up and the real materials return. Floors are never faded.
 *
 * Values live in Config/DefaultGame.ini under [/Script/Alleylock.CameraFadeSubsystem].
 *
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 * Initialize / Tick / DoesSupportWorldType (POLYMORPHISM: the engine only
 * calls the base-class versions).
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UCameraFadeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** How see-through a blocking mesh becomes (0 = invisible, 1 = solid). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FadedOpacity = 0.3f;

	/** Seconds a fade out (or back in) takes. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FadeTime = 0.6f;

	/** Radius of each sweep: bigger catches meshes that only cover part of the hero. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float TraceRadius = 40.f;

	/** How far around the hero (camera side) the ground is kept visible. 0 = only the hero. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float ClearRadius = 500.f;

	/** Meshes whose top is less than this above the hero's feet count as floor and never fade. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FloorHeight = 30.f;

	/** Colour multiplied over the faded mesh. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	FLinearColor FadeTint = FLinearColor(0.8f, 0.8f, 0.85f);

	/** Translucent material used while faded. Needs the parameters SlateUI (texture),
	 *  TintColorAndOpacity (colour) and OpacityFromTexture (scalar). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	TSoftObjectPtr<UMaterialInterface> FadeMaterial;

private:
	/** Sweeps from the camera to the hero and the ground around it, marking every mesh in between. */
	void MarkBlockers(const FVector& CameraLocation, const APawn* Hero);

	/** One sweep from Start to End; marks the meshes it touches (floors and pawns skipped). */
	void SweepAndMark(const FVector& Start, const FVector& End, const APawn* Hero, float FeetZ);

	/** Finds or starts a fade entry for this mesh. */
	FFadedMesh* FindOrAddFade(UStaticMeshComponent* Mesh);

	/** Puts the mesh's own materials back. */
	static void Restore(FFadedMesh& Fade);

	/** Best guess at a material's colour texture, so the faded mesh still looks like itself. */
	static UTexture* FindColorTexture(const UMaterialInterface* Material);

	/** Sets the fade progress and pushes the eased opacity to the fade materials. */
	void SetProgress(FFadedMesh& Fade, float Progress) const;

	UPROPERTY(Transient)
	TArray<FFadedMesh> Fades;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedFadeMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> WhiteTexture;
};
