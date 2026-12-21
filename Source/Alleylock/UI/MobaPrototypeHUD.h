#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerController;
class AMobaPlayerState;
class UFont;

/**
 * Temporary HUD for the prototype: crosshair (third-person only), the shop
 * list while the shop is open (B), the match clock,
 * VICTORY / DEFEAT when the match ends, and the hero select screen before it starts.
 * At the bottom: the ability bar (each ability's Icon, a cooldown shade in the
 * icon's shape that drains downward, and one diamond per rank). Bottom-left:
 * your mana, health and XP bars with their values.
 * Rayyan's UMG widgets will replace the rest of it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	AMobaPrototypeHUD();

	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	/** Show the engine's on-screen debug messages (top-left corner). Off for a clean screen. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Debug")
	bool bShowDebugMessages = false;

	/** Width and height of one ability icon on the bar (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "16"))
	float AbilityIconSize = 112.f;

	/** Colour of the cooldown shade over an icon (alpha = how dark). It takes the icon's shape. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor CooldownShadeColour = FLinearColor(0.f, 0.f, 0.f, 0.7f);

	/** Gap between two ability icons (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "0"))
	float AbilityIconGap = 16.f;

	/** Space between the bottom of the screen and the rank diamonds (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "0"))
	float AbilityBarBottomMargin = 20.f;

	/** Half the width of one rank diamond (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "1"))
	float RankDiamondRadius = 6.f;

	/** Colour of a rank the ability has; unlearned ranks are drawn faint. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor RankDiamondColour = FLinearColor(1.f, 0.8f, 0.25f);

	/** Size of your hero's health bar in the bottom-left corner (pixels, without the border). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FVector2D HealthBarSize = FVector2D(340.f, 30.f);

	/** Height of the thinner mana (above) and XP (below) bars; same width as the health bar. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "2"))
	float ResourceBarHeight = 12.f;

	/** Vertical gap between the bars (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0"))
	float PlayerBarGap = 9.f;

	/** Gap between the bars and the left / bottom edges of the screen (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FVector2D PlayerBarsMargin = FVector2D(40.f, 34.f);

	/** How far the point on the right end of the health bar sticks out (pixels); thinner bars scale it down. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0"))
	float HealthBarTipLength = 22.f;

	/** How far the left (outer) end of the health bar is cut at an angle (pixels); thinner bars scale it down. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0"))
	float HealthBarSlant = 16.f;

	/** Border thickness of the health bar (pixels); the thinner bars use two thirds of it. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0"))
	float HealthBarBorderThickness = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor PlayerBarBorderColour = FLinearColor(0.9f, 0.72f, 0.35f);

	/** Inside of a bar where it is empty. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor PlayerBarBackgroundColour = FLinearColor(0.04f, 0.04f, 0.06f, 0.85f);

	/** Health fill at full health; it shifts toward HealthLowColour (through yellow) as health drops. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor HealthHighColour = FLinearColor(0.f, 1.f, 0.05f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor HealthLowColour = FLinearColor(1.f, 0.02f, 0.f);

	/** Health just lost: shown for a moment, then drains away. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor HealthTrailColour = FLinearColor(1.f, 0.85f, 0.5f, 0.9f);

	/** Shield, drawn right after the health fill. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor HealthShieldColour = FLinearColor(0.85f, 0.9f, 1.f, 0.9f);

	/** A thin tick mark every this many HP (0 = no ticks). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0"))
	float HealthPerTick = 100.f;

	/** Below this fraction of max health the health bar's border pulses red. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthLowWarningFraction = 0.25f;

	/** Mana bar fill (above the health bar). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor ManaColour = FLinearColor(0.05f, 0.35f, 1.f);

	/** XP bar fill (below the health bar): progress to the next level. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FLinearColor XPColour = FLinearColor(1.f, 0.68f, 0.05f);

	/** Font of the numbers next to the bars, and which of its typefaces to use. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	TObjectPtr<UFont> BarValueFont;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars")
	FName BarValueTypeface = TEXT("Bold");

	/** Font size of the health number; the mana and XP numbers use ResourceValueFontSize. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "4"))
	int32 HealthValueFontSize = 20;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "4"))
	int32 ResourceValueFontSize = 13;

	/** Space between the end of a bar and its number (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Player Bars", meta = (ClampMin = "0"))
	float BarValueGap = 12.f;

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

	/**
	 * Bottom-left of this player's screen: mana bar, health bar (with shield, damage trail
	 * and ticks) and XP bar, all blade-shaped with a border, each with its value in bold beside it.
	 */
	void DrawPlayerBars(const class AHero* Hero, const AMobaPlayerState* MobaPlayerState);

	/**
	 * A bar's outline: cut at an angle on the outer (left) end, pointed on the right, toward the middle of the screen. The point and the cut
	 * scale with the bar's height. Grow widens it on every side (for the border).
	 */
	TArray<FVector2D> MakeBarShape(float Left, float Top, const FVector2D& Size, float Grow) const;

	/** Dark rim, border and empty background of a bar. Returns the inside shape to fill. */
	TArray<FVector2D> DrawBarFrame(float Left, float Top, const FVector2D& Size, float BorderThickness, const FLinearColor& BorderColour);

	/** Bold number to the right of a bar, vertically centred on CentreY. */
	void DrawBarValue(const FString& Text, float X, float CentreY, int32 FontSize, const FLinearColor& Colour);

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
