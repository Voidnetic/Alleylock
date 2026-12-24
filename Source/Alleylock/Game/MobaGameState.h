#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/MobaTypes.h"
#include "MobaGameState.generated.h"

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	Title,      // the title screen, until someone presses play
	HeroSelect, // players pick heroes; nobody can move or fight yet
	Countdown,  // 3-2-1 over the map; everyone is still frozen
	InProgress,
	Ended
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMatchStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchEnded, ETeam, WinningTeam);

/**
 * What everyone can see about the match: hero select, playing or over,
 * who won, and how long it has lasted. The rules that decide these live in AMobaGameMode;
 * this class only stores and reports them (HUD, minions and towers read it).
 *
 * OOP: ENCAPSULATION + FRIEND CLASS. The phase and winner are private and
 * there is no public setter. Only AMobaGameMode, declared a friend, can
 * call BeginTitle() / BeginHeroSelect() / BeginCountdown() / StartMatch() / EndMatch(), so nothing else can
 * change the phase by accident.
 *
 * OOP: OBSERVER. OnMatchEnded lets UI or other systems react to the end
 * without the game mode knowing about them.
 */
UCLASS()
class ALLEYLOCK_API AMobaGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Match")
	EMatchPhase GetMatchPhase() const { return MatchPhase; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsMatchOver() const { return MatchPhase == EMatchPhase::Ended; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsHeroSelect() const { return MatchPhase == EMatchPhase::HeroSelect; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsTitle() const { return MatchPhase == EMatchPhase::Title; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsCountdown() const { return MatchPhase == EMatchPhase::Countdown; }

	/** True only while playing: not in hero select, not after the end. */
	UFUNCTION(BlueprintPure, Category = "Match")
	bool IsMatchInProgress() const { return MatchPhase == EMatchPhase::InProgress; }

	/** Neutral while the match is still going. */
	UFUNCTION(BlueprintPure, Category = "Match")
	ETeam GetWinningTeam() const { return WinningTeam; }

	/** Seconds since the match started (0 during hero select); stops counting when it ends. */
	UFUNCTION(BlueprintPure, Category = "Match")
	float GetMatchTime() const;

	/** Seconds since the match was decided (0 while it is still going). */
	UFUNCTION(BlueprintPure, Category = "Match")
	float GetTimeSinceMatchEnd() const;

	/** Seconds until the level restarts after the match (0 if no restart is scheduled). */
	UFUNCTION(BlueprintPure, Category = "Match")
	float GetRestartTimeRemaining() const;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchStarted OnMatchStarted;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchEnded OnMatchEnded;

protected:
	virtual void BeginPlay() override;

private:
	friend class AMobaGameMode;

	void BeginTitle();
	void BeginHeroSelect();
	void BeginCountdown();

	/** Hero select is over: the clock starts. */
	void StartMatch();

	/** RestartDelay <= 0 means no automatic restart. */
	void EndMatch(ETeam InWinningTeam, float RestartDelay);

	UPROPERTY(VisibleInstanceOnly, Category = "Match")
	EMatchPhase MatchPhase = EMatchPhase::InProgress;

	UPROPERTY(VisibleInstanceOnly, Category = "Match")
	ETeam WinningTeam = ETeam::Neutral;

	double MatchStartTime = 0.0;
	double MatchEndTime = -1.0;
	double RestartTime = -1.0;
};
