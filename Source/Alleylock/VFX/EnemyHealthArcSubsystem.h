#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/MobaTypes.h"
#include "EnemyHealthArcSubsystem.generated.h"

class AMobaCharacter;
class APlayerController;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * Health bars for enemy units (minions and heroes): an orange half-circle on
 * the floor, curving around the south side of the unit (the screen-bottom
 * side, towards the camera). It's the same idea as the tower health ring: the
 * arc gets shorter as the unit loses health, draining from the right end so
 * the left end stays put like a normal bar. Runs by itself in every game
 * world, nothing to place.
 *
 * Each unit gets one floor plane with M_UnitHealthArc. Only players on the
 * other team see it (it goes on the hidden list of same-team players), so in
 * split-screen each half sees only its own enemies' bars, and your own units
 * never get one. "South" follows the camera of the player who sees it.
 *
 * Values live in Config/DefaultGame.ini under
 * [/Script/Alleylock.EnemyHealthArcSubsystem] (defaults below if missing).
 *
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 *      Initialize / Tick / Deinitialize / DoesSupportWorldType (POLYMORPHISM).
 * OOP: COMPOSITION. Adds a component to each unit instead of changing the
 *      hero or minion classes, so it works for every AMobaCharacter subclass.
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UEnemyHealthArcSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Turn the whole effect on or off. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	bool bEnabled = true;

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	bool bShowOnMinions = true;

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	bool bShowOnHeroes = true;

	/** Emissive colour of the arc (above 1 = brighter). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	FLinearColor ArcColour = FLinearColor(2.f, 0.55f, 0.f);

	/** Gap between the unit's collision capsule and the inside of the arc (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0"))
	float ArcGap = 15.f;

	/** Width of the arc band (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "1"))
	float ArcThickness = 14.f;

	/** How much of a full circle the arc covers at full health (0.5 = half circle). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0.05", ClampMax = "1"))
	float ArcSpan = 0.5f;

	/** Opacity of the lost-health part (0 = not drawn, so the arc just gets shorter). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0", ClampMax = "1"))
	float EmptyAlpha = 0.f;

	/** Height above the bottom of the unit's capsule (cm), so it doesn't flicker with the floor. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	float HeightAboveFeet = 4.f;

	/** Needs vector "Colour", "Dir" and scalars "Health", "Inner", "Outer", "EmptyAlpha", "Alpha", "Span". */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	TSoftObjectPtr<UMaterialInterface> ArcMaterial;

	/** Seconds between looking for new units (health and position update every frame). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0.05"))
	float RefreshInterval = 0.2f;

private:
	/** One unit's arc. */
	struct FArc
	{
		TWeakObjectPtr<AMobaCharacter> Unit;
		TWeakObjectPtr<UStaticMeshComponent> Plane;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
	};

	/** Gives every minion/hero that doesn't have one yet an arc; forgets destroyed units. */
	void AddArcsToNewUnits();

	/** Health, size, direction and who-sees-it for one arc. */
	void UpdateArc(const FArc& Arc) const;

	bool WantsArc(const AMobaCharacter* Unit) const;

	/** The first local player not on Team: the one who sees this unit's arc (nullptr if none). */
	APlayerController* GetEnemyViewer(ETeam Team) const;

	TArray<FArc> Arcs;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;

	UPROPERTY(Transient)
	TObjectPtr<class UStaticMesh> PlaneMesh;

	float TimeToRefresh = 0.f;
};
