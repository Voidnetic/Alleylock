#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/MobaTypes.h"
#include "Player/MobaPlayerController.h" // EMenuButton
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerState;

/**
 * Temporary debug HUD for the prototype: crosshair (third-person only), a
 * line of text with the player's hero, level, health and mana, gold/XP,
 * owned items, the shop list while the shop is open (B), the match clock,
 * VICTORY / DEFEAT when the match ends, the hero select screen before it starts,
 * and a plain lobby when the level opens.
 *
 * Clickable buttons: each frame the screens call AddMenuButton() for every
 * button they draw; the HUD remembers which one is under the mouse and the
 * player controller asks for it on a click (GetHoveredMenuButton).
 *
 * The lobby, hero select and result screens are virtual (DrawMainMenu,
 * DrawHeroSelect, DrawMatchResult). AMobaMenuHUD overrides them with the
 * finished-looking versions; the plain ones here stay as a fallback.
 *
 * OOP: POLYMORPHISM. DrawHUD() calls the three screen functions without
 * knowing which HUD class it is; the subclass's versions run.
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

	/** Button under this player's mouse this frame (None if there is none, or this player has no mouse). */
	EMenuButton GetHoveredMenuButton() const { return HoveredMenuButton; }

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

	/** Item list on the right of this player's screen while their shop is open. */
	void DrawShopPanel(const AMobaPlayerController* PC, const AMobaPlayerState* MobaPlayerState);

	/** Match clock at the top, and the result screen once the match is over. */
	void DrawMatchStatus(AMobaPlayerController* PC);

	/** Starts a frame of clickable buttons: forgets last frame's, reads the mouse. */
	void BeginMenuFrame(const AMobaPlayerController* PC);

	/** Ends it: a button the mouse just moved onto becomes the arrow keys' starting point. */
	void EndMenuFrame(AMobaPlayerController* PC);

	EMenuButton HoveredMenuButton = EMenuButton::None;
	EMenuButton LastHoveredMenuButton = EMenuButton::None;
	bool bHasMouse = false;
	FVector2D MousePosition = FVector2D::ZeroVector;

protected:
	/** The lobby; replaces the rest of the HUD. Plain buttons here (see AMobaMenuHUD). */
	virtual void DrawMainMenu(AMobaPlayerController* PC);

	/** Four hero cards; replaces the rest of the HUD until the match starts. */
	virtual void DrawHeroSelect(AMobaPlayerController* PC);

	/** VICTORY / DEFEAT over the frozen match, and the play again / main menu choice. */
	virtual void DrawMatchResult(AMobaPlayerController* PC, ETeam WinningTeam);

	/**
	 * Registers a clickable button for this frame (position and size in this
	 * player's part of the screen). Returns true if the mouse is over it, so
	 * the caller can draw it highlighted.
	 */
	bool AddMenuButton(float X, float Y, float Width, float Height, EMenuButton Button);

	/** A filled diamond (a square turned 45 degrees) centred on (CentreX, CentreY). */
	void DrawDiamond(float CentreX, float CentreY, float Radius, const FLinearColor& Colour);

	/** Draws Text centred horizontally on this player's part of the screen. Returns its height. */
	float DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale);
};
