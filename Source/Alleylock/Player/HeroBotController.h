#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Core/MobaTypes.h"
#include "HeroBotController.generated.h"

class AHero;
class AMobaGameMode;

/** What the bot is doing right now. Shown over its head on the prototype HUD. */
UENUM(BlueprintType)
enum class EBotState : uint8
{
	Pushing,    // no enemy near: walk toward the enemy base
	Fighting,   // enemy in range: basic-attack it and cast abilities
	Retreating, // low health: walk home, heal and shop
	Dead        // waiting to respawn: shop
};

/**
 * A computer-controlled hero, so one person can play a full 1v1.
 *
 * It drives an ordinary AHero exactly like a player would: the same
 * SetAttackTarget() and TryActivateAbility() calls, the same gold, XP,
 * items and respawns (it has its own AMobaPlayerState). Nothing in the
 * hero classes knows whether a person or the bot is in control.
 *
 * Spawned by AMobaGameMode when Spawn Bot Opponent is ticked and split-screen is off.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Derives from Unreal's AAIController and
 * overrides OnPossess(). The hero only talks to "its controller".
 *
 * OOP: STATE MACHINE. Think() runs every ThinkInterval seconds, picks one
 * EBotState from health and surroundings, and runs that state's behaviour.
 */
UCLASS()
class ALLEYLOCK_API AHeroBotController : public AAIController
{
	GENERATED_BODY()

public:
	AHeroBotController();

	EBotState GetBotState() const { return BotState; }

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Seconds between decisions. Lower = sharper bot. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0.05"))
	float ThinkInterval = 0.25f;

	/** The bot notices enemies this close (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float AggroRange = 1800.f;

	/** Minimum seconds between two ability casts, so it doesn't dump everything at once. Higher = easier. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0"))
	float MinTimeBetweenCasts = 1.5f;

	/** Goes home below this share of max health. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0", ClampMax = "1"))
	float RetreatHealthRatio = 0.2f;

	/** Comes back out once healed to this share. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot", meta = (ClampMin = "0", ClampMax = "1"))
	float ReturnHealthRatio = 0.9f;

	/** Items to buy in order (shop item Ids), per hero class. The list loops if all are bought. */
	UPROPERTY(EditDefaultsOnly, Category = "Bot|Items")
	TArray<FName> TankBuild;

	UPROPERTY(EditDefaultsOnly, Category = "Bot|Items")
	TArray<FName> FighterBuild;

	UPROPERTY(EditDefaultsOnly, Category = "Bot|Items")
	TArray<FName> MageBuild;

	UPROPERTY(EditDefaultsOnly, Category = "Bot|Items")
	TArray<FName> AssassinBuild;

private:
	void Think();

	// One function per state.
	void UpdatePushing(AHero* Hero, AMobaGameMode* GameMode);
	void UpdateFighting(AHero* Hero, AActor* Target);
	void UpdateRetreating(AHero* Hero, AMobaGameMode* GameMode);

	void SetBotState(EBotState NewState);

	/** Casts the first ready ability that can reach Target. */
	void TryCastAbility(AHero* Hero, AActor* Target);

	/** Buys the next affordable item from this hero's build (only works in base or while dead). */
	void TryBuyItems(AHero* Hero, AMobaGameMode* GameMode);

	const TArray<FName>& GetBuild(const AHero* Hero) const;

	/** Spends all skill points, always raising the lowest-rank ability it can (Q first on ties). */
	void SpendSkillPoints(AHero* Hero);

	/** Walks to Location unless already walking there. */
	void MoveToward(const FVector& Location);

	UPROPERTY(VisibleInstanceOnly, Category = "Bot")
	EBotState BotState = EBotState::Pushing;

	FTimerHandle ThinkTimer;
	double NextCastTime = 0.0;
	int32 NextBuildIndex = 0;
	FVector CurrentMoveGoal = FVector(FLT_MAX);
};
