#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerController;
class AMobaPlayerState;

/**
 * Temporary HUD for the prototype: crosshair (third-person only), the shop
 * list while the shop is open (B), the match clock,
 * VICTORY / DEFEAT when the match ends, and the hero select screen before it starts.
 * At the bottom: the ability bar (each ability's Icon, a cooldown shade in the
 * icon's shape that drains downward, and one diamond per rank).
 * Rayyan's UMG widgets (health bars, gold) will replace the rest of it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	/** Show the engine's on-screen debug messages (top-left corner). Off for a clean screen. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Debug")
	bool bShowDebugMessages = false;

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

	/** Size of your hero's health bar in the bottom-right corner (pixels, without the border). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FVector2D HealthBarSize = FVector2D(340.f, 30.f);

	/** Gap between the health bar and the right / bottom edges of the screen (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FVector2D HealthBarMargin = FVector2D(40.f, 40.f);

	/** How far the pointed left end sticks out (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar", meta = (ClampMin = "0"))
	float HealthBarTipLength = 22.f;

	/** How far the right end is cut at an angle (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar", meta = (ClampMin = "0"))
	float HealthBarSlant = 16.f;

	/** Thickness of the border around the bar (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar", meta = (ClampMin = "0"))
	float HealthBarBorderThickness = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FLinearColor HealthBarBorderColour = FLinearColor(0.9f, 0.72f, 0.35f);

	/** Inside of the bar where health is missing. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FLinearColor HealthBarBackgroundColour = FLinearColor(0.04f, 0.04f, 0.06f, 0.85f);

	/** Fill colour at full health; it blends toward HealthLowColour as health drops. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FLinearColor HealthHighColour = FLinearColor(0.15f, 0.8f, 0.25f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FLinearColor HealthLowColour = FLinearColor(0.85f, 0.1f, 0.08f);

	/** Health just lost: shown for a moment, then drains away. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FLinearColor HealthTrailColour = FLinearColor(1.f, 0.85f, 0.5f, 0.9f);

	/** Shield, drawn right after the health fill. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	FLinearColor HealthShieldColour = FLinearColor(0.85f, 0.9f, 1.f, 0.9f);

	/** A thin tick mark every this many HP (0 = no ticks). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar", meta = (ClampMin = "0"))
	float HealthPerTick = 100.f;

	/** Below this fraction of max health the border pulses red. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthLowWarningFraction = 0.25f;

	/** Write "current / max" on the bar. Off to keep the screen free of text. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Health Bar")
	bool bShowHealthNumbers = false;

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

	/** Your hero's health (and shield) as a blade-shaped bar with a border, bottom-right of this player's screen. */
	void DrawHealthBar(const class AHero* Hero);

	/** The bar's outline: pointed on the left, cut at an angle on the right. Grow widens it on every side (for the border). */
	TArray<FVector2D> MakeHealthBarShape(float Left, float Top, float Grow) const;

	/** Fills a convex polygon, blending from TopColour at its top to BottomColour at its bottom. */
	void DrawConvexPolygon(const TArray<FVector2D>& Points, const FLinearColor& TopColour, const FLinearColor& BottomColour);

	/** Health fraction the "just lost" trail is at; drains toward the real health after a short hold. */
	float HealthTrailFraction = 1.f;
	float HealthTrailHoldTime = 0.f;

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
