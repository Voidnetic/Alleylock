#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerController;
class AMobaPlayerState;

/**
 * Temporary debug HUD for the prototype: crosshair (third-person only), a
 * line of text with the player's hero, level, health and mana, gold/XP,
 * owned items, the shop list while the shop is open (B), the match clock,
 * VICTORY / DEFEAT when the match ends, and the hero select screen before it starts.
 * At the bottom: the ability bar (each ability's Icon, a cooldown shade that
 * drains downward, and one diamond per rank).
 * Rayyan's UMG widgets (health bars, gold) will replace the rest of it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Width and height of one ability icon on the bar (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "16"))
	float AbilityIconSize = 72.f;

	/** Gap between two ability icons (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "0"))
	float AbilityIconGap = 10.f;

	/** Space between the bottom of the screen and the rank diamonds (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "0"))
	float AbilityBarBottomMargin = 20.f;

	/** Half the width of one rank diamond (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "1"))
	float RankDiamondRadius = 4.f;

	/** Colour of a rank the ability has; unlearned ranks are drawn faint. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor RankDiamondColour = FLinearColor(1.f, 0.8f, 0.25f);

private:
	/** Q/W/E/R icons centred at the bottom of this player's screen. */
	void DrawAbilityBar(const class AHero* Hero);

	/** A filled diamond (a square turned 45 degrees) centred on (CentreX, CentreY). */
	void DrawDiamond(float CentreX, float CentreY, float Radius, const FLinearColor& Colour);

	/** Item list on the right of this player's screen while their shop is open. */
	void DrawShopPanel(const AMobaPlayerController* PC, const AMobaPlayerState* MobaPlayerState);

	/** Four hero cards; replaces the rest of the HUD until the match starts. */
	void DrawHeroSelect(const AMobaPlayerController* PC);

	/** Match clock at the top, and the result banner once the match is over. */
	void DrawMatchStatus(const AMobaPlayerController* PC);

	/** Draws Text centred horizontally on this player's part of the screen. */
	void DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale);
};
