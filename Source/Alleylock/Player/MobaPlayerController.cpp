#include "Player/MobaPlayerController.h"
#include "Abilities/Ability.h"
#include "Alleylock.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Controls/ControlScheme.h"
#include "Controls/ThirdPersonControls.h"
#include "Controls/TopDownControls.h"
#include "Core/MobaQuery.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "Game/MobaGameState.h"
#include "EngineUtils.h"
#include "Player/HeroBotController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "Structures/Tower.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AMobaPlayerController::AMobaPlayerController()
{
	DefaultControlScheme = UTopDownControls::StaticClass();
	AlternateControlScheme = UThirdPersonControls::StaticClass();
}

void AMobaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// The input component exists now, so the scheme can bind to it.
	SetControlScheme(ControlScheme ? ControlScheme->GetClass() : DefaultControlScheme.Get());
	SetupMenuInput();
}

void AMobaPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// How far away a sound is counts from the hero, not from the camera high above.
	if (InPawn)
	{
		SetAudioListenerAttenuationOverride(InPawn->GetRootComponent(), FVector::ZeroVector);
	}

	if (ControlScheme)
	{
		ControlScheme->ConfigureHero(GetHero());
	}

	// Hero select starts with your current hero highlighted.
	if (const AHero* Hero = GetHero(); Hero && !bHeroLockedIn)
	{
		SelectedHeroIndex = static_cast<int32>(Hero->GetHeroClass());
	}

		// A newly spawned hero gets the stats of the items this player already owns.
	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->ApplyItemsToHero();
	}
}

void AMobaPlayerController::SetControlScheme(TSubclassOf<UControlScheme> NewSchemeClass)
{
	if (!NewSchemeClass)
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogAlleylock, Warning, TEXT("%s: no Enhanced Input component. Check Config/DefaultInput.ini."), *GetName());
		return;
	}

	CloseShop(); // it may have changed the cursor
	if (ControlScheme)
	{
		ControlScheme->Deactivate();
	}
	StopMovement(); // cancel any click-to-move path

	ControlScheme = NewObject<UControlScheme>(this, NewSchemeClass);
	ControlScheme->Activate(this, EnhancedInput);

	if (AHero* Hero = GetHero())
	{
		ControlScheme->ConfigureHero(Hero);
	}
}

AHero* AMobaPlayerController::GetHero() const
{
	return Cast<AHero>(GetPawn());
}

EMouseCursor::Type AMobaPlayerController::GetMouseCursor() const
{
	const EMouseCursor::Type Usual = Super::GetMouseCursor();
	if ((bCursorOnButton || bShopOpen) && Usual != EMouseCursor::None)
	{
		return EMouseCursor::Default;
	}
	// Not while the cursor is hidden, or in the escape menu (paused).
	if (Usual != EMouseCursor::None && IsMatchInProgress() && !IsPaused() && ControlScheme && ControlScheme->IsCursorOnEnemy())
	{
		return EMouseCursor::GrabHand; // the red cursor, set in Config/DefaultEngine.ini
	}
	return Usual;
}

int32 AMobaPlayerController::GetLocalPlayerIndex() const
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UGameInstance* GameInstance = GetGameInstance();
	if (!LocalPlayer || !GameInstance)
	{
		return 0;
	}
	return FMath::Max(0, GameInstance->GetLocalPlayers().IndexOfByKey(LocalPlayer));
}

void AMobaPlayerController::RequestBasicAttack(AActor* Target)
{
	AHero* Hero = GetHero();
	if (!Hero || !IsMatchInProgress() || bShopOpen)
	{
		return;
	}
	if (bCursorOnButton && IsInputKeyDown(EKeys::LeftMouseButton))
	{
		return; // the click is for the HUD
	}

	if (!Target)
	{
		const float SearchRange = Hero->GetStats().AttackRange + GamepadAutoTargetExtraRange;
		Target = MobaQuery::FindNearestEnemy<AActor>(Hero, Hero->GetActorLocation(), SearchRange);
	}
	if (Target)
	{
		Hero->SetAttackTarget(Target);
	}
	else
	{
		// Nobody in range: swing at the air toward where the player aims.
		const FVector Aim = ControlScheme
			? ControlScheme->GetAimTarget()
			: Hero->GetActorLocation() + Hero->GetActorForwardVector() * 100.f;
		Hero->TryFreeBasicAttack(Aim);
	}
}

void AMobaPlayerController::PressAbility(int32 Slot)
{
	AHero* Hero = GetHero();
	if (!Hero || !ControlScheme || !IsMatchInProgress() || bShopOpen)
	{
		return;
	}

	if (IsLevelUpModifierHeld())
	{
		RequestRankUp(Slot);
		return;
	}

	const UAbility* Ability = Hero->GetAbility(Slot);
	if (!Ability)
	{
		return;
	}
	if (!Ability->IsLearned())
	{
		ShowMessage(FText::Format(INVTEXT("{0} not learned yet: hold Ctrl (gamepad: LB) and press the key to learn it"),
			Ability->AbilityName), FColor::Orange);
		USfxSubsystem::Play(this, ESfx::UiRefused);
		return;
	}

	// Aim until the key comes back up (pressing another ability key switches to that one).
	AimingSlot = Slot;
}

void AMobaPlayerController::ReleaseAbility(int32 Slot)
{
	if (AimingSlot != Slot)
	{
		return; // this key wasn't aiming (not learned, used to rank up, or another key took over)
	}
	AimingSlot = INDEX_NONE;
	CastAbility(Slot);
}

void AMobaPlayerController::CastAbility(int32 Slot)
{
	AHero* Hero = GetHero();
	if (!Hero || !ControlScheme || !IsMatchInProgress())
	{
		return;
	}
	if (!Hero->TryActivateAbility(Slot, ControlScheme->GetAimTarget()))
	{
		USfxSubsystem::Play(this, ESfx::UiRefused);
		if (GEngine)
		{
			// Quick feedback until the HUD shows cooldowns properly.
			GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Silver,
				FString::Printf(TEXT("P%d: ability %d not ready"), GetLocalPlayerIndex() + 1, Slot + 1));
		}
	}
}

bool AMobaPlayerController::IsLevelUpModifierHeld() const
{
	return IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl)
		|| IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
}

void AMobaPlayerController::RequestRankUp(int32 Slot)
{
	AHero* Hero = GetHero();
	UAbility* Ability = Hero ? Hero->GetAbility(Slot) : nullptr;
	if (!Ability)
	{
		return;
	}

	const bool bRankedUp = Hero->TryRankUpAbility(Slot);
	USfxSubsystem::Play(this, bRankedUp ? ESfx::SkillUp : ESfx::UiRefused);
	if (bRankedUp)
	{
		ShowMessage(FText::Format(INVTEXT("{0} is now rank {1}"), Ability->AbilityName, Ability->GetRank()), FColor::Cyan);
	}
	else if (Ability->GetRank() >= Ability->GetMaxRank())
	{
		ShowMessage(FText::Format(INVTEXT("{0} is already max rank"), Ability->AbilityName), FColor::Orange);
	}
	else if (Hero->GetSkillPoints() <= 0)
	{
		ShowMessage(INVTEXT("No skill points - level up first"), FColor::Orange);
	}
	else
	{
		ShowMessage(FText::Format(INVTEXT("{0} rank {1} needs hero level {2}"),
			Ability->AbilityName, Ability->GetRank() + 1, Ability->GetLevelRequiredForRank(Ability->GetRank() + 1)), FColor::Orange);
	}
}

// ---------------------------------------------------------------- Match end

void AMobaPlayerController::OnMatchEnded(ETeam WinningTeam)
{
	CloseShop();
	StopMovement();

	// A cursor for the PLAY AGAIN button, also in third person.
	if (!UsesGamepad())
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
	}

	if (AHero* Hero = GetHero())
	{
		Hero->ClearAttackTarget();
		Hero->GetCharacterMovement()->StopMovementImmediately();
		Hero->GetCharacterMovement()->DisableMovement(); // no walking, dashing or click-to-move
	}
}

bool AMobaPlayerController::IsMatchOver() const
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMatchOver();
}

float AMobaPlayerController::GetPlayAgainAge() const
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMatchOver() ? MobaGameState->GetTimeSinceMatchEnd() - PlayAgainDelay : -1.f;
}

bool AMobaPlayerController::IsMatchInProgress() const
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	return !MobaGameState || MobaGameState->IsMatchInProgress();
}

bool AMobaPlayerController::IsHeroSelect() const
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsHeroSelect();
}

// ---------------------------------------------------------------- Hero select

void AMobaPlayerController::MoveHeroSelection(int32 Delta)
{
	if (!bHeroLockedIn)
	{
		SelectedHeroIndex = (SelectedHeroIndex + Delta + NumHeroChoices) % NumHeroChoices;
	}
}

void AMobaPlayerController::SelectHero(int32 Index)
{
	if (IsHeroSelect() && !bHeroLockedIn && Index >= 0 && Index < NumHeroChoices)
	{
		SelectedHeroIndex = Index;
	}
}

void AMobaPlayerController::OnConfirm()
{
	if (CanPlayAgain())
	{
		RestartMatch();
		return;
	}
	PressPlay(); // does nothing unless the title screen is up
	if (!IsHeroSelect() || bHeroLockedIn)
	{
		return;
	}
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		bHeroLockedIn = true; // set first: the game mode checks every player's flag
		USfxSubsystem::Play(this, ESfx::HeroLockIn);
		GameMode->LockInHero(this, static_cast<EHeroClass>(SelectedHeroIndex));
	}
}

void AMobaPlayerController::SwitchControls()
{
	// Switch every local player so both halves of the split-screen match.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get()))
		{
			const bool bOnDefault = PC->ControlScheme && PC->ControlScheme->IsA(PC->DefaultControlScheme);
			PC->SetControlScheme(bOnDefault ? PC->AlternateControlScheme : PC->DefaultControlScheme);
		}
	}
}

void AMobaPlayerController::DamageSelf(float Amount)
{
	if (AHero* Hero = GetHero())
	{
		const float Dealt = Hero->ReceiveDamage(Amount, nullptr);
		UE_LOG(LogAlleylock, Log, TEXT("DamageSelf: dealt %.1f, health now %.1f"), Dealt, Hero->GetHealthComponent()->GetHealth());
	}
}

void AMobaPlayerController::SetHeroLevel(int32 NewLevel)
{
	// Through the player state, which owns the level and XP: the HUD reads them from there.
	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->SetHeroLevel(NewLevel);
	}
}

void AMobaPlayerController::GiveGold(int32 Amount)
{
	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->AddGold(Amount);
	}
}

void AMobaPlayerController::GiveXP(float Amount)
{
	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->AddExperience(Amount);
	}
}

void AMobaPlayerController::PickHero(const FString& HeroName)
{
	PickHeroForPlayer(HeroName, GetLocalPlayerIndex());
}

void AMobaPlayerController::PickHeroP2(const FString& HeroName)
{
	PickHeroForPlayer(HeroName, 1);
}

void AMobaPlayerController::PickHeroForPlayer(const FString& HeroName, int32 PlayerIndex)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	EHeroClass NewHero;
	if (!AMobaGameMode::FindHeroByName(HeroName, NewHero))
	{
		ShowMessage(INVTEXT("PickHero: use Tank, Fighter, Mage or Assassin"), FColor::Orange);
		return;
	}

	// Find that player's controller.
	AController* Target = nullptr;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get());
		if (PC && PC->GetLocalPlayerIndex() == PlayerIndex)
		{
			Target = PC;
			break;
		}
	}

	// No second person playing: Player 2 is the bot.
	if (!Target && PlayerIndex == 1)
	{
		TActorIterator<AHeroBotController> Bot(GetWorld());
		Target = Bot ? *Bot : nullptr;
	}
	if (!Target)
	{
		ShowMessage(INVTEXT("PickHero: there is no Player 2 or bot in this match"), FColor::Orange);
		return;
	}
	if (!GameMode->SwapHero(Target, NewHero))
	{
		ShowMessage(INVTEXT("PickHero: could not swap (no hero, or the match is over)"), FColor::Orange);
	}
}

void AMobaPlayerController::EnemyHero(const FString& HeroName)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}
	if (!TActorIterator<AHeroBotController>(GetWorld()))
	{
		ShowMessage(INVTEXT("EnemyHero: there is no bot in this match"), FColor::Orange);
	}
	else if (GameMode->SetBotHero(HeroName))
	{
		ShowMessage(FText::Format(INVTEXT("Enemy hero: {0}"), FText::FromString(HeroName)), FColor::Green);
	}
	else
	{
		ShowMessage(INVTEXT("EnemyHero: use Tank, Fighter, Mage, Assassin or Random"), FColor::Orange);
	}
}

void AMobaPlayerController::DestroyCore(const FString& TeamName)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	if (TeamName.Equals(TEXT("Blue"), ESearchCase::IgnoreCase))
	{
		GameMode->OnCoreDestroyed(ETeam::Blue, GetHero());
	}
	else if (TeamName.Equals(TEXT("Red"), ESearchCase::IgnoreCase))
	{
		GameMode->OnCoreDestroyed(ETeam::Red, GetHero());
	}
	else
	{
		ShowMessage(INVTEXT("DestroyCore: use Blue or Red"), FColor::Orange);
	}
}

void AMobaPlayerController::DestroyTower(const FString& TeamName)
{
	const bool bRed = TeamName.Equals(TEXT("Red"), ESearchCase::IgnoreCase);
	if (!bRed && !TeamName.Equals(TEXT("Blue"), ESearchCase::IgnoreCase))
	{
		ShowMessage(INVTEXT("DestroyTower: use Blue or Red"), FColor::Orange);
		return;
	}
	if (ATower* Tower = Cast<ATower>(AStructure::FindActiveStructure(GetWorld(), bRed ? ETeam::Red : ETeam::Blue)))
	{
		Tower->GetHealthComponent()->ApplyDamage(Tower->GetHealthComponent()->GetMaxHealth(), nullptr);
	}
}

void AMobaPlayerController::WinMatch()
{
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->EndMatch(AMobaGameMode::GetTeamForPlayerIndex(GetLocalPlayerIndex()));
	}
}

void AMobaPlayerController::LoseMatch()
{
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		const ETeam OwnTeam = AMobaGameMode::GetTeamForPlayerIndex(GetLocalPlayerIndex());
		GameMode->EndMatch(OwnTeam == ETeam::Red ? ETeam::Blue : ETeam::Red);
	}
}

void AMobaPlayerController::RestartMatch()
{
	USfxSubsystem::Play(this, ESfx::UiClick);
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->RestartMatch();
	}
}

void AMobaPlayerController::PressPlay()
{
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->PressPlay();
	}
}

void AMobaPlayerController::SkipHeroSelect()
{
	if (IsHeroSelect())
	{
		OnConfirm();
	}
}

void AMobaPlayerController::ToggleSplitScreen()
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && IsHeroSelect() && GetLocalPlayerIndex() == 0)
	{
		GameMode->SetSplitScreen(!GameMode->IsSplitScreen());
	}
}

// ---------------------------------------------------------------- Shop

void AMobaPlayerController::SetupMenuInput()
{
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	if (!MenuMappingContext)
	{
		MenuMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Menu"));

		auto MakeAction = [this](const TCHAR* Name, EInputActionValueType ValueType)
		{
			UInputAction* Action = NewObject<UInputAction>(this, Name);
			Action->ValueType = ValueType;
			return Action;
		};
		ShopToggleAction  = MakeAction(TEXT("IA_ShopToggle"), EInputActionValueType::Boolean);
		HeroUpAction      = MakeAction(TEXT("IA_HeroUp"), EInputActionValueType::Boolean);
		HeroDownAction    = MakeAction(TEXT("IA_HeroDown"), EInputActionValueType::Boolean);
		HeroNumberAction  = MakeAction(TEXT("IA_HeroNumber"), EInputActionValueType::Axis1D);
		ConfirmAction     = MakeAction(TEXT("IA_Confirm"), EInputActionValueType::Boolean);
		SplitScreenAction = MakeAction(TEXT("IA_SplitScreen"), EInputActionValueType::Boolean);

		MenuMappingContext->MapKey(SplitScreenAction, EKeys::Tab);
		MenuMappingContext->MapKey(ShopToggleAction, EKeys::B);
		MenuMappingContext->MapKey(ShopToggleAction, EKeys::Gamepad_Special_Left);
		MenuMappingContext->MapKey(HeroUpAction, EKeys::Up);
		MenuMappingContext->MapKey(HeroUpAction, EKeys::Gamepad_DPad_Up);
		MenuMappingContext->MapKey(HeroDownAction, EKeys::Down);
		MenuMappingContext->MapKey(HeroDownAction, EKeys::Gamepad_DPad_Down);
		MenuMappingContext->MapKey(ConfirmAction, EKeys::Enter);
		MenuMappingContext->MapKey(ConfirmAction, EKeys::SpaceBar);
		MenuMappingContext->MapKey(ConfirmAction, EKeys::Gamepad_FaceButton_Bottom);

		// Number key N gives the value N (a key press is 1, scaled by N).
		const TArray<FKey> NumberKeys = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		for (int32 Index = 0; Index < NumberKeys.Num(); ++Index)
		{
			FEnhancedActionKeyMapping& Mapping = MenuMappingContext->MapKey(HeroNumberAction, NumberKeys[Index]);
			UInputModifierScalar* Scale = NewObject<UInputModifierScalar>(MenuMappingContext);
			Scale->Scalar = FVector(Index + 1.0);
			Mapping.Modifiers.Add(Scale);
		}
	}

	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(MenuMappingContext, 1);
		}
	}

	EnhancedInput->BindAction(ShopToggleAction, ETriggerEvent::Started, this, &AMobaPlayerController::ToggleShop);
	EnhancedInput->BindAction(HeroUpAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnHeroUp);
	EnhancedInput->BindAction(HeroDownAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnHeroDown);
	EnhancedInput->BindAction(HeroNumberAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnHeroNumberKey);
	EnhancedInput->BindAction(ConfirmAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnConfirm);
	EnhancedInput->BindAction(SplitScreenAction, ETriggerEvent::Started, this, &AMobaPlayerController::ToggleSplitScreen);
}

void AMobaPlayerController::OnHeroUp()
{
	if (IsHeroSelect())
	{
		MoveHeroSelection(-1);
	}
}

void AMobaPlayerController::OnHeroDown()
{
	if (IsHeroSelect())
	{
		MoveHeroSelection(1);
	}
}

void AMobaPlayerController::OnHeroNumberKey(const FInputActionValue& Value)
{
	SelectHero(FMath::RoundToInt(Value.Get<float>()) - 1);
}

void AMobaPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (bShopOpen && !CanUseShop())
	{
		CloseShop(); // walked or was pushed away, or died
	}
}

bool AMobaPlayerController::CanUseShop() const
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	return GameMode && GameMode->CanUseShop(GetHero());
}

void AMobaPlayerController::ToggleShop()
{
	if (bShopOpen)
	{
		CloseShop();
		return;
	}
	if (!CanUseShop())
	{
		return;
	}

	bShopOpen = true;
	ShopMessageTime = -1.f;
	USfxSubsystem::Play(this, ESfx::UiOpen);

	// Stay here: the order to walk away would close the shop again.
	CancelAiming();
	StopMovement();
	GetHero()->ClearAttackTarget();

	if (!UsesGamepad() && !ShouldShowMouseCursor())
	{
		bShopShowedCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
		SetShowMouseCursor(true);
	}
}

void AMobaPlayerController::CloseShop()
{
	if (!bShopOpen)
	{
		return;
	}
	bShopOpen = false;
	USfxSubsystem::Play(this, ESfx::UiBack);
	if (bShopShowedCursor)
	{
		bShopShowedCursor = false;
		SetShowMouseCursor(false);
		SetInputMode(FInputModeGameOnly());
	}
}

void AMobaPlayerController::SelectShopItem(int32 ItemIndex)
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (bShopOpen && GameMode && GameMode->GetShopItems().IsValidIndex(ItemIndex) && ItemIndex != SelectedShopItem)
	{
		SelectedShopItem = ItemIndex;
		USfxSubsystem::Play(this, ESfx::UiHover);
	}
}

void AMobaPlayerController::UseShopItem(int32 ItemIndex)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>();
	if (!GameMode || !MobaPlayerState || !GameMode->GetShopItems().IsValidIndex(ItemIndex))
	{
		return;
	}
	const FShopItem& Item = GameMode->GetShopItems()[ItemIndex];
	const UInventoryComponent* Inventory = MobaPlayerState->GetInventory();

	if (Inventory->IsEquipped(Item.Id))
	{
		ReportShopResult(GameMode->TryUnequipItem(MobaPlayerState, ItemIndex),
			FText::Format(INVTEXT("{0} unequipped"), Item.DisplayName), ESfx::UiToggle);
	}
	else if (Inventory->OwnsItem(Item.Id))
	{
		ReportShopResult(GameMode->TryEquipItem(MobaPlayerState, ItemIndex),
			FText::Format(INVTEXT("{0} equipped"), Item.DisplayName), ESfx::UiToggle);
	}
	else
	{
		const FText Bought = Inventory->IsLoadoutFull()
			? INVTEXT("Bought. Unequip an item to use it")
			: FText::Format(INVTEXT("Bought {0}"), Item.DisplayName);
		ReportShopResult(GameMode->TryBuyItem(MobaPlayerState, ItemIndex), Bought, ESfx::ShopBuy);
	}
}

void AMobaPlayerController::SellItem(int32 ItemIndex)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode || !GameMode->GetShopItems().IsValidIndex(ItemIndex))
	{
		return;
	}
	const FShopItem& Item = GameMode->GetShopItems()[ItemIndex];
	ReportShopResult(GameMode->TrySellItem(GetPlayerState<AMobaPlayerState>(), ItemIndex),
		FText::Format(INVTEXT("Sold for {0} gold"), GameMode->GetSellPrice(Item)), ESfx::ShopSell);
}

void AMobaPlayerController::ReportShopResult(EShopResult Result, const FText& SuccessText, ESfx SuccessSound)
{
	bShopMessageSuccess = Result == EShopResult::Success;
	ShopMessage = bShopMessageSuccess ? SuccessText : GetShopResultText(Result);
	ShopMessageTime = GetWorld()->GetRealTimeSeconds();
	USfxSubsystem::Play(this, bShopMessageSuccess ? SuccessSound : ESfx::UiRefused);
	ShowMessage(ShopMessage, bShopMessageSuccess ? FColor::Green : FColor::Orange);
}

const FText& AMobaPlayerController::GetShopMessage(bool& bOutSuccess, float& OutAge) const
{
	bOutSuccess = bShopMessageSuccess;
	OutAge = ShopMessageTime < 0.f ? -1.f : GetWorld()->GetRealTimeSeconds() - ShopMessageTime;
	return ShopMessage;
}

void AMobaPlayerController::ShowMessage(const FText& Message, const FColor& Colour) const
{
	OnMessage.Broadcast(Message.ToString(), FLinearColor(Colour));
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, Colour,
			FString::Printf(TEXT("P%d: %s"), GetLocalPlayerIndex() + 1, *Message.ToString()));
	}
}
