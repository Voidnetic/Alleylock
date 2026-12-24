#pragma once

#include "CoreMinimal.h"
#include "Audio/SfxBank.h"
#include "Characters/MobaCharacter.h"
#include "Core/MobaTypes.h"
#include "Core/StatBlock.h"
#include "Hero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UAbility;
class AProjectile;
class ASwordWave;
class UAnimMontage;

/**
 * Abstract base for the playable heroes (ATank, AFighter, AMage, AAssassin).
 *
 * Adds what only heroes have: a class, a camera, levels, mana, a basic
 * attack, abilities and passives. Each subclass sets its own stats and
 * abilities in its constructor and overrides the passive hooks.
 *
 * OOP: COMPOSITION. A hero *has* abilities (TArray<UAbility*>), each one an
 * object of one of the four ability types with its own settings.
 *
 * OOP: POLYMORPHISM. Passives are built by overriding the virtual hooks
 * ModifyIncomingDamage, ModifyOutgoingDamage, OnBasicAttackHit, OnAbilityHit.
 */
UCLASS(Abstract)
class ALLEYLOCK_API AHero : public AMobaCharacter
{
	GENERATED_BODY()

public:
	AHero();

	static constexpr int32 MaxLevel = 18;

	EHeroClass GetHeroClass() const { return HeroClass; }

	// Read-only info for the hero select screen (works on the class default object too).
	const FStatBlock& GetBaseStats() const { return BaseStats; }
	const FStatBlock& GetGrowthPerLevel() const { return GrowthPerLevel; }
	bool HasRangedBasicAttack() const { return bRangedBasicAttack; }
	const FText& GetPassiveDescription() const { return PassiveDescription; }
	int32 GetLevel() const { return Level; }

	/** Sets the level (1..MaxLevel) and recalculates stats. */
	void SetLevel(int32 NewLevel);

	/** Sets the total bonus from the equipped items (called by the player state whenever they change). */
	void SetItemStats(const FStatBlock& NewItemStats);

	float GetMana() const { return CurrentMana; }

	/** Spends mana if there is enough. Returns false (and spends nothing) otherwise. */
	bool TrySpendMana(float Cost);

	void RestoreMana(float Amount);

	// ---- Abilities ----

	/** Slot 0/1/2/3 = Q/W/E/R. Returns true if the ability went off. */
	bool TryActivateAbility(int32 Slot, const FVector& AimTarget);

	UAbility* GetAbility(int32 Slot) const;

	/** The montage played when this ability is cast (AbilityMontages at its slot), or null. */
	UAnimMontage* GetAbilityMontage(const UAbility* Ability) const;

	/** True for a moment after casting: the hero can't walk or basic attack (see UAbility::CastLockDuration). */
	bool IsCastLocked() const;

	/** True for a moment after each basic attack swing: the hero stands still (see AttackMoveLockDuration). */
	bool IsAttackLocked() const;
	int32 GetNumAbilities() const { return Abilities.Num(); }

	/** One skill point per level, minus the ranks already learned. */
	int32 GetSkillPoints() const;

	/** Spends a skill point to learn / upgrade the ability in this slot. False if no point or the rank limit is reached. */
	bool TryRankUpAbility(int32 Slot);

	// ---- Basic attack ----

	/** Walk into range of Target and keep basic-attacking it. */
	void SetAttackTarget(AActor* Target);
	void ClearAttackTarget();
	AActor* GetAttackTarget() const { return AttackTarget.Get(); }

	/**
	 * Attack pressed with no enemy in range: swing toward AimTarget anyway (melee whiffs,
	 * ranged fires a straight shot). Uses the normal attack timer. False if it can't swing yet.
	 */
	bool TryFreeBasicAttack(const FVector& AimTarget);

	/** Heroes are worth more the higher their level. */
	virtual int32 GetGoldBounty() const override { return HeroGoldBounty; }
	virtual float GetXPBounty() const override { return HeroXPBountyBase + HeroXPBountyPerLevel * Level; }

	/** Adds the level advantage and passives (outgoing damage + on-hit hooks) around the base version. */
	virtual float DealDamage(AActor* Target, float Amount, EDamageKind Kind) override;

	// ---- Death ----

	/** Back to life at full health and mana (called by the game mode). */
	void Respawn(const FVector& Location, const FRotator& Rotation);

	USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnTeamChanged() override;
	virtual void HandleDeath(AActor* Killer) override;

	/** Base walk speed, but 0 while cast-locked or mid-swing. */
	virtual void RefreshMoveSpeed() override;

	// ---- Passive hooks: override these in subclasses ----

	/** Change damage this hero deals, before the target's armor. */
	virtual float ModifyOutgoingDamage(float Amount, AActor* Target, EDamageKind Kind) { return Amount; }

	/** After a basic attack lands. */
	virtual void OnBasicAttackHit(AActor* Target, float DamageDealt) {}

	/** After an ability damages something. */
	virtual void OnAbilityHit(AActor* Target, float DamageDealt) {}

	/** One swing/shot at Target (melee = instant, ranged = homing projectile). */
	virtual void PerformBasicAttack(AActor* Target);

	/**
	 * Hero vs hero only: damage multiplier from the level difference. Above 1 against a
	 * lower-level hero, below 1 against a higher-level one, exactly 1 at equal levels
	 * and against minions and structures.
	 */
	float GetLevelAdvantageMultiplier(const AActor* Target) const;

	/** Stats = BaseStats + GrowthPerLevel * (Level - 1) + ItemStats, kept inside the limits below. */
	void RecalculateStats();

	/** Used in subclass constructors: creates an ability of type T and adds it to the next slot. */
	template <typename T>
	T* AddAbility(FName Name)
	{
		T* Ability = CreateDefaultSubobject<T>(Name);
		Abilities.Add(Ability);
		return Ability;
	}

	/**
	 * Same, for the ultimate (R, the 4th slot): unlocks at level 6, 3 ranks (levels 6, 11, 16).
	 * With 5 + 5 + 5 + 3 ranks, the 18 skill points of levels 1-18 max everything exactly.
	 */
	template <typename T>
	T* AddUltimate(FName Name)
	{
		T* Ability = AddAbility<T>(Name);
		Ability->bIsUltimate = true;
		Ability->MaxRank = 3;
		Ability->FirstRankLevel = 6;
		Ability->LevelsPerRank = 5;
		return Ability;
	}

	/** Set in each subclass constructor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	EHeroClass HeroClass = EHeroClass::Fighter;

	/** One line describing the passive, e.g. "Plated: takes 10% less damage". Shown on the hero select screen. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero")
	FText PassiveDescription;

	/** Stats at level 1. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats")
	FStatBlock BaseStats;

	/** Added once per level after level 1. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats")
	FStatBlock GrowthPerLevel;

	/**
	 * Hero vs hero: extra damage per level ahead (0.25 = +25%). A hero that is behind
	 * has its damage divided by the same amount. 0 turns the level advantage off.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats", meta = (ClampMin = "0"))
	float LevelAdvantagePerLevel = 0.25f;

	/** Level differences bigger than this count as this many levels. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats", meta = (ClampMin = "0"))
	int32 MaxLevelAdvantage = 4;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats")
	float ManaRegenPerSecond = 6.f;

	/** Out of battle: percent of max health regained per second, anywhere on the map. Towers heal 4. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats", meta = (ClampMin = "0"))
	float OutOfCombatHealPercent = 2.f;

	/** Seconds without taking damage before that healing starts. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats", meta = (ClampMin = "0"))
	float OutOfCombatDelay = 4.f;

	/** However many items add to it, cooldowns never get shorter than by this share. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats|Limits", meta = (ClampMin = "0", ClampMax = "0.9"))
	float MaxCooldownReduction = 0.4f;

	/** The most life steal items can add up to. The Fighter's passive is on top of it. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats|Limits", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxLifeSteal = 0.3f;

	/** Items with a downside never bring a hero below these. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats|Limits", meta = (ClampMin = "1"))
	float MinMaxHealth = 150.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats|Limits", meta = (ClampMin = "1"))
	float MinMoveSpeed = 300.f;

	/** Q, W, E, R (ultimate). Created in each subclass constructor; tweakable in a Blueprint child. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "Hero|Abilities")
	TArray<TObjectPtr<UAbility>> Abilities;

	/** Ranged heroes fire a homing projectile instead of hitting instantly. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack")
	bool bRangedBasicAttack = false;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (EditCondition = "bRangedBasicAttack"))
	float BasicAttackProjectileSpeed = 2000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (EditCondition = "bRangedBasicAttack"))
	TSubclassOf<AProjectile> BasicAttackProjectileClass;

	/** A ranged hero's free shot (no target) flies attack range + this far before vanishing. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (EditCondition = "bRangedBasicAttack", ClampMin = "0"))
	float FreeShotExtraRange = 150.f;

	/**
	 * How far through the basic attack montage (0 = start, 1 = end) a ranged hero lets the shot go,
	 * so it leaves the hand in step with the cast. 0 fires the moment the attack starts.
	 * Ignored with no montage (the shot is instant) and by melee heroes (they use MeleeHitPoint).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (EditCondition = "bRangedBasicAttack", ClampMin = "0", ClampMax = "1"))
	float RangedReleasePoint = 0.f;

	/** Seconds the hero can't walk after each basic attack swing (always at least until the swing lands). Capped at 80% of the time between attacks. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (ClampMin = "0"))
	float AttackMoveLockDuration = 0.35f;

	/**
	 * How far through BasicAttackMontage (0 = start, 1 = end) a melee swing lands: the damage and the
	 * sword wave both happen then, in step with the blade. 0.4 matches the Fighter's slash.
	 * Ignored with no montage (the hit is instant) and by ranged heroes.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (ClampMin = "0", ClampMax = "1"))
	float MeleeHitPoint = 0.4f;

	/**
	 * Play the swing faster when it takes longer than the time between two attacks, so buying attack speed
	 * never cuts a swing off. The hit moves along with it. Off = always at the montage's own speed.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack")
	bool bScaleSwingWithAttackSpeed = false;

	/** Melee heroes launch a short sword wave with every basic attack (ranged heroes never do: they already shoot). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sword Wave")
	bool bSwordWave = true;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sword Wave", meta = (EditCondition = "bSwordWave"))
	TSubclassOf<ASwordWave> SwordWaveClass;

	/** How far the wave travels before fading out. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sword Wave", meta = (EditCondition = "bSwordWave", ClampMin = "0"))
	float SwordWaveRange = 450.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sword Wave", meta = (EditCondition = "bSwordWave", ClampMin = "1"))
	float SwordWaveSpeed = 1500.f;

	/** The blade (or the shot) going through the air. Set in each subclass constructor. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sounds")
	ESfx SwingSound = ESfx::None;

	/** A basic attack landing on a unit. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sounds")
	ESfx HitSound = ESfx::None;

	/** A basic attack landing on a tower or core. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sounds")
	ESfx StructureHitSound = ESfx::HitStone;

	/** A melee swing is heard this many seconds before the hit, because the rush of air is loudest just before the blade lands. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack|Sounds", meta = (ClampMin = "0"))
	float SwingSoundLead = 0.08f;

	/** When chasing a target, walk until it is this far inside attack range (so a small step back doesn't break range). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (ClampMin = "0"))
	float ChaseStopInset = 30.f;

	/** Once in range, keep swinging while the target is at most this far past attack range (no stop-start stutter). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Basic Attack", meta = (ClampMin = "0"))
	float AttackRangeLeeway = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Rewards", meta = (ClampMin = "0"))
	int32 HeroGoldBounty = 300;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Rewards", meta = (ClampMin = "0"))
	float HeroXPBountyBase = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hero|Rewards", meta = (ClampMin = "0"))
	float HeroXPBountyPerLevel = 30.f;

	// ---- Animation (assigned by Rayyan in each hero's Blueprint child) ----

	/** Played on every basic attack (taking turns with AltBasicAttackMontage if that is set). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation")
	TObjectPtr<UAnimMontage> BasicAttackMontage;

	/** Optional: if set, basic attacks alternate between BasicAttackMontage and this (the Mage's two casts). */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation")
	TObjectPtr<UAnimMontage> AltBasicAttackMontage;

	/** One per ability slot: [0] = Q, [1] = W, [2] = E. Leave empty for no animation. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation")
	TArray<TObjectPtr<UAnimMontage>> AbilityMontages;

	/** If set, the body stays on the floor playing this until respawn instead of vanishing. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

private:
	void UpdateBasicAttack();

	/** Attacking from tall grass shows this hero to the enemy for a moment (see UStealthSubsystem). */
	void GiveAwayPosition(bool bAbility) const;

	void UpdatePlaceholder();

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Coloured cylinder shown until Rayyan assigns a real skeletal mesh. */
	UPROPERTY(VisibleAnywhere, Category = "Placeholder")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	/** Small block on the front so you can see which way the hero faces. */
	UPROPERTY(VisibleAnywhere, Category = "Placeholder")
	TObjectPtr<UStaticMeshComponent> PlaceholderNose;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlaceholderMaterial;

	UPROPERTY(VisibleInstanceOnly, Category = "Hero")
	int32 Level = 1;

	UPROPERTY(VisibleInstanceOnly, Category = "Hero")
	float CurrentMana = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Hero|Stats")
	FStatBlock ItemStats;

	TWeakObjectPtr<AActor> AttackTarget;
	double NextAttackTime = 0.0;
	double LastChaseTime = -1.0;
	bool bChasingAttackTarget = false;

	/** Holds the hero still for Duration seconds (extends an existing lock, never shortens it). */
	/** Spawns the basic attack projectile. HomingTarget = null fires a straight shot. */
	void FireBasicAttackProjectile(const FVector& Direction, AActor* HomingTarget);

	void StartCastLock(float Duration);
	void EndCastLock();

	/** Holds the hero still for the swing (AttackMoveLockDuration, at least MinDuration, capped by attack speed). */
	void StartAttackLock(float MinDuration = 0.f);
	void EndAttackLock();

	/**
	 * Plays BasicAttackMontage; returns seconds until the blade lands, or for a ranged hero until the
	 * shot is released (0 with no montage).
	 * Alternates with AltBasicAttackMontage when that is set.
	 */
	float PlayBasicAttackSwing();

	/** Waits Delay seconds, then lands the melee hit on Target (may be null) and fires the sword wave. */
	void QueueMeleeHit(AActor* Target, const FVector& Direction, float Delay);
	void LandMeleeHit();

	/** The swing's sound, unless the hero was stunned or killed during the wind-up. */
	void PlaySwingSound();

	/** Launches the sword wave along Direction. AlreadyHit (the swing's own target) is passed through, not hit twice. */
	void FireSwordWave(const FVector& Direction, AActor* AlreadyHit);

	/**
	 * Waits Delay seconds, then fires the basic attack projectile: at Target if it is still alive
	 * (aim refreshed as it moves), otherwise straight along Direction. A shot still waiting is fired at once first.
	 */
	void QueueRangedShot(AActor* Target, const FVector& Direction, float Delay);
	void ReleaseRangedShot();

	TWeakObjectPtr<AActor> PendingShotTarget;
	bool bPendingShotHoming = false;
	FVector PendingShotDirection = FVector::ForwardVector;
	FTimerHandle RangedShotTimer;

	TWeakObjectPtr<AActor> PendingHitTarget;
	FVector PendingHitDirection = FVector::ForwardVector;
	FTimerHandle MeleeHitTimer;
	FTimerHandle SwingSoundTimer;

	/** Counts basic attacks, to alternate BasicAttackMontage and AltBasicAttackMontage. */
	int32 BasicAttackSwingCount = 0;

	double AttackLockEndTime = 0.0;
	FTimerHandle AttackLockTimer;

	double CastLockEndTime = 0.0;
	FTimerHandle CastLockTimer;
};
