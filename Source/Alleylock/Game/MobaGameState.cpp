#include "Game/MobaGameState.h"
#include "Engine/World.h"

void AMobaGameState::BeginPlay()
{
	Super::BeginPlay();
	MatchStartTime = GetWorld()->GetTimeSeconds();
}

void AMobaGameState::BeginTitle()
{
	MatchPhase = EMatchPhase::Title;
}

void AMobaGameState::BeginHeroSelect()
{
	MatchPhase = EMatchPhase::HeroSelect;
}

void AMobaGameState::BeginCountdown()
{
	MatchPhase = EMatchPhase::Countdown;
}

void AMobaGameState::StartMatch()
{
	if (!IsHeroSelect() && !IsCountdown())
	{
		return;
	}
	MatchPhase = EMatchPhase::InProgress;
	MatchStartTime = GetWorld()->GetTimeSeconds();
	OnMatchStarted.Broadcast();
}

float AMobaGameState::GetMatchTime() const
{
	if (IsTitle() || IsHeroSelect() || IsCountdown())
	{
		return 0.f;
	}
	const double Now = IsMatchOver() ? MatchEndTime : GetWorld()->GetTimeSeconds();
	return static_cast<float>(FMath::Max(0.0, Now - MatchStartTime));
}

float AMobaGameState::GetTimeSinceMatchEnd() const
{
	return IsMatchOver() ? static_cast<float>(FMath::Max(0.0, GetWorld()->GetTimeSeconds() - MatchEndTime)) : 0.f;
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
