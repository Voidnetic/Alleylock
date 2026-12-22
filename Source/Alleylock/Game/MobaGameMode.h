#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/MobaTypes.h"
#include "Shop/ShopItem.h"
#include "MobaGameMode.generated.h"

class AHero;
class AMobaCharacter;
class AMobaPlayerState;
class AHeroBotController;
class AMobaPlayerController;

/**
 * The match rules. Everything about "how a match works" lives here so that
 * online play could be added later without touching gameplay classes.
 *
 * Now:     show the main menu (vs bot or two players), then run hero select (players lock in a hero, the bot picks one,
 *          then the match starts); spawn each player's hero, give them a team, put them on the
 *          right Player Start, create Player 2 for split-screen; on every
 *          kill hand out gold and XP; respawn dead heroes after a timer that
 *          grows with their level; trickle passive gold; run the shop
 *          (what is for sale and who may buy); end the match when a core
 *          is destroyed, then restart the level after RestartDelay;
 *          heal heroes standing in their own base; spawn a bot opponent
 *          when there is no second player.
 *
 * Player Starts: tag one "Blue" and one "Red" (Details panel -> Player Start Tag).
 */
UCLASS()
class ALLEYLOCK_API AMobaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMobaGameMode();

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/**
	 * Always false: Unreal picks a first start spot before a new controller knows which local player it is,
	 * so Player 2 would be sent to the Blue base. This makes it choose again once the player is known.
	 */
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override { return false; }

	/**
	 * Replaces this player's hero with one of another class, on the same spot.
	 * Team, level, gold and items are kept (they live on the player state).
	 * Used by the PickHero console command to show every hero in a demo.
	 */
	AHero* SwapHero(AController* Player, EHeroClass NewClass);

	/** The class spawned for a hero type (see HeroClasses). */
	TSubclassOf<AHero> GetHeroClass(EHeroClass HeroClass) const;

	/** Player 1 is Blue, Player 2 is Red. */
	static ETeam GetTeamForPlayerIndex(int32 PlayerIndex);

	/**
	 * Called by every AMobaCharacter (heroes and minions) when it dies.
	 * Gold goes to the hero who landed the killing blow; XP is shared by the
	 * killer's team heroes within XPShareRadius. Dead heroes get a respawn timer.
	 */
	void OnUnitKilled(AMobaCharacter* Victim, AActor* Killer);

	/** Seconds a hero stays dead: BaseRespawnTime + RespawnTimePerLevel * Level. */
	float GetRespawnDelay(const AHero* Hero) const;

	// ---- Main menu ----

	/** The start screen is showing. Nobody can move; Player 1 picks a mode. */
	bool IsMainMenu() const;

	/**
	 * Player 1 picked a mode on the main menu. Adds Player 2 (split-screen) or
	 * the bot, then goes on to hero select. Ignored outside the main menu.
	 */
	void StartFromMainMenu(EMatchMode Mode);

	EMatchMode GetMatchMode() const { return MatchMode; }

	/** True if this level was opened with the third-person controls remembered (see RestartMatch). */
	bool ShouldStartWithAlternateControls() const;

	// ---- Hero select ----

	/** A player has chosen. Swaps their hero to HeroClass; starts the match once every player has locked in. */
	void LockInHero(AMobaPlayerController* Player, EHeroClass HeroClass);

	bool IsHeroSelect() const;

	/** Two people on one screen (true) or one player against the bot (false). */
	bool IsSplitScreen() const;

	/**
	 * Hero select only: true swaps the bot for a second local player, false swaps Player 2 for the bot.
	 * Happens on the next tick, because it adds or removes a player and may be called while the screen is
	 * being drawn. The choice survives RestartMatch: local players are kept when the level reloads.
	 */
	void SetSplitScreen(bool bEnable);

	/** Playing: not in hero select and not over. Attacks, abilities, the shop and the bot only work now. */
	bool IsMatchInProgress() const;

		// ---- Win condition ----

	/**
	 * Call this when a team's core is destroyed (from ACore's death code).
	 * The other team wins. Ignored if the match is already over.
	 */
	void OnCoreDestroyed(ETeam CoreTeam, AActor* DestroyedBy);

	/** Ends the match: freezes every hero, stops gold and respawns, shows the result. */
	void EndMatch(ETeam WinningTeam);

	bool IsMatchOver() const;

	/** Reloads the current level for a fresh match in the same mode (skips the main menu). */
	void RestartMatch();

	/** Reloads the current level and shows the main menu again. */
	void ReturnToMainMenu();

	// ---- Bases ----

	/** Where a team's base is (its tagged Player Start). False if the level has none. */
	bool GetBaseLocation(ETeam Team, FVector& OutLocation) const;

	/** Alive and within ShopRadius of its own base (also true if the level has no tagged Player Starts). */
	bool IsInOwnBase(const AHero* Hero) const;

	// ---- Shop ----

	const TArray<FShopItem>& GetShopItems() const { return ShopItems; }

	/** Index in GetShopItems() of the item with this Id, or INDEX_NONE. */
	int32 FindShopItemIndex(FName ItemId) const;

	/** A hero can shop while dead, or while in its own base. */
	bool CanUseShop(const AHero* Hero) const;

	/** Checks the rules, takes the gold and adds ShopItems[ItemIndex] to the buyer's inventory. */
	EShopResult TryBuyItem(AMobaPlayerState* Buyer, int32 ItemIndex);

	/** Removes one ShopItems[ItemIndex] from the seller's inventory and refunds part of its cost. */
	EShopResult TrySellItem(AMobaPlayerState* Seller, int32 ItemIndex);

	/** Gold you get back for selling Item (Cost * SellRefundRatio). */
	int32 GetSellPrice(const FShopItem& Item) const;

protected:
	virtual void BeginPlay() override;

	/** Show the start screen when the level opens. Untick to go straight to hero select (Spawn Second Local Player decides the mode). */
	UPROPERTY(EditAnywhere, Category = "Match|Main Menu")
	bool bShowMainMenu = true;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player1Hero;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player2Hero;

	/** Start each match with a hero select screen. Untick to jump straight into the match with Player 1 Hero / Player 2 Hero. */
	UPROPERTY(EditAnywhere, Category = "Match|Hero Select")
	bool bHeroSelect = true;

	/** The bot picks a random hero when the match starts (otherwise it keeps Player 2 Hero). */
	UPROPERTY(EditAnywhere, Category = "Match|Hero Select")
	bool bBotPicksRandomHero = true;

		/** With no second local player, spawn a computer-controlled Player 2 hero (Red) on the Red Player Start. */
	UPROPERTY(EditAnywhere, Category = "Match|Bot")
	bool bSpawnBotOpponent = true;

	UPROPERTY(EditAnywhere, Category = "Match|Bot", meta = (EditCondition = "bSpawnBotOpponent"))
	TSubclassOf<AHeroBotController> BotControllerClass;

	/** Share of max health and mana healed per second while standing in your own base. */
	UPROPERTY(EditAnywhere, Category = "Match|Base", meta = (ClampMin = "0", ClampMax = "1"))
	float BaseHealPerSecond = 0.1f;

	/** No base healing until this many seconds after the hero last took damage (no healing mid-fight). */
	UPROPERTY(EditAnywhere, Category = "Match|Base", meta = (ClampMin = "0"))
	float BaseHealCombatDelay = 8.f;

	/** Class used by PickHero for each hero type. Point these at the BP_ heroes once they have models. */
	UPROPERTY(EditAnywhere, Category = "Match")
	TMap<EHeroClass, TSubclassOf<AHero>> HeroClasses;

	/** Start in split-screen. Off = start against the bot; Player 1 can switch on the hero select screen. Player 2 uses the first gamepad. */
	UPROPERTY(EditAnywhere, Category = "Match")
	bool bSpawnSecondLocalPlayer = false;

	UPROPERTY(EditAnywhere, Category = "Match|Respawn", meta = (ClampMin = "0"))
	float BaseRespawnTime = 4.f;

	UPROPERTY(EditAnywhere, Category = "Match|Respawn", meta = (ClampMin = "0"))
	float RespawnTimePerLevel = 1.5f;

	/** Heroes this close to a kill share its XP, even if they didn't land the last hit. */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	float XPShareRadius = 1600.f;

	/** Every kill's XP is multiplied by this (1 = the unit's own XP bounty). */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	float XPGainMultiplier = 3.f;

	/** Gold every player gets each second just for playing. */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	int32 PassiveGoldPerSecond = 3;

	/** Seconds after the match ends before a new match starts in the same mode. 0 = never (players press Enter / A, or type RestartMatch). */
	UPROPERTY(EditAnywhere, Category = "Match|End", meta = (ClampMin = "0"))
	float RestartDelay = 15.f;

	/** What the shop sells. Filled in the constructor; editable in a Blueprint child. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TArray<FShopItem> ShopItems;

	/** How close to your own Player Start you must be to shop (cm). */
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "0"))
	float ShopRadius = 1200.f;

	/** Share of an item's cost you get back when selling it. */
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "0", ClampMax = "1"))
	float SellRefundRatio = 0.5f;

private:
	static int32 GetPlayerIndex(const AController* Controller);

	/** The Player Start tagged with this team's name ("Blue"/"Red"), or null. */
	AActor* FindPlayerStartForTeam(ETeam Team) const;

	void StartRespawnTimer(AHero* Hero);
	void RespawnHero(TWeakObjectPtr<AHero> WeakHero);
	void GivePassiveGold();
	void HealHeroesInBase();
	void SpawnBotOpponent();
	void ApplySplitScreen(bool bEnable);
	/** Starts the match if every human player has locked in. */
	void StartMatchIfAllLockedIn();

	/** Adds Player 2 or the bot for this mode (and removes a Player 2 left over from an earlier split-screen match). */
	void SetUpPlayersForMode(EMatchMode Mode);

	/** Hero select if it is on, otherwise straight into the match. */
	void BeginHeroSelectOrMatch();

	/** Next tick after the level opens: freeze every hero (spawned by then). */
	void OpenMainMenu();

	/** Reopens this level with these URL options ("Mode=VsBot", "AltControls"...). */
	void ReloadLevel(bool bKeepMatchMode);

	EMatchMode MatchMode = EMatchMode::VsBot;

	/** Everyone locked in (or hero select is off): unfreeze heroes, start the clock, gold and healing. */
	void StartMatch();
	void FreezeAllHeroes();

	/** Frozen heroes can't walk, dash or be pushed (used during hero select and after the match). */
	static void SetHeroFrozen(AHero* Hero, bool bFrozen);

	FTimerHandle PassiveGoldTimer;
	FTimerHandle BaseHealTimer;
	FTimerHandle RestartTimer;
};
