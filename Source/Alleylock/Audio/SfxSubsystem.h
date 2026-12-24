#pragma once

#include "CoreMinimal.h"
#include "Audio/SfxBank.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SfxSubsystem.generated.h"

class UAudioComponent;
class USoundConcurrency;
class USubmixEffectDynamicsProcessorPreset;

/**
 * Plays the sound effects. Anything in the game calls one of the two static Play functions with an ESfx;
 * volume, variation, limits and music ducking come from the bank asset (USfxBank).
 *
 * Distance is measured from each player's hero and not from the camera (see AMobaPlayerController::OnPossess),
 * so zooming out doesn't make the fight quieter. In split-screen a sound plays once, as loud as the closer
 * of the two players hears it.
 *
 * It belongs to the game instance, like UMusicSubsystem, so the click on PLAY AGAIN survives the level reload.
 * The volume and mute in the escape menu cover everything played here.
 *
 * Values live in Config/DefaultGame.ini under [/Script/Alleylock.SfxSubsystem].
 *
 * OOP: INHERITANCE. Derives from UGameInstanceSubsystem and overrides Initialize / Deinitialize.
 * OOP: ENCAPSULATION. When something last played, the voice limits and the limiter are private.
 * OOP: FUNCTION OVERLOADING. Play(Context, Sound) for the screen, Play(Context, Sound, Location) for the world.
 */
UCLASS(Config = Game)
class ALLEYLOCK_API USfxSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	USfxSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Menus and popups. Context is any object in the level. Does nothing outside a running game. */
	static UAudioComponent* Play(const UObject* Context, ESfx Sound);

	/** Something happening at a place in the world. The result can be used to stop it early; it is null if nothing plays. */
	static UAudioComponent* Play(const UObject* Context, ESfx Sound, const FVector& Location);

protected:
	UPROPERTY(Config, EditAnywhere, Category = "Sfx")
	TSoftObjectPtr<USfxBank> Bank;

	/** All sound effects together, on top of each one's own volume in the bank. */
	UPROPERTY(Config, EditAnywhere, Category = "Sfx", meta = (ClampMin = "0", ClampMax = "2"))
	float Volume = 1.f;

	/** The loudest the game may get, music included (dB below full scale), so many sounds at once don't crackle. */
	UPROPERTY(Config, EditAnywhere, Category = "Sfx", meta = (ClampMin = "-24", ClampMax = "0"))
	float LimiterThreshold = -2.f;

private:
	UAudioComponent* PlayEntry(UWorld& World, ESfx Sound, const FVector* Location);

	/** One of the entry's files, not the one that played last. */
	USoundBase* PickSound(const FSfxEntry& Entry, ESfx Sound);

	/** The voice limit of one sound (null = unlimited). */
	USoundConcurrency* GetConcurrency(const FSfxEntry& Entry, ESfx Sound);

	/** Puts the limiter on this game's sound output, once. */
	void AddLimiter(const UWorld& World);

	UPROPERTY(Transient)
	TObjectPtr<USfxBank> LoadedBank;

	UPROPERTY(Transient)
	TMap<ESfx, TObjectPtr<USoundConcurrency>> Concurrencies;

	UPROPERTY(Transient)
	TObjectPtr<USubmixEffectDynamicsProcessorPreset> Limiter;

	/** Real time each sound last played (seconds; keeps running through pauses and level changes). */
	TMap<ESfx, double> LastPlayed;
	TMap<ESfx, int32> LastPicked;
};
