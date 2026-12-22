#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MobaPlayerState.generated.h"

class AHero;
class UInventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoldChanged, int32, NewGold);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnExperienceChanged, int32, Level, float, XPIntoLevel, float, XPNeededForNextLevel);

/**
 * Per-player match progress: gold, experience, level, kills and deaths.
 * Lives on the PlayerState (not the hero) so it survives the hero dying,
 * and so it is replicated automatically if online play is added later.
 *
 * OOP: ENCAPSULATION. Gold and XP are private. Gold only changes through
 * AddGold() / SpendGold(), which refuses to go below 0 ("you can't buy
 * what you can't afford"). XP only through AddExperience(), which handles
 * levelling up and pushes the new level to the hero.
 *
 * OOP: OBSERVER. OnGoldChanged / OnExperienceChanged let the HUD update
 * without this class knowing the HUD exists. It also listens to its own
 * inventory's OnInventoryChanged and pushes the item stats to the hero.
 *
 * OOP: COMPOSITION. Has a UInventoryComponent holding the bought items.
 */
UCLASS()
class ALLEYLOCK_API AMobaPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AMobaPlayerState();

	// ---- Gold ----
	UFUNCTION(BlueprintPure, Category = "Economy")
	int32 GetGold() const { return Gold; }

	void AddGold(int32 Amount);

	/** Takes the gold if the player has enough. Returns false (and takes nothing) otherwise. */
	bool SpendGold(int32 Amount);

	// ---- Experience ----
	UFUNCTION(BlueprintPure, Category = "Experience")
	int32 GetHeroLevel() const { return HeroLevel; }

	UFUNCTION(BlueprintPure, Category = "Experience")
	float GetTotalXP() const { return TotalXP; }

	/** XP earned since reaching the current level. */
	UFUNCTION(BlueprintPure, Category = "Experience")
	float GetXPIntoLevel() const;

	/** XP needed to go from the current level to the next (0 at max level). */
	UFUNCTION(BlueprintPure, Category = "Experience")
	float GetXPNeededForNextLevel() const;

	/** Adds XP and levels up as many times as it earns. */
	void AddExperience(float Amount);

	/**
	 * Jumps straight to a level (1..max), up or down, with no XP into it yet. Keeps the XP, the hero and
	 * the HUD in step, so use this instead of AHero::SetLevel, which only changes the hero's stats.
	 */
	void SetHeroLevel(int32 NewLevel);

	/** Total XP needed to reach Level from level 1. Level 2 = 200, 3 = 500, 4 = 900, ... */
	static float GetTotalXPForLevel(int32 Level);

	// ---- Score ----
	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetKills() const { return Kills; }

	UFUNCTION(BlueprintPure, Category = "Score")
	int32 GetDeaths() const { return Deaths; }

	void AddKill() { ++Kills; }
	void AddDeath() { ++Deaths; }

	/** The hero this player controls (null while none is spawned). */
	AHero* GetHero() const;

	// ---- Items ----
	UInventoryComponent* GetInventory() const { return Inventory; }

	/** Gives the hero the stats of every owned item. Called when items change and when a hero is possessed. */
	void ApplyItemsToHero();

	UPROPERTY(BlueprintAssignable, Category = "Economy")
	FOnGoldChanged OnGoldChanged;

	UPROPERTY(BlueprintAssignable, Category = "Experience")
	FOnExperienceChanged OnExperienceChanged;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 StartingGold = 500;

private:
	void BroadcastExperience();

	UFUNCTION()
	void HandleInventoryChanged();

	UPROPERTY(VisibleAnywhere, Category = "Items")
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(VisibleInstanceOnly, Category = "Economy")
	int32 Gold = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Experience")
	float TotalXP = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Experience")
	int32 HeroLevel = 1;

	UPROPERTY(VisibleInstanceOnly, Category = "Score")
	int32 Kills = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Score")
	int32 Deaths = 0;
};
