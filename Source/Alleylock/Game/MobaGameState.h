#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/MobaTypes.h"
#include "MobaGameState.generated.h"

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	InProgress,
	Ended
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchEnded, ETeam, WinningTeam);

/**
 * What everyone can see about the match: is it still going, who won, and
 * how long it has lasted. The rules that decide these live in AMobaGameMode;
 * this class only stores and reports them (HUD, minions and towers read it).
 *
 * OOP: ENCAPSULATION + FRIEND CLASS. The phase and winner are private and
 * there is no public setter. Only AMobaGameMode, declared a friend, can
 * call EndMatch(), so nothing else can end the game by accident.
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

	/** Neutral while the match is still going. */
	UFUNCTION(BlueprintPure, Category = "Match")
	ETeam GetWinningTeam() const { return WinningTeam; }

	/** Seconds since the match started; stops counting when it ends. */
	UFUNCTION(BlueprintPure, Category = "Match")
	float GetMatchTime() const;

	/** Seconds until the level restarts after the match (0 if no restart is scheduled). */
	UFUNCTION(BlueprintPure, Category = "Match")
	float GetRestartTimeRemaining() const;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchEnded OnMatchEnded;

protected:
	virtual void BeginPlay() override;

private:
	friend class AMobaGameMode;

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
