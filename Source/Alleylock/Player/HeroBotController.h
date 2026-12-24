#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Core/MobaTypes.h"
#include "Player/Bot/BotSituation.h"
#include "HeroBotController.generated.h"

class AHero;
class AMobaGameMode;
class UBotGoal;
class UBotPathFilter;
enum class EBotIntent : uint8;

/** What the bot plans to do with its gold, its skill points and its courage for one hero class. */
USTRUCT(BlueprintType)
struct FBotHeroPlan
{
	GENERATED_BODY()

	/**
	 * Items to buy in this order (shop item Ids). It saves up for the next one. Once the loadout is
	 * full it sells its cheapest item to make room for the rest of the list.
	 */
	UPROPERTY(EditAnywhere, Category = "Plan")
	TArray<FName> Items;

	/** Ability slots (0 = Q, 1 = W, 2 = E) in the order it maxes them. The ultimate always comes first. */
	UPROPERTY(EditAnywhere, Category = "Plan")
	TArray<int32> SkillOrder;

	/** Added to its advantage in every fight: above 0 = picks more fights, below 0 = more careful. */
	UPROPERTY(EditAnywhere, Category = "Plan")
	float Courage = 0.f;
};

/**
 * A computer-controlled hero, so one person can play a full 1v1.
 *
 * It drives an ordinary AHero exactly like a player would: the same
 * SetAttackTarget() and TryActivateAbility() calls, the same shop, gold, XP,
 * items and respawns (it has its own AMobaPlayerState). Nothing in the
 * hero classes knows whether a person or the bot is in control, and it can't
 * see a hero in tall grass either.
 *
 * Every ThinkInterval seconds, Think():
 *   1. looks around (FBotSituation: health, enemy hero, minions, towers, who would win),
 *   2. asks every UBotGoal how much it wants to run now, and picks the highest,
 *   3. runs it. The goals decide *what* to do; this class has the hands and feet: WalkTo(),
 *      Attack(), TryCast(), buying items and spending skill points.
 *
 * Walking uses nav mesh paths through UBotPathFilter, which goes round enemy tower ranges and camps
 * where it can. If the hero makes no progress it takes a side step and tries again.
 *
 * Spawned by AMobaGameMode when Spawn Bot Opponent is ticked and split-screen is off.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Derives from Unreal's AAIController and
 * overrides OnPossess(). The hero only talks to "its controller".
 *
 * OOP: COMPOSITION + STATE PATTERN. Has an array of UBotGoal objects; the running one is its state.
 */
UCLASS()
class ALLEYLOCK_API AHeroBotController : public AAIController
{
	GENERATED_BODY()

public:
	AHeroBotController();

	/** What it is busy with. Null while dead or outside a match. */
	const UBotGoal* GetGoal() const { return CurrentGoal; }

	const TArray<TObjectPtr<UBotGoal>>& GetGoals() const { return Goals; }

	const TMap<EHeroClass, FBotHeroPlan>& GetHeroPlans() const { return HeroPlans; }

	// ---- Questions goals ask ----

	/** Is this spot in the range of a living enemy tower or core (plus Margin cm)? */
	bool IsInEnemyTowerRange(const FVector& Location, float Margin = 0.f) const;

	/** The enemy hero can't see the bot (it is in tall grass). */
	bool IsHidden() const;

	/** The enemy hero is close and nearly dead while the bot is healthy: worth a few tower shots. */
	bool IsWorthDiving(const FBotSituation& Situation) const;

	/** No enemy hero around, and strong enough to destroy the front tower alone and walk away. */
	bool CanTankTower(const FBotSituation& Situation) const;

	/**
	 * The enemy hero is dead, or out of sight while the bot is at the tower already: hit the front tower even without
	 * minions, as long as the bot can take a few more shots and still walk away. It doesn't have to finish the tower: towers don't heal.
	 */
	bool CanChipTower(const FBotSituation& Situation) const;

	/** Share of the bot's current health it loses while killing something with basic attacks. Above 1 = it dies first. */
	float EstimateHealthCost(float TargetHealth, float TargetArmor, float TargetDamagePerSecond) const;

	/** Enough gold for the next item on its list (counting what it gets for the one it has to replace). */
	bool CanAffordNextItem() const;

	/**
	 * The walkable floor at (or right beside) Location, looked for at the hero's own height: the origin of a tower
	 * or core can be far above the ground, and a path to a point in the air fails. False if there is none.
	 */
	bool FindFloor(const FVector& Location, FVector& OutFloor) const;

	// ---- Orders goals give ----

	/** Walks to Location along the nav mesh, round danger where possible. Call it every think; it only looks for a new path when needed. */
	void WalkTo(const FVector& Location);

	void StandStill();

	/** Walks into range of Target (round danger, unlike the hero's own chase) and basic-attacks it. */
	void Attack(AActor* Target);

	/** Basic-attacks the enemy hero or a minion if one is in reach, without walking. False if there is none. */
	bool AttackInReach(const FBotSituation& Situation);

	/** Casts an ability that serves Intent, if one is ready and says it would be useful (UAbility::ChooseBotAim). */
	bool TryCast(const FBotSituation& Situation, EBotIntent Intent, AActor* Target, const FVector& EscapeTo = FVector::ZeroVector);

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Seconds between decisions. Lower = quicker reactions, harder to beat. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Difficulty", meta = (ClampMin = "0.05"))
	float ThinkInterval = 0.25f;

	/** Minimum seconds between two ability casts, so it doesn't dump everything at once. Higher = easier. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Difficulty", meta = (ClampMin = "0"))
	float MinTimeBetweenCasts = 1.5f;

	/** Aimed abilities miss their mark by up to this many cm, in a random direction. Higher = easier. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Difficulty", meta = (ClampMin = "0"))
	float AimError = 70.f;

	/** Added to its advantage in every fight. Lower = more careful, higher = more aggressive. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Difficulty")
	float Courage = 0.f;

	/** It sees heroes, minions and camps this close (cm), about as far as a player's screen reaches. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float SightRange = 2200.f;

	/** The lane counts as busy with an enemy minion this close (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float LaneRange = 1300.f;

	/** Starts hitting a tower alone while the enemy hero is dead if it would survive its shots for this many seconds... */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float ChipStartSeconds = 5.f;

	/** ...and walks out again when only this many are left. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float ChipStopSeconds = 3.5f;

	/** Added to both while the enemy hero is alive but out of sight: they may turn up. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float ChipReserveSeconds = 1.f;

	/** Only spends mana on minions, camps and towers above this share. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0", ClampMax = "1"))
	float FarmManaRatio = 0.6f;

	/** Sticks with a goal for at least this many seconds, unless something urgent comes up. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Goals", meta = (ClampMin = "0"))
	float MinGoalTime = 1.5f;

	/** Added to the score of the running goal, so a slightly better one doesn't take over straight away. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Goals", meta = (ClampMin = "0"))
	float StickyBonus = 5.f;

	/** Everything it can be busy with. Created in the constructor. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "Bot|Goals")
	TArray<TObjectPtr<UBotGoal>> Goals;

	/** Items, skill order and courage per hero class. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Heroes")
	TMap<EHeroClass, FBotHeroPlan> HeroPlans;

	/** How it judges routes. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Walking")
	TSubclassOf<UBotPathFilter> PathFilter;

	/** No progress for this many seconds while walking = stuck. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Walking", meta = (ClampMin = "0.3"))
	float StuckTime = 1.f;

private:
	void Think();

	/** Fills in what the bot can see now. Remembers where the enemy hero was last seen. */
	FBotSituation LookAround(AHero& Hero, const AMobaGameMode& GameMode);

	/** FBotSituation::Advantage. */
	float EstimateAdvantage(const FBotSituation& Situation) const;

	UBotGoal* ChooseGoal(const FBotSituation& Situation) const;
	void SetGoal(UBotGoal* NewGoal, const FBotSituation* Situation);

	/** True while the hero is stepping aside after getting stuck. */
	bool HandleStuck(const AHero& Hero);

	/** Buys the next items of its list that the gold allows. Only does something at the bot's own final tower. */
	void TryBuyItems(AHero& Hero, AMobaGameMode& GameMode);

	/** The first item on the list it hasn't bought yet, as an index into the shop, or INDEX_NONE. */
	int32 GetNextItem(const AMobaGameMode& GameMode) const;

	/** Shop index of its cheapest equipped item if the loadout is full, else INDEX_NONE. */
	int32 GetItemToReplace(const AMobaGameMode& GameMode) const;

	/** Ultimate first, then every ability once, then the order of its plan. */
	void SpendSkillPoints(AHero& Hero);

	const FBotHeroPlan& GetPlan() const;

	/** Transient: always one of Goals. */
	UPROPERTY(Transient)
	TObjectPtr<UBotGoal> CurrentGoal;

	double GoalStartTime = 0.0;

	/** Items it has bought so far, so one it sold for a better one isn't bought again. */
	TSet<FName> BoughtItems;

	FTimerHandle ThinkTimer;
	double NextCastTime = 0.0;

	FVector LastSeen = FVector::ZeroVector;
	double LastSeenTime = -1.e6;

	/** Where WalkTo() is heading. */
	FVector WalkGoal = FVector(FLT_MAX);

	/** Already warned that it can't walk there, so the log isn't flooded. */
	FVector WarnedGoal = FVector(FLT_MAX);

	FVector ProgressLocation = FVector::ZeroVector;
	double ProgressTime = 0.0;
	double SideStepUntil = 0.0;
};
