#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/MobaTypes.h"
#include "MobaGameMode.generated.h"

class AHero;
class AMobaCharacter;

/**
 * The match rules. Everything about "how a match works" lives here so that
 * online play could be added later without touching gameplay classes.
 *
 * Now:     spawn each player's hero, give them a team, put them on the
 *          right Player Start, create Player 2 for split-screen; on every
 *          kill hand out gold and XP; respawn dead heroes after a timer that
 *          grows with their level; trickle passive gold.
 * Later:   win when a core dies.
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

	/**
	 * Called by every AMobaCharacter (heroes and minions) when it dies.
	 * Gold goes to the hero who landed the killing blow; XP is shared by the
	 * killer's team heroes within XPShareRadius. Dead heroes get a respawn timer.
	 */
	void OnUnitKilled(AMobaCharacter* Victim, AActor* Killer);

	/** Seconds a hero stays dead: BaseRespawnTime + RespawnTimePerLevel * Level. */
	float GetRespawnDelay(const AHero* Hero) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player1Hero;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player2Hero;

	/** Turn on for split-screen. Player 2 uses the first gamepad. */
	UPROPERTY(EditAnywhere, Category = "Match")
	bool bSpawnSecondLocalPlayer = false;

	UPROPERTY(EditAnywhere, Category = "Match|Respawn", meta = (ClampMin = "0"))
	float BaseRespawnTime = 4.f;

	UPROPERTY(EditAnywhere, Category = "Match|Respawn", meta = (ClampMin = "0"))
	float RespawnTimePerLevel = 1.5f;

	/** Heroes this close to a kill share its XP, even if they didn't land the last hit. */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	float XPShareRadius = 1600.f;

	/** Gold every player gets each second just for playing. */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	int32 PassiveGoldPerSecond = 3;

private:
	static int32 GetPlayerIndex(const AController* Controller);

	/** The Player Start tagged with this team's name ("Blue"/"Red"), or null. */
	AActor* FindPlayerStartForTeam(ETeam Team) const;

	void StartRespawnTimer(AHero* Hero);
	void RespawnHero(TWeakObjectPtr<AHero> WeakHero);
	void GivePassiveGold();

	FTimerHandle PassiveGoldTimer;
};
