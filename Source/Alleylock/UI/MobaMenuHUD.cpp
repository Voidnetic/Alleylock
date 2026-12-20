#include "UI/MobaMenuHUD.h"
#include "Abilities/Ability.h"
#include "CanvasItem.h"
#include "Characters/Hero.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Fonts/CompositeFont.h"
#include "Engine/Texture2D.h"
#include "Game/MobaGameMode.h"
#include "Game/MobaGameState.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "RenderUtils.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor BlueTeam(FColor(70, 150, 255));
	const FLinearColor RedTeam(FColor(235, 75, 60));

	FLinearColor WithAlpha(FLinearColor Colour, float Alpha)
	{
		Colour.A = Alpha;
		return Colour;
	}

	EMenuButton HeroButton(int32 Index)
	{
		return static_cast<EMenuButton>(static_cast<int32>(EMenuButton::Hero1) + Index);
	}

	FString UpperName(const AHero* Hero)
	{
		return Hero ? UEnum::GetDisplayValueAsText(Hero->GetHeroClass()).ToString().ToUpper() : FString();
	}
}

AMobaMenuHUD::AMobaMenuHUD()
{
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	TextFont = Roboto.Object;
}

void AMobaMenuHUD::UpdateLayout(float WideDesignWidth)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	bNarrow = W / H < 1.3f; // half of a side-by-side split screen
	// Narrow: designed for 1000 px wide (a 1080p half is 960), so text keeps its size.
	UIScale = FMath::Clamp(FMath::Min(H / 1080.f, W / (bNarrow ? 1000.f : WideDesignWidth)), 0.5f, 2.5f);
}

// ================================================================ Lobby

void AMobaMenuHUD::DrawMainMenu(AMobaPlayerController* PC)
{
	UpdateLayout(1450.f);
	const float BarHeight = Px(64.f);

	// Player 2's half (left over from a split-screen match) only waits.
	if (!PC->CanUseMainMenu())
	{
		PC->SetShowcaseScreenPosition(FVector2D(0.f, 0.1f));
		DrawGradient(0.f, Canvas->ClipY * 0.55f, Canvas->ClipX, Canvas->ClipY * 0.45f, WithAlpha(Navy, 0.f), WithAlpha(Navy, 0.9f), false);
		DrawLabelCentred(TEXT("ALLEYLOCK"), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.72f, MenuFont(56.f, TEXT("Black")), GoldBright, true);
		DrawLabelCentred(TEXT("Player 1 is choosing a mode..."), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.72f + Px(80.f), MenuFont(18.f), TextGrey);
		return;
	}

	switch (PC->GetMenuPage())
	{
	case EMenuPage::Home:      DrawHomePage(PC, BarHeight); break;
	case EMenuPage::Play:      DrawPlayPage(PC, BarHeight); break;
	case EMenuPage::Heroes:    DrawHeroesPage(PC, BarHeight); break;
	case EMenuPage::HowToPlay: DrawHowToPlayPage(PC, BarHeight); break;
	}
	DrawTopBar(PC, BarHeight); // last, so it sits on top of the pages
}

void AMobaMenuHUD::DrawTopBar(AMobaPlayerController* PC, float BarHeight)
{
	const float W = Canvas->ClipX;
	DrawGradient(0.f, 0.f, W, BarHeight, WithAlpha(Navy, 0.97f), WithAlpha(NavyLight, 0.94f), false);
	DrawRect(GoldDark, 0.f, BarHeight - 1.f, W, 1.f);

	const bool bOnHome = PC->GetMenuPage() == EMenuPage::Home;
	const EMenuButton Focused = PC->GetFocusedMenuButton();

	// Logo (left out on half a split screen, where the bar is short of room)
	float X = Px(bNarrow ? 16.f : 28.f);
	if (!bNarrow)
	{
		const FSlateFontInfo LogoFont = MenuFont(22.f, TEXT("Black"));
		const FVector2D LogoSize = MeasureText(TEXT("ALLEYLOCK"), LogoFont);
		DrawLabel(TEXT("ALLEYLOCK"), X, (BarHeight - LogoSize.Y) * 0.5f, LogoFont, GoldBright);
		X += LogoSize.X + Px(28.f);
	}

	// PLAY
	const float PlayWidth = Px(bNarrow ? 120.f : 150.f);
	const float PlayHeight = Px(40.f);
	DrawButton(X, (BarHeight - PlayHeight) * 0.5f, PlayWidth, PlayHeight, TEXT("PLAY"), EMenuButton::TabPlay, EMenuButtonStyle::Primary,
		PC->GetMenuPage() == EMenuPage::Play || (bOnHome && Focused == EMenuButton::TabPlay));
	X += PlayWidth + Px(bNarrow ? 22.f : 36.f);

	// Page tabs: text with a gold line under the open page.
	struct FTab
	{
		const TCHAR* Label;
		EMenuButton Button;
		EMenuPage Page;
	};
	const FTab Tabs[] =
	{
		{ TEXT("HOME"), EMenuButton::TabHome, EMenuPage::Home },
		{ TEXT("HEROES"), EMenuButton::TabHeroes, EMenuPage::Heroes },
		{ TEXT("HOW TO PLAY"), EMenuButton::TabHowToPlay, EMenuPage::HowToPlay },
	};
	const FSlateFontInfo TabFont = MenuFont(15.f, TEXT("Bold"));
	for (const FTab& Tab : Tabs)
	{
		const FVector2D Size = MeasureText(Tab.Label, TabFont);
		const float Pad = Px(bNarrow ? 9.f : 14.f);
		const bool bHovered = AddMenuButton(X - Pad, 0.f, Size.X + Pad * 2.f, BarHeight, Tab.Button);
		const bool bOpen = PC->GetMenuPage() == Tab.Page;
		const bool bFocused = bOnHome && Focused == Tab.Button;
		DrawLabel(Tab.Label, X, (BarHeight - Size.Y) * 0.5f, TabFont, bOpen || bHovered ? GoldBright : (bFocused ? Gold : TextGrey));
		if (bOpen || bFocused)
		{
			DrawRect(bOpen ? Gold : Teal, X - Pad * 0.5f, BarHeight - Px(3.f), Size.X + Pad, Px(3.f));
		}
		X += Size.X + Pad * 2.f + Px(bNarrow ? 2.f : 8.f);
	}

	// Right side: controls switch and quit.
	const float SmallHeight = Px(34.f);
	const float SmallY = (BarHeight - SmallHeight) * 0.5f;
	const float QuitWidth = Px(bNarrow ? 70.f : 90.f);
	const float QuitX = W - Px(bNarrow ? 12.f : 24.f) - QuitWidth;
	DrawButton(QuitX, SmallY, QuitWidth, SmallHeight, TEXT("QUIT"), EMenuButton::Quit, EMenuButtonStyle::Secondary,
		bOnHome && Focused == EMenuButton::Quit);

	const FString ControlsLabel = bNarrow
		? (PC->IsUsingAlternateControls() ? TEXT("3RD PERSON") : TEXT("TOP-DOWN"))
		: (PC->IsUsingAlternateControls() ? TEXT("CONTROLS: THIRD-PERSON") : TEXT("CONTROLS: TOP-DOWN"));
	const float ControlsWidth = MeasureText(ControlsLabel, MenuFont(13.f, TEXT("Bold"))).X + Px(bNarrow ? 20.f : 36.f);
	DrawButton(QuitX - Px(bNarrow ? 8.f : 12.f) - ControlsWidth, SmallY, ControlsWidth, SmallHeight, ControlsLabel, EMenuButton::ToggleControls,
		EMenuButtonStyle::Secondary, bOnHome && Focused == EMenuButton::ToggleControls);
}

void AMobaMenuHUD::DrawHomePage(AMobaPlayerController* PC, float Top)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// The hero stands on the right; the left fades to dark for the text.
	PC->SetShowcaseScreenPosition(FVector2D(bNarrow ? 0.5f : 0.36f, 0.08f));
	DrawGradient(0.f, Top, W * (bNarrow ? 0.75f : 0.62f), H - Top, WithAlpha(Navy, 0.93f), WithAlpha(Navy, 0.f), true);
	DrawGradient(0.f, H * 0.7f, W, H * 0.3f, WithAlpha(Navy, 0.f), WithAlpha(Navy, 0.85f), false);

	const float X = Px(bNarrow ? 40.f : 80.f);
	const float TextWidth = bNarrow ? W * 0.52f - X : Px(560.f);
	float Y = Top + H * 0.09f;

	DrawLabel(TEXT("A 1V1 ALLEY BRAWLER"), X, Y, MenuFont(15.f, TEXT("Bold")), Teal);
	Y += Px(26.f);
	const FSlateFontInfo TitleFont = MenuFont(bNarrow ? 60.f : 92.f, TEXT("Black"));
	DrawLabel(TEXT("ALLEYLOCK"), X, Y, TitleFont, GoldBright, true);
	Y += MeasureText(TEXT("ALLEYLOCK"), TitleFont).Y + Px(4.f);
	DrawRect(Gold, X, Y, Px(120.f), Px(3.f));
	Y += Px(18.f);
	Y += DrawWrapped(TEXT("Two heroes, one alley, one core each. Push through the towers and break theirs first."),
		X, Y, TextWidth, MenuFont(18.f), TextGrey);
	Y += Px(30.f);

	DrawButton(X, Y, Px(260.f), Px(58.f), TEXT("PLAY NOW"), EMenuButton::TabPlay, EMenuButtonStyle::Primary,
		PC->GetFocusedMenuButton() == EMenuButton::TabPlay);

	// Hero spotlight, low on the left.
	const AHero* Hero = GetHeroDefaults(PC->GetSelectedHeroIndex());
	if (Hero)
	{
		float SpotY = H * 0.6f;
		DrawLabel(TEXT("HERO SPOTLIGHT"), X, SpotY, MenuFont(13.f, TEXT("Bold")), Gold);
		DrawRect(GoldDark, X + Px(150.f), SpotY + Px(9.f), Px(220.f), 1.f);
		SpotY += Px(24.f);
		const FSlateFontInfo NameFont = MenuFont(bNarrow ? 36.f : 46.f, TEXT("Black"));
		DrawLabel(UpperName(Hero), X, SpotY, NameFont, GoldBright, true);
		SpotY += MeasureText(TEXT("A"), NameFont).Y;
		DrawLabel(Hero->GetHeroTitle().ToString(), X, SpotY, MenuFont(19.f, TEXT("Italic")), Hero->GetThemeColour());
		SpotY += Px(32.f);
		SpotY += DrawWrapped(Hero->GetHeroLore().ToString(), X, SpotY, bNarrow ? TextWidth : Px(520.f), MenuFont(15.f), TextGrey);
		SpotY += Px(18.f);

		// One diamond per hero: the current one bright; click to jump to it.
		float DotX = X + Px(8.f);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const bool bHovered = AddMenuButton(DotX - Px(10.f), SpotY - Px(10.f), Px(20.f), Px(20.f), HeroButton(Index));
			const bool bCurrent = Index == PC->GetSelectedHeroIndex();
			DrawDiamond(DotX, SpotY, Px(bCurrent ? 7.f : 5.f), bCurrent ? Gold : (bHovered ? GoldBright : WithAlpha(TextGrey, 0.5f)));
			DotX += Px(26.f);
		}
		DrawButton(DotX + Px(16.f), SpotY - Px(17.f), Px(170.f), Px(34.f), TEXT("VIEW HEROES"), EMenuButton::TabHeroes,
			EMenuButtonStyle::Secondary, PC->GetFocusedMenuButton() == EMenuButton::TabHeroes);
	}

	if (bNarrow)
	{
		return; // no room for the players panel and footer on half a split screen
	}

	// Local players, top right.
	const float PanelWidth = Px(250.f);
	const float PanelX = W - PanelWidth - Px(24.f);
	float PanelY = Top + Px(24.f);
	DrawRect(WithAlpha(Navy, 0.8f), PanelX, PanelY, PanelWidth, Px(140.f));
	DrawFrame(PanelX, PanelY, PanelWidth, Px(140.f), GoldDark, 1.f);
	DrawLabel(TEXT("LOCAL PLAYERS"), PanelX + Px(16.f), PanelY + Px(12.f), MenuFont(12.f, TEXT("Bold")), Gold);
	PanelY += Px(42.f);
	struct FSeat
	{
		const TCHAR* Name;
		const TCHAR* Device;
		FLinearColor Colour;
	};
	const FSeat Seats[] =
	{
		{ TEXT("PLAYER 1"), TEXT("Keyboard + mouse, Blue side"), BlueTeam },
		{ TEXT("PLAYER 2"), TEXT("Gamepad or the bot, Red side"), RedTeam },
	};
	for (const FSeat& Seat : Seats)
	{
		DrawDiamond(PanelX + Px(24.f), PanelY + Px(10.f), Px(6.f), Seat.Colour);
		DrawLabel(Seat.Name, PanelX + Px(40.f), PanelY, MenuFont(14.f, TEXT("Bold")), GoldBright);
		DrawLabel(Seat.Device, PanelX + Px(40.f), PanelY + Px(20.f), MenuFont(12.f), TextGrey);
		PanelY += Px(46.f);
	}

	DrawLabel(TEXT("OOP final project  |  Hassan & Rayyan  |  Unreal Engine 5"), X, H - Px(40.f), MenuFont(12.f), WithAlpha(TextGrey, 0.7f));
	DrawLabel(TEXT("Up/Down or 1-5: choose     Enter: open     Mouse: click"), W - Px(430.f), H - Px(40.f), MenuFont(12.f), WithAlpha(TextGrey, 0.7f));
}

void AMobaMenuHUD::DrawPlayPage(AMobaPlayerController* PC, float Top)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	PC->SetShowcaseScreenPosition(FVector2D(bNarrow ? 0.62f : 0.55f, 0.08f));
	DrawGradient(0.f, Top, W * (bNarrow ? 1.f : 0.8f), H - Top, WithAlpha(Navy, 0.95f), WithAlpha(Navy, bNarrow ? 0.6f : 0.35f), true);

	const float X = Px(bNarrow ? 40.f : 80.f);
	float Y = Top + Px(44.f);
	DrawLabel(TEXT("CHOOSE A MODE"), X, Y, MenuFont(30.f, TEXT("Bold")), GoldBright);
	Y += Px(46.f);
	Y += DrawWrapped(TEXT("Both modes are played on this computer, on one alley, to the first core."), X, Y, W - X * 2.f, MenuFont(15.f), TextGrey);
	Y += Px(30.f);

	const float CardWidth = FMath::Min(Px(320.f), (W - X * 2.f - Px(32.f)) * 0.5f);
	const float CardHeight = FMath::Min(Px(420.f), H - Y - Px(150.f));
	const float Gap = Px(32.f);
	DrawModeCard(PC, X, Y, CardWidth, CardHeight, EMatchMode::VsBot);
	DrawModeCard(PC, X + CardWidth + Gap, Y, CardWidth, CardHeight, EMatchMode::TwoPlayers);

	// CANCEL / CONFIRM under the cards, right-aligned with them.
	const float RowY = Y + CardHeight + Px(36.f);
	const float RightEdge = X + CardWidth * 2.f + Gap;
	const float ConfirmWidth = Px(210.f);
	const float ButtonHeight = Px(50.f);
	DrawButton(RightEdge - ConfirmWidth, RowY, ConfirmWidth, ButtonHeight, TEXT("CONFIRM"), EMenuButton::Confirm, EMenuButtonStyle::Primary, true);
	DrawButton(RightEdge - ConfirmWidth - Px(16.f) - Px(150.f), RowY, Px(150.f), ButtonHeight, TEXT("CANCEL"), EMenuButton::Back, EMenuButtonStyle::Secondary);
	const float HelpY = bNarrow ? RowY + ButtonHeight + Px(18.f) : RowY + Px(14.f);
	DrawLabel(TEXT("Up/Down or 1-2: choose     Enter: confirm     Backspace: back"), X, HelpY, MenuFont(13.f), WithAlpha(TextGrey, 0.8f));
}

void AMobaMenuHUD::DrawModeCard(AMobaPlayerController* PC, float X, float Y, float Width, float Height, EMatchMode Mode)
{
	const bool bVsBot = Mode == EMatchMode::VsBot;
	const bool bSelected = PC->GetSelectedMode() == Mode;
	const bool bHovered = AddMenuButton(X, Y, Width, Height, bVsBot ? EMenuButton::ModeVsBot : EMenuButton::ModeTwoPlayers);

	if (bSelected)
	{
		DrawFrame(X - Px(5.f), Y - Px(5.f), Width + Px(10.f), Height + Px(10.f), WithAlpha(Gold, 0.3f), Px(3.f)); // glow
	}
	DrawGradient(X, Y, Width, Height, WithAlpha(NavyLight, 0.96f), WithAlpha(Navy, 0.96f), false);
	DrawFrame(X, Y, Width, Height, bSelected ? Gold : (bHovered ? GoldBright : GoldDark), bSelected ? Px(2.f) : 1.f);

	// Emblem: a gold diamond with a short label inside.
	const float CentreX = X + Width * 0.5f;
	const float EmblemY = Y + Px(92.f);
	DrawDiamond(CentreX, EmblemY, Px(58.f), bSelected ? Gold : GoldDark);
	DrawDiamond(CentreX, EmblemY, Px(52.f), Navy);
	DrawDiamond(CentreX, EmblemY, Px(40.f), WithAlpha(bVsBot ? RedTeam : BlueTeam, 0.35f));
	const FSlateFontInfo EmblemFont = MenuFont(26.f, TEXT("Black"));
	const FString EmblemText = bVsBot ? TEXT("AI") : TEXT("2P");
	DrawLabelCentred(EmblemText, CentreX, EmblemY - MeasureText(EmblemText, EmblemFont).Y * 0.5f, EmblemFont, GoldBright);

	float TextY = Y + Px(176.f);
	DrawLabelCentred(bVsBot ? TEXT("VS BOT") : TEXT("TWO PLAYERS"), CentreX, TextY, MenuFont(28.f, TEXT("Black")), GoldBright);
	TextY += Px(44.f);
	DrawLabelCentred(bVsBot ? TEXT("1 PLAYER  |  KEYBOARD + MOUSE") : TEXT("SPLIT-SCREEN  |  P2 ON GAMEPAD"), CentreX, TextY,
		MenuFont(12.f, TEXT("Bold")), Teal);
	TextY += Px(30.f);
	DrawWrapped(bVsBot
		? TEXT("Face the bot on a single alley. It pushes the lane, fights, shops and runs home to heal, just like a player.")
		: TEXT("Share the screen with a friend. Player 2 plays with the first gamepad on the Red side."),
		X + Px(24.f), TextY, Width - Px(48.f), MenuFont(14.f), TextGrey, true);

	if (bSelected)
	{
		DrawLabelCentred(TEXT("SELECTED"), CentreX, Y + Height - Px(36.f), MenuFont(13.f, TEXT("Bold")), Gold);
	}
}

void AMobaMenuHUD::DrawHeroesPage(AMobaPlayerController* PC, float Top)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const AHero* Hero = GetHeroDefaults(PC->GetSelectedHeroIndex());

	if (bNarrow)
	{
		// Half a split screen: tiles in a row on top, the hero on the left, details on the right.
		const float TileSize = Px(78.f);
		const float RowWidth = TileSize * 4.f + Px(12.f) * 3.f;
		const float RowX = (W - RowWidth) * 0.5f;
		const float RowY = Top + Px(46.f);
		const float PanelX = W * 0.47f;
		const float HeroCentreX = W * 0.23f;
		PC->SetShowcaseScreenPosition(FVector2D(HeroCentreX / W * 2.f - 1.f, 0.14f));

		DrawGradient(0.f, Top, W, Px(170.f), WithAlpha(Navy, 0.9f), WithAlpha(Navy, 0.f), false);
		DrawGradient(PanelX - W * 0.08f, Top, W - PanelX + W * 0.08f, H - Top, WithAlpha(Navy, 0.f), WithAlpha(Navy, 0.94f), true);
		DrawGhostName(Hero, HeroCentreX, H * 0.5f);

		DrawLabelCentred(TEXT("HEROES"), W * 0.5f, Top + Px(16.f), MenuFont(13.f, TEXT("Bold")), Gold);
		DrawHeroTiles(PC, RowX, RowY, TileSize, false);
		DrawHeroDetails(PC, Hero, PanelX, RowY + TileSize + Px(36.f), W * 0.5f, H - Px(24.f), true);
		DrawButton(HeroCentreX - Px(75.f), H - Px(90.f), Px(150.f), Px(46.f), TEXT("BACK"), EMenuButton::Back, EMenuButtonStyle::Secondary);
		return;
	}

	// Tiles on the left, the hero in the middle, its details on the right.
	const float TileSize = Px(92.f);
	const float TilesX = Px(48.f);
	const float PanelX = W * 0.58f;
	const float HeroCentreX = (TilesX + TileSize + PanelX) * 0.5f;
	PC->SetShowcaseScreenPosition(FVector2D(HeroCentreX / W * 2.f - 1.f, 0.06f));

	DrawGradient(W * 0.48f, Top, W * 0.52f, H - Top, WithAlpha(Navy, 0.f), WithAlpha(Navy, 0.94f), true);
	DrawGradient(0.f, Top, Px(260.f), H - Top, WithAlpha(Navy, 0.85f), WithAlpha(Navy, 0.f), true);

	DrawGhostName(Hero, HeroCentreX, H * 0.42f);

	DrawLabel(TEXT("HEROES"), TilesX, Top + Px(28.f), MenuFont(13.f, TEXT("Bold")), Gold);
	DrawHeroTiles(PC, TilesX, Top + Px(56.f), TileSize, true);

	DrawHeroDetails(PC, Hero, PanelX, Top + Px(40.f), W * 0.38f, H - Px(30.f), false);

	DrawButton(TilesX, H - Px(80.f), Px(150.f), Px(46.f), TEXT("BACK"), EMenuButton::Back, EMenuButtonStyle::Secondary);
}

void AMobaMenuHUD::DrawHowToPlayPage(AMobaPlayerController* PC, float Top)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	PC->SetShowcaseScreenPosition(FVector2D(0.6f, 0.08f));
	DrawGradient(0.f, Top, W * (bNarrow ? 1.f : 0.85f), H - Top, WithAlpha(Navy, 0.95f), WithAlpha(Navy, bNarrow ? 0.75f : 0.4f), true);

	struct FHelpLine
	{
		const TCHAR* Text;
		bool bHeading;
	};
	static const FHelpLine Lines[] =
	{
		{ TEXT("GOAL"), true },
		{ TEXT("Destroy the enemy core at the far end of the alley. Its towers must fall first, front to back."), false },
		{ TEXT("Kills and minions give gold and XP. Standing in your base heals you once you are out of combat."), false },
		{ TEXT("TOP-DOWN  (keyboard + mouse)"), true },
		{ TEXT("Right click: move     Left click or A: attack     Q W E R: abilities     Mouse wheel: zoom"), false },
		{ TEXT("THIRD-PERSON  (keyboard + mouse)"), true },
		{ TEXT("W A S D: move     Mouse: look     Left click: attack     Q E R F: abilities"), false },
		{ TEXT("GAMEPAD  (Player 2)"), true },
		{ TEXT("Left stick: move     A or RT: attack     X Y B: abilities     RB: ultimate"), false },
		{ TEXT("ABILITIES"), true },
		{ TEXT("Hold the key to aim, let go to cast. Ctrl (gamepad LB) + key: learn or upgrade it."), false },
		{ TEXT("One skill point per level. The ultimate unlocks at level 6; the max level is 18."), false },
		{ TEXT("SHOP"), true },
		{ TEXT("B (gamepad View) opens it in your base or while dead. 1-6 buy, Backspace sells."), false },
	};

	const float X = Px(bNarrow ? 40.f : 80.f);
	const float WrapWidth = FMath::Min(Px(900.f), W - X - Px(56.f));
	float Y = Top + Px(44.f);
	DrawLabel(TEXT("HOW TO PLAY"), X, Y, MenuFont(30.f, TEXT("Bold")), GoldBright);
	Y += Px(60.f);
	for (const FHelpLine& Line : Lines)
	{
		if (Line.bHeading)
		{
			Y += Px(10.f);
			DrawLabel(Line.Text, X, Y, MenuFont(13.f, TEXT("Bold")), Gold);
			Y += Px(26.f);
		}
		else
		{
			Y += DrawWrapped(Line.Text, X + Px(16.f), Y, WrapWidth, MenuFont(15.f), GoldBright) + Px(6.f);
		}
	}
	DrawButton(X, FMath::Max(Y + Px(24.f), H - Px(110.f)), Px(150.f), Px(46.f), TEXT("BACK"), EMenuButton::Back, EMenuButtonStyle::Secondary, true);
}

// ================================================================ Hero select

void AMobaMenuHUD::DrawHeroSelect(AMobaPlayerController* PC)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	UpdateLayout(1000.f);

	const int32 PlayerIndex = PC->GetLocalPlayerIndex();
	const ETeam Team = AMobaGameMode::GetTeamForPlayerIndex(PlayerIndex);
	const AHero* Hero = GetHeroDefaults(PC->GetSelectedHeroIndex());
	const bool bLocked = PC->IsHeroLockedIn();

	// Layout: where the tiles, the hero and the details panel go.
	const float TileSize = bNarrow ? Px(78.f) : Px(96.f);
	const float HeaderHeight = Px(110.f);
	float HeroCentreX = 0.f;
	float PanelX = 0.f;
	float PanelTop = 0.f;
	float PanelWidth = 0.f;
	if (bNarrow)
	{
		PanelX = W * 0.47f;
		PanelWidth = W * 0.5f;
		PanelTop = HeaderHeight + TileSize + Px(60.f);
		HeroCentreX = W * 0.23f;
		PC->SetShowcaseScreenPosition(FVector2D(HeroCentreX / W * 2.f - 1.f, 0.12f));
	}
	else
	{
		PanelX = W * 0.6f;
		PanelWidth = W * 0.37f;
		PanelTop = Px(130.f);
		HeroCentreX = (Px(40.f) + TileSize + PanelX) * 0.5f;
		PC->SetShowcaseScreenPosition(FVector2D(HeroCentreX / W * 2.f - 1.f, 0.04f));
	}

	// Dark edges so the text reads over the level.
	DrawGradient(0.f, 0.f, W, Px(170.f), WithAlpha(Navy, 0.95f), WithAlpha(Navy, 0.f), false);
	DrawGradient(PanelX - W * 0.08f, 0.f, W - PanelX + W * 0.08f, H, WithAlpha(Navy, 0.f), WithAlpha(Navy, 0.94f), true);
	DrawGradient(0.f, H * 0.78f, W, H * 0.22f, WithAlpha(Navy, 0.f), WithAlpha(Navy, 0.85f), false);
	if (!bNarrow)
	{
		DrawGradient(0.f, 0.f, Px(220.f), H, WithAlpha(Navy, 0.8f), WithAlpha(Navy, 0.f), true);
	}

	DrawGhostName(Hero, HeroCentreX, H * 0.42f);

	// Header
	DrawLabelCentred(bLocked ? TEXT("HERO LOCKED IN") : TEXT("CHOOSE YOUR HERO"), W * 0.5f, Px(22.f), MenuFont(bNarrow ? 26.f : 30.f, TEXT("Bold")), GoldBright, true);
	DrawLabelCentred(FString::Printf(TEXT("PLAYER %d  |  %s SIDE"), PlayerIndex + 1, Team == ETeam::Blue ? TEXT("BLUE") : TEXT("RED")),
		W * 0.5f, Px(66.f), MenuFont(14.f, TEXT("Bold")), Team == ETeam::Blue ? BlueTeam : RedTeam);

	// Hero tiles, then the opponent's "?" tile.
	float OpponentX = 0.f;
	float OpponentY = 0.f;
	if (bNarrow)
	{
		const float RowWidth = TileSize * 5.f + Px(12.f) * 4.f + Px(16.f);
		const float RowX = (W - RowWidth) * 0.5f;
		const float RowEnd = DrawHeroTiles(PC, RowX, HeaderHeight, TileSize, false);
		OpponentX = RowEnd + Px(16.f);
		OpponentY = HeaderHeight;
	}
	else
	{
		const float ColumnEnd = DrawHeroTiles(PC, Px(40.f), Px(150.f), TileSize, true);
		OpponentX = Px(40.f);
		OpponentY = ColumnEnd + Px(40.f);
	}

	// Opponent: who they are and whether they have chosen.
	FString OpponentStatus = TEXT("Picks when you lock in");
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && GameMode->GetMatchMode() == EMatchMode::TwoPlayers)
	{
		OpponentStatus = TEXT("Choosing...");
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const AMobaPlayerController* Other = Cast<AMobaPlayerController>(It->Get());
			if (Other && Other != PC && Other->IsHeroLockedIn())
			{
				OpponentStatus = TEXT("Locked in");
			}
		}
	}
	DrawLabel(TEXT("OPPONENT"), OpponentX, OpponentY - Px(20.f), MenuFont(11.f, TEXT("Bold")), Gold);
	DrawGradient(OpponentX, OpponentY, TileSize, TileSize, WithAlpha(NavyLight, 0.9f), WithAlpha(Navy, 0.9f), false);
	DrawFrame(OpponentX, OpponentY, TileSize, TileSize, Team == ETeam::Blue ? WithAlpha(RedTeam, 0.7f) : WithAlpha(BlueTeam, 0.7f), 1.f);
	const FSlateFontInfo QuestionFont = MenuFont(TileSize / UIScale * 0.5f, TEXT("Black"));
	DrawLabelCentred(TEXT("?"), OpponentX + TileSize * 0.5f, OpponentY + (TileSize - MeasureText(TEXT("?"), QuestionFont).Y) * 0.5f, QuestionFont, WithAlpha(GoldBright, 0.6f));
	if (!bNarrow)
	{
		DrawWrapped(OpponentStatus, OpponentX, OpponentY + TileSize + Px(8.f), TileSize + Px(40.f), MenuFont(12.f), TextGrey);
	}

	// Details on the right.
	DrawHeroDetails(PC, Hero, PanelX, PanelTop, PanelWidth, H - Px(24.f), bNarrow);

	// LOCK IN under the hero.
	const float ButtonWidth = bNarrow ? Px(230.f) : Px(280.f);
	const float ButtonHeight = Px(58.f);
	const float ButtonX = HeroCentreX - ButtonWidth * 0.5f;
	const float ButtonY = H - Px(120.f);
	if (bLocked)
	{
		DrawPointedBox(ButtonX, ButtonY, ButtonWidth, ButtonHeight, WithAlpha(Teal, 0.35f), WithAlpha(Navy, 0.9f), Teal, Px(2.f));
		const FSlateFontInfo LockedFont = MenuFont(20.f, TEXT("Bold"));
		DrawLabelCentred(TEXT("LOCKED IN"), HeroCentreX, ButtonY + (ButtonHeight - MeasureText(TEXT("LOCKED IN"), LockedFont).Y) * 0.5f, LockedFont, GoldBright);
		const FString Waiting = GameMode && GameMode->GetMatchMode() == EMatchMode::TwoPlayers
			? TEXT("Waiting for the other player...") : TEXT("Starting...");
		DrawLabelCentred(Waiting, HeroCentreX, ButtonY + ButtonHeight + Px(12.f), MenuFont(14.f), TextGrey);
	}
	else
	{
		DrawButton(ButtonX, ButtonY, ButtonWidth, ButtonHeight, TEXT("LOCK IN"), EMenuButton::LockIn, EMenuButtonStyle::Primary, true);
		const FString Help = PC->UsesGamepad()
			? TEXT("D-pad up/down: choose     A: lock in")
			: TEXT("1-4, Up/Down or click: choose     Enter: lock in");
		DrawLabelCentred(Help, HeroCentreX, ButtonY + ButtonHeight + Px(12.f), MenuFont(13.f), WithAlpha(TextGrey, 0.85f));
	}
}

float AMobaMenuHUD::DrawHeroTiles(AMobaPlayerController* PC, float X, float Y, float TileSize, bool bColumn)
{
	const float Gap = Px(12.f);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const float TileX = bColumn ? X : X + Index * (TileSize + Gap);
		const float TileY = bColumn ? Y + Index * (TileSize + Gap) : Y;
		const bool bLocked = PC->IsHeroLockedIn();
		const bool bHovered = !bLocked && AddMenuButton(TileX, TileY, TileSize, TileSize, HeroButton(Index));
		DrawHeroTile(GetHeroDefaults(Index), TileX, TileY, TileSize, Index == PC->GetSelectedHeroIndex(), bHovered, bLocked);

		// Number key in the corner.
		DrawLabel(FString::FromInt(Index + 1), TileX + Px(5.f), TileY + Px(3.f), MenuFont(11.f, TEXT("Bold")), WithAlpha(GoldBright, 0.7f));
	}
	return bColumn ? Y + 4 * TileSize + 3 * Gap : X + 4 * TileSize + 3 * Gap;
}

void AMobaMenuHUD::DrawHeroTile(const AHero* Hero, float X, float Y, float Size, bool bSelected, bool bHovered, bool bLocked)
{
	if (bSelected)
	{
		DrawFrame(X - Px(4.f), Y - Px(4.f), Size + Px(8.f), Size + Px(8.f), WithAlpha(bLocked ? Teal : Gold, 0.35f), Px(3.f)); // glow
	}
	DrawGradient(X, Y, Size, Size, NavyLight, Navy, false);
	if (!Hero)
	{
		DrawFrame(X, Y, Size, Size, GoldDark, 1.f);
		return;
	}

	// Art: the ultimate's icon (or any ability icon); without one, the hero's initial.
	UTexture2D* Art = nullptr;
	for (int32 Slot = Hero->GetNumAbilities() - 1; Slot >= 0 && !Art; --Slot)
	{
		const UAbility* Ability = Hero->GetAbility(Slot);
		Art = Ability ? Ability->Icon.Get() : nullptr;
	}
	const float Brightness = bSelected ? 1.f : (bHovered ? 0.85f : 0.5f);
	if (Art)
	{
		DrawTexture(Art, X, Y, Size, Size, 0.f, 0.f, 1.f, 1.f, FLinearColor(Brightness, Brightness, Brightness));
	}
	else
	{
		const FString Initial = UpperName(Hero).Left(1);
		const FSlateFontInfo InitialFont = MenuFont(Size / UIScale * 0.5f, TEXT("Black"));
		DrawLabelCentred(Initial, X + Size * 0.5f, Y + Size * 0.12f, InitialFont, WithAlpha(Hero->GetThemeColour(), 0.4f + 0.6f * Brightness));
	}

	// Name band along the bottom.
	const float BandHeight = Size * 0.26f;
	DrawRect(WithAlpha(Navy, 0.8f), X, Y + Size - BandHeight, Size, BandHeight);
	const FSlateFontInfo NameFont = MenuFont(FMath::Min(12.f, Size / UIScale * 0.13f), TEXT("Bold"));
	DrawLabelCentred(UpperName(Hero), X + Size * 0.5f, Y + Size - BandHeight + (BandHeight - MeasureText(TEXT("A"), NameFont).Y) * 0.5f,
		NameFont, bSelected ? GoldBright : TextGrey);

	const FLinearColor FrameColour = bSelected ? (bLocked ? Teal : Gold) : (bHovered ? GoldBright : GoldDark);
	DrawFrame(X, Y, Size, Size, FrameColour, bSelected ? Px(2.f) : 1.f);
}

void AMobaMenuHUD::DrawHeroDetails(const AMobaPlayerController* PC, const AHero* Hero, float X, float Top, float Width, float Bottom, bool bCompact)
{
	if (!Hero)
	{
		return;
	}
	float Y = Top;

	// Role chip: MAGE | RANGED
	const FString RoleChip = FString::Printf(TEXT("%s  |  %s"), *UpperName(Hero), Hero->HasRangedBasicAttack() ? TEXT("RANGED") : TEXT("MELEE"));
	const FSlateFontInfo ChipFont = MenuFont(11.f, TEXT("Bold"));
	const FVector2D ChipSize = MeasureText(RoleChip, ChipFont);
	DrawRect(WithAlpha(Navy, 0.7f), X, Y, ChipSize.X + Px(20.f), ChipSize.Y + Px(8.f));
	DrawFrame(X, Y, ChipSize.X + Px(20.f), ChipSize.Y + Px(8.f), GoldDark, 1.f);
	DrawLabel(RoleChip, X + Px(10.f), Y + Px(4.f), ChipFont, Gold);
	Y += ChipSize.Y + Px(16.f);

	// Name and title
	const FSlateFontInfo NameFont = MenuFont(bCompact ? 40.f : 58.f, TEXT("Black"));
	DrawLabel(UpperName(Hero), X - Px(2.f), Y, NameFont, GoldBright, true);
	Y += MeasureText(TEXT("A"), NameFont).Y - Px(4.f);
	DrawLabel(Hero->GetHeroTitle().ToString(), X, Y, MenuFont(bCompact ? 16.f : 20.f, TEXT("Italic")), Hero->GetThemeColour());
	Y += Px(bCompact ? 28.f : 36.f);

	if (!bCompact)
	{
		Y += DrawWrapped(Hero->GetHeroLore().ToString(), X, Y, Width, MenuFont(14.f), TextGrey) + Px(14.f);
	}
	DrawDivider(X, Y, Width);
	Y += Px(16.f);

	// Stat bars, measured against the best hero in each stat.
	struct FStatRow
	{
		const TCHAR* Label;
		float FStatBlock::* Stat;
	};
	const FStatRow Rows[] =
	{
		{ TEXT("HEALTH"), &FStatBlock::MaxHealth },
		{ TEXT("ATTACK"), &FStatBlock::AttackDamage },
		{ TEXT("POWER"), &FStatBlock::AbilityPower },
		{ TEXT("ARMOR"), &FStatBlock::Armor },
		{ TEXT("SPEED"), &FStatBlock::MoveSpeed },
	};
	const FSlateFontInfo StatFont = MenuFont(11.f, TEXT("Bold"));
	const float LabelWidth = MeasureText(TEXT("HEALTH"), StatFont).X + Px(14.f);
	const float ValueWidth = MeasureText(TEXT("0000"), StatFont).X + Px(12.f);
	const float RowHeight = FMath::Max(Px(bCompact ? 19.f : 22.f), MeasureText(TEXT("A"), StatFont).Y + Px(3.f));
	const float BarWidth = Width - LabelWidth - ValueWidth;
	for (const FStatRow& Row : Rows)
	{
		float Best = 1.f;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			if (const AHero* Other = GetHeroDefaults(Index))
			{
				Best = FMath::Max(Best, Other->GetBaseStats().*Row.Stat);
			}
		}
		const float Value = Hero->GetBaseStats().*Row.Stat;
		const float Fill = FMath::Clamp(Value / Best, 0.05f, 1.f);
		DrawLabel(Row.Label, X, Y, StatFont, TextGrey);
		const float BarY = Y + (RowHeight - Px(7.f)) * 0.5f - Px(1.f);
		DrawRect(WithAlpha(NavyLight, 0.9f), X + LabelWidth, BarY, BarWidth, Px(7.f));
		DrawGradient(X + LabelWidth, BarY, BarWidth * Fill, Px(7.f), WithAlpha(Hero->GetThemeColour(), 0.55f), Hero->GetThemeColour(), true);
		DrawLabel(FString::Printf(TEXT("%.0f"), Value), X + LabelWidth + BarWidth + Px(10.f), Y, StatFont, GoldBright);
		Y += RowHeight;
	}
	Y += Px(8.f);
	DrawDivider(X, Y, Width);
	Y += Px(14.f);

	// Passive: "Name: what it does"
	FString PassiveName;
	FString PassiveText;
	if (!Hero->GetPassiveDescription().ToString().Split(TEXT(":"), &PassiveName, &PassiveText))
	{
		PassiveText = Hero->GetPassiveDescription().ToString();
	}
	DrawDiamond(X + Px(7.f), Y + Px(8.f), Px(6.f), Hero->GetThemeColour());
	const FSlateFontInfo PassiveLabelFont = MenuFont(11.f, TEXT("Bold"));
	const FSlateFontInfo PassiveNameFont = MenuFont(15.f, TEXT("Bold"));
	DrawLabel(TEXT("PASSIVE"), X + Px(22.f), Y + Px(2.f), PassiveLabelFont, Gold);
	if (!PassiveName.IsEmpty())
	{
		DrawLabel(PassiveName, X + Px(22.f) + MeasureText(TEXT("PASSIVE"), PassiveLabelFont).X + Px(10.f), Y - Px(1.f), PassiveNameFont, GoldBright);
	}
	Y += MeasureText(TEXT("A"), PassiveNameFont).Y;
	Y += DrawWrapped(PassiveText.TrimStartAndEnd(), X + Px(22.f), Y, Width - Px(22.f), MenuFont(13.f), TextGrey) + Px(12.f);

	// Abilities
	DrawLabel(TEXT("ABILITIES"), X, Y, MenuFont(11.f, TEXT("Bold")), Gold);
	Y += Px(22.f);
	for (int32 Slot = 0; Slot < FMath::Min(Hero->GetNumAbilities(), 4); ++Slot)
	{
		if (Y + Px(40.f) > Bottom)
		{
			break; // no room left on a small screen
		}
		Y += DrawAbilityRow(Hero->GetAbility(Slot), GetAbilityKey(PC, Slot), X, Y, Width, bCompact) + Px(bCompact ? 8.f : 12.f);
	}
}

float AMobaMenuHUD::DrawAbilityRow(const UAbility* Ability, const FString& Key, float X, float Y, float Width, bool bCompact)
{
	if (!Ability)
	{
		return 0.f;
	}
	const float IconSize = Px(bCompact ? 40.f : 52.f);
	const FLinearColor UltimateColour(FColor(255, 160, 60));

	// Icon (or a dark square with the key), framed; the key in a badge on the corner.
	if (Ability->Icon)
	{
		DrawTexture(Ability->Icon, X, Y, IconSize, IconSize, 0.f, 0.f, 1.f, 1.f);
	}
	else
	{
		DrawGradient(X, Y, IconSize, IconSize, NavyLight, Navy, false);
	}
	DrawFrame(X, Y, IconSize, IconSize, Ability->bIsUltimate ? UltimateColour : GoldDark, 1.f);
	const FSlateFontInfo KeyFont = MenuFont(10.f, TEXT("Bold"));
	const FVector2D KeySize = MeasureText(Key, KeyFont);
	DrawRect(WithAlpha(Navy, 0.9f), X, Y + IconSize - KeySize.Y - Px(2.f), KeySize.X + Px(8.f), KeySize.Y + Px(2.f));
	DrawLabel(Key, X + Px(4.f), Y + IconSize - KeySize.Y - Px(1.f), KeyFont, GoldBright);

	// Name, numbers, description.
	const float TextX = X + IconSize + Px(14.f);
	const float TextWidth = Width - IconSize - Px(14.f);
	float TextY = Y - Px(2.f);
	const FSlateFontInfo NameFont = MenuFont(bCompact ? 14.f : 16.f, TEXT("Bold"));
	const FString Name = Ability->AbilityName.ToString();
	DrawLabel(Name, TextX, TextY, NameFont, GoldBright);
	if (Ability->bIsUltimate)
	{
		DrawLabel(TEXT("ULTIMATE"), TextX + MeasureText(Name, NameFont).X + Px(10.f), TextY + Px(3.f), MenuFont(10.f, TEXT("Bold")), UltimateColour);
	}
	TextY += MeasureText(Name, NameFont).Y;
	const FSlateFontInfo NumbersFont = MenuFont(11.f, TEXT("Bold"));
	DrawLabel(FString::Printf(TEXT("Cooldown %.0fs   |   %.0f mana"), Ability->Cooldown, Ability->ManaCost), TextX, TextY,
		NumbersFont, Teal);
	TextY += MeasureText(TEXT("A"), NumbersFont).Y + Px(1.f);
	if (!Ability->Description.IsEmpty())
	{
		TextY += DrawWrapped(Ability->Description.ToString(), TextX, TextY, TextWidth, MenuFont(bCompact ? 11.5f : 13.f), TextGrey);
	}
	return FMath::Max(IconSize, TextY - Y);
}

void AMobaMenuHUD::DrawGhostName(const AHero* Hero, float CentreX, float CentreY)
{
	if (!Hero)
	{
		return;
	}
	const FString Name = UpperName(Hero);
	const FSlateFontInfo GhostFont = MenuFont(230.f, TEXT("Black"));
	const FVector2D Size = MeasureText(Name, GhostFont);
	DrawLabel(Name, CentreX - Size.X * 0.5f, CentreY - Size.Y * 0.5f, GhostFont, WithAlpha(Hero->GetThemeColour(), 0.07f));
}

const AHero* AMobaMenuHUD::GetHeroDefaults(int32 Index) const
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const TSubclassOf<AHero> HeroClass = GameMode && Index >= 0 && Index < 4
		? GameMode->GetHeroClass(static_cast<EHeroClass>(Index)) : nullptr;
	return HeroClass ? HeroClass->GetDefaultObject<AHero>() : nullptr;
}

FString AMobaMenuHUD::GetAbilityKey(const AMobaPlayerController* PC, int32 Slot)
{
	static const TCHAR* TopDownKeys[] = { TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R") };
	static const TCHAR* ThirdPersonKeys[] = { TEXT("Q"), TEXT("E"), TEXT("R"), TEXT("F") };
	static const TCHAR* GamepadKeys[] = { TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("RB") };
	if (Slot < 0 || Slot > 3)
	{
		return FString();
	}
	if (PC->UsesGamepad())
	{
		return GamepadKeys[Slot];
	}
	return PC->IsUsingAlternateControls() ? ThirdPersonKeys[Slot] : TopDownKeys[Slot];
}

// ================================================================ Result

void AMobaMenuHUD::DrawMatchResult(AMobaPlayerController* PC, ETeam WinningTeam)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	UpdateLayout(1100.f);

	const bool bWon = AMobaGameMode::GetTeamForPlayerIndex(PC->GetLocalPlayerIndex()) == WinningTeam;
	const FLinearColor Glow = bWon ? FLinearColor(FColor(60, 150, 255)) : FLinearColor(FColor(200, 50, 40));
	const float CentreX = W * 0.5f;
	const float CentreY = H * 0.4f;

	// Darken the frozen match, with a soft glow behind the banner.
	DrawRect(WithAlpha(Navy, 0.6f), 0.f, 0.f, W, H);
	DrawDiamond(CentreX, CentreY, Px(420.f), WithAlpha(Glow, 0.06f));
	DrawDiamond(CentreX, CentreY, Px(320.f), WithAlpha(Glow, 0.09f));
	DrawDiamond(CentreX, CentreY, Px(230.f), WithAlpha(Glow, 0.13f));

	// Wings: three gold feathers on each side of the plate.
	const float HalfWidth = Px(290.f);
	const float HalfHeight = Px(64.f);
	const FLinearColor Feather = bWon ? Gold : FLinearColor(FColor(150, 130, 120));
	for (const float Side : { -1.f, 1.f })
	{
		const float BaseX = CentreX + Side * (HalfWidth - Px(10.f));
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const float Reach = Px(150.f - Index * 32.f);
			const float Lift = Px(120.f - Index * 46.f);
			const FVector2D Root(BaseX, CentreY - HalfHeight * 0.4f + Index * Px(18.f));
			const FVector2D Tip(BaseX + Side * Reach, CentreY - Lift);
			const FVector2D Back(BaseX + Side * Reach * 0.35f, CentreY + Index * Px(16.f));
			DrawTriangle(Root, Tip, Back, WithAlpha(Feather, 0.85f - Index * 0.2f));
			DrawLine(Root.X, Root.Y, Tip.X, Tip.Y, GoldBright, 1.f);
		}
	}

	// Crest points above and below.
	DrawTriangle(FVector2D(CentreX, CentreY - HalfHeight - Px(50.f)), FVector2D(CentreX - Px(44.f), CentreY - HalfHeight), FVector2D(CentreX + Px(44.f), CentreY - HalfHeight), Feather);
	DrawTriangle(FVector2D(CentreX, CentreY + HalfHeight + Px(34.f)), FVector2D(CentreX - Px(32.f), CentreY + HalfHeight), FVector2D(CentreX + Px(32.f), CentreY + HalfHeight), Feather);

	// The plate: a dark bronze box with pointed ends and a double gold frame.
	const FLinearColor PlateTop = bWon ? FLinearColor(FColor(70, 52, 24)) : FLinearColor(FColor(55, 30, 28));
	const FLinearColor PlateBottom = bWon ? FLinearColor(FColor(22, 16, 8)) : FLinearColor(FColor(20, 10, 10));
	DrawPointedBox(CentreX - HalfWidth, CentreY - HalfHeight, HalfWidth * 2.f, HalfHeight * 2.f, PlateTop, PlateBottom, Feather, Px(3.f));
	DrawPointedBox(CentreX - HalfWidth + Px(10.f), CentreY - HalfHeight + Px(8.f), HalfWidth * 2.f - Px(20.f), HalfHeight * 2.f - Px(16.f),
		WithAlpha(PlateTop, 0.f), WithAlpha(PlateBottom, 0.f), WithAlpha(Feather, 0.5f), 1.f);

	const FString Result = bWon ? TEXT("VICTORY") : TEXT("DEFEAT");
	const FSlateFontInfo ResultFont = MenuFont(92.f, TEXT("Black"));
	const FVector2D ResultSize = MeasureText(Result, ResultFont);
	DrawLabel(Result, CentreX - ResultSize.X * 0.5f, CentreY - ResultSize.Y * 0.5f, ResultFont,
		bWon ? FLinearColor(FColor(245, 215, 140)) : FLinearColor(FColor(215, 120, 105)), true);

	// Who won and how the match went for this player.
	float Y = CentreY + HalfHeight + Px(64.f);
	const FLinearColor WinnerColour = WinningTeam == ETeam::Blue ? BlueTeam : RedTeam;
	DrawLabelCentred(FString::Printf(TEXT("%s TEAM WINS"), WinningTeam == ETeam::Blue ? TEXT("BLUE") : TEXT("RED")),
		CentreX, Y, MenuFont(20.f, TEXT("Bold")), WinnerColour, true);
	Y += Px(38.f);

	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	const AMobaPlayerState* MobaPlayerState = PC->GetPlayerState<AMobaPlayerState>();
	if (MobaGameState && MobaPlayerState)
	{
		const int32 Seconds = FMath::FloorToInt(MobaGameState->GetMatchTime());
		const FString Stats = FString::Printf(TEXT("MATCH  %02d:%02d      K / D  %d / %d      LEVEL  %d      GOLD  %d"),
			Seconds / 60, Seconds % 60, MobaPlayerState->GetKills(), MobaPlayerState->GetDeaths(),
			MobaPlayerState->GetHeroLevel(), MobaPlayerState->GetGold());
		const FSlateFontInfo StatsFont = MenuFont(15.f, TEXT("Bold"));
		const FVector2D StatsSize = MeasureText(Stats, StatsFont);
		DrawRect(WithAlpha(Navy, 0.85f), CentreX - StatsSize.X * 0.5f - Px(24.f), Y - Px(10.f), StatsSize.X + Px(48.f), StatsSize.Y + Px(20.f));
		DrawFrame(CentreX - StatsSize.X * 0.5f - Px(24.f), Y - Px(10.f), StatsSize.X + Px(48.f), StatsSize.Y + Px(20.f), GoldDark, 1.f);
		DrawLabelCentred(Stats, CentreX, Y, StatsFont, GoldBright);
		Y += StatsSize.Y + Px(52.f);
	}

	// PLAY AGAIN / MAIN MENU (they wake up after a short delay).
	const bool bReady = PC->CanLeaveEndScreen();
	const float ButtonWidth = Px(230.f);
	const float ButtonHeight = Px(50.f);
	const float Gap = Px(20.f);
	DrawButton(CentreX - ButtonWidth - Gap * 0.5f, Y, ButtonWidth, ButtonHeight, TEXT("PLAY AGAIN"), EMenuButton::PlayAgain, EMenuButtonStyle::Danger, false, bReady);
	DrawButton(CentreX + Gap * 0.5f, Y, ButtonWidth, ButtonHeight, TEXT("MAIN MENU"), EMenuButton::MainMenu, EMenuButtonStyle::Secondary, false, bReady);
	Y += ButtonHeight + Px(18.f);

	const FString Hint = PC->UsesGamepad() ? TEXT("A: play again     B: main menu") : TEXT("Enter: play again     Backspace: main menu");
	DrawLabelCentred(Hint, CentreX, Y, MenuFont(13.f), TextGrey);
	const float RestartIn = MobaGameState ? MobaGameState->GetRestartTimeRemaining() : 0.f;
	if (RestartIn > 0.f)
	{
		DrawLabelCentred(FString::Printf(TEXT("Next match starts in %.0f s"), FMath::CeilToFloat(RestartIn)), CentreX, Y + Px(24.f),
			MenuFont(13.f), WithAlpha(TextGrey, 0.7f));
	}
}

// ================================================================ Drawing helpers

FSlateFontInfo AMobaMenuHUD::MenuFont(float Size, FName Typeface) const
{
	// Small print grows a little on half a split screen (the whole layout is scaled down
	// there), and nothing goes below 10 pt (about 13 px), so it all stays readable.
	const float Boost = bNarrow && Size < 16.f ? 1.5f : 0.f;
	return FCoreStyle::GetDefaultFontStyle(Typeface, FMath::Max(10, FMath::RoundToInt((Size + Boost) * UIScale)));
}

UFont* AMobaMenuHUD::GetCanvasFont(const FSlateFontInfo& Font, bool& bOutHasTypeface)
{
	bOutHasTypeface = false;
	UFont* Base = TextFont ? TextFont.Get() : (GEngine ? GEngine->GetLargeFont() : nullptr);
	if (!Base || Base->FontCacheType != EFontCacheType::Runtime)
	{
		return Base; // an old-style font has one look only
	}

	// "Black" is the heaviest look: Bold, drawn twice.
	const FName Wanted = Font.TypefaceFontName == TEXT("Black") ? FName(TEXT("Bold")) : Font.TypefaceFontName;
	if (const TObjectPtr<UFont>* Cached = TypefaceFonts.Find(Wanted))
	{
		bOutHasTypeface = *Cached != nullptr;
		return bOutHasTypeface ? Cached->Get() : Base;
	}

	// First use of this typeface: copy the font and point the copy at it
	// (the canvas always draws a font's "legacy" typeface).
	UFont* Copy = nullptr;
	const FCompositeFont* Composite = Base->GetCompositeFont();
	for (const FTypefaceEntry& Entry : Composite ? Composite->DefaultTypeface.Fonts : TArray<FTypefaceEntry>())
	{
		if (Entry.Name == Wanted)
		{
			Copy = DuplicateObject<UFont>(Base, this);
			Copy->LegacyFontName = Wanted;
			break;
		}
	}
	TypefaceFonts.Add(Wanted, Copy);
	bOutHasTypeface = Copy != nullptr;
	return Copy ? Copy : Base;
}

float AMobaMenuHUD::GetTextScale(UFont* CanvasFont, const FSlateFontInfo& Font)
{
	// Slate sizes are points (1 pt = 4/3 px); scale the font so one line is as
	// tall as a Slate line of that size would be.
	if (!CanvasFont || !Canvas)
	{
		return 1.f;
	}
	float BaseWidth = 0.f;
	float BaseHeight = 0.f;
	Canvas->TextSize(CanvasFont, TEXT("Ag"), BaseWidth, BaseHeight);
	return BaseHeight > 0.f ? (Font.Size * 4.f / 3.f * 1.2f) / BaseHeight : 1.f;
}

float AMobaMenuHUD::GetBoldOffset(const FSlateFontInfo& Font, bool bHasTypeface) const
{
	const bool bBlack = Font.TypefaceFontName == TEXT("Black");
	const bool bBold = Font.TypefaceFontName == TEXT("Bold");
	if (bBlack || (bBold && !bHasTypeface))
	{
		return FMath::Max(1.f, Font.Size * 0.035f);
	}
	return 0.f;
}

FVector2D AMobaMenuHUD::MeasureText(const FString& Text, const FSlateFontInfo& Font)
{
	bool bHasTypeface = false;
	UFont* CanvasFont = GetCanvasFont(Font, bHasTypeface);
	if (!CanvasFont || !Canvas)
	{
		return FVector2D(Text.Len() * Font.Size * 0.6f, Font.Size * 1.3f); // rough guess
	}
	const float Scale = GetTextScale(CanvasFont, Font);
	float Width = 0.f;
	float Height = 0.f;
	Canvas->TextSize(CanvasFont, Text, Width, Height, Scale, Scale);
	return FVector2D(Width + GetBoldOffset(Font, bHasTypeface), Height);
}

void AMobaMenuHUD::DrawLabel(const FString& Text, float X, float Y, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bShadow)
{
	bool bHasTypeface = false;
	UFont* CanvasFont = GetCanvasFont(Font, bHasTypeface);
	if (!CanvasFont || !Canvas || Text.IsEmpty())
	{
		return;
	}
	const float Scale = GetTextScale(CanvasFont, Font);
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X), FMath::RoundToFloat(Y)), FText::FromString(Text), CanvasFont, Colour);
	Item.Scale = FVector2D(Scale, Scale);

	// Every label gets a soft shadow so it reads over the 3D scene; big titles a deeper one.
	const float ShadowOffset = bShadow ? FMath::Max(2.f, Px(3.f)) : FMath::Max(1.f, Px(1.5f));
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, (bShadow ? 0.8f : 0.55f) * Colour.A), FVector2D(ShadowOffset, ShadowOffset));
	Canvas->DrawItem(Item);

	const float BoldOffset = GetBoldOffset(Font, bHasTypeface);
	if (BoldOffset > 0.f)
	{
		Item.DisableShadow();
		Item.Position.X += BoldOffset;
		Canvas->DrawItem(Item);
	}
}

void AMobaMenuHUD::DrawLabelCentred(const FString& Text, float CentreX, float Y, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bShadow)
{
	DrawLabel(Text, CentreX - MeasureText(Text, Font).X * 0.5f, Y, Font, Colour, bShadow);
}

float AMobaMenuHUD::DrawWrapped(const FString& Text, float X, float Y, float MaxWidth, const FSlateFontInfo& Font, const FLinearColor& Colour, bool bCentred, bool bDraw)
{
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "));
	const float LineHeight = MeasureText(TEXT("Ag"), Font).Y * 1.12f;

	float Height = 0.f;
	FString Line;
	auto FlushLine = [&]()
	{
		if (Line.IsEmpty())
		{
			return;
		}
		if (bDraw)
		{
			if (bCentred)
			{
				DrawLabelCentred(Line, X + MaxWidth * 0.5f, Y + Height, Font, Colour);
			}
			else
			{
				DrawLabel(Line, X, Y + Height, Font, Colour);
			}
		}
		Height += LineHeight;
		Line.Reset();
	};

	for (const FString& Word : Words)
	{
		const FString Candidate = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
		if (!Line.IsEmpty() && MeasureText(Candidate, Font).X > MaxWidth)
		{
			FlushLine();
			Line = Word;
		}
		else
		{
			Line = Candidate;
		}
	}
	FlushLine();
	return Height;
}

void AMobaMenuHUD::DrawGradient(float X, float Y, float Width, float Height, const FLinearColor& From, const FLinearColor& To, bool bLeftToRight)
{
	if (Width <= 0.f || Height <= 0.f)
	{
		return;
	}
	// Thin strips, each a little closer to the end colour.
	const int32 Steps = 32;
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		const FLinearColor Colour = FMath::Lerp(From, To, (Step + 0.5f) / Steps);
		// Snap each strip to whole pixels with no overlap, so see-through
		// colours don't double up into visible lines where strips meet.
		if (bLeftToRight)
		{
			const float Start = FMath::RoundToFloat(X + Width * Step / Steps);
			const float End = FMath::RoundToFloat(X + Width * (Step + 1) / Steps);
			if (End > Start)
			{
				DrawRect(Colour, Start, Y, End - Start, Height);
			}
		}
		else
		{
			const float Start = FMath::RoundToFloat(Y + Height * Step / Steps);
			const float End = FMath::RoundToFloat(Y + Height * (Step + 1) / Steps);
			if (End > Start)
			{
				DrawRect(Colour, X, Start, Width, End - Start);
			}
		}
	}
}

void AMobaMenuHUD::DrawFrame(float X, float Y, float Width, float Height, const FLinearColor& Colour, float Thickness)
{
	DrawRect(Colour, X, Y, Width, Thickness);
	DrawRect(Colour, X, Y + Height - Thickness, Width, Thickness);
	DrawRect(Colour, X, Y + Thickness, Thickness, Height - Thickness * 2.f);
	DrawRect(Colour, X + Width - Thickness, Y + Thickness, Thickness, Height - Thickness * 2.f);
}

void AMobaMenuHUD::DrawTriangle(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Colour)
{
	FCanvasTriangleItem Triangle(A, B, C, GWhiteTexture);
	Triangle.SetColor(Colour);
	Triangle.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Triangle);
}

void AMobaMenuHUD::DrawPointedBox(float X, float Y, float Width, float Height, const FLinearColor& Top, const FLinearColor& Bottom, const FLinearColor& Edge, float EdgeThickness)
{
	const float Point = Height * 0.35f;
	const float MidY = Y + Height * 0.5f;
	const FLinearColor Middle = FMath::Lerp(Top, Bottom, 0.5f);

	DrawGradient(X + Point, Y, Width - Point * 2.f, Height, Top, Bottom, false);
	DrawTriangle(FVector2D(X, MidY), FVector2D(X + Point, Y), FVector2D(X + Point, Y + Height), Middle);
	DrawTriangle(FVector2D(X + Width, MidY), FVector2D(X + Width - Point, Y), FVector2D(X + Width - Point, Y + Height), Middle);

	// Outline: top, bottom and the four slanted edges.
	DrawLine(X + Point, Y, X + Width - Point, Y, Edge, EdgeThickness);
	DrawLine(X + Point, Y + Height, X + Width - Point, Y + Height, Edge, EdgeThickness);
	DrawLine(X, MidY, X + Point, Y, Edge, EdgeThickness);
	DrawLine(X, MidY, X + Point, Y + Height, Edge, EdgeThickness);
	DrawLine(X + Width, MidY, X + Width - Point, Y, Edge, EdgeThickness);
	DrawLine(X + Width, MidY, X + Width - Point, Y + Height, Edge, EdgeThickness);
}

bool AMobaMenuHUD::DrawButton(float X, float Y, float Width, float Height, const FString& Label, EMenuButton Button, EMenuButtonStyle Style, bool bActive, bool bEnabled)
{
	const bool bHovered = AddMenuButton(X, Y, Width, Height, Button) && bEnabled;
	const float Alpha = bEnabled ? 1.f : 0.45f;
	const bool bLit = bHovered || bActive;
	FLinearColor LabelColour = WithAlpha(bLit ? GoldBright : Gold, Alpha);

	switch (Style)
	{
	case EMenuButtonStyle::Primary:
	{
		const FLinearColor TopColour = bHovered ? FLinearColor(FColor(20, 90, 100)) : FLinearColor(FColor(10, 55, 66));
		const FLinearColor BottomColour = bHovered ? FLinearColor(FColor(8, 40, 50)) : FLinearColor(FColor(4, 22, 30));
		DrawPointedBox(X, Y, Width, Height, WithAlpha(TopColour, 0.95f * Alpha), WithAlpha(BottomColour, 0.95f * Alpha),
			WithAlpha(bLit ? GoldBright : Gold, Alpha), Px(2.f));
		break;
	}
	case EMenuButtonStyle::Danger:
	{
		const FLinearColor TopColour = bHovered ? FLinearColor(FColor(170, 40, 30)) : FLinearColor(FColor(130, 25, 20));
		const FLinearColor BottomColour = bHovered ? FLinearColor(FColor(90, 15, 10)) : FLinearColor(FColor(60, 10, 8));
		DrawGradient(X, Y, Width, Height, WithAlpha(TopColour, Alpha), WithAlpha(BottomColour, Alpha), false);
		DrawFrame(X, Y, Width, Height, WithAlpha(bLit ? GoldBright : Gold, Alpha), Px(2.f));
		break;
	}
	case EMenuButtonStyle::Secondary:
	default:
		DrawRect(WithAlpha(bHovered ? NavyLight : Navy, 0.88f * Alpha), X, Y, Width, Height);
		DrawFrame(X, Y, Width, Height, WithAlpha(bLit ? Gold : GoldDark, Alpha), bActive ? Px(2.f) : 1.f);
		break;
	}

	const FSlateFontInfo LabelFont = MenuFont(Style == EMenuButtonStyle::Secondary ? 13.f : 17.f, TEXT("Bold"));
	const FVector2D LabelSize = MeasureText(Label, LabelFont);
	DrawLabel(Label, X + (Width - LabelSize.X) * 0.5f, Y + (Height - LabelSize.Y) * 0.5f, LabelFont, LabelColour);
	return bHovered;
}

void AMobaMenuHUD::DrawDivider(float X, float Y, float Width)
{
	DrawRect(WithAlpha(GoldDark, 0.8f), X, Y, Width, 1.f);
	DrawDiamond(X + Width * 0.5f, Y + 0.5f, Px(4.f), Gold);
}
