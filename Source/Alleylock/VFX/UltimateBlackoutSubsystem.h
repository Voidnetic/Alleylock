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
 * hidden for that time. Meanwhile the camera glides a little closer to the
 * hero. Then it all eases back. Only the caster's own screen changes; in
 * split-screen the other half stays normal. Nothing to place.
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
 *   5. The same camera modifier asks GetZoomedLocation() where the camera should
 *      be. The hero's own camera is never touched, so it always returns exactly
 *      to where it was, also if the player moves or zooms meanwhile.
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

	/** Shakes the caster's camera while their ultimate runs: Strength in cm, dying out over Seconds. A weaker shake never replaces a stronger one. */
	void ShakeCamera(const AHero& Hero, float Strength, float Seconds);

	/** How dark this player's screen is: 0 = normal, 1 = black. */
	float GetAmount(const APlayerController* Player) const;

	/** True while this player's HUD should not be drawn. False once the match is over, so VICTORY / DEFEAT shows. */
	bool ShouldHideUI(const APlayerController* Player) const;

	/** Where this player's camera should be: its normal spot, or closer to the caster (and shaking) during an ultimate. */
	FVector GetZoomedLocation(const APlayerController* Player, const FVector& ViewLocation, const FRotator& ViewRotation) const;

	/** True while any player's screen is dark. */
	bool IsAnyActive() const { return Blackouts.ContainsByPredicate([](const FBlackout& Blackout) { return Blackout.IsDark(); }); }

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

	// ---- Camera: glides in while the screen darkens, back when it fades back. ----

	/** How much closer the camera gets: 0.2 = 20% of the way to the hero. 0 = no camera move. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Camera", meta = (ClampMin = "0", ClampMax = "0.6"))
	float ZoomAmount = 0.2f;

	/**
	 * The same for the Tank's Earthshatter. Negative = the camera glides away instead: -0.35 = 35%
	 * further out, so the outer rings of rocks are on screen.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Camera", meta = (ClampMin = "-1", ClampMax = "0.6"))
	float TankZoomAmount = -0.35f;

	/** The same for the Assassin: glides out, so more of the long wall of fire is on screen. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Camera", meta = (ClampMin = "-1", ClampMax = "0.6"))
	float AssassinZoomAmount = -0.25f;

	/** Seconds to glide in. Under 1 s it is there just before the Mage's and Tank's ultimates hit. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Camera", meta = (ClampMin = "0"))
	float ZoomInTime = 0.85f;

	/** Seconds to glide back. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Camera", meta = (ClampMin = "0"))
	float ZoomOutTime = 1.f;

	// ---- Seconds from the cast until the screen starts to fade back, per hero. 0 = no blackout. ----

	/** Decimate: 2 s of slashes, then the finishing slash that tears the screen. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float FighterDuration = 2.7f;

	/** Thunderstorm: strikes 1 s after the cast. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float MageDuration = 2.f;

	/** Earthshatter: slams 1 s after the cast, the last of the three rings bursts out at 2.2 s, then the rocks stand and sink. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float TankDuration = 3.f;

	/** Hellrend: the sword strikes 0.8 s after the cast, then the wall burns for 2.5 s. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Ultimate Blackout|Heroes", meta = (ClampMin = "0"))
	float AssassinDuration = 2.6f;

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
		float Zoom = 0.f;     // same for the camera; GetZoomedLocation() smooths it
		float ShakeStrength = 0.f; // cm at the start of the shake
		float ShakeDuration = 0.f;
		float ShakeLeft = 0.f;     // seconds

		/** Shake size right now (cm), dying out to 0. */
		float GetShake() const { return ShakeLeft > 0.f ? ShakeStrength * FMath::Square(ShakeLeft / ShakeDuration) : 0.f; }

		/** False once only the camera is still gliding back. */
		bool IsDark() const { return TimeLeft > 0.f || Fade > 0.f; }
	};

	float GetDuration(EHeroClass HeroClass) const;

	/** How much closer the camera gets for this hero (negative = further away). */
	float GetZoomAmount(EHeroClass HeroClass) const;

	bool IsMatchOver() const;

	/** Gives each local player's camera a blackout modifier, if it doesn't have one yet. */
	void AddModifiersToPlayers();

	TArray<FBlackout> Blackouts;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;
};
