#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/MobaTypes.h"
#include "EnemyOutlineSubsystem.generated.h"

class AActor;
class UMaterialInterface;
class UMeshComponent;

/**
 * Gives enemy minions and towers a red outline, so they stand out from your
 * own side at a glance. Runs by itself in every game world, nothing to place.
 *
 * How it works (Unreal's "custom depth stencil"):
 *   1. A few times a second it marks the model of every living minion and
 *      structure (tower, core) with a stencil number for its team
 *      (BlueStencil / RedStencil), and unmarks dead ones.
 *   2. It gives every local player's camera a UEnemyOutlineCameraModifier,
 *      which runs the outline post-process material (M_EnemyOutline) on that
 *      player's view, set to the OTHER team's number. The material draws a
 *      line around the pixels that carry that number.
 * So in split-screen each half outlines its own enemies, and friendly units
 * never get an outline.
 *
 * During an ultimate's blackout (UUltimateBlackoutSubsystem) it also marks the
 * units without an outline, with VisibleStencil, because the blackout leaves
 * exactly the marked pixels visible.
 *
 * Needs r.CustomDepth=3 (Config/DefaultEngine.ini). Values live in
 * Config/DefaultGame.ini under [/Script/Alleylock.EnemyOutlineSubsystem].
 *
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 *      Initialize / Tick / DoesSupportWorldType (POLYMORPHISM).
 * OOP: COMPOSITION. Hands the per-screen drawing to a camera modifier per player.
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UEnemyOutlineSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Turn the whole effect on or off. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline")
	bool bEnabled = true;

	/** Outline enemy minions. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline")
	bool bOutlineMinions = true;

	/** Outline enemy towers and the core. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline")
	bool bOutlineStructures = true;

	/** Outline the enemy hero too (off: only minions and towers were asked for). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline")
	bool bOutlineHeroes = false;

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline")
	FLinearColor OutlineColour = FLinearColor(1.f, 0.05f, 0.03f);

	/** Line width in screen pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline", meta = (ClampMin = "0.5"))
	float OutlineThickness = 2.f;

	/** 0 = invisible, 1 = solid line. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline", meta = (ClampMin = "0", ClampMax = "1"))
	float OutlineOpacity = 1.f;

	/** Stencil number Blue units are drawn with (1-255). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline", meta = (ClampMin = "1", ClampMax = "255"))
	int32 BlueStencil = 1;

	/** Stencil number Red units are drawn with (1-255). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline", meta = (ClampMin = "1", ClampMax = "255"))
	int32 RedStencil = 2;

	/** Post-process material. Needs scalars EnemyStencil, Thickness, Opacity and vector Colour. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline")
	TSoftObjectPtr<UMaterialInterface> OutlineMaterial;

	/** Seconds between re-marking units (new minions, deaths). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Outline", meta = (ClampMin = "0.05"))
	float RefreshInterval = 0.2f;

private:
	/** Marks (or unmarks) every minion, structure and hero with its team's stencil. */
	void RefreshMarks();

	/** Sets custom depth + stencil on an actor's model meshes. Stencil 0 = take it off. */
	static void MarkActor(AActor* Actor, uint8 Stencil);

	/** Gives each local player's camera an outline modifier, if it doesn't have one yet. */
	void AddModifiersToPlayers();

	/** Like MarkActor, for one mesh. */
	static void MarkMesh(UMeshComponent& Mesh, uint8 Stencil);

	uint8 StencilFor(ETeam Team) const;

	/** The number a mesh should have now: its team's if outlined, VisibleStencil during a blackout, else 0. */
	uint8 MarkFor(bool bOutlined, ETeam Team) const;

	bool HasOutlines() const { return bEnabled && LoadedMaterial; }

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;

	float TimeToRefresh = 0.f;

	/** A player's screen is dark for their ultimate (as of the last tick). */
	bool bBlackout = false;
};
