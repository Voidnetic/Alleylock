#include "Player/Bot/BotGoal.h"
#include "Player/HeroBotController.h"

FString UBotGoal::GetGoalName() const
{
	FString Name = GetClass()->GetName(); // "BotRetreatGoal"
	Name.RemoveFromStart(TEXT("Bot"));
	Name.RemoveFromEnd(TEXT("Goal"));
	return Name;
}

bool UBotGoal::IsRunning(const AHeroBotController& Bot) const
{
	return Bot.GetGoal() == this;
}
