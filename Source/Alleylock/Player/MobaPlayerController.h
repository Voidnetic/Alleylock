#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/MobaTypes.h"
#include "MobaPlayerController.generated.h"

class AHero;
class AHeroShowcaseCamera;
class UControlScheme;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** The pages of the lobby (main menu). The top bar is on every page. */
UENUM(BlueprintType)
enum class EMenuPage : uint8
{
	Home,      // title, hero spotlight, PLAY
	Play,      // choose vs bot or two players, then CONFIRM
	Heroes,    // look through the heroes and their abilities
	HowToPlay  // goal and controls
};

/**
 * Every clickable button on the lobby, hero select and end screens. The HUD
 * draws them and reports which one the mouse is over; the player controller
 * decides what pressing one does (PressMenuButton).
 */
UENUM(BlueprintType)
enum class EMenuButton : uint8
{
	None,
	// Lobby top bar
	TabPlay,
	TabHome,
	TabHeroes,
	TabHowToPlay,
	ToggleControls,
	Quit,
	// Lobby pages
	ModeVsBot,
	ModeTwoPlayers,
	Confirm,
	Back,
	// Hero tiles (lobby Heroes page and hero select), in EHeroClass order
	Hero1,
	Hero2,
	Hero3,
	Hero4,
	LockIn,
	// End screen
	PlayAgain,
	MainMenu
};

/**
 * One per local player (two in split-screen).
 *
 * Holds the active UControlScheme (Strategy pattern) and forwards attack and
 * ability requests to the hero. It never checks which scheme it has; it just
 * calls the virtual methods.
 *
 * Lobby (main menu, when the level opens; only Player 1 uses it):
 *     mouse                            click any button
 *     Up/Down arrows, 1-5              choose (a top-bar button, a mode, a hero)
 *     Enter / Space                    press it (on the Play page: CONFIRM)
 *     Backspace                        back to Home
 *
 * Hero select (start of each match, Rayyan's hero cards):
 *     1-4 or Up/Down arrows, D-pad up/down   choose a hero
 *     Enter / Space, gamepad A               lock in
 *     Mouse: hover a card to choose it, left-click to lock in (handled by the HUD, which knows where the cards are)
 *     Tab (Player 1): switch between the bot and split-screen
 *
 * After the match: Enter / gamepad A / PLAY AGAIN = same mode again,
 * Backspace / gamepad B / MAIN MENU = back to the lobby.
 *
 * In the lobby an AHeroShowcaseCamera films this player's hero. It stays on
 * through hero select (behind the cards) so the cursor and camera behave the same.
 *
 * Abilities: hold the key to see the range and where it will land, release to cast.
 *
 * Also owns the shop controls, which work the same in every scheme:
 *     Ctrl + ability key / LB + X/Y/B learn or upgrade that ability (one skill point per level)
 *     B / gamepad View (Back)        open or close the shop
 *     1-6                            buy that item
 *     Up/Down arrows, D-pad up/down  choose an item
 *     Enter, D-pad right             buy the chosen item
 *     Backspace, D-pad left          sell one of the chosen item
 * The rules (gold, being in base) are checked by AMobaGameMode.
 *
 * Console commands for testing (press ` or ~ in game):
 *     SwitchControls        toggle top-down <-> third-person for all players
 *     DamageSelf 200        hurt your own hero
 *     SetHeroLevel 10       test stat growth (skips XP)
 *     GiveGold 1000         add gold
 *     GiveXP 500            add experience (levels up normally)
 *     PickHero Tank         swap your hero (Tank/Fighter/Mage/Assassin)
 *     PickHeroP2 Mage       swap Player 2's hero
 *     DestroyCore Red       pretend that team's core died (tests the win screen)
 *     RestartMatch          reload the level for a new match
 *     MainMenu              go back to the start screen
 */
UCLASS()
class ALLEYLOCK_API AMobaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMobaPlayerController();

	/** Replaces the current control scheme with a new one of the given class. */
	UFUNCTION(BlueprintCallable, Category = "Controls")
	void SetControlScheme(TSubclassOf<UControlScheme> NewSchemeClass);

	UControlScheme* GetControlScheme() const { return ControlScheme; }

	AHero* GetHero() const;

	/** 0 for Player 1, 1 for Player 2. */
	int32 GetLocalPlayerIndex() const;

	/** Player 1 uses keyboard + mouse, Player 2 uses a gamepad. */
	bool UsesGamepad() const { return GetLocalPlayerIndex() > 0; }

	/**
	 * Called by the control scheme. Target = the enemy that was clicked.
	 * Null (gamepad button) = attack the nearest enemy in range.
	 */
	void RequestBasicAttack(AActor* Target);

	/**
	 * Ability key pressed. Slot 0/1/2/3 = Q/W/E/R. Starts aiming: the HUD shows the
	 * ability's range and target while the key is held, and releasing it casts.
	 * With Ctrl (keyboard) or LB (gamepad) held, spends a skill point on it instead.
	 */
	void PressAbility(int32 Slot);

	/** Ability key released: casts toward the scheme's aim point if this slot was being aimed. */
	void ReleaseAbility(int32 Slot);

	/** Slot whose key is held down (aim preview shown), or INDEX_NONE. */
	int32 GetAimingSlot() const { return AimingSlot; }

	/** Called by the game mode when a core falls: closes the shop and freezes the hero. */
	void OnMatchEnded(ETeam WinningTeam);

	/** True once the match has a winner. Attacks, abilities and the shop stop working. */
	bool IsMatchOver() const;

	/** True while actually playing (not in hero select, not after the end). */
	bool IsMatchInProgress() const;

	// ---- Lobby (main menu) ----

	bool IsMainMenu() const;

	/** Player 1 drives the lobby; Player 2 (left over from a split-screen match) only watches. */
	bool CanUseMainMenu() const;

	EMenuPage GetMenuPage() const { return MenuPage; }

	/** Mode card chosen on the Play page. */
	EMatchMode GetSelectedMode() const { return SelectedMode; }

	/** Top-bar button the arrow keys are on (Home page). */
	EMenuButton GetFocusedMenuButton() const;

	/** The HUD calls this when the mouse moves onto a button: the arrow keys continue from there. */
	void SetFocusedMenuButton(EMenuButton Button);

	/** Does what a lobby, hero select or end screen button says (on the next frame, see RunPendingMenuButton). */
	void PressMenuButton(EMenuButton Button);

	/** True while on the third-person scheme (remembered when the level reloads). */
	bool IsUsingAlternateControls() const;

	/** The HUD says where its layout leaves room for the hero (-1..1 on each axis) and the showcase camera puts it there. */
	void SetShowcaseScreenPosition(const FVector2D& ScreenPosition) { ShowcaseScreenPosition = ScreenPosition; }

	/** Lobby or hero select: the screens that film the hero instead of playing. */
	bool IsInShowcase() const { return bInShowcase; }

	/** The end screen's buttons work (the match is over and EndScreenInputDelay has passed). */
	bool CanLeaveEndScreen() const;

	// ---- Hero select ----

	bool IsHeroLockedIn() const { return bHeroLockedIn; }

	/** Card highlighted on the hero select screen (an EHeroClass value: 0 Tank, 1 Fighter, 2 Mage, 3 Assassin). */
	int32 GetSelectedHeroIndex() const { return SelectedHeroIndex; }

	/**
	 * Highlights a hero (e.g. the card under the mouse). In the lobby it also swaps the
	 * hero on screen to it. Ignored after locking in or outside 0-3.
	 */
	void SelectHero(int32 HeroIndex);

	// ---- Shop ----

	bool IsShopOpen() const { return bShopOpen; }

	/** Row highlighted in the shop list (index into AMobaGameMode::GetShopItems()). */
	int32 GetSelectedShopItem() const { return SelectedShopItem; }

	void ToggleShop();

	/** Asks the game mode to buy/sell ShopItems[ItemIndex] and shows why if it fails. */
	void BuyItem(int32 ItemIndex);
	void SellItem(int32 ItemIndex);

	// ---- Console commands ----
	UFUNCTION(Exec)
	void SwitchControls();

	UFUNCTION(Exec)
	void DamageSelf(float Amount);

	UFUNCTION(Exec)
	void SetHeroLevel(int32 NewLevel);

	UFUNCTION(Exec)
	void GiveGold(int32 Amount);

	UFUNCTION(Exec)
	void GiveXP(float Amount);

	/** Hero: Tank, Fighter, Mage or Assassin. Swaps this player's hero. */
	UFUNCTION(Exec)
	void PickHero(const FString& HeroName);

	/** Same, for Player 2 (who has no keyboard to type it). */
	UFUNCTION(Exec)
	void PickHeroP2(const FString& HeroName);

	/** Team name: Blue or Red. */
	UFUNCTION(Exec)
	void DestroyCore(const FString& TeamName);

	UFUNCTION(Exec)
	void RestartMatch();

	/** Back to the start screen (reloads the level). */
	UFUNCTION(Exec)
	void MainMenu();

	/** Locks in the highlighted hero, same as pressing Enter on the hero select screen. */
	UFUNCTION(Exec)
	void SkipHeroSelect();

	/** Hero select, Player 1 only: switches between playing the bot and split-screen (Tab does the same). */
	UFUNCTION(Exec)
	void ToggleSplitScreen();

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Camera that films the hero in the lobby and hero select. */
	UPROPERTY(EditAnywhere, Category = "Lobby")
	TSubclassOf<AHeroShowcaseCamera> ShowcaseCameraClass;

	/** On the lobby's Home page the spotlight moves to the next hero every this many seconds. 0 = never. */
	UPROPERTY(EditAnywhere, Category = "Lobby", meta = (ClampMin = "0"))
	float SpotlightInterval = 9.f;

	/** Scheme used when the game starts. Change it in a Blueprint child or here. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	TSubclassOf<UControlScheme> DefaultControlScheme;

	/** Scheme that SwitchControls toggles to. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	TSubclassOf<UControlScheme> AlternateControlScheme;

	/** After the match ends, Enter / A (play again) and Backspace / B (main menu) wait this long, so a button still held from the fight doesn't skip the result. */
	UPROPERTY(EditAnywhere, Category = "Controls", meta = (ClampMin = "0"))
	float EndScreenInputDelay = 2.f;

	/** Gamepad attack button looks this much further than attack range for a target. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	float GamepadAutoTargetExtraRange = 400.f;

private:
	/** Creates the shop key mappings once and binds them. Not part of the control scheme, so switching schemes keeps them. */
	void SetupShopInput();

	void OnShopUp();
	void OnShopDown();
	void OnShopBuySelected();
	void OnShopSellSelected();
	void OnShopNumberKey(const FInputActionValue& Value);
	void OnConfirm();
	void OnBack();
	void OnMenuClick();

	/** Up/Down on the lobby: moves along the top bar, the mode cards or the heroes, depending on the page. */
	void MoveMenuSelection(int32 Delta);

	/**
	 * Runs the button pressed last frame. Starting a match or switching
	 * controls rebuilds the input bindings, which must not happen while a key
	 * press is still being handled, so presses wait one frame.
	 */
	void RunPendingMenuButton();
	EMenuButton PendingMenuButton = EMenuButton::None;

	/** Hero select: lock in the highlighted hero. */
	void LockInSelectedHero();

	/** Lobby / hero select started: camera on the hero, mouse cursor on, mouse-look off. */
	void EnterShowcase();

	/** The match started: camera back on the hero's own camera and the control scheme's mouse rules. */
	void LeaveShowcase();

	/** Cursor that can click the screens (Player 1 only), even with third-person controls. */
	void ApplyShowcaseInputMode();

	void MoveHeroSelection(int32 Delta);
	bool IsHeroSelect() const;
	void MoveShopSelection(int32 Delta);
	int32 GetNumShopItems() const;
	/** Short on-screen message for this player. */
	void ShowMessage(const FText& Message, const FColor& Colour) const;

	/** True while Ctrl or the gamepad's LB is held: ability keys learn/upgrade instead of cast. */
	bool IsLevelUpModifierHeld() const;

	void RequestRankUp(int32 Slot);

	/** Fires the ability toward the scheme's aim point. */
	void CastAbility(int32 Slot);

	/** See GetAimingSlot(). */
	int32 AimingSlot = INDEX_NONE;

	/** Shared by PickHero / PickHeroP2. PlayerIndex 0 = Player 1, 1 = Player 2. */
	void PickHeroForPlayer(const FString& HeroName, int32 PlayerIndex);

	UPROPERTY(Transient)
	TObjectPtr<UControlScheme> ControlScheme;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> ShopMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopToggleAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopUpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopDownAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopBuyAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopSellAction;

	/** Enter / Space / gamepad A: lock in on the hero select screen. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ConfirmAction;

	/** Backspace / gamepad B: close How to Play, or leave the end screen for the main menu. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BackAction;

	/** Left mouse button: press the main menu button under the cursor. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MenuClickAction;

	/** Tab: bot or split-screen, on the hero select screen. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SplitScreenAction;

	/** Keys 1-6 all trigger this one action; each key is scaled so the value says which number it was. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopNumberAction;

	bool bShopOpen = false;
	int32 SelectedShopItem = 0;

	EMenuPage MenuPage = EMenuPage::Home;
	EMatchMode SelectedMode = EMatchMode::VsBot;
	int32 FocusedTopBarIndex = 0;
	float SpotlightTimer = 0.f;

	bool bInShowcase = false;
	FVector2D ShowcaseScreenPosition = FVector2D(0.3f, 0.f);

	UPROPERTY(Transient)
	TObjectPtr<AHeroShowcaseCamera> ShowcaseCamera;

	/**
	 * In split-screen both heroes wait near each other, so each player's showcase
	 * would also film the other hero (and their stage). Those actors are hidden
	 * from this player's view only (Unreal's HiddenActors list) while in the showcase.
	 */
	void UpdateShowcaseHiddenActors();
	void ClearShowcaseHiddenActors();
	TArray<TWeakObjectPtr<AActor>> ShowcaseHiddenActors;

	bool bHeroLockedIn = false;
	int32 SelectedHeroIndex = 1; // Fighter
	static constexpr int32 NumHeroChoices = 4;
};
