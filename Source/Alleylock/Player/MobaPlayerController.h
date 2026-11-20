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
 *     SetHeroLevel 10       test stat growth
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
	 * Called by the control scheme. Target may be null (aim at GetAimTarget() instead).
	 * Week 2: forward to the hero's basic attack. For now it draws where you aimed.
	 */
	void RequestBasicAttack(AActor* Target);

	/** Week 2: forward to Hero->Abilities[Slot]->Activate(). For now it draws where you aimed. */
	void RequestAbility(int32 Slot);

	// ---- Console commands ----
	UFUNCTION(Exec)
	void SwitchControls();

	UFUNCTION(Exec)
	void DamageSelf(float Amount);

	UFUNCTION(Exec)
	void SetHeroLevel(int32 NewLevel);

protected:
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	/** Scheme used when the game starts. Change it in a Blueprint child or here. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	TSubclassOf<UControlScheme> DefaultControlScheme;

	/** Scheme that SwitchControls toggles to. */
	UPROPERTY(EditAnywhere, Category = "Controls")
	TSubclassOf<UControlScheme> AlternateControlScheme;

private:
	void DebugShowAim(const FString& What, const FColor& Colour) const;

	UPROPERTY(Transient)
	TObjectPtr<UControlScheme> ControlScheme;
};
