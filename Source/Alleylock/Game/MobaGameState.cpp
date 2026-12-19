#include "Game/MobaGameState.h"
#include "Engine/World.h"

void AMobaGameState::BeginPlay()
{
	Super::BeginPlay();
	MatchStartTime = GetWorld()->GetTimeSeconds();
}

void AMobaGameState::BeginMainMenu()
{
	MatchPhase = EMatchPhase::MainMenu;
}

void AMobaGameState::BeginHeroSelect()
{
	MatchPhase = EMatchPhase::HeroSelect;
}

void AMobaGameState::StartMatch()
{
	if (MatchPhase != EMatchPhase::HeroSelect && MatchPhase != EMatchPhase::MainMenu)
	{
		return;
	}
	MatchPhase = EMatchPhase::InProgress;
	MatchStartTime = GetWorld()->GetTimeSeconds();
	OnMatchStarted.Broadcast();
}

float AMobaGameState::GetMatchTime() const
{
	if (IsMainMenu() || IsHeroSelect())
	{
		return 0.f;
	}
	const double Now = IsMatchOver() ? MatchEndTime : GetWorld()->GetTimeSeconds();
	return static_cast<float>(FMath::Max(0.0, Now - MatchStartTime));
}

float AMobaGameState::GetTimeSinceMatchEnded() const
{
	if (!IsMatchOver())
	{
		return 0.f;
	}
	return static_cast<float>(GetWorld()->GetTimeSeconds() - MatchEndTime);
}

float AMobaGameState::GetRestartTimeRemaining() const
{
	if (RestartTime < 0.0)
	{
		return 0.f;
	}
	return static_cast<float>(FMath::Max(0.0, RestartTime - GetWorld()->GetTimeSeconds()));
}

void AMobaGameState::EndMatch(ETeam InWinningTeam, float RestartDelay)
{
	if (IsMatchOver())
	{
		return;
	}

	MatchPhase = EMatchPhase::Ended;
	WinningTeam = InWinningTeam;
	MatchEndTime = GetWorld()->GetTimeSeconds();
	RestartTime = RestartDelay > 0.f ? MatchEndTime + RestartDelay : -1.0;

	OnMatchEnded.Broadcast(WinningTeam);
}
