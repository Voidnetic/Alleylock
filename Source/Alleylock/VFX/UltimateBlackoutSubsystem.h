#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/MobaTypes.h"
#include "UltimateBlackoutSubsystem.generated.h"

class AHero;
class APlayerController;
class UMaterialInterface;

/**
 * Makes ultimates feel big: when a player casts one, their screen fades to
 * black except for heroes, minions, towers, health bars and the effects, so
 * all they see is the ultimate hitting and the health going down. Their HUD is
 * hidden for that time. Then it all fades back. Only the caster's own screen
 * changes; in split-screen the other half stays normal. Nothing to place.
 *
 * How it works:
 *   1. UAbility::TryActivate tells it about every ultimate (OnUltimateCast).
 *      If that hero has a duration here, the caster's blackout starts.
 *   2. Every local player's camera gets a UUltimateBlackoutCameraModifier. It
 *      runs M_UltimateBlackout, which darkens everything that has no custom
 *      stencil number. It runs before see-through materials are added to the
 *      picture, so Niagara effects, slashes and health arcs stay bright.
 *   3. While IsAnyActive(), UEnemyOutlineSubsystem gives a number to every unit
 *      (those without an outline get VisibleStencil). The Tank's rocks do the same.
 *   4. The HUD asks ShouldHideUI(), and UEnemyHealthArcSubsystem shows the
 *      caster's own health arc, because their health bar on the HUD is gone.
 *
 * Values live in Config/DefaultGame.ini under
 * [/Script/Alleylock.UltimateBlackoutSubsystem].
 *
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 *      Initialize / Tick / DoesSupportWorldType (POLYMORPHISM).
 * OOP: ENCAPSULATION. The timers are private; others only ask "how dark?".
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UUltimateBlackoutSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Called when an ultimate went off. Does nothing for bots and for heroes whose duration is 0. */
	void OnUltimateCast(const AHero& Hero);

	/** How dark this player's screen is: 0 = normal, 1 = black. */
	float GetAmount(const APlayerController* Player) const;

	/** True while this player's HUD should not be drawn. False once the match is over, so VICTORY / DEFEAT shows. */
	bool ShouldHideUI(const APlayerController* Player) const;

	/** True while any player's screen is dark. */
	bool IsAnyActive() const { return Blackouts.Num() > 0; }

	/** Stencil number for things that stay visible but have no outline. Must differ from the outline's team numbers. */
	static constexpr uint8 VisibleStencil = 3;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Turn the whole effect on or off. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout")
	bool bEnabled = true;

	/** Seconds to fade to black. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout", meta = (ClampMin = "0"))
	float FadeInTime = 0.4f;

	/** Seconds to fade back to normal. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout", meta = (ClampMin = "0"))
	float FadeOutTime = 0.6f;

	/** How dark it gets: 1 = fully black, 0.9 = the map is still faintly visible. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout", meta = (ClampMin = "0", ClampMax = "1"))
	float Darkness = 1.f;

	// ---- Seconds from the cast until the screen starts to fade back, per hero. 0 = no blackout. ----

	/** Decimate: 2 s of slashes, then the finishing slash. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float FighterDuration = 2.3f;

	/** Thunderstorm: strikes 1 s after the cast. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float MageDuration = 2.f;

	/** Earthshatter: hits 1 s after the cast, then the rocks stand and sink. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float TankDuration = 2.f;

	/** Death Mark: off for now. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float AssassinDuration = 0.f;

	/** Post-process material with a scalar "Amount". Blendable location: Scene Color Before DOF. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout")
	TSoftObjectPtr<UMaterialInterface> BlackoutMaterial;

private:
	/** One player's running blackout. */
	struct FBlackout
	{
		TWeakObjectPtr<const APlayerController> Player;
		TWeakObjectPtr<const AHero> Hero;
		float TimeLeft = 0.f; // until the fade back starts
		float Fade = 0.f;     // 0 to 1, straight line; GetAmount() smooths it
	};

	float GetDuration(EHeroClass HeroClass) const;

	bool IsMatchOver() const;

	/** Gives each local player's camera a blackout modifier, if it doesn't have one yet. */
	void AddModifiersToPlayers();

	TArray<FBlackout> Blackouts;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;
};
