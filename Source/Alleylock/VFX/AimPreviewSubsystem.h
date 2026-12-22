#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/MobaTypes.h"
#include "AimPreviewSubsystem.generated.h"

class AActor;
class AHero;
class AMobaPlayerController;
class UAbility;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
struct FAbilityAimPreview;

/** The decoration a hero's previews are drawn with. (The numbers are used by the material M_AimPreview.) */
UENUM(BlueprintType)
enum class EAimPreviewPattern : uint8
{
	Blades = 0,    // sweeping blade arcs
	Fangs = 1,     // teeth pointing in, curling smoke
	Lightning = 2, // crackling threads and spell-circle marks
	Stone = 3      // uneven blocks and cracks
};

/** How one hero's aim previews look. */
USTRUCT(BlueprintType)
struct FAimPreviewStyle
{
	GENERATED_BODY()

	FAimPreviewStyle() = default;
	FAimPreviewStyle(EAimPreviewPattern InPattern, const FLinearColor& InColour, const FLinearColor& InAccent)
		: Pattern(InPattern), Colour(InColour), Accent(InAccent) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Preview")
	EAimPreviewPattern Pattern = EAimPreviewPattern::Blades;

	/** Outlines and fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Preview")
	FLinearColor Colour = FLinearColor(0.3f, 0.9f, 1.f);

	/** Second colour, for small details. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim Preview")
	FLinearColor Accent = FLinearColor::White;
};

/**
 * The hold-to-aim preview: while a player holds an ability key, shows on the
 * floor how far the ability reaches and what it will hit, in the colours and
 * pattern of that player's hero. Red with stripes when it can't be cast.
 * Runs by itself in every game world, nothing to place.
 *
 * Each local player has one floor plane with the material M_AimPreview, which
 * draws every shape from a few numbers (sizes in cm). The outer edge of each
 * shape is exactly the area that gets hit; decoration is only ever inside it.
 * Units stand on top of it, so minions are never painted over. In split-screen
 * only the player who is aiming sees it.
 *
 * Abilities that hit after a delay use the same shapes as a warning on the
 * floor (ShowWarning). That one is seen by everybody, so it can be dodged.
 *
 * Values live in Config/DefaultGame.ini under
 * [/Script/Alleylock.AimPreviewSubsystem] (defaults below if missing).
 *
 * OOP: POLYMORPHISM. Asks the held ability for its virtual GetAimPreview() and
 *      draws whatever comes back, so a new kind of ability needs no change here.
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 *      Initialize / Tick / Deinitialize / DoesSupportWorldType.
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UAimPreviewSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/**
	 * Shows an ability that was just cast on the floor for Duration seconds, to every player, in the
	 * caster's colours. It stays where it was cast, or moves along with the hero (bFollowHero).
	 */
	void ShowWarning(AHero& Hero, const UAbility& Ability, FAbilityAimPreview Shapes, float Duration, bool bFollowHero = false);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Turn the whole preview on or off. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview")
	bool bEnabled = true;

	// ---- Look per hero ----

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview|Heroes")
	FAimPreviewStyle FighterStyle = FAimPreviewStyle(EAimPreviewPattern::Blades, FLinearColor(0.06f, 0.34f, 1.f), FLinearColor(1.f, 0.06f, 0.05f));

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview|Heroes")
	FAimPreviewStyle AssassinStyle = FAimPreviewStyle(EAimPreviewPattern::Fangs, FLinearColor(0.08f, 1.f, 0.12f), FLinearColor(0.5f, 0.08f, 1.f));

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview|Heroes")
	FAimPreviewStyle MageStyle = FAimPreviewStyle(EAimPreviewPattern::Lightning, FLinearColor(1.f, 0.62f, 0.12f), FLinearColor(1.f, 0.18f, 0.55f));

	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview|Heroes")
	FAimPreviewStyle TankStyle = FAimPreviewStyle(EAimPreviewPattern::Stone, FLinearColor(0.08f, 0.9f, 0.72f), FLinearColor(0.85f, 0.62f, 0.36f));

	// ---- Shared look ----

	/** Used instead of the hero's colours while the ability can't be cast (cooldown, mana, stunned). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview")
	FLinearColor BlockedColour = FLinearColor(1.f, 0.05f, 0.03f);

	/** Width of the outline around the area that gets hit (cm, inside the area). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0.5"))
	float LineWidth = 8.f;

	/** How solid the filled-in area is (it fades toward the middle). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float FillOpacity = 0.35f;

	/** How solid the range circle is on the side you aim at (the rest is fainter). 0 = no range circle. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float RangeOpacity = 0.7f;

	/** Soft dark edge around lines so they stand out on bright floors. 0 = none. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float ShadowOpacity = 0.5f;

	/** Multiplies all colours. The material cancels the camera's auto-exposure, so they look the same on bright and dark maps. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0"))
	float Brightness = 1.4f;

	/** Radius of the ring for a buff on yourself that has no area (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "10"))
	float SelfBuffRadius = 90.f;

	/** Space between a locked-on enemy's body and the ring around it (cm). Leaves room for its health arc. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0"))
	float LockOnGap = 45.f;

	/** The path starts this far from the hero's centre, so it doesn't run under the feet (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0"))
	float PathStartGap = 45.f;

	/** Seconds to fade in when a key is pressed, and out when it is released. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview", meta = (ClampMin = "0"))
	float FadeTime = 0.08f;

	/** Height above the floor (cm), so it doesn't flicker with it. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview")
	float HeightAboveFloor = 3.f;

	/** Draws the shapes (made for this class: see UpdateMaterial for the parameters it needs). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Aim Preview")
	TSoftObjectPtr<UMaterialInterface> PreviewMaterial;

private:
	/** One local player's preview. The plane belongs to an actor of its own, owned by the hero. */
	struct FPlayerPreview
	{
		TWeakObjectPtr<AMobaPlayerController> Player;
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UStaticMeshComponent> Plane;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
		int32 Slot = INDEX_NONE;
		float Opacity = 0.f;
		float TimeAiming = 0.f;
	};

	/** Shapes of an ability that was cast, on the floor until TimeLeft runs out. */
	struct FWarning
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
		float TimeLeft = 0.f;
		float Opacity = 0.f;
		float Age = 0.f;
	};

	/** Spawns an actor with a floor plane that has the preview material. Null if it couldn't be made. */
	UStaticMeshComponent* SpawnPlane() const;

	/** Fades the warnings in and out and removes the finished ones. */
	void UpdateWarnings(float DeltaTime);

	/** The player's entry, with its plane (made the first time). Null if it couldn't be made. */
	FPlayerPreview* FindOrAddPreview(AMobaPlayerController* Player);

	/** Shows, moves or fades one player's preview. */
	void UpdatePreview(FPlayerPreview& Preview, float DeltaTime);

	/** Places the plane under the hero, big enough for everything, and hands the shapes to the material. */
	void UpdateMaterial(AActor& PlaneActor, UMaterialInstanceDynamic& Material, const AHero& Hero, const UAbility& Ability,
		const FAbilityAimPreview& Shapes, bool bCanCast) const;

	const FAimPreviewStyle& GetStyle(EHeroClass HeroClass) const;

	TArray<FPlayerPreview> Previews;
	TArray<FWarning> Warnings;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaneMesh;
};
