#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Audio/SfxBank.h"
#include "Core/MobaTypes.h"
#include "Ability.generated.h"

class AHero;
struct FBotCast;
class UAudioComponent;
class UTexture2D;
class UNiagaraSystem;

/** How the way from the hero to FAbilityAimPreview::PathEnd is drawn. (The numbers are used by the material M_AimPreview.) */
enum class EAimPathStyle : uint8
{
	None = 0,
	Lane = 1,  // everything on it gets hit (projectiles, line attacks)
	Dash = 2,  // the hero runs along it
	Blink = 3  // the hero jumps over it
};

/** What the shape at FAbilityAimPreview::TargetCentre means. (The numbers are used by the material M_AimPreview.) */
enum class EAimTargetStyle : uint8
{
	None = 0,
	Area = 1,    // enemies inside TargetRadius get hit
	Landing = 2, // the hero ends up here, nothing is hit
	Aura = 3,    // a buff on yourself; TargetRadius 0 = no area, just a ring at the feet
	LockOn = 4   // the one enemy that will be hit; TargetRadius = the size of its body
};

/**
 * What to show on the ground while an ability key is held (before release casts it).
 * The ability only fills in where things are; UAimPreviewSubsystem decides how it looks.
 * All points are in world space; sizes are cm and match what the ability really hits.
 */
struct FAbilityAimPreview
{
	/** Circle around the hero showing how far the ability reaches. 0 = don't show one. */
	float RangeRadius = 0.f;

	/** Strip from the hero to PathEnd, PathHalfWidth to each side (and round the end). */
	EAimPathStyle PathStyle = EAimPathStyle::None;
	FVector PathEnd = FVector::ZeroVector;
	float PathHalfWidth = 0.f;

	/** Circle showing what gets hit, or where the hero lands. */
	EAimTargetStyle TargetStyle = EAimTargetStyle::None;
	FVector TargetCentre = FVector::ZeroVector;
	float TargetRadius = 0.f;
};

/**
 * Abstract base for every hero ability.
 *
 * OOP: ABSTRACTION + POLYMORPHISM. The hero holds TArray<UAbility*> and calls
 * Ability->TryActivate(Aim) without knowing which ability it is. Each of the
 * four subclasses implements Activate() differently:
 *     UProjectileAbility  - fires a skillshot
 *     UDashAbility        - dash or blink
 *     UAreaAbility        - hits everything in a circle
 *     UStatusAbility      - stun/slow/shield/buff/poison on one unit or yourself
 * A concrete ability (e.g. the Mage's "Arc Bolt") is just one of these
 * objects with its own settings, made in the hero's constructor.
 *
 * OOP: TEMPLATE METHOD. TryActivate() does the shared checks (learned,
 * alive, not stunned, off cooldown, enough mana), calls the virtual
 * Activate(), then spends mana and starts the cooldown only if Activate()
 * succeeded.
 *
 * Ranks: every ability starts at rank 0 (locked). The hero spends skill
 * points (one per level) to raise it, up to MaxRank. Each rank above 1 adds
 * damage and status strength and shortens the cooldown. Rank N needs hero
 * level FirstRankLevel + (N - 1) * LevelsPerRank: basic abilities 1/3/5/7/9,
 * ultimates (see AHero::AddUltimate) 6/11/16.
 *
 * OOP: ENCAPSULATION. The cooldown timer and the rank are private. The rank
 * only goes up through RankUp(), which refuses past MaxRank or the level
 * limit. The tuning values below are public settings, like a Blueprint's
 * Details panel.
 *
 * Note: in Unreal a UObject class can't have a true "= 0" pure virtual
 * method, so Activate() uses PURE_VIRTUAL, which does the same job.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class ALLEYLOCK_API UAbility : public UObject
{
	GENERATED_BODY()

public:
	/** Runs the shared checks, then the ability. Returns true if it went off. */
	bool TryActivate(const FVector& AimTarget);

	bool IsReady() const { return GetCooldownRemaining() <= 0.f; }
	float GetCooldownRemaining() const;
	/** 1 = just used, 0 = ready (for cooldown overlays on the HUD). */
	float GetCooldownPercent() const;

	// ---- Ranks ----

	/** 0 = not learned yet (can't be cast). */
	int32 GetRank() const { return Rank; }
	int32 GetMaxRank() const { return MaxRank; }
	bool IsLearned() const { return Rank > 0; }

	/** Highest rank allowed at this hero level (0 = not unlockable yet). */
	int32 GetRankLimitForLevel(int32 HeroLevel) const;

	/** Hero level needed to reach this rank. */
	int32 GetLevelRequiredForRank(int32 InRank) const;

	bool CanRankUp(int32 HeroLevel) const;

	/** Raises the rank by one if CanRankUp(). The hero checks skill points before calling this. */
	bool RankUp(int32 HeroLevel);

	/** Cooldown at the current rank (shorter at higher ranks), with the hero's cooldown reduction from items. */
	float GetCurrentCooldown() const;

	/** Status at the current rank (stronger at higher ranks). */
	FStatusEffect GetScaledStatus() const;

	/** How close an enemy must be for this ability to hit it (the bot uses this). Area abilities override it. */
	virtual float GetEffectiveRange() const { return Range; }

	/**
	 * For the bot: would casting this now serve its purpose, and where should it aim?
	 * OOP: POLYMORPHISM. Each ability type knows what it is good for: a skillshot leads its target
	 * and wants a clear way, a dash jumps in or runs away, an area wants several victims, a shield
	 * wants someone hitting you. The bot asks all four without checking their type.
	 * The base version: damage on a target in range, and ultimates only on a hero worth it.
	 */
	virtual bool ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const;

	/**
	 * What to show on the ground while the player holds this ability's key and aims at AimTarget.
	 * OOP: POLYMORPHISM. The base gives the range and the (clamped) aim point; each ability
	 * type overrides it to add its own shape (dash path and landing circle, projectile lane,
	 * area circle, locked-on enemy, self-buff ring). UAimPreviewSubsystem draws it without checking the type.
	 */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const;

	/**
	 * Seconds the hero stands still after this cast (see CastLockDuration).
	 * OOP: POLYMORPHISM. Dashes override it so the lock also covers the dash itself.
	 */
	virtual float GetCastLockDuration() const { return CastLockDuration; }

	/** The hero died (called by AHero): cuts the cast sound if bStopCastSoundOnDeath. */
	void OnOwnerDied();

	/** The hero that owns this ability (its Outer object). */
	AHero* GetOwnerHero() const;

	/** UObjects don't know their world by default; ours uses the hero's. */
	virtual UWorld* GetWorld() const override;

	// ---- Settings ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText AbilityName;

	/** Picture on the HUD's ability bar. Set it in the hero Blueprint: Class Defaults > Hero > Abilities. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float Cooldown = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float ManaCost = 50.f;

	/**
	 * After casting, the hero can't walk or basic attack for this many seconds, so casts feel planted.
	 * A move order isn't cancelled, only paused: the hero carries on once the lock ends. 0 = cast on the move.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float CastLockDuration = 0.35f;

	/** How far from the hero it can reach (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability", meta = (ClampMin = "0"))
	float Range = 800.f;

	/** Damage = BaseDamage + AttackDamage * AttackDamageRatio + AbilityPower * AbilityPowerRatio */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Damage")
	float BaseDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Damage")
	float AttackDamageRatio = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Damage")
	float AbilityPowerRatio = 0.f;

	// ---- Effects (Niagara systems, set in the hero Blueprint: Class Defaults > Hero > Abilities) ----

	/**
	 * Played on the hero's feet when the ability goes off and follows the hero
	 * (dash trail, weapon swing, aura). Leave empty for none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects")
	TObjectPtr<UNiagaraSystem> CastEffect;

	/** Played where the ability lands (dash arrival, area centre, status target). Leave empty for none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	/** Passed to both effects as the user parameter User.Colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects")
	FLinearColor EffectColour = FLinearColor(0.1f, 0.5f, 1.f);

	// ---- Sounds (what they sound like and how loud: Content/Audio/SFX/DA_SfxBank) ----

	/** The moment it is cast: a dash, a shout, or a charge that ends when the delayed hit lands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Sounds")
	ESfx CastSound = ESfx::None;

	/** The moment it lands, whether it hurts anyone or not (dash arrival, area, line start, status target). Projectiles: only when they hurt someone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Sounds")
	ESfx ImpactSound = ESfx::None;

	/** Each part of an ability that comes in several (rocks along a line, rock rings, small bolts, slashes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Sounds")
	ESfx StepSound = ESfx::None;

	/** The cast sound breaks off if the hero dies, because the hit it leads up to won't come. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Sounds")
	bool bStopCastSoundOnDeath = false;

	/** Status put on every unit this ability hits (or on yourself for self-buffs). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status")
	bool bApplyStatus = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status", meta = (EditCondition = "bApplyStatus"))
	FStatusEffect Status;

	// ---- Rank scaling (rank 1 uses the values above) ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "1"))
	int32 MaxRank = 5;

	/** Hero level needed for rank 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "1"))
	int32 FirstRankLevel = 1;

	/** Hero levels between one rank and the next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "1"))
	int32 LevelsPerRank = 2;

	/** The R ability: shown as ULT on the HUD, unlocks later and has fewer ranks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks")
	bool bIsUltimate = false;

	/** Extra damage per rank above 1, as a share of rank-1 damage (0.2 = +20% per rank). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "0"))
	float DamageGrowthPerRank = 0.2f;

	/** Extra status strength per rank above 1 (shield, slow, buffs, poison damage). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "0"))
	float StatusGrowthPerRank = 0.15f;

	/** Extra stun seconds per rank above 1 (stuns have no strength, only a duration). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "0"))
	float StunDurationPerRank = 0.1f;

	/** Cooldown shortened by this share per rank above 1 (0.08 = 8% shorter per rank). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Ranks", meta = (ClampMin = "0", ClampMax = "0.2"))
	float CooldownReductionPerRank = 0.08f;

protected:
	/** The ability itself. Return false if it couldn't go off (no mana or cooldown is used). */
	virtual bool Activate(const FVector& AimTarget) PURE_VIRTUAL(UAbility::Activate, return false;);

	/** Damage from the formula above, using the hero's current stats. */
	float CalculateDamage() const;

	/** Damage + status on one target. Shared by all ability types. */
	void HitTarget(AActor* Target) const;

	/**
	 * Plays ImpactEffect at Location (on the ground under it). EffectRadius is
	 * passed as User.Radius so the effect matches the area that was hit.
	 */
	void SpawnImpactEffect(const FVector& Location, float EffectRadius) const;

	/** Flat direction from the hero toward the aim point. */
	FVector GetAimDirection(const FVector& AimTarget) const;

	/** The aim point, pulled in to at most Range from the hero, at the hero's height. */
	FVector ClampToRange(const FVector& AimTarget) const;

private:
	/** Ranks above 1 (0 for ranks 0 and 1). */
	int32 GetBonusRanks() const { return FMath::Max(0, Rank - 1); }

	/** Plays CastEffect attached to the hero. Called by TryActivate after a successful cast. */
	void SpawnCastEffect() const;

	/** Hands User.Colour and User.Radius to a freshly spawned effect. */
	void ConfigureEffect(class UNiagaraComponent* Effect, float EffectRadius) const;

	/** The cast sound that is playing, if any. */
	TWeakObjectPtr<UAudioComponent> CastAudio;

	double CooldownEndTime = 0.0;

	UPROPERTY(VisibleInstanceOnly, Category = "Ability|Ranks")
	int32 Rank = 0;
};
