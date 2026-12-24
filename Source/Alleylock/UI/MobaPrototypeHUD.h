#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/MobaTypes.h"
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerController;
class AMobaPlayerState;
class UFont;
class UTexture2D;
class UTitleScreen;
class UMatchCountdown;
class UTowerAnnouncement;
class UEscapeMenu;
class UShopMenu;
class SDebugConsole;
class AStructure;

/**
 * Temporary HUD for the prototype: crosshair (third-person only), the button prompt at
 * your final tower and the item shop it opens (UShopMenu), the top bar (match countdown, next wave,
 * one diamond per tower and core for each team),
 * VICTORY / DEFEAT when the match ends, the hero select screen before it starts, the logo between the two, and
 * YOU DIED with a respawn countdown in the hero's colour while your hero is dead.
 * At the bottom: the ability bar (each ability's Icon, darkened with a countdown
 * dial while on cooldown, and one diamond per rank). Bottom-left:
 * your mana, health and XP bars with their values. Bottom-right: your level
 * (with a ring of XP progress), gold and unspent skill points.
 * Rayyan's UMG widgets will replace the rest of it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	AMobaPrototypeHUD();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void DrawHUD() override;

	/** Show the engine's on-screen debug messages (top-left corner). Off for a clean screen. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Debug")
	bool bShowDebugMessages = false;

	/** Match length shown by the countdown at the top (seconds). It stops at 0:00; it does not end the match. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "1"))
	float MatchDuration = 600.f;

	/** In the last this many seconds the countdown turns red. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "0"))
	float TimerWarningSeconds = 60.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "4"))
	int32 TimerFontSize = 40;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "4"))
	int32 NextWaveFontSize = 15;

	/** Gap between the top of the screen and the countdown (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "0"))
	float TimerTopMargin = 10.f;

	/** Half-width of a small tower diamond and of the big outlined core diamond (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "1"))
	float TowerDiamondRadius = 9.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "1"))
	float CoreDiamondRadius = 15.f;

	/** Gap between the countdown and the first diamond, and between diamonds (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "0"))
	float TowerDiamondGap = 14.f;

	/** Your team's structures (left of the countdown) and the enemy's (right). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar")
	FLinearColor OwnStructureColour = FLinearColor(0.2f, 0.55f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar")
	FLinearColor EnemyStructureColour = FLinearColor(1.f, 0.2f, 0.15f);

	/** Opacity of a destroyed structure's diamond. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Top Bar", meta = (ClampMin = "0", ClampMax = "1"))
	float DestroyedStructureAlpha = 0.18f;

	/** Width and height of one ability icon on the bar (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "16"))
	float AbilityIconSize = 112.f;

	/** The icon is multiplied by this for the whole cooldown (darker = clearer that it can't be used). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor CooldownIconTint = FLinearColor(0.12f, 0.12f, 0.14f);

	/** Radius of the countdown dial over an icon on cooldown (fraction of the icon's size). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "0.1", ClampMax = "0.5"))
	float CooldownDialRadius = 0.29f;

	/** Background of the dial, behind the seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor CooldownDialColour = FLinearColor(0.01f, 0.01f, 0.015f, 0.85f);

	/** Ring of the dial: the bright part is the cooldown still left. Also the ring that spreads out when it ends. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar")
	FLinearColor CooldownRingColour = FLinearColor(1.f, 1.f, 1.f);

	/** Thickness of the dial's ring (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "1"))
	float CooldownRingThickness = 5.f;

	/** Length of the pop when an ability comes off cooldown (seconds). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Ability Bar", meta = (ClampMin = "0.01"))
	float AbilityReadyPopTime = 0.4f;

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

	/** Size of the gold / skill point panel in the bottom-right corner (pixels, without the level badge). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel")
	FVector2D ProgressPanelSize = FVector2D(250.f, 92.f);

	/** Gap between the panel and the right / bottom edges of the screen (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel")
	FVector2D ProgressPanelMargin = FVector2D(40.f, 34.f);

	/** Radius of the round level badge on the panel's left end (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel", meta = (ClampMin = "10"))
	float LevelBadgeRadius = 48.f;

	/** Width and height of the gold and skill point icons (pixels). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel", meta = (ClampMin = "8"))
	float ProgressIconSize = 32.f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel")
	TObjectPtr<UTexture2D> GoldIcon;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel")
	TObjectPtr<UTexture2D> SkillPointIcon;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel")
	FLinearColor GoldTextColour = FLinearColor(1.f, 0.82f, 0.3f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel")
	FLinearColor SkillPointColour = FLinearColor(0.35f, 0.9f, 1.f);

	/** How long the "LEVEL UP" / "+1 SKILL POINT" captions stay above the panel (seconds). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel", meta = (ClampMin = "0.1"))
	float ProgressCaptionTime = 2.f;

	/** The gold icon bounces when at least this much gold comes in at once (so passive gold doesn't set it off). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Progress Panel", meta = (ClampMin = "1"))
	int32 GoldPopMinGain = 15;

	/** The title screen's drawing: neon lock, name and PRESS TO PLAY. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "HUD|Title")
	TObjectPtr<UTitleScreen> TitleScreen;

	/** 3 - 2 - 1 - FIGHT! before the match. How long it counts is the game mode's Countdown Seconds. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "HUD|Countdown")
	TObjectPtr<UMatchCountdown> MatchCountdown;

	/** The popup when a tower is destroyed: blue for your own, red for the enemy's. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "HUD|Tower Popup")
	TObjectPtr<UTowerAnnouncement> TowerAnnouncement;

	/** Escape during a match: volume, mute, debugging and restart, over the darkened game. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "HUD|Escape Menu")
	TObjectPtr<UEscapeMenu> EscapeMenu;

	/** The button prompt at your final tower, the item shop and your loadout. */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "HUD|Shop")
	TObjectPtr<UShopMenu> ShopMenu;

	/** Picture of each hero on its hero select card (a cut-out whose head may stick out of the circle behind it). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select")
	TMap<EHeroClass, TObjectPtr<UTexture2D>> HeroPortraits;

	/** Each hero card's colour: its glow, border and the circle behind the portrait. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select")
	TMap<EHeroClass, FLinearColor> HeroAccentColours;

	/** Font of the hero select screen. When it is not set or can't be loaded, the bar font (Roboto) is used. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select")
	TSoftObjectPtr<UFont> HeroSelectFont;

	/** Typeface of HeroSelectFont to use (a font with a single typeface ignores it). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select")
	FName HeroSelectTypeface = TEXT("Bold");

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "4"))
	int32 HeroSelectTitleFontSize = 40;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "4"))
	int32 HeroNameFontSize = 30;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "4"))
	int32 HeroAbilityFontSize = 15;

	/** How far the cards lean: horizontal shift per pixel of height (0 = upright). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "0", ClampMax = "0.5"))
	float HeroCardSlant = 0.1f;

	/** Size of the cut-off top-right and bottom-left corners of a card (fraction of the card's width). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "0", ClampMax = "0.5"))
	float HeroCardCorner = 0.16f;

	/** Size of the cards not chosen, and of the chosen one (1 = the card's base size). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "0.1"))
	float HeroCardIdleScale = 0.92f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "0.1"))
	float HeroCardSelectedScale = 1.04f;

	/** Largest ability icon on a card, as a fraction of the card's width (rows that are too short make it smaller). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "0.05", ClampMax = "0.6"))
	float HeroAbilityIconWidth = 0.3f;

	/** Length of the selection animation (bounce, light sweep, ring burst), in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Hero Select", meta = (ClampMin = "0.05"))
	float HeroSelectAnimDuration = 0.55f;

	/** Height of the band across the screen while your hero is dead (pixels on a 1080p screen; smaller screens scale it down). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Respawn Screen", meta = (ClampMin = "40"))
	float RespawnBandHeight = 190.f;

	/** Middle of that band (0 = top of the screen, 1 = bottom). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Respawn Screen", meta = (ClampMin = "0", ClampMax = "1"))
	float RespawnBandPosition = 0.4f;

	/** How dark the rest of the screen gets (0 = not at all, 1 = black). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Respawn Screen", meta = (ClampMin = "0", ClampMax = "1"))
	float RespawnScreenDarkness = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Respawn Screen", meta = (ClampMin = "4"))
	int32 RespawnTitleFontSize = 52;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Respawn Screen", meta = (ClampMin = "4"))
	int32 RespawnLabelFontSize = 18;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Respawn Screen", meta = (ClampMin = "4"))
	int32 RespawnSecondsFontSize = 40;

	/** Seconds the battlefield stays visible after the core falls, before the VICTORY / DEFEAT screen comes in. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Result", meta = (ClampMin = "0"))
	float ResultDelay = 0.8f;

	/** How dark the battlefield gets behind it (0 = not at all, 1 = black). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Result", meta = (ClampMin = "0", ClampMax = "1"))
	float ResultScreenDarkness = 0.86f;

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Result")
	FLinearColor VictoryColour = FLinearColor(1.f, 0.72f, 0.2f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Result")
	FLinearColor DefeatColour = FLinearColor(0.85f, 0.08f, 0.08f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Result", meta = (ClampMin = "4"))
	int32 ResultTitleFontSize = 84;

	/** Sparks rising behind VICTORY (half as many embers fall behind DEFEAT). 0 = none. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Result", meta = (ClampMin = "0", ClampMax = "200"))
	int32 ResultSparkCount = 50;

	/** Logo that slams onto the screen once everyone has locked in. How long it plays is the game mode's Match Intro Duration. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Intro")
	TObjectPtr<UTexture2D> MatchIntroLogo;

	/** Size of the logo (fraction of the screen's height; a narrow split-screen half makes it smaller). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Intro", meta = (ClampMin = "0.1", ClampMax = "1"))
	float MatchIntroLogoSize = 0.62f;

	/** Seconds the hero select screen (LOCKED IN) stays before the logo comes in. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Intro", meta = (ClampMin = "0"))
	float MatchIntroDelay = 0.6f;

	/** Seconds the logo takes to fade away over the battlefield, before the countdown. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Intro", meta = (ClampMin = "0.01"))
	float MatchIntroFadeOutTime = 0.6f;

	/** Glow and rings of the logo: its two neon colours. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Intro")
	FLinearColor MatchIntroColourA = FLinearColor(0.1f, 0.8f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category = "HUD|Match Intro")
	FLinearColor MatchIntroColourB = FLinearColor(0.8f, 0.2f, 1.f);

private:
	/** Shows the debugging console while Debugging is on in the escape menu. Only for the player with the keyboard. */
	void UpdateDebugConsole(AMobaPlayerController* PC);

	/** Made the first time it is needed. */
	TSharedPtr<SDebugConsole> DebugConsole;

	/** Everything except the escape menu: the title, hero select, the result screen or the match HUD. */
	void DrawScreen();

	/**
	 * After the match, instead of the rest of the HUD: hero portrait, VICTORY (gold, with light rays) or DEFEAT
	 * (red), the player's kills, deaths, level and the match time, and the PLAY AGAIN button.
	 */
	void DrawMatchResult(AMobaPlayerController* PC);

	/** PLAY AGAIN: click it, or press Enter / Space (gamepad A). Starts a new match. */
	void DrawPlayAgainButton(AMobaPlayerController* PC, float CentreY, float Scale, const FLinearColor& Accent);

	/** Mouse position in this player's part of the screen. False without a mouse (gamepad player, or cursor outside the window). */
	bool GetMouseOnScreen(const AMobaPlayerController* PC, FVector2D& OutMouse) const;

	/**
	 * The logo between hero select and the match: the screen goes dark, the logo slams in with a flash and two
	 * rings, a light sweeps across it, then it fades to show the battlefield.
	 * Age: seconds since it began. FadeOut: 0 while the match waits, up to 1 when it is gone.
	 */
	void DrawMatchIntro(float Age, float FadeOut);

	/** The logo was shown, so it still has to fade out over the start of the match. */
	bool bMatchIntroShown = false;

	/** World time the map appeared behind the logo (negative = not yet). */
	float MapShownAt = -1.f;

	/** Sounds that belong to a moment of an animation, so they play once when it is reached. */
	bool bTitleNeonPlayed = false;
	bool bLogoSoundPlayed = false;
	bool bResultSoundPlayed = false;
	bool bPlayAgainHovered = false;
	/** The countdown number that was last heard (0 = FIGHT!, INDEX_NONE = none yet). */
	int32 LastCountdownNumber = INDEX_NONE;
	void PlayCountdownSound(float CountdownTime, int32 Seconds);

	/** A destroyed tower whose popup is playing or waiting its turn. */
	struct FFallenTower
	{
		ETeam Team = ETeam::Neutral;
		int32 TowersLeft = 0;
		/** World time its popup started (negative = not yet). */
		float ShownAt = -1.f;
	};

	/** Oldest first; only the first one is on screen. */
	TArray<FFallenTower> FallenTowers;

	/** Listens to every tower's OnStructureDestroyed. */
	void OnTowerDestroyed(AStructure* Tower);
	void DrawTowerAnnouncement(const AMobaPlayerController* PC);

	/**
	 * While your hero is dead: the screen darkens and a band in the hero's colour shows their portrait, YOU DIED
	 * and the seconds left. The ring around the portrait fills up until the hero is back. Uses HeroAccentColours.
	 */
	void DrawRespawnScreen(const class AHero* Hero);

	/** Q/W/E/R icons (X/Y/B/RB for the gamepad player) centred at the bottom of this player's screen. */
	void DrawAbilityBar(const class AHero* Hero);

	/** Countdown over an icon on cooldown: dark disc, a ring that empties as it runs out, and the seconds left. */
	void DrawCooldownDial(const class UAbility* Ability, const FVector2D& Centre, float Radius);

	/** What each ability slot showed last frame, to notice the moment a cooldown ends. */
	struct FAbilitySlotState
	{
		TWeakObjectPtr<const class UAbility> Ability;
		bool bWasOnCooldown = false;
		float ReadyAt = -100.f;
	};
	FAbilitySlotState AbilitySlotStates[4];

	/** Y just above the ability bar and its "+" marks: corner panels move here when a narrow (split) screen has no room beside the bar. */
	float GetBottomAboveAbilityBar() const;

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

	/**
	 * Four leaning, corner-cut hero cards (portrait, bold name, the four abilities with their icons);
	 * replaces the rest of the HUD until the match starts. The chosen card grows with a bounce,
	 * a light sweep and a ring burst; the others shrink and dim.
	 */
	void DrawHeroSelect(const AMobaPlayerController* PC);

	/** One hero card. Focus: 0 = not chosen, 1 = chosen (eased). Pop: seconds since it was chosen (negative = not chosen). */
	void DrawHeroCard(const class AHero* Hero, int32 Index, const FVector2D& Centre, const FVector2D& Size,
		float Focus, float Pop, bool bLockedIn, float LockAge);

	/** Text in the hero select font with a shadow; centred on X when bCentreX, otherwise X is its left edge. Y is its vertical centre. */
	void DrawSelectText(const FString& Text, float X, float Y, int32 FontSize, float Scale, const FLinearColor& Colour, bool bCentreX);

	/** A circle filled with a top-to-bottom gradient. */
	void DrawDisc(const FVector2D& Centre, float Radius, const FLinearColor& TopColour, const FLinearColor& BottomColour);

	/** A circle's outline, or the first Fraction of it, clockwise from the top. */
	void DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Colour, float Fraction = 1.f);

	/**
	 * Bottom-right of this player's screen: round level badge with a ring of XP progress, gold and
	 * unspent skill points. A level up bounces the badge, sends out a ring and a light sweep and shows a
	 * caption; new skill points bounce their icon, which keeps glowing until they are spent.
	 */
	void DrawProgressPanel(const class AHero* Hero, const AMobaPlayerState* MobaPlayerState);

	/** What the panel showed last frame, to notice gains (INDEX_NONE = nothing yet). */
	int32 LastShownLevel = INDEX_NONE;
	int32 LastShownSkillPoints = 0;
	int32 LastShownGold = 0;

	/** Gold number on screen; counts toward the real amount. */
	float DisplayedGold = 0.f;

	/** World time each panel animation started, and how many points the last gain was. */
	float LevelUpAt = -100.f;
	float SkillPointsGainedAt = -100.f;
	float GoldGainedAt = -100.f;
	int32 SkillPointsGained = 0;

	/**
	 * Mouse players: moving the mouse over a card highlights it (it pops out), a left click on it locks it in.
	 * Uses the card outlines from the last frame. A cursor that stays still doesn't override the keys.
	 */
	void HandleHeroSelectMouse(AMobaPlayerController* PC);

	/** Player 1's "VS BOT | SPLIT SCREEN" switch under the hero cards (click a side, or press Tab). */
	void DrawSplitScreenSwitch();

	/** Outline of each side of the switch from the last frame, for the mouse: 0 = vs bot, 1 = split-screen. */
	TArray<FVector2D> SplitSwitchShapes[2];

	/** Width and height of Text in the hero select font. */
	FVector2D MeasureSelectText(const FString& Text, int32 FontSize) const;

	/** Each card's outline on screen, from the last frame (for the mouse). */
	TArray<FVector2D> HeroCardShapes[4];

	/** Mouse position last frame, in this player's screen space; a hover only selects once the mouse moves. */
	FVector2D LastHeroSelectMouse = FVector2D(-1.f, -1.f);

	/** Hero select font, loaded from HeroSelectFont on first use. */
	UPROPERTY(Transient)
	TObjectPtr<UFont> LoadedHeroSelectFont;

	/** Selection animation state: eased focus of each card, which card was chosen last and when (real seconds). */
	float HeroCardFocus[4] = { 0.f, 0.f, 0.f, 0.f };
	int32 LastSelectedHeroIndex = INDEX_NONE;
	float HeroSelectedAt = 0.f;
	bool bWasLockedIn = false;
	float LockedInAt = 0.f;
	float LastHeroSelectTime = -1.f;

	/** When hero select appeared (real seconds; negative = not yet). The cards slide in from then on. */
	float HeroSelectOpenedAt = -1.f;

	/** 0-1 entrance of one part of hero select, Delay seconds after it appeared; overshoots a little before settling. */
	float GetHeroSelectEntrance(float Delay) const;

	/** The top bar (once there is a game state to read). */
	void DrawMatchStatus(const AMobaPlayerController* PC);

	/**
	 * Top centre: big countdown, "Next wave: N" under it, and one diamond per structure
	 * on each side (your team left, enemy right): small ones for towers, a big outlined
	 * one for the core, faded once destroyed.
	 */
	void DrawTopBar(const AMobaPlayerController* PC, const class AMobaGameState* MobaGameState);

	/** One team's diamonds, from the countdown's edge outward (Direction -1 = left, +1 = right). */
	void DrawStructureDiamonds(ETeam Team, float StartX, float Direction, float CentreY, const FLinearColor& Colour);

	/** The outline of a diamond, Thickness pixels wide. */
	void DrawDiamondOutline(float CentreX, float CentreY, float Radius, float Thickness, const FLinearColor& Colour);

	/** Width and height of Text in the bold bar font at FontSize. */
	FVector2D MeasureBoldText(const FString& Text, int32 FontSize) const;

	/** Draws Text in the bold bar font with a shadow; (X, Y) is its top-left corner. */
	void DrawBoldText(const FString& Text, float X, float Y, int32 FontSize, const FLinearColor& Colour);

	/** The level's minion spawner (for the next-wave time), found on first use. */
	TWeakObjectPtr<class AMinionWaveSpawner> WaveSpawner;
};
