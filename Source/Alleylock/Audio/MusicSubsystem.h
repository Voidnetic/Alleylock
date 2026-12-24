#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MusicSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * The background music: one looping track through the title, hero select, the
 * match and the end screen. Nothing to place; the game mode calls Play() when
 * a level starts.
 *
 * It belongs to the game instance and not to the level, because PLAY AGAIN
 * reopens the level: the music carries on instead of starting over.
 *
 * The track is already cut to the part that loops, so the sound asset's own
 * Looping tick does the repeating without a gap.
 *
 * Values live in Config/DefaultGame.ini under [/Script/Alleylock.MusicSubsystem].
 *
 * OOP: INHERITANCE. Derives from UGameInstanceSubsystem and overrides
 *      Deinitialize (POLYMORPHISM): the engine creates and removes it.
 * OOP: ENCAPSULATION. The audio component is private; others only ask to Play().
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UMusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UMusicSubsystem();

	virtual void Deinitialize() override;

	/** Starts the music. Does nothing if it is already playing. */
	void Play();

	/**
	 * Makes room for a big sound: the music drops to Level (share of its volume) and comes back after Hold seconds.
	 * Asked for again meanwhile: the lower level and the later end win.
	 */
	void Duck(float Level, float Hold);

protected:
	/** The looping track. Nothing plays while this asset doesn't exist. */
	UPROPERTY(Config, EditAnywhere, Category = "Music")
	TSoftObjectPtr<USoundBase> Music;

	/** 0 = silent, 1 = as loud as the file. */
	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (ClampMin = "0", ClampMax = "2"))
	float Volume = 0.7f;

	/** Seconds to drop out of the way, and to come back. */
	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (ClampMin = "0"))
	float DuckTime = 0.08f;

	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (ClampMin = "0"))
	float DuckReturnTime = 0.9f;

private:
	/** Ends the current duck. */
	bool EndDuck(float DeltaTime);

	/** Runs in real time, so the music also comes back while the game is paused. */
	FTSTicker::FDelegateHandle DuckTimer;
	double DuckUntil = 0.0;
	float DuckLevel = 1.f;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Player;
};
