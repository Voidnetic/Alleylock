#include "Game/MobaGameMode.h"
#include "Alleylock.h"
#include "Audio/MusicSubsystem.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Characters/Heroes/Assassin.h"
#include "Characters/Heroes/Fighter.h"
#include "Characters/Heroes/Mage.h"
#include "Characters/Heroes/Tank.h"
#include "Camera/TitleScene.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/GameStateBase.h"
#include "Game/MobaGameState.h"
#include "Combat/HealthComponent.h"
#include "Player/HeroBotController.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "Shop/ItemCatalogue.h"
#include "Structures/Core.h"
#include "UI/MobaPrototypeHUD.h"

AMobaGameMode::AMobaGameMode()
{
	PlayerControllerClass = AMobaPlayerController::StaticClass();
	PlayerStateClass = AMobaPlayerState::StaticClass();
	GameStateClass = AMobaGameState::StaticClass();
	HUDClass = AMobaPrototypeHUD::StaticClass();
	DefaultPawnClass = AFighter::StaticClass();

	Player1Hero = AFighter::StaticClass();
	Player2Hero = AMage::StaticClass();

	BotControllerClass = AHeroBotController::StaticClass();

	HeroClasses.Add(EHeroClass::Tank, ATank::StaticClass());
	HeroClasses.Add(EHeroClass::Fighter, AFighter::StaticClass());
	HeroClasses.Add(EHeroClass::Mage, AMage::StaticClass());
	HeroClasses.Add(EHeroClass::Assassin, AAssassin::StaticClass());

	ShopItems = ItemCatalogue::Build();
}

void AMobaGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameplayStatics::HasOption(OptionsString, TEXT("EnemyHero")))
	{
		SetBotHero(UGameplayStatics::ParseOption(OptionsString, TEXT("EnemyHero"))); // chosen before the restart
	}

	const UGameInstance* GameInstance = GetGameInstance();
	if (UMusicSubsystem* Music = GameInstance ? GameInstance->GetSubsystem<UMusicSubsystem>() : nullptr)
	{
		Music->Play(); // still playing after PLAY AGAIN: then this does nothing
	}

	if (bSpawnSecondLocalPlayer && GameInstance && GameInstance->GetNumLocalPlayers() < 2)
	{
		// -1 = next free controller id. The screen splits automatically.
		UGameplayStatics::CreatePlayer(this, -1, /*bSpawnPlayerController=*/true);
	}

	else if (bSpawnBotOpponent && GameInstance && GameInstance->GetNumLocalPlayers() < 2)
	{
		SpawnBotOpponent();
	}

	AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (bHeroSelect && MobaGameState)
	{
		if (bTitleScreen && !UGameplayStatics::HasOption(OptionsString, TEXT("SkipTitle")))
		{
			MobaGameState->BeginTitle();
			TitleStartedAt = GetWorld()->GetTimeSeconds();
			GetWorldTimerManager().SetTimerForNextTick(this, &AMobaGameMode::SetUpTitle);
		}
		else
		{
			MobaGameState->BeginHeroSelect();
		}
		// Next tick, so every player's hero has been spawned.
		GetWorldTimerManager().SetTimerForNextTick(this, &AMobaGameMode::FreezeAllHeroes);
	}
	else
	{
		PickBotHero();
		StartMatch();
	}
}

// ---------------------------------------------------------------- Title screen

bool AMobaGameMode::IsTitle() const
{
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsTitle();
}

void AMobaGameMode::SetUpTitle()
{
	if (!IsTitle())
	{
		return;
	}
	TitleScene = ATitleScene::Spawn(GetWorld());
	if (!TitleScene)
	{
		return; // no cores in this level: the title is drawn over the heroes' own view
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			PC->SetViewTarget(TitleScene);
		}
	}
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		It->SetActorHiddenInGame(true); // the bot would stand right behind the core
	}
}

void AMobaGameMode::PressPlay()
{
	if (!IsTitle() || GetWorldTimerManager().IsTimerActive(TitleEnterTimer))
	{
		return;
	}
	if (TitleScene)
	{
		TitleScene->Enter(TitleEnterDuration);
	}
	USfxSubsystem::Play(this, ESfx::TitleEnter);
	GetWorldTimerManager().SetTimer(TitleEnterTimer, this, &AMobaGameMode::FinishTitle, FMath::Max(TitleEnterDuration, 0.8f), false);
}

void AMobaGameMode::FinishTitle()
{
	GetWorldTimerManager().ClearTimer(TitleEnterTimer);
	if (AMobaGameState* MobaGameState = GetGameState<AMobaGameState>(); MobaGameState && MobaGameState->IsTitle())
	{
		MobaGameState->BeginHeroSelect();
	}
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		It->SetActorHiddenInGame(false);
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get(); PC && PC->GetPawn())
		{
			PC->SetViewTarget(PC->GetPawn());
		}
	}
	if (TitleScene)
	{
		TitleScene->Destroy();
		TitleScene = nullptr;
	}
}

bool AMobaGameMode::GetTitleState(float& OutAge, float& OutPressAge, float& OutFlash) const
{
	if (!IsTitle())
	{
		return false;
	}
	OutAge = GetWorld()->GetTimeSeconds() - TitleStartedAt;
	const FTimerManager& Timers = GetWorldTimerManager();
	OutPressAge = Timers.IsTimerActive(TitleEnterTimer) ? Timers.GetTimerElapsed(TitleEnterTimer) : -1.f;
	OutFlash = TitleScene ? TitleScene->GetFlash() : 0.f;
	return true;
}

// ---------------------------------------------------------------- Hero select

bool AMobaGameMode::IsHeroSelect() const
{
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsHeroSelect();
}

bool AMobaGameMode::IsMatchInProgress() const
{
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMatchInProgress();
}

void AMobaGameMode::SetHeroFrozen(AHero* Hero, bool bFrozen)
{
	if (!Hero)
	{
		return;
	}
	UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	if (bFrozen)
	{
		Hero->ClearAttackTarget();
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
	else
	{
		Movement->SetMovementMode(MOVE_Walking);
	}
}

void AMobaGameMode::FreezeAllHeroes()
{
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		SetHeroFrozen(*It, true);
	}
}

void AMobaGameMode::LockInHero(AMobaPlayerController* Player, EHeroClass HeroClass)
{
	if (!Player || !IsHeroSelect())
	{
		return;
	}

	// Only swap if they picked something other than what they already are.
	const AHero* Current = Player->GetHero();
	if (!Current || Current->GetHeroClass() != HeroClass)
	{
		SwapHero(Player, HeroClass);
	}

	StartMatchIfAllLockedIn();
}

bool AMobaGameMode::GetMatchIntroAge(float& OutAge) const
{
	if (!GetWorldTimerManager().IsTimerActive(MatchIntroTimer))
	{
		return false;
	}
	OutAge = GetWorldTimerManager().GetTimerElapsed(MatchIntroTimer);
	return true;
}

void AMobaGameMode::StartMatchIfAllLockedIn()
{
	if (GetWorldTimerManager().IsTimerActive(MatchIntroTimer))
	{
		return; // already on its way
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get());
		if (PC && !PC->IsHeroLockedIn())
		{
			return;
		}
	}

	// Still hero select while the logo plays: everyone stays frozen and no clock runs yet.
	if (MatchIntroDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(MatchIntroTimer, this, &AMobaGameMode::StartCountdown, MatchIntroDuration, false);
	}
	else
	{
		StartCountdown();
	}
}

bool AMobaGameMode::IsSplitScreen() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance && GameInstance->GetNumLocalPlayers() > 1;
}

void AMobaGameMode::SetSplitScreen(bool bEnable)
{
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AMobaGameMode::ApplySplitScreen, bEnable));
}

void AMobaGameMode::ApplySplitScreen(bool bEnable)
{
	// Too late to add or remove a player once the logo plays.
	if (!IsHeroSelect() || GetWorldTimerManager().IsTimerActive(MatchIntroTimer) || bEnable == IsSplitScreen())
	{
		return;
	}

	USfxSubsystem::Play(this, ESfx::UiToggle);
	if (bEnable)
	{
		// The bot leaves, Player 2 takes its place.
		for (TActorIterator<AHeroBotController> It(GetWorld()); It; ++It)
		{
			if (APawn* BotHero = It->GetPawn())
			{
				It->UnPossess();
				BotHero->Destroy();
			}
			It->Destroy();
		}
		UGameplayStatics::CreatePlayer(this, -1, /*bSpawnPlayerController=*/true);
	}
	else
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && GetPlayerIndex(PC) > 0)
			{
				UGameplayStatics::RemovePlayer(PC, /*bDestroyPawn=*/true);
				break; // the list just changed
			}
		}
		if (bSpawnBotOpponent)
		{
			SpawnBotOpponent();
		}
	}

	FreezeAllHeroes(); // the new hero waits for the match like everyone else
	StartMatchIfAllLockedIn(); // Player 1 may have been waiting for a Player 2 who just left
}

void AMobaGameMode::StartCountdown()
{
	AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (!MobaGameState || !MobaGameState->IsHeroSelect())
	{
		return;
	}
	PickBotHero(); // now, so nobody changes in front of the players when the match starts
	if (CountdownSeconds <= 0)
	{
		StartMatch();
		return;
	}
	MobaGameState->BeginCountdown();
	FreezeAllHeroes();
	GetWorldTimerManager().SetTimer(CountdownTimer, this, &AMobaGameMode::StartMatch, CountdownDelay + CountdownSeconds, false);
}

void AMobaGameMode::PickBotHero()
{
	// The bot chooses last, so it isn't decided before the players.
	for (TActorIterator<AHeroBotController> It(GetWorld()); It; ++It)
	{
		const AHero* Picked = SwapHero(*It, bBotPicksRandomHero ? static_cast<EHeroClass>(FMath::RandRange(0, 3)) : BotHeroClass);
		UE_LOG(LogAlleylock, Log, TEXT("Bot: plays %s"), *GetNameSafe(Picked));
	}
}

bool AMobaGameMode::SetBotHero(const FString& HeroName)
{
	const bool bRandom = HeroName.Equals(TEXT("Random"), ESearchCase::IgnoreCase);
	if (!bRandom && !FindHeroByName(HeroName, BotHeroClass))
	{
		return false;
	}
	bBotPicksRandomHero = bRandom;
	BotHeroOption = HeroName;

	// Hero select: PickBotHero() does it when the match starts.
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (MobaGameState && (MobaGameState->IsCountdown() || MobaGameState->IsMatchInProgress()))
	{
		PickBotHero();
	}
	return true;
}

bool AMobaGameMode::FindHeroByName(const FString& HeroName, EHeroClass& OutHero)
{
	const UEnum* HeroEnum = StaticEnum<EHeroClass>();
	for (int32 Index = 0; Index < HeroEnum->NumEnums() - 1; ++Index) // last entry is the hidden _MAX
	{
		if (HeroEnum->GetNameStringByIndex(Index).Equals(HeroName, ESearchCase::IgnoreCase))
		{
			OutHero = static_cast<EHeroClass>(HeroEnum->GetValueByIndex(Index));
			return true;
		}
	}
	return false;
}

bool AMobaGameMode::GetCountdownTime(float& OutTime) const
{
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (!MobaGameState)
	{
		return false;
	}
	if (MobaGameState->IsCountdown())
	{
		OutTime = -FMath::Max(GetWorldTimerManager().GetTimerRemaining(CountdownTimer), 0.001f);
		return true;
	}
	OutTime = MobaGameState->GetMatchTime();
	return CountdownSeconds > 0 && MobaGameState->IsMatchInProgress();
}

void AMobaGameMode::StartMatch()
{
	if (AMobaGameState* MobaGameState = GetGameState<AMobaGameState>())
	{
		MobaGameState->StartMatch();
	}

	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		if (It->IsAlive())
		{
			SetHeroFrozen(*It, false);
		}
	}

	GetWorldTimerManager().SetTimer(PassiveGoldTimer, this, &AMobaGameMode::GivePassiveGold, 1.f, true);

	const float HealTickSeconds = 0.25f;
	GetWorldTimerManager().SetTimer(BaseHealTimer, this, &AMobaGameMode::HealHeroesInBase, HealTickSeconds, true);
}

void AMobaGameMode::SpawnBotOpponent()
{
	FVector Location;
	if (!GetBaseLocation(ETeam::Red, Location))
	{
		UE_LOG(LogTemp, Warning, TEXT("No Player Start tagged Red: no bot opponent spawned."));
		return;
	}
	const AActor* RedStart = FindPlayerStartForTeam(ETeam::Red);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const TSubclassOf<AHero> HeroClass = Player2Hero ? Player2Hero : TSubclassOf<AHero>(AMage::StaticClass());
	AHero* BotHero = GetWorld()->SpawnActor<AHero>(HeroClass, Location, RedStart->GetActorRotation(), Params);
	AHeroBotController* Bot = BotControllerClass ? GetWorld()->SpawnActor<AHeroBotController>(BotControllerClass) : nullptr;
	if (!BotHero || !Bot)
	{
		return;
	}
	BotHero->SetTeam(ETeam::Red);
	Bot->Possess(BotHero);
}

void AMobaGameMode::HealHeroesInBase()
{
	if (IsMatchOver())
	{
		return;
	}
	const float TickSeconds = GetWorldTimerManager().GetTimerRate(BaseHealTimer);
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		AHero* Hero = *It;
		const bool bInCombat = Hero->GetTimeSinceLastDamaged() < BaseHealCombatDelay;
		if (!bInCombat && IsInOwnBase(Hero) && FindPlayerStartForTeam(Hero->GetTeam()))
		{
			UHealthComponent* Health = Hero->GetHealthComponent();
			Health->Heal(Health->GetMaxHealth() * BaseHealPerSecond * TickSeconds);
			Hero->RestoreMana(Hero->GetStats().MaxMana * BaseHealPerSecond * TickSeconds);
		}
	}
}

void AMobaGameMode::GivePassiveGold()
{
	if (!GameState)
	{
		return;
	}
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (AMobaPlayerState* MobaPlayerState = Cast<AMobaPlayerState>(PlayerState))
		{
			MobaPlayerState->AddGold(PassiveGoldPerSecond);
		}
	}
}

int32 AMobaGameMode::GetPlayerIndex(const AController* Controller)
{
	const AMobaPlayerController* PC = Cast<AMobaPlayerController>(Controller);
	return PC ? PC->GetLocalPlayerIndex() : 0;
}

ETeam AMobaGameMode::GetTeamForPlayerIndex(int32 PlayerIndex)
{
	return PlayerIndex == 0 ? ETeam::Blue : ETeam::Red;
}

UClass* AMobaGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	const TSubclassOf<AHero> HeroClass = GetPlayerIndex(InController) == 0 ? Player1Hero : Player2Hero;
	if (HeroClass)
	{
		return HeroClass;
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* AMobaGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	APawn* Pawn = Super::SpawnDefaultPawnAtTransform_Implementation(NewPlayer, SpawnTransform);
	if (AMobaCharacter* Character = Cast<AMobaCharacter>(Pawn))
	{
		Character->SetTeam(GetTeamForPlayerIndex(GetPlayerIndex(NewPlayer)));
	}
	return Pawn;
}

AActor* AMobaGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (AActor* TeamStart = FindPlayerStartForTeam(GetTeamForPlayerIndex(GetPlayerIndex(Player))))
	{
		return TeamStart;
	}
	// No tagged starts in this level: fall back to any Player Start.
	return Super::ChoosePlayerStart_Implementation(Player);
}

AActor* AMobaGameMode::FindPlayerStartForTeam(ETeam Team) const
{
	const FName WantedTag = Team == ETeam::Blue ? FName(TEXT("Blue")) : FName(TEXT("Red"));
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == WantedTag)
		{
			return *It;
		}
	}
	return nullptr;
}

float AMobaGameMode::GetRespawnDelay(const AHero* Hero) const
{
	// The death it is waiting for is already counted.
	const AMobaPlayerState* PlayerState = Hero ? Hero->GetPlayerState<AMobaPlayerState>() : nullptr;
	const int32 EarlierDeaths = PlayerState ? FMath::Max(0, PlayerState->GetDeaths() - 1) : 0;
	return FMath::Min(MinRespawnTime + RespawnTimePerDeath * EarlierDeaths, MaxRespawnTime);
}

bool AMobaGameMode::GetRespawnProgress(const AHero* Hero, float& OutRemaining, float& OutTotal) const
{
	const FTimerHandle* Handle = RespawnTimers.Find(Hero);
	if (!Handle || !GetWorldTimerManager().IsTimerActive(*Handle))
	{
		return false;
	}
	OutRemaining = GetWorldTimerManager().GetTimerRemaining(*Handle);
	OutTotal = GetWorldTimerManager().GetTimerRate(*Handle);
	return true;
}

void AMobaGameMode::OnUnitKilled(AMobaCharacter* Victim, AActor* Killer)
{
	if (!Victim)
	{
		return;
	}

	// Gold: only the hero who landed the killing blow.
	AHero* KillerHero = Cast<AHero>(Killer);
	AHero* VictimHero = Cast<AHero>(Victim);
	if (AMobaPlayerState* KillerState = KillerHero ? KillerHero->GetPlayerState<AMobaPlayerState>() : nullptr)
	{
		KillerState->AddGold(Victim->GetGoldBounty());
		if (VictimHero)
		{
			KillerState->AddKill();
		}
	}

	// XP: every living hero on the killer's team close enough to the kill.
	// (So a hero still earns XP when their minions or tower get the last hit.)
	const ETeam KillerTeam = IDamageable::GetTeamOf(Killer);
	if (KillerTeam != ETeam::Neutral)
	{
		const float XP = Victim->GetXPBounty() * XPGainMultiplier;
		for (TActorIterator<AHero> It(GetWorld()); It; ++It)
		{
			AHero* Hero = *It;
			if (Hero->GetTeam() == KillerTeam && Hero->IsAlive()
				&& FVector::Dist2D(Hero->GetActorLocation(), Victim->GetActorLocation()) <= XPShareRadius)
			{
				if (AMobaPlayerState* HeroState = Hero->GetPlayerState<AMobaPlayerState>())
				{
					HeroState->AddExperience(XP);
				}
			}
		}
	}

	if (VictimHero)
	{
		if (AMobaPlayerState* VictimState = VictimHero->GetPlayerState<AMobaPlayerState>())
		{
			VictimState->AddDeath();
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Red,
				FString::Printf(TEXT("%s was killed by %s - respawn in %.1fs"),
					*VictimHero->GetName(), *GetNameSafe(Killer), GetRespawnDelay(VictimHero)));
		}
		// With one person at the screen it is their loss or their kill. In split-screen it is always both.
		USfxSubsystem::Play(this, VictimHero->IsPlayerControlled() && !IsSplitScreen() ? ESfx::PlayerDeath : ESfx::HeroSlain);
		StartRespawnTimer(VictimHero);
	}
}

void AMobaGameMode::StartRespawnTimer(AHero* Hero)
{
	FTimerHandle& Handle = RespawnTimers.FindOrAdd(Hero);
	GetWorldTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateUObject(this, &AMobaGameMode::RespawnHero, TWeakObjectPtr<AHero>(Hero)),
		GetRespawnDelay(Hero), false);
}

void AMobaGameMode::RespawnHero(TWeakObjectPtr<AHero> WeakHero)
{
	RespawnTimers.Remove(WeakHero);
	AHero* Hero = WeakHero.Get();
	if (!Hero || IsMatchOver())
	{
		return; // nobody comes back once the match is decided
	}

	FVector Location = Hero->GetActorLocation();
	FRotator Rotation = Hero->GetActorRotation();
	if (const AActor* Start = FindPlayerStartForTeam(Hero->GetTeam()))
	{
		Location = Start->GetActorLocation();
		Rotation = Start->GetActorRotation();
	}
	Hero->Respawn(Location, Rotation);
}

// ---------------------------------------------------------------- Hero swap

TSubclassOf<AHero> AMobaGameMode::GetHeroClass(EHeroClass HeroClass) const
{
	const TSubclassOf<AHero>* Found = HeroClasses.Find(HeroClass);
	return Found ? *Found : nullptr;
}

AHero* AMobaGameMode::SwapHero(AController* Player, EHeroClass NewClass)
{
	const TSubclassOf<AHero> Class = GetHeroClass(NewClass);
	AHero* OldHero = Player ? Cast<AHero>(Player->GetPawn()) : nullptr;
	if (!Class || !OldHero || IsMatchOver())
	{
		return nullptr;
	}

	// A dead hero comes back at the base; a living one swaps where it stands.
	FVector Location = OldHero->GetActorLocation();
	FRotator Rotation = OldHero->GetActorRotation();
	if (!OldHero->IsAlive())
	{
		if (const AActor* Start = FindPlayerStartForTeam(OldHero->GetTeam()))
		{
			Location = Start->GetActorLocation();
			Rotation = Start->GetActorRotation();
		}
	}
	const ETeam Team = OldHero->GetTeam();

	// Remove the old hero first so the new one doesn't spawn inside it.
	// (Its pending respawn timer, if any, holds a weak pointer and does nothing.)
	Player->UnPossess();
	OldHero->Destroy();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AHero* NewHero = GetWorld()->SpawnActor<AHero>(Class, Location, Rotation, Params);
	if (!NewHero)
	{
		return nullptr;
	}
	NewHero->SetTeam(Team);

	if (const AMobaPlayerState* MobaPlayerState = Player->GetPlayerState<AMobaPlayerState>())
	{
		NewHero->SetLevel(MobaPlayerState->GetHeroLevel());
	}
	NewHero->RestoreMana(NewHero->GetStats().MaxMana); // start full after the level-up raised max mana
	Player->Possess(NewHero); // the controller re-applies controls and item stats on possess
	if (!IsMatchInProgress())
	{
		SetHeroFrozen(NewHero, true);
	}
	return NewHero;
}

// ---------------------------------------------------------------- Win condition

void AMobaGameMode::OnCoreDestroyed(ETeam CoreTeam, AActor* DestroyedBy)
{
	const ETeam Winner = GetOpposingTeam(CoreTeam);
	if (Winner == ETeam::Neutral)
	{
		return; // a neutral core can't decide the match
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::White,
			FString::Printf(TEXT("%s core destroyed by %s"),
				*UEnum::GetDisplayValueAsText(CoreTeam).ToString(), *GetNameSafe(DestroyedBy)));
	}
	EndMatch(Winner);
}

void AMobaGameMode::EndMatch(ETeam WinningTeam)
{
	AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (!MobaGameState || MobaGameState->IsMatchOver())
	{
		return;
	}

	if (MobaGameState->IsTitle())
	{
		FinishTitle(); // WinMatch can be typed on the title screen
	}
	MobaGameState->EndMatch(WinningTeam, RestartDelay);
	GetWorldTimerManager().ClearTimer(CountdownTimer);
	GetWorldTimerManager().ClearTimer(MatchIntroTimer); // WinMatch can be typed while the logo plays
	GetWorldTimerManager().ClearTimer(PassiveGoldTimer);

	// Freeze every player and their hero.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get()))
		{
			PC->OnMatchEnded(WinningTeam);
		}
	}

	if (RestartDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(RestartTimer, this, &AMobaGameMode::RestartMatch, RestartDelay, false);
	}
}

bool AMobaGameMode::IsMatchOver() const
{
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMatchOver();
}

void AMobaGameMode::RestartMatch()
{
	// Reopening the level resets everything (heroes, gold, items, the map).
	// SkipTitle: another match starts at hero select, not at the title screen.
	const FString Options = BotHeroOption.IsEmpty() ? TEXT("SkipTitle") : TEXT("SkipTitle?EnemyHero=") + BotHeroOption;
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, Options);
}

// ---------------------------------------------------------------- Shop

bool AMobaGameMode::GetBaseLocation(ETeam Team, FVector& OutLocation) const
{
	if (const AActor* Start = FindPlayerStartForTeam(Team))
	{
		OutLocation = Start->GetActorLocation();
		return true;
	}
	return false;
}

bool AMobaGameMode::IsInOwnBase(const AHero* Hero) const
{
	if (!Hero || !Hero->IsAlive())
	{
		return false;
	}
	FVector Base;
	if (!GetBaseLocation(Hero->GetTeam(), Base))
	{
		return true; // no tagged Player Start in this level: everywhere counts as base for shopping
	}
	return FVector::Dist2D(Hero->GetActorLocation(), Base) <= ShopRadius;
}

int32 AMobaGameMode::FindShopItemIndex(FName ItemId) const
{
	return ShopItems.IndexOfByPredicate([ItemId](const FShopItem& Item) { return Item.Id == ItemId; });
}

const ACore* AMobaGameMode::FindCore(ETeam Team) const
{
	for (TActorIterator<ACore> It(GetWorld()); It; ++It)
	{
		if (It->GetTeam() == Team)
		{
			return *It;
		}
	}
	return nullptr;
}

bool AMobaGameMode::CanUseShop(const AHero* Hero) const
{
	if (!Hero || !Hero->IsAlive() || !IsMatchInProgress())
	{
		return false;
	}
	const ACore* FinalTower = FindCore(Hero->GetTeam());
	return FinalTower ? FinalTower->IsInsideRangeRing(Hero) : IsInOwnBase(Hero);
}

EShopResult AMobaGameMode::CheckShopAction(const AMobaPlayerState* Player, int32 ItemIndex) const
{
	if (!Player || !ShopItems.IsValidIndex(ItemIndex))
	{
		return EShopResult::InvalidItem;
	}
	return CanUseShop(Player->GetHero()) ? EShopResult::Success : EShopResult::NotInShopRange;
}

EShopResult AMobaGameMode::TryBuyItem(AMobaPlayerState* Buyer, int32 ItemIndex)
{
	if (const EShopResult Check = CheckShopAction(Buyer, ItemIndex); Check != EShopResult::Success)
	{
		return Check;
	}
	const FShopItem& Item = ShopItems[ItemIndex];
	if (Buyer->GetInventory()->OwnsItem(Item.Id))
	{
		return EShopResult::AlreadyOwned;
	}
	if (!Buyer->SpendGold(Item.Cost))
	{
		return EShopResult::NotEnoughGold;
	}
	Buyer->GetInventory()->AddItem(Item); // the player state hears this and updates the hero's stats
	return EShopResult::Success;
}

EShopResult AMobaGameMode::TrySellItem(AMobaPlayerState* Seller, int32 ItemIndex)
{
	if (const EShopResult Check = CheckShopAction(Seller, ItemIndex); Check != EShopResult::Success)
	{
		return Check;
	}
	FShopItem Sold;
	if (!Seller->GetInventory()->RemoveItem(ShopItems[ItemIndex].Id, Sold))
	{
		return EShopResult::NotOwned;
	}
	Seller->AddGold(GetSellPrice(Sold));
	return EShopResult::Success;
}

EShopResult AMobaGameMode::TryEquipItem(AMobaPlayerState* Player, int32 ItemIndex)
{
	if (const EShopResult Check = CheckShopAction(Player, ItemIndex); Check != EShopResult::Success)
	{
		return Check;
	}
	if (Player->GetInventory()->EquipItem(ShopItems[ItemIndex].Id))
	{
		return EShopResult::Success;
	}
	return Player->GetInventory()->OwnsItem(ShopItems[ItemIndex].Id) ? EShopResult::LoadoutFull : EShopResult::NotOwned;
}

EShopResult AMobaGameMode::TryUnequipItem(AMobaPlayerState* Player, int32 ItemIndex)
{
	if (const EShopResult Check = CheckShopAction(Player, ItemIndex); Check != EShopResult::Success)
	{
		return Check;
	}
	return Player->GetInventory()->UnequipItem(ShopItems[ItemIndex].Id) ? EShopResult::Success : EShopResult::NotOwned;
}

int32 AMobaGameMode::GetSellPrice(const FShopItem& Item) const
{
	return FMath::RoundToInt(Item.Cost * SellRefundRatio);
}
