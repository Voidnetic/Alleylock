#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MobaTypes.h"
#include "MinionWaveSpawner.generated.h"

class AMinion;
class AStructure;

/** One wave's line-up: the minions each team gets, left to right across the lane. */
USTRUCT(BlueprintType)
struct FMinionWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TArray<TSubclassOf<AMinion>> Minions;
};

/**
 * Sends out minion waves for both teams. Place one in the level (it does
 * nothing on its own position; the minions appear at the towers).
 *
 * Once the match starts (after hero select) it spawns a wave FirstWaveDelay
 * seconds in, then one every WaveInterval seconds. Each wave spawns in front
 * of each team's active tower (the one that can be damaged, so it moves back
 * as towers fall), in a row across the lane, and the minions start walking
 * to the enemy's active tower. The waves cycle through Waves in order:
 * by default 3 small, then 1 big + 2 small, and repeat.
 * It stops when the match ends.
 */
UCLASS()
class ALLEYLOCK_API AMinionWaveSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMinionWaveSpawner();

	/** Spawns the next wave for both teams right now (also used by the timer). */
	UFUNCTION(BlueprintCallable, Category = "Minions")
	void SpawnNextWave();

	/** Seconds of match time until the next wave (the HUD's "Next wave" line). */
	UFUNCTION(BlueprintPure, Category = "Minions")
	float GetTimeUntilNextWave() const { return TimeUntilNextWave; }

	/** False when waves are turned off on this spawner. */
	UFUNCTION(BlueprintPure, Category = "Minions")
	bool IsSpawningWaves() const { return bSpawnWaves; }

protected:
	virtual void BeginPlay() override;

	/** Seconds after the match starts before the first wave. */
	UPROPERTY(EditAnywhere, Category = "Minions", meta = (ClampMin = "0"))
	float FirstWaveDelay = 15.f;

	/** Seconds between waves. */
	UPROPERTY(EditAnywhere, Category = "Minions", meta = (ClampMin = "1"))
	float WaveInterval = 25.f;

	/** The waves, used in order and then repeated. */
	UPROPERTY(EditAnywhere, Category = "Minions")
	TArray<FMinionWave> Waves;

	/** How far in front of the tower (toward mid) the row of minions appears (cm). */
	UPROPERTY(EditAnywhere, Category = "Minions|Placement", meta = (ClampMin = "0"))
	float SpawnDistanceInFront = 450.f;

	/** Gap between minions in the row (cm). */
	UPROPERTY(EditAnywhere, Category = "Minions|Placement", meta = (ClampMin = "0"))
	float SpawnSpacing = 200.f;

	/** Turn off to stop waves (e.g. while testing heroes alone). */
	UPROPERTY(EditAnywhere, Category = "Minions")
	bool bSpawnWaves = true;

private:
	/** Runs a few times a second: counts down while the match is being played. */
	void UpdateCountdown();

	/** Spawns one team's share of Wave in front of its active structure. */
	void SpawnWaveForTeam(const FMinionWave& Wave, ETeam Team);

	/** Seconds of match time until the next wave. */
	float TimeUntilNextWave = 0.f;

	/** Index into Waves of the next wave. */
	int32 NextWaveIndex = 0;

	FTimerHandle CountdownTimer;

	static constexpr float CountdownStep = 0.25f;
};
