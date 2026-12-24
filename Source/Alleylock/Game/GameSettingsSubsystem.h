#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameSettingsSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnDebuggingChanged, bool /*bEnabled*/);

/**
 * What the player can change in the escape menu: the volume of the whole game, mute, and debugging.
 *
 * It belongs to the game instance, so everything survives RestartMatch. Volume and mute are also written to
 * the player's own GameUserSettings.ini (under Saved/Config) and are still there the next time the game starts.
 * Debugging always starts off.
 *
 * The HUD shows the debugging console (SDebugConsole) while IsDebuggingEnabled().
 *
 * OOP: ENCAPSULATION. The values are private; the setters keep them in range and apply them to the sound.
 * OOP: OBSERVER. OnDebuggingChanged tells whoever is interested, without this class knowing them.
 */
UCLASS(Config = GameUserSettings)
class ALLEYLOCK_API UGameSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 0 = silent, 1 = full volume. Kept while muted. */
	float GetMasterVolume() const { return MasterVolume; }
	void SetMasterVolume(float NewVolume);

	bool IsMuted() const { return bMuted; }
	void SetMuted(bool bNewMuted);

	bool IsDebuggingEnabled() const { return bDebugging; }
	void SetDebuggingEnabled(bool bEnabled);

	/** Sends the volume to the sound device. Needed again after a level loads, because the engine may reset it. */
	void ApplyVolume() const;

	/** Writes volume and mute to disk. */
	void Save();

	FOnDebuggingChanged OnDebuggingChanged;

private:
	void SetDeviceVolume(float Volume) const;

	UPROPERTY(Config)
	float MasterVolume = 1.f;

	UPROPERTY(Config)
	bool bMuted = false;

	bool bDebugging = false;
};
