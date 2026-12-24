#include "Game/GameSettingsSubsystem.h"
#include "AudioDevice.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UGameSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// The class defaults were read when the editor started; read again what was saved since then.
	LoadConfig();
	MasterVolume = FMath::Clamp(MasterVolume, 0.f, 1.f);
}

void UGameSettingsSubsystem::Deinitialize()
{
	SetDeviceVolume(1.f); // Play-In-Editor can share the editor's sound device
	Super::Deinitialize();
}

void UGameSettingsSubsystem::SetMasterVolume(float NewVolume)
{
	MasterVolume = FMath::Clamp(NewVolume, 0.f, 1.f);
	ApplyVolume();
}

void UGameSettingsSubsystem::SetMuted(bool bNewMuted)
{
	bMuted = bNewMuted;
	ApplyVolume();
}

void UGameSettingsSubsystem::SetDebuggingEnabled(bool bEnabled)
{
	if (bDebugging != bEnabled)
	{
		bDebugging = bEnabled;
		OnDebuggingChanged.Broadcast(bDebugging);
	}
}

void UGameSettingsSubsystem::ApplyVolume() const
{
	SetDeviceVolume(bMuted ? 0.f : MasterVolume);
}

void UGameSettingsSubsystem::SetDeviceVolume(float Volume) const
{
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	if (FAudioDeviceHandle Device = World->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(Volume);
	}
}

void UGameSettingsSubsystem::Save()
{
	SaveConfig();
}
