#include "Audio/SfxSubsystem.h"
#include "Alleylock.h"
#include "Audio/MusicSubsystem.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"

USfxSubsystem::USfxSubsystem()
{
	Bank = TSoftObjectPtr<USfxBank>(FSoftObjectPath(TEXT("/Game/Audio/SFX/DA_SfxBank.DA_SfxBank")));
}

void USfxSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// All of them now, so the first swing of a match doesn't wait for a file.
	if (!Bank.IsNull() && FPackageName::DoesPackageExist(Bank.ToSoftObjectPath().GetLongPackageName()))
	{
		LoadedBank = Bank.LoadSynchronous();
	}
	if (!LoadedBank)
	{
		UE_LOG(LogAlleylock, Warning, TEXT("Sound effects: %s not found, the game stays silent apart from the music."), *Bank.ToString());
	}
}

void USfxSubsystem::Deinitialize()
{
	// Play-In-Editor can share the editor's sound device: don't leave the limiter on it.
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (Limiter && World)
	{
		UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(World, Limiter);
	}
	Limiter = nullptr;
	Super::Deinitialize();
}

UAudioComponent* USfxSubsystem::Play(const UObject* Context, ESfx Sound)
{
	UWorld* World = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	USfxSubsystem* Sfx = GameInstance ? GameInstance->GetSubsystem<USfxSubsystem>() : nullptr;
	return Sfx ? Sfx->PlayEntry(*World, Sound, nullptr) : nullptr;
}

UAudioComponent* USfxSubsystem::Play(const UObject* Context, ESfx Sound, const FVector& Location)
{
	UWorld* World = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	USfxSubsystem* Sfx = GameInstance ? GameInstance->GetSubsystem<USfxSubsystem>() : nullptr;
	return Sfx ? Sfx->PlayEntry(*World, Sound, &Location) : nullptr;
}

UAudioComponent* USfxSubsystem::PlayEntry(UWorld& World, ESfx Sound, const FVector* Location)
{
	const FSfxEntry* Entry = Sound != ESfx::None && LoadedBank ? LoadedBank->Entries.Find(Sound) : nullptr;
	if (!Entry)
	{
		return nullptr;
	}

	const double Now = FPlatformTime::Seconds();
	const double* Last = LastPlayed.Find(Sound);
	if (Last && Now - *Last < Entry->MinGap)
	{
		return nullptr;
	}
	USoundBase* File = PickSound(*Entry, Sound);
	if (!File)
	{
		return nullptr;
	}
	LastPlayed.Add(Sound, Now);
	AddLimiter(World);

	const float Loudness = Volume * Entry->Volume * FMath::FRandRange(1.f - Entry->Variation, 1.f);
	const float Pitch = FMath::FRandRange(1.f - Entry->Variation, 1.f + Entry->Variation);
	USoundConcurrency* Concurrency = GetConcurrency(*Entry, Sound);

	UAudioComponent* Player = nullptr;
	if (Location && Entry->Reach != ESfxReach::Screen)
	{
		Player = UGameplayStatics::SpawnSoundAtLocation(&World, File, *Location, FRotator::ZeroRotator, Loudness, Pitch, 0.f,
			Entry->Reach == ESfxReach::Far ? LoadedBank->FarAttenuation : LoadedBank->NearAttenuation, Concurrency);
	}
	else
	{
		Player = UGameplayStatics::CreateSound2D(&World, File, Loudness, Pitch, 0.f, Concurrency, /*bPersistAcrossLevelTransition=*/true);
		if (Player)
		{
			Player->bIsUISound = true; // also heard while the escape menu pauses the game
			Player->Play();
		}
	}

	if (Player && Entry->MusicLevel < 1.f)
	{
		if (UMusicSubsystem* Music = GetGameInstance()->GetSubsystem<UMusicSubsystem>())
		{
			Music->Duck(Entry->MusicLevel, Entry->MusicHold);
		}
	}
	return Player;
}

USoundBase* USfxSubsystem::PickSound(const FSfxEntry& Entry, ESfx Sound)
{
	const int32 Num = Entry.Sounds.Num();
	if (Num == 0)
	{
		return nullptr;
	}
	int32& Picked = LastPicked.FindOrAdd(Sound, 0);
	if (Num > 1)
	{
		Picked = (Picked + FMath::RandRange(1, Num - 1)) % Num; // any step but a full circle
	}
	return Entry.Sounds.IsValidIndex(Picked) ? Entry.Sounds[Picked] : Entry.Sounds[0];
}

USoundConcurrency* USfxSubsystem::GetConcurrency(const FSfxEntry& Entry, ESfx Sound)
{
	if (Entry.MaxVoices <= 0)
	{
		return nullptr;
	}
	TObjectPtr<USoundConcurrency>& Concurrency = Concurrencies.FindOrAdd(Sound);
	if (!Concurrency)
	{
		Concurrency = NewObject<USoundConcurrency>(this);
		Concurrency->Concurrency.MaxCount = Entry.MaxVoices;
		Concurrency->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
		Concurrency->Concurrency.VoiceStealReleaseTime = 0.03f; // a very short fade instead of a click
	}
	return Concurrency;
}

void USfxSubsystem::AddLimiter(const UWorld& World)
{
	if (Limiter)
	{
		return;
	}
	Limiter = NewObject<USubmixEffectDynamicsProcessorPreset>(this);
	FSubmixEffectDynamicsProcessorSettings Settings;
	Settings.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Limiter;
	Settings.PeakMode = ESubmixEffectDynamicsPeakMode::Peak;
	Settings.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak;
	Settings.ThresholdDb = LimiterThreshold;
	Settings.KneeBandwidthDb = 0.f;
	Settings.LookAheadMsec = 3.f;
	Settings.AttackTimeMsec = 1.f;
	Settings.ReleaseTimeMsec = 90.f;
	Limiter->SetSettings(Settings);
	UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(&World, Limiter);
}
