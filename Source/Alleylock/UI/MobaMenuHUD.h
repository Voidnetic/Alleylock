#pragma once

#include "CoreMinimal.h"
#include "UI/MobaPrototypeHUD.h"
#include "Fonts/SlateFontInfo.h"
#include "MobaMenuHUD.generated.h"

class UFont;

class AHero;
class UAbility;

/** Look of a lobby button (see AMobaMenuHUD::DrawButton). */
enum class EMenuButtonStyle : uint8
{
	Primary,   // dark teal with a gold frame and pointed ends (PLAY, CONFIRM, LOCK IN)
	Secondary, // navy with a thin gold frame
	Danger     // dark red with a gold frame (PLAY AGAIN)
};

/**
 * The finished-looking screens around a match, styled like a MOBA game
 * client (dark navy panels, gold frames):
 *
 *   Lobby         top bar (PLAY, HOME, HEROES, HOW TO PLAY, controls, quit)
 *                 and four pages: Home (title + hero spotlight), Play (mode
 *                 cards + CONFIRM), Heroes (every hero's kit), How to Play.
 *   Hero select   hero tiles, the real hero model in the middle (filmed by
 *                 AHeroShowcaseCamera), and a panel with the hero's name,
 *                 title, background, stat bars, passive and four abilities.
 *   Result        a gold VICTORY / DEFEAT banner, match stats, and PLAY
 *                 AGAIN / MAIN MENU buttons.
 *
 * Everything is drawn in code (no textures besides the ability icons), and
 * every button can be clicked or reached with the keyboard / gamepad.
 * The in-match HUD is still AMobaPrototypeHUD's.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Overrides the three virtual screen
 * functions of AMobaPrototypeHUD; the base DrawHUD() calls them without
 * knowing this class exists.
 */
UCLASS()
class ALLEYLOCK_API AMobaMenuHUD : public AMobaPrototypeHUD
{
	GENERATED_BODY()

public:
	AMobaMenuHUD();

	/**
	 * Font for every label. Must be a "Runtime" font with Regular / Bold / Italic /
	 * Light typefaces (Unreal's Roboto, the default, has them); an imported font
	 * asset can be set here to restyle the whole menu.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Text")
	TObjectPtr<UFont> TextFont;

	// ---- Colours (sRGB, like a colour picker) ----

	/** Darkest background (panels fade into it). */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor Navy = FLinearColor(FColor(1, 10, 19));

	/** Lighter background for cards and bars. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor NavyLight = FLinearColor(FColor(16, 30, 52));

	/** Frames, headings, highlights. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor Gold = FLinearColor(FColor(200, 170, 110));

	/** Titles and text on hovered buttons. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor GoldBright = FLinearColor(FColor(240, 230, 210));

	/** Quiet frames. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor GoldDark = FLinearColor(FColor(120, 90, 40));

	/** Small highlights: captions, cooldowns, "locked in". */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor Teal = FLinearColor(FColor(10, 200, 185));

	/** Body text. */
	UPROPERTY(EditDefaultsOnly, Category = "HUD|Menu Colours")
	FLinearColor TextGrey = FLinearColor(FColor(196, 190, 176));

protected:
	virtual void DrawMainMenu(AMobaPlayerController* PC) override;
	virtual void DrawHeroSelect(AMobaPlayerController* PC) override;
	virtual void DrawMatchResult(AMobaPlayerController* PC, ETeam WinningTeam) override;

private:
	// ---- Lobby pages ----
	void DrawTopBar(AMobaPlayerController* PC, float BarHeight);
	void DrawHomePage(AMobaPlayerController* PC, float Top);
	void DrawPlayPage(AMobaPlayerController* PC, float Top);
	void DrawHeroesPage(AMobaPlayerController* PC, float Top);
	void DrawHowToPlayPage(AMobaPlayerController* PC, float Top);
	void DrawModeCard(AMobaPlayerController* PC, float X, float Y, float Width, float Height, EMatchMode Mode);

	// ---- Hero pieces (Heroes page and hero select) ----

	/** The four hero tiles, in a column or a row. Returns the far edge (bottom of a column, right of a row). */
	float DrawHeroTiles(AMobaPlayerController* PC, float X, float Y, float TileSize, bool bColumn);

	/** One tile: the hero's ultimate icon (or initial), name band and frame. */
	void DrawHeroTile(const AHero* Hero, float X, float Y, float Size, bool bSelected, bool bHovered, bool bLocked);

	/** Name, title, background, stat bars, passive and abilities, stacked from Top down to Bottom. */
	void DrawHeroDetails(const AMobaPlayerController* PC, const AHero* Hero, float X, float Top, float Width, float Bottom, bool bCompact);

	/** One ability: icon with its key, name, cooldown / mana and description. Returns its height. */
	float DrawAbilityRow(const UAbility* Ability, const FString& Key, float X, float Y, float Width, bool bCompact);

	/** The hero's name, huge and faint, behind the model. */
	void DrawGhostName(const AHero* Hero, float CentreX, float CentreY);

	/** Hero of class Index (0 Tank, 1 Fighter, 2 Mage, 3 Assassin) as set in the game mode, or null. */
	const AHero* GetHeroDefaults(int32 Index) const;

	/** Q W E R, Q E R F or X Y B RB, matching this player's controls. */
	static FString GetAbilityKey(const AMobaPlayerController* PC, int32 Slot);

	// ---- Drawing helpers ----

	/** Unreal's default font (Roboto) at Size, scaled with the screen. Typefaces: Regular, Bold, Italic, Light, Black. */
	FSlateFontInfo MenuFont(float Size, FName Typeface = TEXT("Regular")) const;
	FVector2D MeasureText(const FString& Text, const FSlateFontInfo& Font);

	/**
	 * Slate fonts don't show on the HUD canvas, so text is drawn with a UFont.
	 * Returns TextFont set to the typeface Font asks for, and whether that
	 * typeface really exists (if not, bold is faked by drawing twice).
	 */
	UFont* GetCanvasFont(const FSlateFontInfo& Font, bool& bOutHasTypeface);
	float GetTextScale(UFont* CanvasFont, const FSlateFontInfo& Font);

	/** How far apart the two copies of faked bold text are drawn (0 = drawn once). */
	float GetBoldOffset(const FSlateFontInfo& Font, bool bHasTypeface) const;
	void DrawLabel(const FString& Text, float X, float Y, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bShadow = false);
	void DrawLabelCentred(const FString& Text, float CentreX, float Y, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bShadow = false);

	/** Word-wrapped text. Returns the height used. With bDraw false it only measures. */
	float DrawWrapped(const FString& Text, float X, float Y, float MaxWidth, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bCentred = false, bool bDraw = true);

	/** A rectangle that fades from one colour to another (top to bottom, or left to right). */
	void DrawGradient(float X, float Y, float Width, float Height, const FLinearColor& From, const FLinearColor& To, bool bLeftToRight);

	/** An outline, Thickness pixels wide, drawn inside the rectangle. */
	void DrawFrame(float X, float Y, float Width, float Height, const FLinearColor& Colour, float Thickness);

	void DrawTriangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Colour);

	/** A box with pointed left and right ends (the PLAY / LOCK IN shape). */
	void DrawPointedBox(float X, float Y, float Width, float Height, const FLinearColor& Top, const FLinearColor& Bottom, const FLinearColor& Edge, float EdgeThickness);

	/** A clickable button. Returns true while the mouse is over it. */
	bool DrawButton(float X, float Y, float Width, float Height, const FString& Label, EMenuButton Button, EMenuButtonStyle Style, bool bActive = false, bool bEnabled = true);

	/** A thin gold line with a small diamond in the middle. */
	void DrawDivider(float X, float Y, float Width);

	/** Copies of TextFont, one per typeface (Bold, Italic...), made the first time each is used. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UFont>> TypefaceFonts;

	/** Pixels per "design pixel" (the screens are designed for 1920 x 1080). */
	float UIScale = 1.f;

	/** True on half of a split screen (taller than wide): pages stack instead of sitting side by side. */
	bool bNarrow = false;

	/** Sets UIScale and bNarrow for this player's part of the screen. */
	void UpdateLayout(float WideDesignWidth);
	float Px(float DesignPixels) const { return DesignPixels * UIScale; }
};
