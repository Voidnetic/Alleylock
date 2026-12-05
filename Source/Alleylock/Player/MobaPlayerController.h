#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MobaPlayerController.generated.h"

class AHero;
class UControlScheme;

/**
 * One per local player (two in split-screen).
 *
 * Holds the active UControlScheme (Strategy pattern) and forwards attack and
 * ability requests to the hero. It never checks which scheme it has; it just
 * calls the virtual methods.
 *
 * Console commands for testing (press ` or ~ in game):
 *     SwitchControls        toggle top-down <-> third-person for all players
 *     DamageSelf 200        hurt your own hero
 *     SetHeroLevel 10       test stat growth (skips XP)
 *     GiveGold 1000         add gold
 *     GiveXP 500            add experience (levels up normally)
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

	/** Slot 0/1/2 = Q/W/E. Fires the hero's ability toward the scheme's aim point. */
	void RequestAbility(int32 Slot);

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

private:
	UPROPERTY(Transient)
	TObjectPtr<UControlScheme> ControlScheme;
};
