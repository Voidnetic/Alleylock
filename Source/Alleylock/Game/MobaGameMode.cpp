#include "Game/MobaGameMode.h"
#include "Characters/Hero.h"
#include "Characters/Heroes/Assassin.h"
#include "Characters/Heroes/Fighter.h"
#include "Characters/Heroes/Mage.h"
#include "Characters/Heroes/Tank.h"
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
#include "UI/MobaMenuHUD.h"

AMobaGameMode::AMobaGameMode()
{
	PlayerControllerClass = AMobaPlayerController::StaticClass();
	PlayerStateClass = AMobaPlayerState::StaticClass();
	GameStateClass = AMobaGameState::StaticClass();
	HUDClass = AMobaMenuHUD::StaticClass(); // the prototype HUD plus the lobby, hero select and result screens
	DefaultPawnClass = AFighter::StaticClass();

	Player1Hero = AFighter::StaticClass();
	Player2Hero = AMage::StaticClass();

	BotControllerClass = AHeroBotController::StaticClass();

	HeroClasses.Add(EHeroClass::Tank, ATank::StaticClass());
	HeroClasses.Add(EHeroClass::Fighter, AFighter::StaticClass());
	HeroClasses.Add(EHeroClass::Mage, AMage::StaticClass());
	HeroClasses.Add(EHeroClass::Assassin, AAssassin::StaticClass());

	// The six items for sale. Each one adds a single stat.
	ShopItems.Emplace_GetRef(TEXT("IronBlade"),   INVTEXT("Iron Blade"),    INVTEXT("+15 attack damage"),        350).Bonus.AttackDamage = 15.f;
	ShopItems.Emplace_GetRef(TEXT("SparkTome"),   INVTEXT("Spark Tome"),    INVTEXT("+30 ability power"),        400).Bonus.AbilityPower = 30.f;
	ShopItems.Emplace_GetRef(TEXT("VitalGem"),    INVTEXT("Vital Gem"),     INVTEXT("+180 max health"),          400).Bonus.MaxHealth    = 180.f;
	ShopItems.Emplace_GetRef(TEXT("PlatedVest"),  INVTEXT("Plated Vest"),   INVTEXT("+20 armor"),                450).Bonus.Armor        = 20.f;
	ShopItems.Emplace_GetRef(TEXT("QuickGlove"),  INVTEXT("Quick Glove"),   INVTEXT("+0.2 attacks / second"),    450).Bonus.AttackSpeed  = 0.2f;
	ShopItems.Emplace_GetRef(TEXT("SwiftBoots"),  INVTEXT("Swift Boots"),   INVTEXT("+60 move speed"),           300).Bonus.MoveSpeed    = 60.f;
}

namespace
{
	// URL options used to carry choices over when the level is reopened.
	const TCHAR* ModeOption = TEXT("Mode");
	const TCHAR* VsBotValue = TEXT("VsBot");
	const TCHAR* TwoPlayersValue = TEXT("TwoPlayers");
	const TCHAR* AltControlsOption = TEXT("AltControls");
}

void AMobaGameMode::BeginPlay()
{
	Super::BeginPlay();

	// "Play again" reopens the level with the mode in its options: skip the menu.
	const FString ModeValue = UGameplayStatics::ParseOption(OptionsString, ModeOption);
	if (ModeValue == VsBotValue || ModeValue == TwoPlayersValue)
	{
		MatchMode = ModeValue == TwoPlayersValue ? EMatchMode::TwoPlayers : EMatchMode::VsBot;
		SetUpPlayersForMode(MatchMode);
		BeginHeroSelectOrMatch();
		return;
	}

	AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (bShowMainMenu && MobaGameState)
	{
		MobaGameState->BeginMainMenu();
		// Next tick, so every player's hero has been spawned.
		GetWorldTimerManager().SetTimerForNextTick(this, &AMobaGameMode::OpenMainMenu);
		return;
	}

	// No menu: the Spawn Second Local Player box decides the mode.
	const UGameInstance* GameInstance = GetGameInstance();
	const bool bTwoPlayers = bSpawnSecondLocalPlayer || (GameInstance && GameInstance->GetNumLocalPlayers() >= 2);
	MatchMode = bTwoPlayers ? EMatchMode::TwoPlayers : EMatchMode::VsBot;
	SetUpPlayersForMode(MatchMode);
	BeginHeroSelectOrMatch();
}

// ---------------------------------------------------------------- Main menu

bool AMobaGameMode::IsMainMenu() const
{
	const AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMainMenu();
}

void AMobaGameMode::OpenMainMenu()
{
	// Each player controller notices the menu phase by itself and switches to its showcase camera.
	FreezeAllHeroes();
}

void AMobaGameMode::StartFromMainMenu(EMatchMode Mode)
{
	if (!IsMainMenu())
	{
		return;
	}
	MatchMode = Mode;
	SetUpPlayersForMode(Mode);
	BeginHeroSelectOrMatch();
}

void AMobaGameMode::SetUpPlayersForMode(EMatchMode Mode)
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
	{
		return;
	}

	if (Mode == EMatchMode::TwoPlayers)
	{
		if (GameInstance->GetNumLocalPlayers() < 2)
		{
			// -1 = next free controller id. The screen splits automatically.
			UGameplayStatics::CreatePlayer(this, -1, /*bSpawnPlayerController=*/true);
		}
		return;
	}

	// Vs bot: local players survive a level reload, so remove a Player 2 left
	// over from an earlier split-screen match (collected first, then removed).
	TArray<APlayerController*> ExtraPlayers;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get());
		if (PC && PC->GetLocalPlayerIndex() > 0)
		{
			ExtraPlayers.Add(It->Get());
		}
	}
	for (APlayerController* Extra : ExtraPlayers)
	{
		UGameplayStatics::RemovePlayer(Extra, /*bDestroyPawn=*/true);
	}

	if (bSpawnBotOpponent)
	{
		SpawnBotOpponent();
	}
}

void AMobaGameMode::BeginHeroSelectOrMatch()
{
	AMobaGameState* MobaGameState = GetGameState<AMobaGameState>();
	if (bHeroSelect && MobaGameState)
	{
		MobaGameState->BeginHeroSelect();
		// Next tick, so every player's hero (and a new Player 2's) has been spawned.
		GetWorldTimerManager().SetTimerForNextTick(this, &AMobaGameMode::FreezeAllHeroes);
	}
	else
	{
		StartMatch();
	}
}

bool AMobaGameMode::ShouldStartWithAlternateControls() const
{
	return UGameplayStatics::HasOption(OptionsString, AltControlsOption);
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

void AMobaGameMode::StartMatchIfAllLockedIn()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get());
		if (PC && !PC->IsHeroLockedIn())
		{
			return;
		}
	}
	StartMatch();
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
	if (!IsHeroSelect() || bEnable == IsSplitScreen())
	{
		return;
	}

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

	MatchMode = bEnable ? EMatchMode::TwoPlayers : EMatchMode::VsBot; // PLAY AGAIN keeps the new choice
	FreezeAllHeroes(); // the new hero waits for the match like everyone else
	StartMatchIfAllLockedIn(); // Player 1 may have been waiting for a Player 2 who just left
}

void AMobaGameMode::StartMatch()
{
	if (AMobaGameState* MobaGameState = GetGameState<AMobaGameState>())
	{
		MobaGameState->StartMatch();
	}

	// The bot chooses now, so it isn't decided before the players.
	if (bBotPicksRandomHero)
	{
		for (TActorIterator<AHeroBotController> It(GetWorld()); It; ++It)
		{
			SwapHero(*It, static_cast<EHeroClass>(FMath::RandRange(0, 3)));
		}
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

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, TEXT("Match started!"));
	}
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
	return Hero ? BaseRespawnTime + RespawnTimePerLevel * Hero->GetLevel() : BaseRespawnTime;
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
				FString::Printf(TEXT("%s was killed by %s - respawn in %.0fs"),
					*VictimHero->GetName(), *GetNameSafe(Killer), GetRespawnDelay(VictimHero)));
		}
		StartRespawnTimer(VictimHero);
	}
}

void AMobaGameMode::StartRespawnTimer(AHero* Hero)
{
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateUObject(this, &AMobaGameMode::RespawnHero, TWeakObjectPtr<AHero>(Hero)),
		GetRespawnDelay(Hero), false);
}

void AMobaGameMode::RespawnHero(TWeakObjectPtr<AHero> WeakHero)
{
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
	if (IsHeroSelect() || IsMainMenu())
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

	MobaGameState->EndMatch(WinningTeam, RestartDelay);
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
	ReloadLevel(/*bKeepMatchMode=*/true);
}

void AMobaGameMode::ReturnToMainMenu()
{
	ReloadLevel(/*bKeepMatchMode=*/false);
}

void AMobaGameMode::ReloadLevel(bool bKeepMatchMode)
{
	// Reopening the level resets everything (heroes, gold, items, the map).
	// The URL options remember the mode and the controls for the next BeginPlay.
	TArray<FString> Options;
	if (bKeepMatchMode)
	{
		Options.Add(FString::Printf(TEXT("%s=%s"), ModeOption,
			MatchMode == EMatchMode::TwoPlayers ? TwoPlayersValue : VsBotValue));
	}
	const APlayerController* FirstPlayer = GetWorld()->GetFirstPlayerController();
	const AMobaPlayerController* Player1 = Cast<AMobaPlayerController>(FirstPlayer);
	if (Player1 && Player1->IsUsingAlternateControls())
	{
		Options.Add(FString(AltControlsOption));
	}

	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)),
		/*bAbsolute=*/true, FString::Join(Options, TEXT("?")));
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

bool AMobaGameMode::CanUseShop(const AHero* Hero) const
{
	if (!Hero)
	{
		return false;
	}
	return !Hero->IsAlive() || IsInOwnBase(Hero); // dead players can always shop
}

EShopResult AMobaGameMode::TryBuyItem(AMobaPlayerState* Buyer, int32 ItemIndex)
{
	if (!Buyer || !ShopItems.IsValidIndex(ItemIndex))
	{
		return EShopResult::InvalidItem;
	}
	if (!CanUseShop(Buyer->GetHero()))
	{
		return EShopResult::NotInShopRange;
	}

	UInventoryComponent* Inventory = Buyer->GetInventory();
	if (Inventory->IsFull())
	{
		return EShopResult::InventoryFull;
	}

	const FShopItem& Item = ShopItems[ItemIndex];
	if (!Buyer->SpendGold(Item.Cost))
	{
		return EShopResult::NotEnoughGold;
	}
	Inventory->AddItem(Item); // the player state hears this and updates the hero's stats
	return EShopResult::Success;
}

EShopResult AMobaGameMode::TrySellItem(AMobaPlayerState* Seller, int32 ItemIndex)
{
	if (!Seller || !ShopItems.IsValidIndex(ItemIndex))
	{
		return EShopResult::InvalidItem;
	}
	if (!CanUseShop(Seller->GetHero()))
	{
		return EShopResult::NotInShopRange;
	}

	FShopItem Sold;
	if (!Seller->GetInventory()->RemoveItem(ShopItems[ItemIndex].Id, Sold))
	{
		return EShopResult::NotOwned;
	}
	Seller->AddGold(GetSellPrice(Sold));
	return EShopResult::Success;
}

int32 AMobaGameMode::GetSellPrice(const FShopItem& Item) const
{
	return FMath::RoundToInt(Item.Cost * SellRefundRatio);
}
