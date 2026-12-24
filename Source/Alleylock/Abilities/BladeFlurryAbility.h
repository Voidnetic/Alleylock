#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "VFX/ScreenTearCameraModifier.h"
#include "BladeFlurryAbility.generated.h"

class AFlurrySlashEffect;
class AFlurryRingEffect;

/**
 * The Fighter's ultimate (Decimate): the hero vanishes and a flurry of very fast slashes
 * tears through the area around the spot where it was cast, then the hero reappears there
 * with one big finishing slash.
 *
 *   On cast   the hero is hidden, has no collision and can't be targeted (MobaQuery skips
 *             hidden actors), stops moving and can't walk, attack or cast until it ends.
 *   Flurry    SlashCount slashes spread evenly over Duration. Each one hits every enemy
 *             inside Radius of the cast point for the ability's damage (Base Damage +
 *             Attack Damage Ratio under Ability|Damage = damage PER SLASH) and shows a
 *             few streaks at random spots and angles inside the circle, plus one through every
 *             enemy it hit. The streaks grow bigger toward the end.
 *   End       the hero reappears where it cast and, if bFinalHit, deals FinalHit damage
 *             to everyone still inside Radius with one gigantic slash. On the caster's
 *             screen that slash tears the picture in two (UScreenTearCameraModifier).
 *
 * OOP: INHERITANCE + POLYMORPHISM. A fifth UAbility type next to the four in Ability.h.
 * The hero still only calls TryActivate(); this class overrides Activate() (start the
 * flurry), GetCastLockDuration() (hold the hero for the whole flurry), GetEffectiveRange()
 * (the bot casts it when an enemy is inside Radius) and GetAimPreview() (ring round self).
 */
UCLASS()
class ALLEYLOCK_API UBladeFlurryAbility : public UAbility
{
	GENERATED_BODY()

public:
	UBladeFlurryAbility();

	virtual float GetEffectiveRange() const override { return Radius; }

	/** See UAbility::ChooseBotAim. */
	virtual bool ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const override;

	/** The circle around the hero that the slashes will hit. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

	/** The hero stays put for the whole flurry. */
	virtual float GetCastLockDuration() const override { return FMath::Max(CastLockDuration, Duration); }

	/** True while the hero is vanished and slashing. */
	bool IsFlurryActive() const { return bFlurryActive; }

	// ---- Flurry ----

	/** Number of slashes (each one hits everything inside Radius). */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry", meta = (ClampMin = "1"))
	int32 SlashCount = 20;

	/** Seconds from the cast until the hero reappears. The slashes are spread evenly over it. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry", meta = (ClampMin = "0.1"))
	float Duration = 2.f;

	/** Radius (cm) around the cast point that gets hit. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry", meta = (ClampMin = "0"))
	float Radius = 450.f;

	/** Finishing slash when the hero reappears. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry")
	bool bFinalHit = true;

	/** Finishing hit damage = FinalHitBaseDamage + Attack Damage * FinalHitAttackDamageRatio (grows with rank like the slashes). */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry", meta = (EditCondition = "bFinalHit", ClampMin = "0"))
	float FinalHitBaseDamage = 60.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry", meta = (EditCondition = "bFinalHit", ClampMin = "0"))
	float FinalHitAttackDamageRatio = 0.6f;

	// ---- Slash look (colour = Effect Colour under Ability|Effects) ----

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look")
	TSubclassOf<AFlurrySlashEffect> SlashEffectClass;

	/** Slash streaks land within this share of Radius from the centre, so they stay inside the ring. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float SlashSpread = 0.8f;

	/** Streaks drawn per slash. Only looks: the damage is still one hit per slash. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "1", ClampMax = "8"))
	int32 StreaksPerSlash = 3;

	/** Streaks grow from SlashStartScale (first slash) to SlashEndScale (last), so the flurry builds up. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0.1"))
	float SlashStartScale = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0.1"))
	float SlashEndScale = 1.4f;

	/** Length (cm) of the extra streak through every enemy a slash hits. 0 = none. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0"))
	float HitStreakLength = 260.f;

	/** Length (cm) of each slash streak: random between these two. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "1"))
	float SlashLengthMin = 380.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "1"))
	float SlashLengthMax = 640.f;

	/** Width (cm) of the plane each slash is drawn on (the blade itself is thinner). */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "1"))
	float SlashWidth = 110.f;

	/** Height above the floor (cm) the slashes appear at: random between these two. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look")
	float SlashHeightMin = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look")
	float SlashHeightMax = 160.f;

	/** Steepest a slash can run (degrees from flat). Each slash gets a random angle between -this and +this,
	 * so the flurry mixes flat, diagonal and near-vertical cuts. 0 = all flat. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0", ClampMax = "90"))
	float SlashMaxElevation = 75.f;

	/** Seconds each slash streak is visible (a little longer than the gap between slashes, so they overlap). */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0.01"))
	float SlashLifetime = 0.2f;

	/** Size (cm) of the finishing slash in the world. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (EditCondition = "bFinalHit", ClampMin = "1"))
	float FinalSlashLength = 2600.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (EditCondition = "bFinalHit", ClampMin = "1"))
	float FinalSlashWidth = 320.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (EditCondition = "bFinalHit", ClampMin = "0.01"))
	float FinalSlashLifetime = 0.45f;

	/** The finishing slash rips the caster's screen open with this material. Empty = only the slash in the world. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (EditCondition = "bFinalHit"))
	TObjectPtr<UMaterialInterface> ScreenTearMaterial;

	/** Look and timing of the tear. Its Angle is also the angle of the finishing slash. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (EditCondition = "bFinalHit"))
	FScreenTearSettings ScreenTear;

	/** Camera kick (cm) on the caster's screen with every slash, and with the finishing blow. 0 = none. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0"))
	float SlashShake = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (ClampMin = "0"))
	float FinalShake = 35.f;

	/** Faint circle on the floor showing Radius while the flurry lasts. */
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look")
	bool bShowRing = true;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Flurry|Look", meta = (EditCondition = "bShowRing"))
	TSubclassOf<AFlurryRingEffect> RingEffectClass;

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	/** One slash: damage everything in the circle and show a streak. */
	void PerformSlash();

	/** The hero comes back, plus the finishing hit. */
	void FinishFlurry();

	/** One streak at a random spot and angle inside the circle. */
	void SpawnRandomStreak(float SizeScale) const;

	/** One gigantic slash through the cast point, plus the tear on the caster's screen. */
	void PlayFinishingSlash() const;

	/** Kicks the caster's camera (nothing for a bot). */
	void ShakeCamera(float Strength, float Seconds) const;

	/** Hits every enemy inside Radius of the cast point for Damage, with a streak through each. */
	void DamageEnemiesInRadius(float Damage) const;

	/** Rotation for a streak at Location running at Elevation/Yaw (degrees), with its flat face turned
	 * toward the camera so steep slashes are never seen edge-on. */
	FRotator MakeSlashRotation(const FVector& Location, float Elevation, float Yaw) const;

	AFlurrySlashEffect* SpawnSlashEffect(const FVector& Location, const FRotator& Rotation, float Length, float Width, float Life) const;

	FTimerHandle SlashTimer;
	FTimerHandle FinishTimer;
	FVector CastCentre = FVector::ZeroVector;
	float GroundZ = 0.f;
	int32 SlashesDone = 0;
	bool bFlurryActive = false;
};
