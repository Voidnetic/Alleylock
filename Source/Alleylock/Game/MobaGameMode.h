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
class ATitleScene;

/**
 * The match rules. Everything about "how a match works" lives here so that
 * online play could be added later without touching gameplay classes.
 *
 * Now:     show the title screen; run hero select (players lock in a hero, the bot picks one,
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

	/**
	 * Chooses the bot's hero: Tank, Fighter, Mage, Assassin or Random (any case). Before the match the bot takes it
	 * when the match starts, during the match it swaps at once. Restarting the match keeps the choice.
	 * False if there is no such hero. Used by the EnemyHero console command.
	 */
	bool SetBotHero(const FString& HeroName);

	/** Finds a hero type by its name (any case). False if there is none. */
	static bool FindHeroByName(const FString& HeroName, EHeroClass& OutHero);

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

	/** Seconds a hero stays dead: MinRespawnTime the first time, RespawnTimePerDeath more every time after that, up to MaxRespawnTime. */
	float GetRespawnDelay(const AHero* Hero) const;

	/**
	 * For the respawn screen: seconds until this dead hero comes back, and how long its whole wait is.
	 * False if the hero isn't waiting to respawn.
	 */
	bool GetRespawnProgress(const AHero* Hero, float& OutRemaining, float& OutTotal) const;

	// ---- Title screen ----

	/** The title screen is up (also while the lock opens after the press). */
	bool IsTitle() const;

	/** Someone pressed play: the lock opens and hero select follows. Ignored when it is already opening. */
	void PressPlay();

	/**
	 * For drawing the title. OutAge = seconds it has been up, OutPressAge = seconds since play was pressed
	 * (negative = not yet), OutFlash = how strongly lightning lights the screen (0-1). False when it isn't up.
	 */
	bool GetTitleState(float& OutAge, float& OutPressAge, float& OutFlash) const;

	float GetTitleEnterDuration() const { return TitleEnterDuration; }

	// ---- Hero select ----

	/** A player has chosen. Swaps their hero to HeroClass; starts the match once every player has locked in. */
	void LockInHero(AMobaPlayerController* Player, EHeroClass HeroClass);

	bool IsHeroSelect() const;

	/** True while the logo plays between the last lock-in and the start of the match. OutAge = seconds since it began. */
	bool GetMatchIntroAge(float& OutAge) const;

	/**
	 * For drawing the countdown: seconds since the match started, negative while it is still counting.
	 * False before the countdown and after the match.
	 */
	bool GetCountdownTime(float& OutTime) const;

	int32 GetCountdownSeconds() const { return CountdownSeconds; }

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

	/** Reloads the current level for a fresh match. */
	void RestartMatch();

	// ---- Bases ----

	/** Where a team's base is (its tagged Player Start). False if the level has none. */
	bool GetBaseLocation(ETeam Team, FVector& OutLocation) const;

	/** Share of max health a hero gets back per second in its own base, once out of combat. */
	float GetBaseHealPerSecond() const { return BaseHealPerSecond; }

	/** Alive and within ShopRadius of its own base (also true if the level has no tagged Player Starts). */
	bool IsInOwnBase(const AHero* Hero) const;

	// ---- Shop ----

	const TArray<FShopItem>& GetShopItems() const { return ShopItems; }

	/** Index in GetShopItems() of the item with this Id, or INDEX_NONE. */
	int32 FindShopItemIndex(FName ItemId) const;

	/** This team's core (its final tower), or null if the level has none. */
	const class ACore* FindCore(ETeam Team) const;

	/**
	 * A living hero can shop during the match inside the range ring of its own final tower (the core).
	 * In a level without cores: within ShopRadius of its Player Start.
	 */
	bool CanUseShop(const AHero* Hero) const;

	/** Checks the rules, takes the gold and gives the buyer ShopItems[ItemIndex]: equipped if a loadout slot is free, otherwise only owned. */
	EShopResult TryBuyItem(AMobaPlayerState* Buyer, int32 ItemIndex);

	/** Removes one ShopItems[ItemIndex] from the seller's inventory and refunds part of its cost. */
	EShopResult TrySellItem(AMobaPlayerState* Seller, int32 ItemIndex);

	/** Puts an owned item into the loadout, or takes it out (it stays owned). Free, but only at the shop. */
	EShopResult TryEquipItem(AMobaPlayerState* Player, int32 ItemIndex);
	EShopResult TryUnequipItem(AMobaPlayerState* Player, int32 ItemIndex);

	/** Gold you get back for selling Item (Cost * SellRefundRatio). */
	int32 GetSellPrice(const FShopItem& Item) const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player1Hero;

	UPROPERTY(EditAnywhere, Category = "Match")
	TSubclassOf<AHero> Player2Hero;

	/** Show the title screen before the first hero select. PLAY AGAIN goes straight to hero select. */
	UPROPERTY(EditAnywhere, Category = "Match|Title")
	bool bTitleScreen = true;

	/** Seconds from pressing play until hero select: the lock turns, clicks and the keyhole swallows the screen. */
	UPROPERTY(EditAnywhere, Category = "Match|Title", meta = (ClampMin = "0.8"))
	float TitleEnterDuration = 1.6f;

	/** Start each match with a hero select screen. Untick to jump straight into the match with Player 1 Hero / Player 2 Hero. */
	UPROPERTY(EditAnywhere, Category = "Match|Hero Select")
	bool bHeroSelect = true;

	/** Seconds the logo plays after everyone has locked in; the match starts when it is over. 0 = start right away. */
	UPROPERTY(EditAnywhere, Category = "Match|Hero Select", meta = (ClampMin = "0"))
	float MatchIntroDuration = 3.f;

	/** The map is shown and this many seconds are counted down before anyone can move. 0 = start right away. */
	UPROPERTY(EditAnywhere, Category = "Match|Countdown", meta = (ClampMin = "0", ClampMax = "10"))
	int32 CountdownSeconds = 3;

	/** Seconds the map is shown before the first number (the logo fades away meanwhile). */
	UPROPERTY(EditAnywhere, Category = "Match|Countdown", meta = (ClampMin = "0"))
	float CountdownDelay = 0.6f;

	/** The hero the bot plays. The EnemyHero console command changes it while playing. */
	UPROPERTY(EditAnywhere, Category = "Match|Bot", meta = (EditCondition = "!bBotPicksRandomHero"))
	EHeroClass BotHeroClass = EHeroClass::Tank;

	/** The bot picks a random hero when the match starts instead of Bot Hero Class. */
	UPROPERTY(EditAnywhere, Category = "Match|Bot")
	bool bBotPicksRandomHero = false;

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
	float MinRespawnTime = 5.f;

	UPROPERTY(EditAnywhere, Category = "Match|Respawn", meta = (ClampMin = "0"))
	float RespawnTimePerDeath = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Match|Respawn", meta = (ClampMin = "0"))
	float MaxRespawnTime = 10.f;

	/** Heroes this close to a kill share its XP, even if they didn't land the last hit. */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	float XPShareRadius = 1600.f;

	/** Every kill's XP is multiplied by this (1 = the unit's own XP bounty). */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	float XPGainMultiplier = 3.f;

	/** Gold every player gets each second just for playing. */
	UPROPERTY(EditAnywhere, Category = "Match|Rewards", meta = (ClampMin = "0"))
	int32 PassiveGoldPerSecond = 3;

	/** Seconds after the match ends before the level restarts. 0 = never (use the RestartMatch command). */
	UPROPERTY(EditAnywhere, Category = "Match|End", meta = (ClampMin = "0"))
	float RestartDelay = 15.f;

	/** What the shop sells. Filled from ItemCatalogue in the constructor; editable in a Blueprint child. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TArray<FShopItem> ShopItems;

	/** Size of a base around its Player Start (cm): heroes heal there. Shopping depends on the core's range ring instead (see CanUseShop). */
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "0"))
	float ShopRadius = 1200.f;

	/** Share of an item's cost you get back when selling it. */
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (ClampMin = "0", ClampMax = "1"))
	float SellRefundRatio = 0.5f;

private:
	/** What every shop action checks first: a valid item, and a hero at the shop. */
	EShopResult CheckShopAction(const AMobaPlayerState* Player, int32 ItemIndex) const;

	static int32 GetPlayerIndex(const AController* Controller);

	/** The Player Start tagged with this team's name ("Blue"/"Red"), or null. */
	AActor* FindPlayerStartForTeam(ETeam Team) const;

	void StartRespawnTimer(AHero* Hero);
	void RespawnHero(TWeakObjectPtr<AHero> WeakHero);
	void GivePassiveGold();
	void HealHeroesInBase();
	void SpawnBotOpponent();
	void ApplySplitScreen(bool bEnable);
	/** Starts the match (after the logo) if every human player has locked in. */
	void StartMatchIfAllLockedIn();

	/** The logo is over: shows the map and counts down to StartMatch(), with everyone still frozen. */
	void StartCountdown();
	void PickBotHero();

	/** What SetBotHero() was last given, passed on when the match restarts. Empty = never used. */
	FString BotHeroOption;

	/** Countdown over (or hero select is off): unfreeze heroes, start the clock, gold and healing. */
	void StartMatch();
	void FreezeAllHeroes();

	/** Frozen heroes can't walk, dash or be pushed (used during hero select and after the match). */
	static void SetHeroFrozen(AHero* Hero, bool bFrozen);

	/** Puts every player's camera on the title scene and hides the heroes. */
	void SetUpTitle();
	/** The keyhole fills the screen: cameras back to the heroes, on to hero select. */
	void FinishTitle();

	UPROPERTY(Transient)
	TObjectPtr<ATitleScene> TitleScene;

	float TitleStartedAt = 0.f;
	FTimerHandle TitleEnterTimer;

	/** Running respawn timer of each dead hero. */
	TMap<TWeakObjectPtr<const AHero>, FTimerHandle> RespawnTimers;

	FTimerHandle MatchIntroTimer;
	FTimerHandle CountdownTimer;
	FTimerHandle PassiveGoldTimer;
	FTimerHandle BaseHealTimer;
	FTimerHandle RestartTimer;
};
