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

	float Opacity = 1.f;

	/** Still in the way this frame? */
	bool bBlocking = false;
};

/**
 * Fades walls and props that stand between a player's camera and their hero,
 * so the hero is never hidden. Works for every local player (split screen)
 * and every control scheme, with no setup: Unreal creates one per game world.
 *
 * Each frame it sweeps a sphere from each camera to its hero. Any static mesh
 * it touches gets its materials swapped for a see-through copy that fades in;
 * once nothing blocks anymore it fades back up and the real materials return.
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

	/** Opacity change per second while fading in or out. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FadeSpeed = 4.f;

	/** Radius of the camera-to-hero sweep: bigger catches meshes that only cover part of the hero. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float TraceRadius = 40.f;

	/** Colour multiplied over the faded mesh. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	FLinearColor FadeTint = FLinearColor(0.8f, 0.8f, 0.85f);

	/** Translucent material used while faded. Needs the parameters SlateUI (texture),
	 *  TintColorAndOpacity (colour) and OpacityFromTexture (scalar). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	TSoftObjectPtr<UMaterialInterface> FadeMaterial;

private:
	/** Sweeps from Camera to Hero and marks every mesh in between as blocking. */
	void MarkBlockers(const FVector& CameraLocation, const APawn* Hero);

	/** Finds or starts a fade entry for this mesh. */
	FFadedMesh* FindOrAddFade(UStaticMeshComponent* Mesh);

	/** Puts the mesh's own materials back. */
	static void Restore(FFadedMesh& Fade);

	/** Best guess at a material's colour texture, so the faded mesh still looks like itself. */
	static UTexture* FindColorTexture(const UMaterialInterface* Material);

	void SetOpacity(FFadedMesh& Fade, float Opacity) const;

	UPROPERTY(Transient)
	TArray<FFadedMesh> Fades;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedFadeMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> WhiteTexture;
};
