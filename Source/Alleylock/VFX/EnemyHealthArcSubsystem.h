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
 * Health bars for enemy units (minions and heroes) and, in green, for your own
 * team's minions: a half-octagon on
 * the floor, curving around the south side of the unit (the screen-bottom
 * side, towards the camera). It's the same idea as the tower health ring: the
 * arc gets shorter as the unit loses health, draining from the right end so
 * the left end stays put like a normal bar. A darker orange outline always
 * shows the full length, and it is drawn like a Limbus Company health bar:
 * straight facets, sharp cuts and a blotchy painted fill. Runs by itself in every game
 * world, nothing to place.
 *
 * Each unit gets a floor plane with M_UnitHealthArc that only the other team
 * sees, and each minion a second, green one that only its own team sees (the
 * plane goes on the hidden list of the other players). So in split-screen the
 * same minion is green in one half and orange in the other. "South" follows
 * the camera of the player who sees it.
 *
 * Heroes have a green one too, but their player only sees it during the blackout
 * of their own ultimate (UUltimateBlackoutSubsystem), while the HUD is hidden.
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

	/** Green arcs under the minions of your own team. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	bool bShowOnFriendlyMinions = true;

	/** Green arc under your own hero while your ultimate's blackout hides the HUD. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	bool bShowOnOwnHeroInBlackout = true;

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	FLinearColor FriendlyArcColour = FLinearColor(0.f, 0.35f, 0.04f);

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	FLinearColor FriendlyOutlineColour = FLinearColor(0.f, 0.05f, 0.01f);

	/** Emissive colour of the enemy arc (above 1 = brighter). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	FLinearColor ArcColour = FLinearColor(0.95f, 0.13f, 0.01f);

	/** Colour of the outline. It stays whole while the health inside it drains. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	FLinearColor OutlineColour = FLinearColor(0.14f, 0.02f, 0.f);

	/** Width of the outline (cm), taken from inside ArcThickness. 0 = no outline. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0"))
	float OutlineThickness = 3.5f;

	/** Hand-drawn look: how blotchy the paint and how uneven the ink lines are (0 = flat colour, straight lines). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0", ClampMax = "1.5"))
	float HandDrawnAmount = 1.f;

	/** Gap between the unit's collision capsule and the inside of the arc (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0"))
	float ArcGap = 15.f;

	/** Width of the arc band, outline included (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "1"))
	float ArcThickness = 19.f;

	/** How much of a full circle the arc covers at full health (0.5 = half circle). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0.05", ClampMax = "1"))
	float ArcSpan = 0.5f;

	/** Opacity of the lost-health part (0 = only the outline is left there). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0", ClampMax = "1"))
	float EmptyAlpha = 0.f;

	/** Height above the bottom of the unit's capsule (cm), so it doesn't flicker with the floor. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	float HeightAboveFeet = 4.f;

	/** Needs vector "Colour", "OutlineColour", "Dir" and scalars "Health", "Inner", "Outer", "EmptyAlpha", "Alpha", "Span", "OutlineWidth", "Roughness", "Seed". */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc")
	TSoftObjectPtr<UMaterialInterface> ArcMaterial;

	/** Seconds between looking for new units (health and position update every frame). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Enemy Health Arc", meta = (ClampMin = "0.05"))
	float RefreshInterval = 0.2f;

private:
	/** One unit's arc, for the other team or (bFriendly) for its own. */
	struct FArc
	{
		TWeakObjectPtr<AMobaCharacter> Unit;
		TWeakObjectPtr<UStaticMeshComponent> Plane;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
		bool bFriendly = false;
	};

	/** Gives every minion/hero that doesn't have one yet an arc; forgets destroyed units. */
	void AddArcsToNewUnits();

	void AddArc(AMobaCharacter* Unit, bool bFriendly);

	/** Health, size, direction and who-sees-it for one arc. */
	void UpdateArc(const FArc& Arc) const;

	bool WantsArc(const AMobaCharacter* Unit, bool bFriendly) const;

	/** How solid this arc is on a player's screen (0 = they don't see it): on the unit's team if friendly, else not. */
	float GetAlphaFor(const APlayerController* Controller, const FArc& Arc, const AMobaCharacter& Unit) const;

	/** The first local player who sees this arc (nullptr if none). */
	APlayerController* GetViewer(const FArc& Arc, const AMobaCharacter& Unit) const;

	TArray<FArc> Arcs;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;

	UPROPERTY(Transient)
	TObjectPtr<class UStaticMesh> PlaneMesh;

	float TimeToRefresh = 0.f;
};
