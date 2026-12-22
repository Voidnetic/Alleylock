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
		Blackout.TimeLeft -= DeltaTime;
	}

	Blackouts.RemoveAll([](const FBlackout& Blackout)
		{ return !Blackout.Player.IsValid() || (Blackout.TimeLeft <= 0.f && Blackout.Fade <= 0.f); });
}

float UUltimateBlackoutSubsystem::GetAmount(const APlayerController* Player) const
{
	const FBlackout* Blackout = Blackouts.FindByPredicate([Player](const FBlackout& Other) { return Other.Player.Get() == Player; });
	return Blackout ? FMath::SmoothStep(0.f, 1.f, Blackout->Fade) * FMath::Clamp(Darkness, 0.f, 1.f) : 0.f;
}

bool UUltimateBlackoutSubsystem::ShouldHideUI(const APlayerController* Player) const
{
	return Blackouts.ContainsByPredicate([Player](const FBlackout& Other) { return Other.Player.Get() == Player; }) && !IsMatchOver();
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
