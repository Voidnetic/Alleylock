#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/MobaTypes.h"
#include "MobaGameMode.generated.h"

class AHero;

/**
 * The match rules. Everything about "how a match works" lives here so that
 * online play could be added later without touching gameplay classes.
 *
 * Week 1-2 (now): spawn each player's hero, give them a team, put them on
 *                 the right Player Start, create Player 2 for split-screen.
 * Week 4-5:       gold/XP on kills, respawn timers, win when a core dies.
 *
 * Player Starts: tag one "Blue" and one "Red" (Details panel -> Player Start Tag).
 */
UCLASS()
class ALLEYLOCK_API AMobaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMobaGameMode();

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Player 1 is Blue, Player 2 is Red. */
	static ETeam GetTeamForPlayerIndex(int32 PlayerIndex);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player1Hero;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player2Hero;

	/** Turn on for split-screen (week 2). Player 2 uses the first gamepad. */
	UPROPERTY(EditAnywhere, Category = "Match")
	bool bSpawnSecondLocalPlayer = false;

private:
	static int32 GetPlayerIndex(const AController* Controller);
};
