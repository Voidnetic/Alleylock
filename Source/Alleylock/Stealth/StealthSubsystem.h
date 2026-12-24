#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/MobaTypes.h"
#include "StealthSubsystem.generated.h"

class ABushVolume;
class AHero;
class APlayerController;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
class UPrimitiveComponent;
class UTexture;

/** One mesh of a hidden hero drawn see-through for its own player, and what to put back afterwards. */
USTRUCT()
struct FSeeThroughMesh
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TWeakObjectPtr<UMeshComponent> Mesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> OriginalMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SeeThroughMaterials;

	bool bCastShadow = true;
};

/** What the subsystem remembers about one hero. */
USTRUCT()
struct FHeroStealth
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TWeakObjectPtr<AHero> Hero;

	/** World time the enemy lost sight of the hero, or negative while they can see it. */
	double HiddenSince = -1.0;

	/** World time until which an attack from the bush keeps the hero visible. */
	double RevealedUntil = -1.0;

	/** The hero's meshes while hidden. Empty while visible. */
	UPROPERTY(Transient)
	TArray<FSeeThroughMesh> SeeThroughMeshes;

	bool IsHidden() const { return HiddenSince >= 0.0; }
};

/**
 * Decides who can see whom, for the tall grass (ABushVolume). Runs by itself in
 * every game world; it does nothing in a level without bushes.
 *
 * A living hero inside a bush is hidden from the other team, unless
 *   - an enemy (hero or minion) stands in the same bush, or
 *   - the hero attacked or cast an ability less than RevealDuration ago.
 *
 * While hidden:
 *   - The enemy player's screen doesn't draw the hero, its weapon, attached
 *     effects or health arc, and the hero casts no shadow. This is per player
 *     (PlayerController::HiddenPrimitiveComponents), so split-screen works.
 *   - Its own player sees it slightly see-through.
 *   - The enemy player can't click it or lock an ability onto it. The bot, towers
 *     and minions keep going for BotForgetDelay, then drop it too (CanTarget).
 *   - Area abilities and shots that reach the bush still hit: hidden, not invulnerable.
 *
 * Values live in Config/DefaultGame.ini under [/Script/Alleylock.StealthSubsystem].
 *
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 *      Initialize / Tick / DoesSupportWorldType (POLYMORPHISM).
 * OOP: ENCAPSULATION. Bushes, timers and hidden lists are private. Targeting code
 *      asks one question, CanTarget(), so every attacker follows the same rules.
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UStealthSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/**
	 * False if Candidate is a hidden hero that From may not aim at. Includes the short
	 * delay before the bot, towers and minions forget it. Says nothing about teams or
	 * health: use MobaQuery::CanTarget for the full check.
	 */
	static bool CanTarget(const AActor* From, const AActor* Candidate);

	/** True if players on ViewerTeam can't see Unit right now (no delay: this is about drawing). */
	static bool IsHiddenFromTeam(const AActor* Unit, ETeam ViewerTeam);

	/** The hero attacked (or cast an ability): show it for RevealDuration even inside a bush. */
	void OnHeroAttacked(const AHero& Hero, bool bAbility);

	void RegisterBush(ABushVolume* Bush);
	void UnregisterBush(ABushVolume* Bush);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Turn hiding in bushes on or off (the grass stays). */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	bool bEnabled = true;

	/** Seconds the bot, towers and minions keep targeting a hero after it disappears. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth", meta = (ClampMin = "0"))
	float BotForgetDelay = 0.5f;

	/** Seconds a hero stays visible after attacking from a bush. 0 = attacking never gives it away. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth", meta = (ClampMin = "0"))
	float RevealDuration = 1.5f;

	/** Casting an ability also gives the hero away, not only basic attacks. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	bool bAbilitiesReveal = true;

	/** An enemy hero in the same bush sees you. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	bool bHeroesInSameBushSee = true;

	/** An enemy minion in the same bush gives you away too. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	bool bMinionsInSameBushSee = true;

	/** Towers can't shoot a hidden hero. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	bool bHiddenFromTowers = true;

	/** Minions can't target a hidden hero. */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	bool bHiddenFromMinions = true;

	/** How solid your own hero looks while hidden (1 = normal, 0 = invisible). */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth", meta = (ClampMin = "0", ClampMax = "1"))
	float OwnHeroOpacity = 0.55f;

	/** Needs the texture parameter "BaseColor" and the scalar "Opacity". */
	UPROPERTY(Config, EditAnywhere, Category = "Stealth")
	TSoftObjectPtr<UMaterialInterface> SeeThroughMaterial;

private:
	/** The components this subsystem hid from one player (never ones another system had already hidden). */
	struct FHiddenFromPlayer
	{
		TWeakObjectPtr<APlayerController> Player;
		TSet<TWeakObjectPtr<UPrimitiveComponent>> Components;
	};

	const FHeroStealth* FindHero(const AActor* Unit) const;

	bool ShouldBeHidden(const FHeroStealth& Entry) const;

	/** True if a living enemy of Team that gives away hidden heroes stands in Bush. */
	bool IsWatched(const ABushVolume& Bush, ETeam Team) const;

	/** Makes the hidden lists of all local players match who is hidden now. */
	void UpdatePlayerViews();

	/** Everything drawn as part of the hero: body, weapon, attached effects. Not the health arcs, which have their own rules. */
	static void GetVisuals(const AHero& Hero, TArray<UPrimitiveComponent*>& OutVisuals);

	void MakeSeeThrough(FHeroStealth& Entry);
	static void MakeSolid(FHeroStealth& Entry);

	UPROPERTY(Transient)
	TArray<FHeroStealth> Heroes;

	TArray<TWeakObjectPtr<ABushVolume>> Bushes;
	TArray<FHiddenFromPlayer> HiddenFromPlayers;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTexture> WhiteTexture;
};
