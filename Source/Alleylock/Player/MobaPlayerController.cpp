#include "Player/MobaPlayerController.h"
#include "Abilities/Ability.h"
#include "Alleylock.h"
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
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "UI/MobaPrototypeHUD.h"

AMobaPlayerController::AMobaPlayerController()
{
	DefaultControlScheme = UTopDownControls::StaticClass();
	AlternateControlScheme = UThirdPersonControls::StaticClass();
}

void AMobaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// The input component exists now, so the scheme can bind to it.
	// After "play again" the level remembers whether third-person was on.
	TSubclassOf<UControlScheme> StartScheme = DefaultControlScheme;
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && GameMode->ShouldStartWithAlternateControls() && AlternateControlScheme)
	{
		StartScheme = AlternateControlScheme;
	}
	SetControlScheme(ControlScheme ? ControlScheme->GetClass() : StartScheme.Get());
	SetupShopInput();
}

void AMobaPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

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
	if (!Hero || !IsMatchInProgress())
	{
		return;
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
	if (!Hero || !ControlScheme || !IsMatchInProgress())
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
	if (!Hero->TryActivateAbility(Slot, ControlScheme->GetAimTarget()) && GEngine)
	{
		// Quick feedback until the HUD shows cooldowns properly.
		GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Silver,
			FString::Printf(TEXT("P%d: ability %d not ready"), GetLocalPlayerIndex() + 1, Slot + 1));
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

	if (Hero->TryRankUpAbility(Slot))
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
	bShopOpen = false;
	StopMovement();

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

// ---------------------------------------------------------------- Main menu

bool AMobaPlayerController::IsMainMenu() const
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMainMenu();
}

bool AMobaPlayerController::CanUseMainMenu() const
{
	return IsMainMenu() && GetLocalPlayerIndex() == 0;
}

bool AMobaPlayerController::IsUsingAlternateControls() const
{
	return ControlScheme && AlternateControlScheme && ControlScheme->IsA(AlternateControlScheme);
}

void AMobaPlayerController::SetSelectedMenuOption(int32 Option)
{
	if (CanUseMainMenu() && !bShowingHowToPlay && Option >= 0 && Option < NumMenuOptions)
	{
		SelectedMenuOption = Option;
	}
}

void AMobaPlayerController::MoveMenuSelection(int32 Delta)
{
	if (!bShowingHowToPlay)
	{
		SelectedMenuOption = (SelectedMenuOption + Delta + NumMenuOptions) % NumMenuOptions;
	}
}

FText AMobaPlayerController::GetMenuOptionLabel(int32 Option) const
{
	switch (static_cast<EMainMenuOption>(Option))
	{
	case EMainMenuOption::PlayVsBot:  return INVTEXT("Play vs Bot");
	case EMainMenuOption::TwoPlayers: return INVTEXT("Two Players (split-screen)");
	case EMainMenuOption::Controls:
		return IsUsingAlternateControls() ? INVTEXT("Controls: Third-person") : INVTEXT("Controls: Top-down");
	case EMainMenuOption::HowToPlay:  return INVTEXT("How to Play");
	case EMainMenuOption::Quit:       return INVTEXT("Quit");
	default:                          return FText::GetEmpty();
	}
}

void AMobaPlayerController::ActivateMenuOption(int32 Option)
{
	if (!CanUseMainMenu() || PendingMenuOption != INDEX_NONE)
	{
		return; // not in the menu, or a button was already pressed this frame
	}
	PendingMenuOption = Option;
	GetWorldTimerManager().SetTimerForNextTick(this, &AMobaPlayerController::RunPendingMenuOption);
}

void AMobaPlayerController::RunPendingMenuOption()
{
	const int32 Option = PendingMenuOption;
	PendingMenuOption = INDEX_NONE;

	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode || !CanUseMainMenu())
	{
		return;
	}

	switch (static_cast<EMainMenuOption>(Option))
	{
	case EMainMenuOption::PlayVsBot:
		GameMode->StartFromMainMenu(EMatchMode::VsBot);
		break;
	case EMainMenuOption::TwoPlayers:
		GameMode->StartFromMainMenu(EMatchMode::TwoPlayers);
		break;
	case EMainMenuOption::Controls:
		SwitchControls();
		break;
	case EMainMenuOption::HowToPlay:
		bShowingHowToPlay = true;
		break;
	case EMainMenuOption::Quit:
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, /*bIgnorePlatformRestrictions=*/false);
		break;
	default:
		break;
	}
}

void AMobaPlayerController::OnMainMenuOpened()
{
	bShopOpen = false;
	AimingSlot = INDEX_NONE;
	StopMovement();

	// The camera stays still on the menu (third-person would turn it with the mouse).
	ResetIgnoreLookInput(); // may be called twice (Controls button), so set it once, not twice
	SetIgnoreLookInput(true);

	if (UsesGamepad())
	{
		return; // Player 2 only watches the menu
	}
	// A normal arrow cursor that can leave the window, even with third-person controls.
	SetShowMouseCursor(true);
	DefaultMouseCursor = EMouseCursor::Default;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void AMobaPlayerController::OnMainMenuClosed()
{
	bShowingHowToPlay = false;
	ResetIgnoreLookInput();
	if (ControlScheme)
	{
		// Re-activating the scheme re-applies its cursor and mouse capture rules.
		SetControlScheme(ControlScheme->GetClass());
	}
}

void AMobaPlayerController::OnMenuClick()
{
	if (!CanUseMainMenu())
	{
		return;
	}
	if (bShowingHowToPlay)
	{
		bShowingHowToPlay = false;
		return;
	}
	// The HUD knows where it drew the buttons.
	const AMobaPrototypeHUD* MenuHUD = GetHUD<AMobaPrototypeHUD>();
	const int32 Hovered = MenuHUD ? MenuHUD->GetHoveredMenuOption() : INDEX_NONE;
	if (Hovered != INDEX_NONE)
	{
		SelectedMenuOption = Hovered;
		ActivateMenuOption(Hovered);
	}
}

void AMobaPlayerController::OnBack()
{
	if (CanUseMainMenu())
	{
		bShowingHowToPlay = false;
		return;
	}
	if (CanLeaveEndScreen())
	{
		if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
		{
			GameMode->ReturnToMainMenu();
		}
	}
}

bool AMobaPlayerController::CanLeaveEndScreen() const
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	return MobaGameState && MobaGameState->IsMatchOver()
		&& MobaGameState->GetTimeSinceMatchEnded() >= EndScreenInputDelay;
}

void AMobaPlayerController::MainMenu()
{
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->ReturnToMainMenu();
	}
}

// ---------------------------------------------------------------- Hero select

void AMobaPlayerController::MoveHeroSelection(int32 Delta)
{
	if (!bHeroLockedIn)
	{
		SelectedHeroIndex = (SelectedHeroIndex + Delta + NumHeroChoices) % NumHeroChoices;
	}
}

void AMobaPlayerController::OnConfirm()
{
	if (CanUseMainMenu())
	{
		if (bShowingHowToPlay)
		{
			bShowingHowToPlay = false;
		}
		else
		{
			ActivateMenuOption(SelectedMenuOption);
		}
		return;
	}
	if (IsMatchOver())
	{
		AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
		if (GameMode && CanLeaveEndScreen())
		{
			GameMode->RestartMatch(); // play again, same mode
		}
		return;
	}
	if (!IsHeroSelect() || bHeroLockedIn)
	{
		return;
	}
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		bHeroLockedIn = true; // set first: the game mode checks every player's flag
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
			if (PC->IsMainMenu())
			{
				PC->OnMainMenuOpened(); // the new scheme hid the cursor; the menu still needs it
			}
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
	if (AHero* Hero = GetHero())
	{
		Hero->SetLevel(NewLevel);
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

	// Find the hero type by name (case doesn't matter).
	const UEnum* HeroEnum = StaticEnum<EHeroClass>();
	int64 FoundValue = INDEX_NONE;
	for (int32 Index = 0; Index < HeroEnum->NumEnums() - 1; ++Index) // last entry is the hidden _MAX
	{
		if (HeroEnum->GetNameStringByIndex(Index).Equals(HeroName, ESearchCase::IgnoreCase))
		{
			FoundValue = HeroEnum->GetValueByIndex(Index);
			break;
		}
	}
	if (FoundValue == INDEX_NONE)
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
	if (!GameMode->SwapHero(Target, static_cast<EHeroClass>(FoundValue)))
	{
		ShowMessage(INVTEXT("PickHero: could not swap (no hero, or the match is over)"), FColor::Orange);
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
		UE_LOG(LogAlleylock, Warning, TEXT("DestroyCore: use Blue or Red"));
	}
}

void AMobaPlayerController::RestartMatch()
{
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->RestartMatch();
	}
}

void AMobaPlayerController::SkipHeroSelect()
{
	OnConfirm(); // does nothing outside hero select
}

// ---------------------------------------------------------------- Shop

void AMobaPlayerController::SetupShopInput()
{
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	if (!ShopMappingContext)
	{
		ShopMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Shop"));

		auto MakeAction = [this](const TCHAR* Name, EInputActionValueType ValueType)
		{
			UInputAction* Action = NewObject<UInputAction>(this, Name);
			Action->ValueType = ValueType;
			return Action;
		};
		ShopToggleAction = MakeAction(TEXT("IA_ShopToggle"), EInputActionValueType::Boolean);
		ShopUpAction     = MakeAction(TEXT("IA_ShopUp"), EInputActionValueType::Boolean);
		ShopDownAction   = MakeAction(TEXT("IA_ShopDown"), EInputActionValueType::Boolean);
		ShopBuyAction    = MakeAction(TEXT("IA_ShopBuy"), EInputActionValueType::Boolean);
		ShopSellAction   = MakeAction(TEXT("IA_ShopSell"), EInputActionValueType::Boolean);
		ShopNumberAction = MakeAction(TEXT("IA_ShopNumber"), EInputActionValueType::Axis1D);
		ConfirmAction    = MakeAction(TEXT("IA_Confirm"), EInputActionValueType::Boolean);
		BackAction       = MakeAction(TEXT("IA_Back"), EInputActionValueType::Boolean);
		MenuClickAction  = MakeAction(TEXT("IA_MenuClick"), EInputActionValueType::Boolean);

		// These share keys with the control scheme (gamepad A = basic attack,
		// B = ability 3, left click = attack). Don't swallow those keys, or the
		// scheme, which has a lower priority, would never see them.
		ConfirmAction->bConsumeInput = false;
		BackAction->bConsumeInput = false;
		MenuClickAction->bConsumeInput = false;

		ShopMappingContext->MapKey(ShopToggleAction, EKeys::B);
		ShopMappingContext->MapKey(ShopToggleAction, EKeys::Gamepad_Special_Left);
		ShopMappingContext->MapKey(ShopUpAction, EKeys::Up);
		ShopMappingContext->MapKey(ShopUpAction, EKeys::Gamepad_DPad_Up);
		ShopMappingContext->MapKey(ShopDownAction, EKeys::Down);
		ShopMappingContext->MapKey(ShopDownAction, EKeys::Gamepad_DPad_Down);
		ShopMappingContext->MapKey(ShopBuyAction, EKeys::Enter);
		ShopMappingContext->MapKey(ShopBuyAction, EKeys::Gamepad_DPad_Right);
		ShopMappingContext->MapKey(ShopSellAction, EKeys::BackSpace);
		ShopMappingContext->MapKey(ShopSellAction, EKeys::Gamepad_DPad_Left);
		ShopMappingContext->MapKey(ConfirmAction, EKeys::Enter);
		ShopMappingContext->MapKey(ConfirmAction, EKeys::SpaceBar);
		ShopMappingContext->MapKey(ConfirmAction, EKeys::Gamepad_FaceButton_Bottom);
		ShopMappingContext->MapKey(BackAction, EKeys::BackSpace);
		ShopMappingContext->MapKey(BackAction, EKeys::Gamepad_FaceButton_Right);
		ShopMappingContext->MapKey(MenuClickAction, EKeys::LeftMouseButton);

		// Number key N gives the value N (a key press is 1, scaled by N).
		const TArray<FKey> NumberKeys = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
		for (int32 Index = 0; Index < NumberKeys.Num(); ++Index)
		{
			FEnhancedActionKeyMapping& Mapping = ShopMappingContext->MapKey(ShopNumberAction, NumberKeys[Index]);
			UInputModifierScalar* Scale = NewObject<UInputModifierScalar>(ShopMappingContext);
			Scale->Scalar = FVector(Index + 1.0);
			Mapping.Modifiers.Add(Scale);
		}
	}

	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(ShopMappingContext, 1);
		}
	}

	EnhancedInput->BindAction(ShopToggleAction, ETriggerEvent::Started, this, &AMobaPlayerController::ToggleShop);
	EnhancedInput->BindAction(ShopUpAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnShopUp);
	EnhancedInput->BindAction(ShopDownAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnShopDown);
	EnhancedInput->BindAction(ShopBuyAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnShopBuySelected);
	EnhancedInput->BindAction(ShopSellAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnShopSellSelected);
	EnhancedInput->BindAction(ShopNumberAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnShopNumberKey);
	EnhancedInput->BindAction(ConfirmAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnConfirm);
	EnhancedInput->BindAction(BackAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnBack);
	EnhancedInput->BindAction(MenuClickAction, ETriggerEvent::Started, this, &AMobaPlayerController::OnMenuClick);
}

void AMobaPlayerController::ToggleShop()
{
	bShopOpen = !bShopOpen && IsMatchInProgress();
}

void AMobaPlayerController::OnShopUp()
{
	if (CanUseMainMenu())
	{
		MoveMenuSelection(-1);
		return;
	}
	IsHeroSelect() ? MoveHeroSelection(-1) : MoveShopSelection(-1);
}

void AMobaPlayerController::OnShopDown()
{
	if (CanUseMainMenu())
	{
		MoveMenuSelection(1);
		return;
	}
	IsHeroSelect() ? MoveHeroSelection(1) : MoveShopSelection(1);
}

void AMobaPlayerController::MoveShopSelection(int32 Delta)
{
	const int32 NumItems = GetNumShopItems();
	if (bShopOpen && NumItems > 0)
	{
		SelectedShopItem = (SelectedShopItem + Delta + NumItems) % NumItems; // wraps around
	}
}

void AMobaPlayerController::OnShopBuySelected()
{
	if (bShopOpen)
	{
		BuyItem(SelectedShopItem);
	}
}

void AMobaPlayerController::OnShopSellSelected()
{
	if (bShopOpen)
	{
		SellItem(SelectedShopItem);
	}
}

void AMobaPlayerController::OnShopNumberKey(const FInputActionValue& Value)
{
	if (CanUseMainMenu())
	{
		SetSelectedMenuOption(FMath::RoundToInt(Value.Get<float>()) - 1);
		return;
	}
	if (IsHeroSelect())
	{
		const int32 HeroIndex = FMath::RoundToInt(Value.Get<float>()) - 1;
		if (!bHeroLockedIn && HeroIndex >= 0 && HeroIndex < NumHeroChoices)
		{
			SelectedHeroIndex = HeroIndex;
		}
		return;
	}
	if (!bShopOpen)
	{
		return;
	}
	const int32 ItemIndex = FMath::RoundToInt(Value.Get<float>()) - 1;
	if (ItemIndex >= 0 && ItemIndex < GetNumShopItems())
	{
		SelectedShopItem = ItemIndex;
		BuyItem(ItemIndex);
	}
}

int32 AMobaPlayerController::GetNumShopItems() const
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	return GameMode ? GameMode->GetShopItems().Num() : 0;
}

void AMobaPlayerController::BuyItem(int32 ItemIndex)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	const EShopResult Result = GameMode->TryBuyItem(GetPlayerState<AMobaPlayerState>(), ItemIndex);
	if (Result == EShopResult::Success)
	{
		ShowMessage(FText::Format(INVTEXT("Bought {0}"), GameMode->GetShopItems()[ItemIndex].DisplayName), FColor::Green);
	}
	else
	{
		ShowMessage(GetShopResultText(Result), FColor::Orange);
	}
}

void AMobaPlayerController::SellItem(int32 ItemIndex)
{
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	const EShopResult Result = GameMode->TrySellItem(GetPlayerState<AMobaPlayerState>(), ItemIndex);
	if (Result == EShopResult::Success)
	{
		const FShopItem& Item = GameMode->GetShopItems()[ItemIndex];
		ShowMessage(FText::Format(INVTEXT("Sold {0} for {1} gold"), Item.DisplayName, GameMode->GetSellPrice(Item)), FColor::Green);
	}
	else
	{
		ShowMessage(GetShopResultText(Result), FColor::Orange);
	}
}

void AMobaPlayerController::ShowMessage(const FText& Message, const FColor& Colour) const
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, Colour,
			FString::Printf(TEXT("P%d: %s"), GetLocalPlayerIndex() + 1, *Message.ToString()));
	}
}
