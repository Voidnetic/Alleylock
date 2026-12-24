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

	/** Share of the hero this mesh hides this frame (0 = none, 1 = all of it). */
	float Coverage = 0.f;
};

/**
 * Fades walls and props that stand between a player's camera and their hero,
 * so the hero is never hidden. Works for every local player (split screen)
 * and every control scheme, with no setup: Unreal creates one per game world.
 *
 * Each frame it traces lines from each camera to a grid of points on its hero
 * (feet to head, left to right). A static mesh only fades when it actually
 * hides some of those points, and the more of the hero it hides the more it
 * fades: walking behind a wall fades it in step, walking out brings it back.
 * Standing next to a mesh does nothing. Floors are never faded.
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

	/** Best guess at a material's colour texture, so a see-through copy still looks like the real thing. Also used by UStealthSubsystem. */
	static UTexture* FindColorTexture(const UMaterialInterface* Material);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** How see-through a blocking mesh becomes (0 = invisible, 1 = solid). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FadedOpacity = 0.3f;

	/** Seconds to go all the way from solid to faded (or back); smooths the follow. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FadeTime = 0.4f;

	/** Share of the hero that must be hidden for a full fade (0.5 = half the hero hidden fades it fully). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera|Fade")
	float FullFadeCoverage = 0.5f;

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
	/** Traces from the camera to points on the hero and records how much of it each mesh hides. */
	void MarkBlockers(const FVector& CameraLocation, const APawn* Hero);

	/** Static meshes a line from Start to End passes through (floors and pawns skipped). */
	void FindBlockers(const FVector& Start, const FVector& End, const APawn* Hero, float FeetZ,
		TArray<UStaticMeshComponent*>& OutMeshes) const;

	/** Finds or starts a fade entry for this mesh. */
	FFadedMesh* FindOrAddFade(UStaticMeshComponent* Mesh);

	/** Puts the mesh's own materials back. */
	static void Restore(FFadedMesh& Fade);

	/** Sets the fade progress and pushes the eased opacity to the fade materials. */
	void SetProgress(FFadedMesh& Fade, float Progress) const;

	UPROPERTY(Transient)
	TArray<FFadedMesh> Fades;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedFadeMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> WhiteTexture;
};
