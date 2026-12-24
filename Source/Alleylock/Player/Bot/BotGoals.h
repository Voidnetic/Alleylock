#pragma once

#include "CoreMinimal.h"
#include "Player/Bot/BotGoal.h"
#include "BotGoals.generated.h"

class ABushVolume;
class AMinion;
class ANeutralCamp;

// The bot's goals, most urgent first. How they are weighed against each other: see UBotGoal.
// All values can be changed in a Blueprint child of HeroBotController (Class Defaults > Bot > Goals).

/**
 * Low on health, or losing a fight: go and heal. The healing spot is whichever gets it healthy soonest: one of
 * its own towers (they heal inside their ring) or its base, but not one the enemy is standing at.
 * On the way it uses its dash, speed, slow or shield, and cuts through tall grass to shake off a chaser.
 */
UCLASS()
class ALLEYLOCK_API UBotRetreatGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotRetreatGoal() { Priority = 100.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Start(const FBotSituation& Situation, AHeroBotController& Bot) override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;
	virtual bool IsUrgent() const override { return true; }

protected:
	/** Always retreats below this share of its health. Lower = braver, and easier to kill. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "1"))
	float RetreatHealth = 0.3f;

	/** Already retreats below this when it would lose against the enemy hero next to it. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "1"))
	float LosingFightHealth = 0.5f;

	/** Goes back to work once healed to this share. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "1"))
	float HealedHealth = 0.85f;

	/** While the enemy hero is dead it goes back to work at this share already: the time is better spent on their tower. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "1"))
	float HealedHealthEnemyDead = 0.6f;

	/** Goes through a bush on the way if that is at most this much further (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float BushDetour = 500.f;

private:
	/** The healing spot that gets the bot healthy soonest. */
	FVector FindHealingSpot(const FBotSituation& Situation, const AHeroBotController& Bot) const;

	/** A bush roughly on the way to Spot that the chaser isn't closer to, or null. */
	const ABushVolume* FindBushOnTheWay(const FBotSituation& Situation, const FVector& Spot) const;

	FVector HealingSpot = FVector::ZeroVector;
	double NextSpotCheck = 0.0;
	TWeakObjectPtr<const ABushVolume> Bush;
};

/** Standing in an enemy tower's range without minions to take its shots: step out, unless a kill or the tower itself is nearly done. */
UCLASS()
class ALLEYLOCK_API UBotLeaveTowerGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotLeaveTowerGoal() { Priority = 90.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;
	virtual bool IsUrgent() const override { return true; }
};

/**
 * Trade with, chase and finish the enemy hero while the fight looks good enough.
 * If the enemy disappears into tall grass it walks to where it last saw them, like a person would.
 */
UCLASS()
class ALLEYLOCK_API UBotFightGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotFightGoal() { Priority = 60.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;

protected:
	/** Goes for an enemy hero this close (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float FightRange = 1300.f;

	/** Fights when its advantage is at least this (0 = even, see FBotSituation::Advantage). Lower = more aggressive. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal")
	float MinAdvantage = -0.1f;

	/** Seconds it keeps looking for an enemy who vanished into the grass. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float SearchTime = 4.f;

	/** While waiting in the grass it lets the enemy come this close first (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float AmbushRange = 650.f;
};

/** Hit the enemy's front tower (or core) while its own minions take the shots, or alone for as long as it can take the shots while the enemy hero is dead. */
UCLASS()
class ALLEYLOCK_API UBotSiegeGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotSiegeGoal() { Priority = 55.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;

protected:
	/** Minions that have to stand in the tower's range before the bot joins them. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "1"))
	int32 MinionsNeeded = 1;
};

/** Go home with enough gold for the next item, when nothing is happening in the lane. The buying itself is in the controller. */
UCLASS()
class ALLEYLOCK_API UBotShopGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotShopGoal() { Priority = 46.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;
};

/**
 * Kill a neutral camp for its gold and XP between two waves, on its own side of the middle first. Its own wave and
 * the enemy's tower matter more: no new camp while a wave is out or the enemy hero is dead.
 */
UCLASS()
class ALLEYLOCK_API UBotCampGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotCampGoal() { Priority = 40.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Start(const FBotSituation& Situation, AHeroBotController& Bot) override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;

protected:
	/** Only starts a camp with at least this share of its health... */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "1"))
	float MinHealth = 0.7f;

	/** ...and only one that should cost it at most this share of its health. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxHealthCost = 0.45f;

	/** Doesn't walk further than this for a camp (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float MaxDistance = 3000.f;

	/** Seconds after starting a camp before it starts another. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float Cooldown = 60.f;

	/** Gives up on a camp after this many seconds, the walk included. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float MaxTime = 25.f;

private:
	ANeutralCamp* FindCamp(const FBotSituation& Situation, const AHeroBotController& Bot) const;

	TWeakObjectPtr<ANeutralCamp> Camp;
	double StartTime = -1000.0;
};

/** The enemy hero just went out of sight and no wave needs it: now and then wait for them a moment in the tall grass beside the lane. */
UCLASS()
class ALLEYLOCK_API UBotAmbushGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotAmbushGoal() { Priority = 36.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Start(const FBotSituation& Situation, AHeroBotController& Bot) override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;

protected:
	/** Gives up after this many seconds, the walk included. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float MaxTime = 5.f;

	/** Seconds before it tries again. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float Cooldown = 60.f;

	/** Only when it saw the enemy hero at most this many seconds ago: nobody comes past otherwise. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float SeenWithin = 8.f;

	/** Only uses a bush this close (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float MaxDistance = 1800.f;

private:
	const ABushVolume* FindBush(const FBotSituation& Situation, const AHeroBotController& Bot) const;

	TWeakObjectPtr<const ABushVolume> Bush;
	double StartTime = -1000.0;
};

/**
 * The ordinary work, and what is left when nothing else applies: walk with its own minions, take the last hit on
 * enemy ones, and throw abilities at the enemy hero from a distance. It catches up with its wave wherever that is, so the minions
 * reach the enemy's tower and UBotSiegeGoal can take over. Without a wave it walks up and down at its front tower.
 */
UCLASS()
class ALLEYLOCK_API UBotLaneGoal : public UBotGoal
{
	GENERATED_BODY()

public:
	UBotLaneGoal() { Priority = 30.f; }
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const override;
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) override;

protected:
	/** Added to the priority while enemy minions are near. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float BusyBonus = 15.f;

	/** Added while its own wave is out: pushing with it beats camps and waiting in the grass. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float WaveBonus = 14.f;

	/** Without a wave it walks this far to each side of its waiting spot (cm), instead of standing like a statue. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float PatrolWidth = 250.f;

	/** Stays this far behind its front minion (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0"))
	float BehindWave = 300.f;

	/** With the advantage below this it stays away from minions next to the enemy hero. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal")
	float ScaredAdvantage = -0.3f;

private:
	/** The enemy minion to hit: one it can finish now, else the nearest. Null if none is safe to reach. */
	AMinion* ChooseMinion(const FBotSituation& Situation, const AHeroBotController& Bot) const;

	/** Where to stand without a minion to hit. */
	FVector GetWaitingSpot(const FBotSituation& Situation, const AHeroBotController& Bot) const;
};
