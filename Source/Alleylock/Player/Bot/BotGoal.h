#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BotGoal.generated.h"

class AHeroBotController;
struct FBotSituation;

/**
 * One thing the bot can be busy with: fight, clear the lane, hit a tower, heal, take a camp, shop...
 *
 * Every think the controller asks each goal for its Score() and runs the highest one. A goal that
 * is running gets a small bonus and a minimum time, so the bot doesn't flip-flop between two.
 *
 * OOP: ABSTRACTION + POLYMORPHISM. The controller has an array of UBotGoal* and only calls
 * Score(), Start() and Run(). Teaching the bot something new means adding a subclass (BotGoals.h),
 * not changing the controller.
 *
 * OOP: STATE PATTERN. The goal that runs is the bot's state, as an object with its own data
 * (which camp, which bush, since when) instead of an enum and a switch.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced)
class ALLEYLOCK_API UBotGoal : public UObject
{
	GENERATED_BODY()

public:
	/** How much the bot wants this now. 0 = not at all; the values in BotGoals.h run up to 100. */
	virtual float Score(const FBotSituation& Situation, const AHeroBotController& Bot) const PURE_VIRTUAL(UBotGoal::Score, return 0.f;);

	/** The bot switches to this goal. */
	virtual void Start(const FBotSituation& Situation, AHeroBotController& Bot) {}

	/** Called every think while this is the bot's goal. */
	virtual void Run(const FBotSituation& Situation, AHeroBotController& Bot) PURE_VIRTUAL(UBotGoal::Run, );

	/** Urgent goals interrupt others at once, without waiting for the minimum time. */
	virtual bool IsUrgent() const { return false; }

	/** For the log, e.g. "Retreat". */
	FString GetGoalName() const;

protected:
	/** How important this goal is when it applies. Higher wins. */
	UPROPERTY(EditDefaultsOnly, Category = "Goal", meta = (ClampMin = "0", ClampMax = "100"))
	float Priority = 30.f;

	/** The bot is busy with this goal right now. */
	bool IsRunning(const AHeroBotController& Bot) const;
};
