#include "Audio/MusicSubsystem.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"

UMusicSubsystem::UMusicSubsystem()
{
	Music = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Audio/Music/BackgroundMusic.BackgroundMusic")));
}

void UMusicSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(DuckTimer);

	// It isn't part of any level, so nothing else would stop it when the game ends.
	if (Player)
	{
		Player->Stop();
		Player = nullptr;
	}
	Super::Deinitialize();
}

void UMusicSubsystem::Play()
{
	if (Player && Player->IsPlaying())
	{
		return;
	}
	// Checked first, so a project without the music file doesn't log a warning every time.
	if (Music.IsNull() || !FPackageName::DoesPackageExist(Music.ToSoftObjectPath().GetLongPackageName()))
	{
		return;
	}
	if (USoundBase* Sound = Music.LoadSynchronous())
	{
		Player = UGameplayStatics::SpawnSound2D(this, Sound, Volume, 1.f, 0.f, nullptr,
			/*bPersistAcrossLevelTransition=*/true, /*bAutoDestroy=*/false);
		if (Player)
		{
			Player->SetUISound(true); // keeps playing while the escape menu pauses the game
		}
	}
}

void UMusicSubsystem::Duck(float Level, float Hold)
{
	if (!Player || !Player->IsPlaying() || Hold <= 0.f)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const bool bDucked = Now < DuckUntil;
	DuckLevel = bDucked ? FMath::Min(DuckLevel, Level) : Level;
	DuckUntil = bDucked ? FMath::Max(DuckUntil, Now + Hold) : Now + Hold;
	Player->AdjustVolume(DuckTime, DuckLevel);

	FTSTicker::GetCoreTicker().RemoveTicker(DuckTimer);
	DuckTimer = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMusicSubsystem::EndDuck),
		static_cast<float>(DuckUntil - Now));
}

bool UMusicSubsystem::EndDuck(float DeltaTime)
{
	DuckUntil = 0.0;
	if (Player)
	{
		Player->AdjustVolume(DuckReturnTime, 1.f); // 1 = back to its own Volume
	}
	return false; // once
}
