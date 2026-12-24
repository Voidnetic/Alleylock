#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Audio/SfxBank.h"
#include "Core/MobaTypes.h"
#include "Shop/ShopItem.h"
#include "MobaPlayerController.generated.h"

class AHero;
class UControlScheme;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPlayerMessage, const FString& /*Text*/, const FLinearColor& /*Colour*/);

/**
 * One per local player (two in split-screen).
 *
 * Holds the active UControlScheme (Strategy pattern) and forwards attack and
 * ability requests to the hero. It never checks which scheme it has; it just
 * calls the virtual methods.
 *
 * Title screen: Enter / Space, gamepad A or a left click starts (either player).
 *
 * Hero select (start of each match):
 *     1-4 or Up/Down arrows, D-pad up/down   choose a hero
 *     Enter / Space, gamepad A               lock in
 *     Mouse: hover a card to choose it, left-click to lock in (handled by the HUD, which knows where the cards are)
 *
 * After the match: Enter / Space, gamepad A or a click on PLAY AGAIN starts a new one (either player).
 *
 * Abilities: hold the key to see the range and where it will land, release to cast.
 *
 * Escape / gamepad Start during a match: the escape menu (UEscapeMenu, handled by the HUD).
 *
 * Also owns these keys, which work the same in every scheme:
 *     Ctrl + ability key / LB + X/Y/B learn or upgrade that ability (one skill point per level)
 *     B / gamepad View (Back)        open or close the shop, at your own final tower
 * The keys inside the shop are read by UShopMenu, which draws it. While it is open the hero can't be told to
 * walk, attack or cast. The rules (gold, being at the final tower) are checked by AMobaGameMode.
 *
 * Console commands for testing (press ` or ~ in game, or turn on Debugging in the escape menu and press /):
 *     SwitchControls        toggle top-down <-> third-person for all players
 *     DamageSelf 200        hurt your own hero
 *     SetHeroLevel 10       test stat growth (skips XP)
 *     GiveGold 1000         add gold
 *     GiveXP 500            add experience (levels up normally)
 *     PickHero Tank         swap your hero (Tank/Fighter/Mage/Assassin)
 *     PickHeroP2 Mage       swap Player 2's hero
 *     EnemyHero Mage        choose the bot's hero (or Random)
 *     DestroyCore Red       pretend that team's core died (tests the win screen)
 *     DestroyTower Red      destroy that team's front tower
 *     WinMatch / LoseMatch  end the match right away, to see the VICTORY / DEFEAT screen
 *     RestartMatch          reload the level for a new match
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

	/** The red cursor while the mouse is over an enemy you can attack, otherwise the usual one. */
	virtual EMouseCursor::Type GetMouseCursor() const override;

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

	/** Stops aiming without casting (the escape menu opened). */
	void CancelAiming() { AimingSlot = INDEX_NONE; }

	/** The mouse is over a button on the HUD, so a left click belongs to it and must not attack. */
	void SetCursorOnButton(bool bOnButton) { bCursorOnButton = bOnButton; }

	virtual void PlayerTick(float DeltaTime) override;

	/** Called by the game mode when a core falls: closes the shop and freezes the hero. */
	void OnMatchEnded(ETeam WinningTeam);

	/** True once the match has a winner. Attacks, abilities and the shop stop working. */
	bool IsMatchOver() const;

	/** The match is over and PLAY AGAIN is on screen. Not right away, so a key pressed in the last fight doesn't skip the result. */
	bool CanPlayAgain() const { return GetPlayAgainAge() >= 0.f; }

	/** Seconds since PLAY AGAIN appeared (negative = not yet, or the match isn't over). */
	float GetPlayAgainAge() const;

	/** True while actually playing (not in hero select, not after the end). */
	bool IsMatchInProgress() const;

	// ---- Hero select ----

	bool IsHeroLockedIn() const { return bHeroLockedIn; }

	/** Card highlighted on the hero select screen (an EHeroClass value: 0 Tank, 1 Fighter, 2 Mage, 3 Assassin). */
	int32 GetSelectedHeroIndex() const { return SelectedHeroIndex; }

	/** Highlights a card (e.g. the one under the mouse). Ignored after locking in or outside 0-3. */
	void SelectHero(int32 Index);

	// ---- Shop ----

	bool IsShopOpen() const { return bShopOpen; }

	/** Row highlighted in the shop list (index into AMobaGameMode::GetShopItems()). */
	int32 GetSelectedShopItem() const { return SelectedShopItem; }

	void SelectShopItem(int32 ItemIndex);

	/** The hero is at the shop (the button prompt shows). */
	bool CanUseShop() const;

	void ToggleShop();
	void CloseShop();

	/** The main button of the shop: buys the item, or equips / unequips it if it is already owned. */
	void UseShopItem(int32 ItemIndex);

	/** Sells the item, equipped or not. */
	void SellItem(int32 ItemIndex);

	/** What the last shop action said ("Bought Spark Cell", "Not enough gold"), for the shop menu. Age in real seconds, negative = nothing yet. */
	const FText& GetShopMessage(bool& bOutSuccess, float& OutAge) const;

	/** A short message for this player: a command that was typed wrong, a failed purchase... The debugging console prints them. */
	FOnPlayerMessage OnMessage;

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

	/** Chooses the bot's hero: Tank, Fighter, Mage, Assassin or Random. Works before and during a match. */
	UFUNCTION(Exec)
	void EnemyHero(const FString& HeroName);

	/** Team name: Blue or Red. */
	UFUNCTION(Exec)
	void DestroyCore(const FString& TeamName);

	/** Destroys that team's front tower (Blue or Red), to test the popup and what follows. Leaves the core alone. */
	UFUNCTION(Exec)
	void DestroyTower(const FString& TeamName);

	/** Your team wins right now (for testing the VICTORY screen). */
	UFUNCTION(Exec)
	void WinMatch();

	/** The other team wins right now (for testing the DEFEAT screen). */
	UFUNCTION(Exec)
	void LoseMatch();

	UFUNCTION(Exec)
	void RestartMatch();

	/** Title screen: same as pressing Enter. */
	UFUNCTION(Exec)
	void PressPlay();

	/** Locks in the highlighted hero, same as pressing Enter on the hero select screen. */
	UFUNCTION(Exec)
	void SkipHeroSelect();

	/** Hero select, Player 1 only: switches between playing the bot and split-screen (Tab does the same). */
	UFUNCTION(Exec)
	void ToggleSplitScreen();

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	/** Scheme used when the game starts. Change it in a Blueprint child or here. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	TSubclassOf<UControlScheme> DefaultControlScheme;

	/** Scheme that SwitchControls toggles to. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	TSubclassOf<UControlScheme> AlternateControlScheme;

	/** Gamepad attack button looks this much further than attack range for a target. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	float GamepadAutoTargetExtraRange = 400.f;

	/** Seconds after the match ends before PLAY AGAIN appears and works. */
	UPROPERTY(EditAnywhere, Category = "Match", meta = (ClampMin = "0"))
	float PlayAgainDelay = 2.4f;

private:
	/** Creates the menu key mappings once and binds them. Not part of the control scheme, so switching schemes keeps them. */
	void SetupMenuInput();

	void OnHeroUp();
	void OnHeroDown();
	void OnHeroNumberKey(const FInputActionValue& Value);
	void OnConfirm();
	void MoveHeroSelection(int32 Delta);
	bool IsHeroSelect() const;
	/** Remembers what a shop action said, with its sound. */
	void ReportShopResult(EShopResult Result, const FText& SuccessText, ESfx SuccessSound);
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
	TObjectPtr<UInputMappingContext> MenuMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ShopToggleAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HeroUpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HeroDownAction;

	/** Enter / Space / gamepad A: lock in on the hero select screen, play again after the match. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ConfirmAction;

	/** Tab: bot or split-screen, on the hero select screen. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SplitScreenAction;

	/** Keys 1-4 (hero select) all trigger this one action; each key is scaled so the value says which number it was. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HeroNumberAction;

	bool bCursorOnButton = false;
	bool bShopOpen = false;
	int32 SelectedShopItem = 0;

	/** Third person hides the cursor; it is hidden again when the shop closes. */
	bool bShopShowedCursor = false;

	FText ShopMessage;
	bool bShopMessageSuccess = false;
	float ShopMessageTime = -1.f;

	bool bHeroLockedIn = false;
	int32 SelectedHeroIndex = 1; // Fighter
	static constexpr int32 NumHeroChoices = 4;
};
