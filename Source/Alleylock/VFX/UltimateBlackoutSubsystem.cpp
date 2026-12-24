#include "VFX/UltimateBlackoutSubsystem.h"
#include "VFX/UltimateBlackoutCameraModifier.h"
#include "Characters/Hero.h"
#include "Game/MobaGameState.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

void UUltimateBlackoutSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (BlackoutMaterial.IsNull())
	{
		BlackoutMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
			TEXT("/Game/VFX/UltimateBlackout/M_UltimateBlackout.M_UltimateBlackout")));
	}
	LoadedMaterial = BlackoutMaterial.LoadSynchronous();
	if (!LoadedMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("UltimateBlackout: material %s not found, ultimates won't darken the screen."), *BlackoutMaterial.ToString());
	}
}

bool UUltimateBlackoutSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UUltimateBlackoutSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UUltimateBlackoutSubsystem, STATGROUP_Tickables);
}

float UUltimateBlackoutSubsystem::GetDuration(EHeroClass HeroClass) const
{
	switch (HeroClass)
	{
	case EHeroClass::Fighter:  return FighterDuration;
	case EHeroClass::Mage:     return MageDuration;
	case EHeroClass::Tank:     return TankDuration;
	case EHeroClass::Assassin: return AssassinDuration;
	default:                   return 0.f;
	}
}

float UUltimateBlackoutSubsystem::GetZoomAmount(EHeroClass HeroClass) const
{
	switch (HeroClass)
	{
	case EHeroClass::Tank:     return TankZoomAmount;
	case EHeroClass::Assassin: return AssassinZoomAmount;
	default:                   return ZoomAmount;
	}
}

bool UUltimateBlackoutSubsystem::IsMatchOver() const
{
	const UWorld* World = GetWorld();
	const AMobaGameState* GameState = World ? World->GetGameState<AMobaGameState>() : nullptr;
	return GameState && GameState->IsMatchOver();
}

void UUltimateBlackoutSubsystem::OnUltimateCast(const AHero& Hero)
{
	const float Duration = GetDuration(Hero.GetHeroClass());
	const APlayerController* Player = Cast<APlayerController>(Hero.GetController()); // null for a bot
	if (!bEnabled || !LoadedMaterial || Duration <= 0.f || !Player || !Player->IsLocalController() || IsMatchOver())
	{
		return;
	}

	AddModifiersToPlayers();

	// Still fading back from the last one: carry on from how dark it is now.
	FBlackout* Blackout = Blackouts.FindByPredicate([Player](const FBlackout& Other) { return Other.Player.Get() == Player; });
	if (!Blackout)
	{
		Blackout = &Blackouts.AddDefaulted_GetRef();
		Blackout->Player = Player;
	}
	Blackout->Hero = &Hero;
	Blackout->TimeLeft = Duration;
}

void UUltimateBlackoutSubsystem::ShakeCamera(const AHero& Hero, float Strength, float Seconds)
{
	FBlackout* Blackout = Blackouts.FindByPredicate([&Hero](const FBlackout& Other) { return Other.Hero.Get() == &Hero; });
	if (Blackout && Seconds > 0.f && Strength > Blackout->GetShake())
	{
		Blackout->ShakeStrength = Strength;
		Blackout->ShakeDuration = Seconds;
		Blackout->ShakeLeft = Seconds;
	}
}

void UUltimateBlackoutSubsystem::Tick(float DeltaTime)
{
	if (Blackouts.IsEmpty())
	{
		return;
	}

	const bool bMatchOver = IsMatchOver();
	for (FBlackout& Blackout : Blackouts)
	{
		// The caster died, or the match ended: fade back right away.
		const AHero* Hero = Blackout.Hero.Get();
		if (!Hero || !Hero->IsAlive() || bMatchOver)
		{
			Blackout.TimeLeft = 0.f;
		}

		const bool bDark = Blackout.TimeLeft > 0.f;
		const float FadeTime = FMath::Max(0.01f, bDark ? FadeInTime : FadeOutTime);
		Blackout.Fade = FMath::Clamp(Blackout.Fade + (bDark ? DeltaTime : -DeltaTime) / FadeTime, 0.f, 1.f);

		const float ZoomTime = FMath::Max(0.01f, bDark ? ZoomInTime : ZoomOutTime);
		Blackout.Zoom = FMath::Clamp(Blackout.Zoom + (bDark ? DeltaTime : -DeltaTime) / ZoomTime, 0.f, 1.f);
		Blackout.TimeLeft -= DeltaTime;
		Blackout.ShakeLeft = FMath::Max(0.f, Blackout.ShakeLeft - DeltaTime);
	}

	Blackouts.RemoveAll([](const FBlackout& Blackout)
		{ return !Blackout.Player.IsValid() || (!Blackout.IsDark() && Blackout.Zoom <= 0.f); });
}

float UUltimateBlackoutSubsystem::GetAmount(const APlayerController* Player) const
{
	const FBlackout* Blackout = Blackouts.FindByPredicate([Player](const FBlackout& Other) { return Other.Player.Get() == Player; });
	return Blackout ? FMath::SmoothStep(0.f, 1.f, Blackout->Fade) * FMath::Clamp(Darkness, 0.f, 1.f) : 0.f;
}

bool UUltimateBlackoutSubsystem::ShouldHideUI(const APlayerController* Player) const
{
	return Blackouts.ContainsByPredicate([Player](const FBlackout& Other) { return Other.Player.Get() == Player && Other.IsDark(); }) && !IsMatchOver();
}

FVector UUltimateBlackoutSubsystem::GetZoomedLocation(const APlayerController* Player, const FVector& ViewLocation, const FRotator& ViewRotation) const
{
	const FBlackout* Blackout = Blackouts.FindByPredicate([Player](const FBlackout& Other) { return Other.Player.Get() == Player; });
	const AHero* Hero = Blackout ? Blackout->Hero.Get() : nullptr;
	if (!Hero)
	{
		return ViewLocation;
	}

	const FVector Forward = ViewRotation.Vector();
	const FVector Focus = Hero->GetActorLocation();
	const float Distance = FVector::DotProduct(Focus - ViewLocation, Forward);
	if (Distance <= 0.f)
	{
		return ViewLocation; // the hero is behind the camera, nothing to zoom in on
	}

	// Same view angle, but looking straight at the hero from closer by (or further away for the Tank and the Assassin).
	const float Closer = GetZoomAmount(Hero->GetHeroClass());
	const FVector CloseUp = Focus - Forward * Distance * (1.f - FMath::Clamp(Closer, -1.f, 0.6f));

	// Smoother step: speed and acceleration are both 0 at the start and the end, so no jolt.
	const float T = Blackout->Zoom;
	const float Alpha = T * T * T * (T * (T * 6.f - 15.f) + 10.f);
	FVector Location = FMath::Lerp(ViewLocation, CloseUp, Alpha);

	// Shake up/down and sideways on the screen, never toward or away from the hero.
	if (const float Shake = Blackout->GetShake(); Shake > 0.f)
	{
		const FRotationMatrix View(ViewRotation);
		const double Time = GetWorld()->GetTimeSeconds();
		Location += View.GetUnitAxis(EAxis::Z) * Shake * FMath::Sin(Time * 95.0)
			+ View.GetUnitAxis(EAxis::Y) * Shake * 0.6 * FMath::Sin(Time * 71.0);
	}
	return Location;
}

void UUltimateBlackoutSubsystem::AddModifiersToPlayers()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		APlayerCameraManager* Camera = Controller && Controller->IsLocalController() ? Controller->PlayerCameraManager.Get() : nullptr;
		if (!Camera || Camera->FindCameraModifierByClass(UUltimateBlackoutCameraModifier::StaticClass()))
		{
			continue;
		}

		if (UUltimateBlackoutCameraModifier* Modifier = Cast<UUltimateBlackoutCameraModifier>(
			Camera->AddNewCameraModifier(UUltimateBlackoutCameraModifier::StaticClass())))
		{
			Modifier->Setup(LoadedMaterial);
		}
	}
}
