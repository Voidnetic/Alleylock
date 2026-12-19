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
 * VICTORY / DEFEAT when the match ends, the hero select screen before it starts,
 * and the main menu (title, five buttons, How to Play page) when the level opens.
 * The menu buttons can be clicked: the HUD works out which button is under
 * the mouse and the player controller asks for it on a click.
 * At the bottom: the ability bar (each ability's Icon, a cooldown shade in the
 * icon's shape that drains downward, and one diamond per rank).
 * Rayyan's UMG widgets (health bars, gold) will replace the rest of it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Main menu button under Player 1's mouse this frame (an EMainMenuOption value), or INDEX_NONE. */
	int32 GetHoveredMenuOption() const { return HoveredMenuOption; }

	/** Darkens the level behind the main menu. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu")
	FLinearColor MenuBackgroundColour = FLinearColor(0.02f, 0.02f, 0.05f, 0.8f);

	/** Title text and the bar on the highlighted button. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu")
	FLinearColor MenuAccentColour = FLinearColor(1.f, 0.75f, 0.2f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu")
	FLinearColor MenuButtonColour = FLinearColor(0.12f, 0.12f, 0.16f, 0.9f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu")
	FLinearColor MenuButtonSelectedColour = FLinearColor(0.35f, 0.27f, 0.08f, 0.95f);

	/** Widest a menu button gets (pixels); narrower on a small screen. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu", meta = (ClampMin = "100"))
	float MenuButtonWidth = 440.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu", meta = (ClampMin = "20"))
	float MenuButtonHeight = 48.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Main Menu", meta = (ClampMin = "0"))
	float MenuButtonGap = 12.f;

	/** Width and height of one ability icon on the bar (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "16"))
	float AbilityIconSize = 56.f;

	/** Colour of the cooldown shade over an icon (alpha = how dark). It takes the icon's shape. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor CooldownShadeColour = FLinearColor(0.f, 0.f, 0.f, 0.7f);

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

	/** Range circle drawn around the hero while an ability key is held. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Aim Preview")
	FLinearColor AimRangeColour = FLinearColor(1.f, 1.f, 1.f, 0.6f);

	/** Aim line and hit area while the ability can be cast. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Aim Preview")
	FLinearColor AimTargetColour = FLinearColor(0.3f, 0.9f, 1.f, 0.9f);

	/** Aim line and hit area while the ability is on cooldown or you lack the mana. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Aim Preview")
	FLinearColor AimBlockedColour = FLinearColor(1.f, 0.25f, 0.2f, 0.8f);

	/** Line thickness of the preview (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Aim Preview", meta = (ClampMin = "1"))
	float AimLineThickness = 2.5f;

private:
	/** While an ability key is held: its range, aim line and hit area, drawn on the ground. */
	void DrawAimPreview(const class AMobaPlayerController* PC, const class AHero* Hero);

	/** A circle lying flat on the ground (at height GroundZ), projected onto this player's screen. */
	void DrawGroundCircle(const FVector& Centre, float Radius, float GroundZ, const FLinearColor& Colour, float Thickness);

	/** A line between two ground points, projected onto this player's screen. */
	void DrawGroundLine(const FVector& Start, const FVector& End, float GroundZ, const FLinearColor& Colour, float Thickness);

	/** Q/W/E/R icons centred at the bottom of this player's screen. */
	void DrawAbilityBar(const class AHero* Hero);

	/** A filled diamond (a square turned 45 degrees) centred on (CentreX, CentreY). */
	void DrawDiamond(float CentreX, float CentreY, float Radius, const FLinearColor& Colour);

	/** Item list on the right of this player's screen while their shop is open. */
	void DrawShopPanel(const AMobaPlayerController* PC, const AMobaPlayerState* MobaPlayerState);

	/** Title and buttons (or the How to Play page); replaces the rest of the HUD. */
	void DrawMainMenu(class AMobaPlayerController* PC);

	/** Goal and controls, shown from the main menu. */
	void DrawHowToPlay();

	/** See GetHoveredMenuOption(). LastHoveredMenuOption stops the mouse fighting the arrow keys. */
	int32 HoveredMenuOption = INDEX_NONE;
	int32 LastHoveredMenuOption = INDEX_NONE;

	/** Four hero cards; replaces the rest of the HUD until the match starts. */
	void DrawHeroSelect(const AMobaPlayerController* PC);

	/** Match clock at the top, and the result banner once the match is over. */
	void DrawMatchStatus(const AMobaPlayerController* PC);

	/** Draws Text centred horizontally on this player's part of the screen. Returns its height. */
	float DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale);
};
