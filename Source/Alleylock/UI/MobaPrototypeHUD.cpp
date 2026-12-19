#include "UI/MobaPrototypeHUD.h"
#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusComponent.h"
#include "Controls/ControlScheme.h"
#include "CanvasItem.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Game/MobaGameMode.h"
#include "Game/MobaGameState.h"
#include "Player/HeroBotController.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"

void AMobaPrototypeHUD::DrawHUD()
{
	Super::DrawHUD();

	const AMobaPlayerController* PC = Cast<AMobaPlayerController>(GetOwningPlayerController());
	if (!PC || !Canvas)
	{
		return;
	}

	HoveredMenuOption = INDEX_NONE;
	if (const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>(); MobaGameState && MobaGameState->IsMainMenu())
	{
		DrawMainMenu(Cast<AMobaPlayerController>(GetOwningPlayerController()));
		return;
	}

	if (const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>(); MobaGameState && MobaGameState->IsHeroSelect())
	{
		DrawHeroSelect(PC);
		return;
	}

		// In split-screen each player's HUD canvas covers only their half.
	const UControlScheme* Scheme = PC->GetControlScheme();
	if (Scheme && Scheme->WantsCrosshair())
	{
		const float CentreX = Canvas->ClipX * 0.5f;
		const float CentreY = Canvas->ClipY * 0.5f;
		DrawLine(CentreX - 10.f, CentreY, CentreX + 10.f, CentreY, FLinearColor::White, 2.f);
		DrawLine(CentreX, CentreY - 10.f, CentreX, CentreY + 10.f, FLinearColor::White, 2.f);
	}

	FString Info = FString::Printf(TEXT("P%d  [%s]"), PC->GetLocalPlayerIndex() + 1,
		Scheme ? *Scheme->GetClass()->GetName() : TEXT("no controls"));

	if (const AHero* Hero = PC->GetHero())
	{
		Info += FString::Printf(TEXT("   %s  Lv %d   HP %.0f / %.0f   Mana %.0f / %.0f"),
			*UEnum::GetDisplayValueAsText(Hero->GetHeroClass()).ToString(),
			Hero->GetLevel(),
			Hero->GetHealthComponent()->GetHealth(), Hero->GetHealthComponent()->GetMaxHealth(),
			Hero->GetMana(), Hero->GetStats().MaxMana);

		const float Shield = Hero->GetStatusComponent()->GetShield();
		if (Shield > 0.f)
		{
			Info += FString::Printf(TEXT("   Shield %.0f"), Shield);
		}
		if (Hero->IsStunned())
		{
			Info += TEXT("   STUNNED");
		}
	}
	DrawText(Info, FLinearColor::White, 20.f, 20.f);

	if (const AMobaPlayerState* MobaPlayerState = PC->GetPlayerState<AMobaPlayerState>())
	{
		const FString Economy = FString::Printf(TEXT("Gold %d   XP %.0f / %.0f   K/D %d / %d"),
			MobaPlayerState->GetGold(),
			MobaPlayerState->GetXPIntoLevel(), MobaPlayerState->GetXPNeededForNextLevel(),
			MobaPlayerState->GetKills(), MobaPlayerState->GetDeaths());
		DrawText(Economy, FLinearColor::Yellow, 20.f, 130.f);

		const UInventoryComponent* Inventory = MobaPlayerState->GetInventory();
		FString ItemsLine = FString::Printf(TEXT("Items %d/%d: "), Inventory->GetItems().Num(), Inventory->GetMaxSlots());
		if (Inventory->GetItems().IsEmpty())
		{
			ItemsLine += TEXT("none (press B to open the shop)");
		}
		for (int32 Index = 0; Index < Inventory->GetItems().Num(); ++Index)
		{
			ItemsLine += (Index > 0 ? TEXT(", ") : TEXT("")) + Inventory->GetItems()[Index].DisplayName.ToString();
		}
		DrawText(ItemsLine, FLinearColor(1.f, 0.85f, 0.4f), 20.f, 155.f);

		if (PC->IsShopOpen())
		{
			DrawShopPanel(PC, MobaPlayerState);
		}
	}

	// A label over every living unit: team, class name and health.
	// (Stands in for team colours until real models are in.)
	const AHero* MyHero = PC->GetHero();
	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		const AMobaCharacter* Unit = *It;
		if (!Unit->IsAlive() || Unit->IsHidden())
		{
			continue;
		}
		const FVector Screen = Project(Unit->GetActorLocation() + FVector(0.f, 0.f, 130.f), true);
		if (Screen.Z <= 0.f)
		{
			continue; // behind the camera
		}

		FLinearColor Colour = FLinearColor::White;
		FString TeamName = TEXT("NEUTRAL");
		switch (Unit->GetTeam())
		{
		case ETeam::Blue: Colour = FLinearColor(0.2f, 0.5f, 1.f); TeamName = TEXT("Blue"); break;
		case ETeam::Red:  Colour = FLinearColor(1.f, 0.2f, 0.1f); TeamName = TEXT("Red");  break;
		default: break;
		}

		FString Label = FString::Printf(TEXT("%s %s  %.0f HP"), *TeamName, *Unit->GetClass()->GetName(),
			Unit->GetHealthComponent()->GetHealth());
		if (Unit == MyHero)
		{
			Label = TEXT("(you) ") + Label;
		}
		else if (MyHero && MyHero->GetAttackTarget() == Unit)
		{
			Label = TEXT("> ") + Label + TEXT(" <");
		}
		if (Unit->IsStunned())
		{
			Label += TEXT("  STUNNED");
		}
		if (const AHeroBotController* Bot = Cast<AHeroBotController>(Unit->GetController()))
		{
			Label += FString::Printf(TEXT("  [bot: %s]"), *UEnum::GetDisplayValueAsText(Bot->GetBotState()).ToString());
		}
		DrawText(Label, Colour, Screen.X - 60.f, Screen.Y);
	}

	if (const AHero* Hero = PC->GetHero())
	{
		DrawAimPreview(PC, Hero);
		DrawAbilityBar(Hero);

		if (Hero->GetSkillPoints() > 0)
		{
			DrawText(FString::Printf(TEXT("Skill points: %d   hold Ctrl (gamepad: LB) + ability key to learn/upgrade"),
				Hero->GetSkillPoints()), FLinearColor(0.3f, 0.9f, 1.f), 20.f, 180.f);
		}
	}

	DrawMatchStatus(PC);
}

void AMobaPrototypeHUD::DrawAimPreview(const AMobaPlayerController* PC, const AHero* Hero)
{
	const UControlScheme* Scheme = PC->GetControlScheme();
	const UAbility* Ability = Hero->GetAbility(PC->GetAimingSlot());
	if (!Scheme || !Ability || !Hero->IsAlive())
	{
		return;
	}

	// Each ability type says what to show (virtual GetAimPreview); the HUD just draws it.
	const FAbilityAimPreview Preview = Ability->GetAimPreview(Scheme->GetAimTarget());
	const FVector HeroLocation = Hero->GetActorLocation();
	const float GroundZ = HeroLocation.Z - Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f;
	const bool bCanCast = Ability->IsReady() && Hero->GetMana() >= Ability->ManaCost;
	const FLinearColor TargetColour = bCanCast ? AimTargetColour : AimBlockedColour;

	if (Preview.RangeRadius > 0.f)
	{
		DrawGroundCircle(HeroLocation, Preview.RangeRadius, GroundZ, AimRangeColour, AimLineThickness);
	}
	if (Preview.bShowAimLine)
	{
		DrawGroundLine(HeroLocation, Preview.AimLineEnd, GroundZ, TargetColour, AimLineThickness + 1.f);
	}
	if (Preview.TargetRadius > 0.f)
	{
		DrawGroundCircle(Preview.TargetCentre, Preview.TargetRadius, GroundZ, TargetColour, AimLineThickness);
	}
}

void AMobaPrototypeHUD::DrawGroundCircle(const FVector& Centre, float Radius, float GroundZ, const FLinearColor& Colour, float Thickness)
{
	constexpr int32 NumSegments = 48;
	FVector Previous;
	for (int32 Index = 0; Index <= NumSegments; ++Index)
	{
		const float Angle = 2.f * PI * Index / NumSegments;
		const FVector Point(Centre.X + Radius * FMath::Cos(Angle), Centre.Y + Radius * FMath::Sin(Angle), GroundZ);
		if (Index > 0)
		{
			DrawGroundLine(Previous, Point, GroundZ, Colour, Thickness);
		}
		Previous = Point;
	}
}

void AMobaPrototypeHUD::DrawGroundLine(const FVector& Start, const FVector& End, float GroundZ, const FLinearColor& Colour, float Thickness)
{
	const FVector ScreenStart = Project(FVector(Start.X, Start.Y, GroundZ), true);
	const FVector ScreenEnd = Project(FVector(End.X, End.Y, GroundZ), true);
	if (ScreenStart.Z <= 0.f || ScreenEnd.Z <= 0.f)
	{
		return; // behind the camera
	}
	DrawLine(ScreenStart.X, ScreenStart.Y, ScreenEnd.X, ScreenEnd.Y, Colour, Thickness);
}

void AMobaPrototypeHUD::DrawAbilityBar(const AHero* Hero)
{
	const int32 NumSlots = FMath::Min(Hero->GetNumAbilities(), 4);
	if (NumSlots == 0)
	{
		return;
	}

	const TCHAR* Keys[] = { TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R") };
	const float Size = AbilityIconSize;
	const float DiamondRowHeight = RankDiamondRadius * 2.f + 8.f;
	const float BarWidth = NumSlots * Size + (NumSlots - 1) * AbilityIconGap;
	const float Left = (Canvas->ClipX - BarWidth) * 0.5f;
	const float Top = Canvas->ClipY - AbilityBarBottomMargin - DiamondRowHeight - Size;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;

	// Dark strip behind the whole bar.
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), Left - 8.f, Top - 8.f, BarWidth + 16.f, Size + DiamondRowHeight + 12.f);

	for (int32 Slot = 0; Slot < NumSlots; ++Slot)
	{
		const UAbility* Ability = Hero->GetAbility(Slot);
		if (!Ability)
		{
			continue;
		}
		const float X = Left + Slot * (Size + AbilityIconGap);
		const bool bLearned = Ability->IsLearned();
		const bool bEnoughMana = Hero->GetMana() >= Ability->ManaCost;

		// Icon: grey while not learned, blue-ish while short on mana.
		FLinearColor Tint = FLinearColor::White;
		if (!bLearned)
		{
			Tint = FLinearColor(0.3f, 0.3f, 0.3f);
		}
		else if (!bEnoughMana)
		{
			Tint = FLinearColor(0.45f, 0.55f, 1.f);
		}
		if (Ability->Icon)
		{
			DrawTexture(Ability->Icon, X, Top, Size, Size, 0.f, 0.f, 1.f, 1.f, Tint);
		}
		else
		{
			// No icon set yet: a plain box with the ability's name.
			DrawRect(FLinearColor(0.15f, 0.15f, 0.2f) * Tint, X, Top, Size, Size);
			DrawText(Ability->AbilityName.ToString(), FLinearColor::White, X + 4.f, Top + Size * 0.4f, SmallFont);
		}

		// Cooldown: a dark shade that starts over the whole icon and drains downward as the cooldown runs out.
		// The shade is the icon itself drawn again in black (bottom part only), so it follows the
		// icon's outline: its transparent pixels stay transparent.
		if (bLearned && !Ability->IsReady())
		{
			const float Remaining = FMath::Clamp(Ability->GetCooldownPercent(), 0.f, 1.f);
			const float ShadeHeight = Size * Remaining;
			if (Ability->Icon)
			{
				DrawTexture(Ability->Icon, X, Top + Size - ShadeHeight, Size, ShadeHeight,
					0.f, 1.f - Remaining, 1.f, Remaining, CooldownShadeColour);
			}
			else
			{
				DrawRect(CooldownShadeColour, X, Top + Size - ShadeHeight, Size, ShadeHeight);
			}

			const FString Seconds = Ability->GetCooldownRemaining() >= 1.f
				? FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Ability->GetCooldownRemaining()))
				: FString::Printf(TEXT("%.1f"), Ability->GetCooldownRemaining());
			float TextWidth = 0.f;
			float TextHeight = 0.f;
			GetTextSize(Seconds, TextWidth, TextHeight, nullptr, 1.4f);
			DrawText(Seconds, FLinearColor::White, X + (Size - TextWidth) * 0.5f, Top + (Size - TextHeight) * 0.5f, nullptr, 1.4f);
		}

		// Key letter in the top-left corner; ultimate in orange.
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, Top, 16.f, 16.f);
		DrawText(Keys[Slot], Ability->bIsUltimate ? FLinearColor(1.f, 0.6f, 0.2f) : FLinearColor::White, X + 3.f, Top + 1.f, SmallFont);

		// "+" above the icon when a skill point can go into it.
		if (Hero->GetSkillPoints() > 0 && Ability->CanRankUp(Hero->GetLevel()))
		{
			DrawText(TEXT("+"), FLinearColor(0.3f, 0.9f, 1.f), X + Size * 0.5f - 5.f, Top - 26.f, nullptr, 1.5f);
		}

		// One diamond per rank, centred under the icon: bright for ranks it has, faint for the rest.
		const int32 MaxRank = Ability->GetMaxRank();
		const float Spacing = RankDiamondRadius * 2.f + 4.f;
		const float FirstX = X + Size * 0.5f - (MaxRank - 1) * Spacing * 0.5f;
		const float DiamondY = Top + Size + 4.f + RankDiamondRadius;
		for (int32 Rank = 1; Rank <= MaxRank; ++Rank)
		{
			const FLinearColor Colour = Rank <= Ability->GetRank()
				? RankDiamondColour
				: FLinearColor(1.f, 1.f, 1.f, 0.15f);
			DrawDiamond(FirstX + (Rank - 1) * Spacing, DiamondY, RankDiamondRadius, Colour);
		}
	}
}

void AMobaPrototypeHUD::DrawDiamond(float CentreX, float CentreY, float Radius, const FLinearColor& Colour)
{
	// A square with the same diagonal, turned 45 degrees around its centre.
	const float Side = Radius * UE_SQRT_2;
	FCanvasTileItem Tile(FVector2D(CentreX - Side * 0.5f, CentreY - Side * 0.5f), FVector2D(Side, Side), Colour);
	Tile.Rotation = FRotator(0.f, 45.f, 0.f);
	Tile.PivotPoint = FVector2D(0.5f, 0.5f);
	Tile.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Tile);
}

void AMobaPrototypeHUD::DrawShopPanel(const AMobaPlayerController* PC, const AMobaPlayerState* MobaPlayerState)
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	const TArray<FShopItem>& Items = GameMode->GetShopItems();
	const bool bCanShop = GameMode->CanUseShop(PC->GetHero());
	const UInventoryComponent* Inventory = MobaPlayerState->GetInventory();

	const float LineHeight = 22.f;
	const float Width = 520.f;
	const float X = Canvas->ClipX - Width - 20.f;
	float Y = 180.f;

	// Dark background behind the list.
	const float Height = LineHeight * (Items.Num() + (bCanShop ? 5 : 6));
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.65f), X - 10.f, Y - 8.f, Width + 20.f, Height);

	DrawText(FString::Printf(TEXT("SHOP   Gold %d"), MobaPlayerState->GetGold()), FLinearColor::Yellow, X, Y);
	Y += LineHeight;
	if (!bCanShop)
	{
		DrawText(TEXT("Go back to your base to buy or sell"), FLinearColor(1.f, 0.5f, 0.1f), X, Y);
		Y += LineHeight;
	}

	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FShopItem& Item = Items[Index];
		const bool bSelected = Index == PC->GetSelectedShopItem();
		const bool bAffordable = MobaPlayerState->GetGold() >= Item.Cost;

		FString Line = FString::Printf(TEXT("%s%d. %s   %dg   %s"), bSelected ? TEXT("> ") : TEXT("   "),
			Index + 1, *Item.DisplayName.ToString(), Item.Cost, *Item.Description.ToString());
		const int32 Owned = Inventory->CountOf(Item.Id);
		if (Owned > 0)
		{
			Line += FString::Printf(TEXT("   (own %d, sells for %dg)"), Owned, GameMode->GetSellPrice(Item));
		}

		FLinearColor Colour = (bAffordable && bCanShop) ? FLinearColor::White : FLinearColor::Gray;
		if (bSelected)
		{
			Colour = FLinearColor::Yellow;
		}
		DrawText(Line, Colour, X, Y);
		Y += LineHeight;
	}

	Y += LineHeight * 0.5f;
	DrawText(TEXT("Keyboard: 1-6 or Enter buy, Up/Down choose, Backspace sell, B close"), FLinearColor::Gray, X, Y);
	Y += LineHeight;
	DrawText(TEXT("Gamepad: D-pad up/down choose, right buy, left sell, View close"), FLinearColor::Gray, X, Y);
}

void AMobaPrototypeHUD::DrawMatchStatus(const AMobaPlayerController* PC)
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	if (!MobaGameState)
	{
		return;
	}

	const int32 Seconds = FMath::FloorToInt(MobaGameState->GetMatchTime());
	DrawCentredText(FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60), FLinearColor::White, 15.f, 1.f);

	if (!MobaGameState->IsMatchOver())
	{
		return;
	}

	// Darken this player's screen and say whether they won.
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);

	const ETeam Winner = MobaGameState->GetWinningTeam();
	const bool bWon = AMobaGameMode::GetTeamForPlayerIndex(PC->GetLocalPlayerIndex()) == Winner;
	const float CentreY = Canvas->ClipY * 0.5f;

	DrawCentredText(bWon ? TEXT("VICTORY") : TEXT("DEFEAT"),
		bWon ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.9f, 0.2f, 0.2f), CentreY - 70.f, 3.f);
	DrawCentredText(FString::Printf(TEXT("%s team wins"), *UEnum::GetDisplayValueAsText(Winner).ToString()),
		FLinearColor::White, CentreY + 10.f, 1.5f);

	const FString ChoiceLine = TEXT("Enter / A: play again     Backspace / B: main menu");
	DrawCentredText(ChoiceLine, FLinearColor::White, CentreY + 55.f, 1.2f);

	const float RestartIn = MobaGameState->GetRestartTimeRemaining();
	if (RestartIn > 0.f)
	{
		DrawCentredText(FString::Printf(TEXT("New match in %.0f s"), FMath::CeilToFloat(RestartIn)),
			FLinearColor::Gray, CentreY + 85.f, 1.f);
	}
}

float AMobaPrototypeHUD::DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Colour, (Canvas->ClipX - Width) * 0.5f, Y, Font, Scale);
	return Height;
}

void AMobaPrototypeHUD::DrawMainMenu(AMobaPlayerController* PC)
{
	if (!PC)
	{
		return;
	}

	// The level shows through, darkened, with a thin accent line under the title.
	DrawRect(MenuBackgroundColour, 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);

	float Y = Canvas->ClipY * 0.12f;
	Y += DrawCentredText(TEXT("ALLEYLOCK"), MenuAccentColour, Y, 4.f) + 6.f;
	const float LineWidth = FMath::Min(360.f, Canvas->ClipX * 0.6f);
	DrawRect(MenuAccentColour, (Canvas->ClipX - LineWidth) * 0.5f, Y, LineWidth, 3.f);
	Y += 14.f;
	DrawCentredText(TEXT("1v1 in the alley. Break their core first."), FLinearColor(0.75f, 0.75f, 0.8f), Y, 1.3f);

	// Player 2's half (left over from a split-screen match) just waits.
	if (PC->GetLocalPlayerIndex() > 0)
	{
		DrawCentredText(TEXT("Player 1 is choosing a mode..."), FLinearColor::Gray, Canvas->ClipY * 0.5f, 1.3f);
		return;
	}

	if (PC->IsShowingHowToPlay())
	{
		DrawHowToPlay();
		return;
	}

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	const float ButtonWidth = FMath::Min(MenuButtonWidth, Canvas->ClipX * 0.8f);
	const float ButtonX = (Canvas->ClipX - ButtonWidth) * 0.5f;
	const float FirstButtonY = Canvas->ClipY * 0.36f;
	auto GetButtonTop = [&](int32 Option) { return FirstButtonY + Option * (MenuButtonHeight + MenuButtonGap); };

	// Which button is under the mouse? (Mouse position is for the whole window; the canvas may be one half.)
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->UsesGamepad() && PC->GetMousePosition(MouseX, MouseY))
	{
		MouseX -= Canvas->OrgX;
		MouseY -= Canvas->OrgY;
		for (int32 Option = 0; Option < AMobaPlayerController::NumMenuOptions; ++Option)
		{
			const float Top = GetButtonTop(Option);
			if (MouseX >= ButtonX && MouseX <= ButtonX + ButtonWidth && MouseY >= Top && MouseY <= Top + MenuButtonHeight)
			{
				HoveredMenuOption = Option;
			}
		}
	}
	// Only when the mouse moves onto a new button, so it doesn't undo the arrow keys every frame.
	if (HoveredMenuOption != LastHoveredMenuOption && HoveredMenuOption != INDEX_NONE)
	{
		PC->SetSelectedMenuOption(HoveredMenuOption);
	}
	LastHoveredMenuOption = HoveredMenuOption;

	for (int32 Option = 0; Option < AMobaPlayerController::NumMenuOptions; ++Option)
	{
		const float Top = GetButtonTop(Option);
		const bool bSelected = Option == PC->GetSelectedMenuOption();
		DrawRect(bSelected ? MenuButtonSelectedColour : MenuButtonColour, ButtonX, Top, ButtonWidth, MenuButtonHeight);
		if (bSelected)
		{
			DrawRect(MenuAccentColour, ButtonX, Top, 6.f, MenuButtonHeight);
		}

		const FString Label = PC->GetMenuOptionLabel(Option).ToString();
		const float TextScale = 1.4f;
		float TextWidth = 0.f;
		float TextHeight = 0.f;
		GetTextSize(Label, TextWidth, TextHeight, Font, TextScale);
		DrawText(Label, bSelected ? FLinearColor::White : FLinearColor(0.7f, 0.7f, 0.75f),
			ButtonX + (ButtonWidth - TextWidth) * 0.5f, Top + (MenuButtonHeight - TextHeight) * 0.5f, Font, TextScale);
	}

	const float HelpY = GetButtonTop(AMobaPlayerController::NumMenuOptions) + 20.f;
	DrawCentredText(TEXT("Up/Down, 1-5 or mouse: choose     Enter or click: select"), FLinearColor::Gray, HelpY, 1.f);
	DrawCentredText(TEXT("Two Players: Player 2 needs a gamepad"), FLinearColor::Gray, HelpY + 24.f, 1.f);
	DrawCentredText(TEXT("OOP final project - Hassan & Rayyan"), FLinearColor(0.45f, 0.45f, 0.5f), Canvas->ClipY - 40.f, 0.9f);
}

void AMobaPrototypeHUD::DrawHowToPlay()
{
	struct FHelpLine
	{
		const TCHAR* Text;
		bool bHeading;
	};
	static const FHelpLine Lines[] =
	{
		{ TEXT("GOAL"), true },
		{ TEXT("Destroy the enemy core at the far end of the alley. Kills and minions give gold and XP."), false },
		{ TEXT("TOP-DOWN  (keyboard + mouse)"), true },
		{ TEXT("Right click: move     Left click / A: attack     Q W E R: abilities"), false },
		{ TEXT("THIRD-PERSON  (keyboard + mouse)"), true },
		{ TEXT("W A S D: move     Mouse: look     Left click: attack     Q E R F: abilities"), false },
		{ TEXT("GAMEPAD  (Player 2)"), true },
		{ TEXT("Left stick: move     A / RT: attack     X Y B: abilities     RB: ultimate"), false },
		{ TEXT("ABILITIES"), true },
		{ TEXT("Hold the key to aim, let go to cast. Ctrl (gamepad LB) + key: learn or upgrade it."), false },
		{ TEXT("You get one skill point per level. The ultimate unlocks at level 6."), false },
		{ TEXT("SHOP"), true },
		{ TEXT("B (gamepad View): open in your base or while dead. 1-6 buy, Backspace sell."), false },
		{ TEXT("Standing in your base heals you when you haven't been hit for a few seconds."), false },
	};

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	const float PanelWidth = FMath::Min(900.f, Canvas->ClipX * 0.92f);
	const float PanelX = (Canvas->ClipX - PanelWidth) * 0.5f;
	const float PanelTop = Canvas->ClipY * 0.3f;
	const float LineHeight = 24.f;
	const float PanelHeight = 60.f + static_cast<float>(UE_ARRAY_COUNT(Lines)) * LineHeight + 50.f;
	DrawRect(MenuButtonColour, PanelX, PanelTop, PanelWidth, PanelHeight);
	DrawRect(MenuAccentColour, PanelX, PanelTop, PanelWidth, 3.f);

	float Y = PanelTop + 14.f;
	DrawCentredText(TEXT("HOW TO PLAY"), FLinearColor::White, Y, 1.5f);
	Y += 46.f;
	for (const FHelpLine& Line : Lines)
	{
		DrawText(Line.Text, Line.bHeading ? MenuAccentColour : FLinearColor(0.85f, 0.85f, 0.9f),
			PanelX + (Line.bHeading ? 20.f : 36.f), Y, Font, 1.f);
		Y += LineHeight;
	}
	DrawCentredText(TEXT("Enter, Backspace or click: back"), FLinearColor::Gray, PanelTop + PanelHeight - 32.f, 1.f);
}

void AMobaPrototypeHUD::DrawHeroSelect(const AMobaPlayerController* PC)
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	DrawCentredText(FString::Printf(TEXT("PLAYER %d - CHOOSE YOUR HERO"), PC->GetLocalPlayerIndex() + 1),
		FLinearColor::White, Canvas->ClipY * 0.08f, 2.f);

	const int32 NumCards = 4;
	const float Margin = 20.f;
	const float CardWidth = (Canvas->ClipX - Margin * (NumCards + 1)) / NumCards;
	const float CardTop = Canvas->ClipY * 0.2f;
	const float CardHeight = Canvas->ClipY * 0.6f;
	const float LineHeight = 20.f;

	for (int32 Index = 0; Index < NumCards; ++Index)
	{
		const TSubclassOf<AHero> HeroClass = GameMode->GetHeroClass(static_cast<EHeroClass>(Index));
		const AHero* Hero = HeroClass ? HeroClass->GetDefaultObject<AHero>() : nullptr;
		if (!Hero)
		{
			continue;
		}

		const bool bSelected = Index == PC->GetSelectedHeroIndex();
		const float X = Margin + Index * (CardWidth + Margin);
		const FLinearColor CardColour = bSelected
			? (PC->IsHeroLockedIn() ? FLinearColor(0.1f, 0.45f, 0.15f, 0.9f) : FLinearColor(0.35f, 0.3f, 0.05f, 0.9f))
			: FLinearColor(0.12f, 0.12f, 0.15f, 0.9f);
		DrawRect(CardColour, X, CardTop, CardWidth, CardHeight);

		const FStatBlock& Base = Hero->GetBaseStats();
		const FStatBlock& Growth = Hero->GetGrowthPerLevel();
		const FLinearColor TitleColour = bSelected ? FLinearColor::Yellow : FLinearColor::White;
		float Y = CardTop + 10.f;
		const float TextX = X + 10.f;

		DrawText(FString::Printf(TEXT("%d. %s"), Index + 1, *UEnum::GetDisplayValueAsText(Hero->GetHeroClass()).ToString()),
			TitleColour, TextX, Y, nullptr, 1.5f);
		Y += LineHeight * 1.8f;
		DrawText(Hero->HasRangedBasicAttack() ? TEXT("Ranged") : TEXT("Melee"), FLinearColor::Gray, TextX, Y);
		Y += LineHeight * 1.5f;

		DrawText(FString::Printf(TEXT("HP %.0f (+%.0f/lvl)"), Base.MaxHealth, Growth.MaxHealth), FLinearColor::White, TextX, Y);
		Y += LineHeight;
		DrawText(FString::Printf(TEXT("Attack %.0f   Power %.0f"), Base.AttackDamage, Base.AbilityPower), FLinearColor::White, TextX, Y);
		Y += LineHeight;
		DrawText(FString::Printf(TEXT("Armor %.0f   Speed %.0f"), Base.Armor, Base.MoveSpeed), FLinearColor::White, TextX, Y);
		Y += LineHeight * 1.5f;

		DrawText(Hero->GetPassiveDescription().ToString(), FLinearColor(0.6f, 0.85f, 1.f), TextX, Y);
		Y += LineHeight * 1.5f;

		const TCHAR* Keys[] = { TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R") };
		for (int32 Slot = 0; Slot < Hero->GetNumAbilities() && Slot < 4; ++Slot)
		{
			if (const UAbility* Ability = Hero->GetAbility(Slot))
			{
				DrawText(FString::Printf(TEXT("%s  %s"), Keys[Slot], *Ability->AbilityName.ToString()),
					Ability->bIsUltimate ? FLinearColor(1.f, 0.6f, 0.2f) : FLinearColor::White, TextX, Y);
				Y += LineHeight;
			}
		}

		if (bSelected && PC->IsHeroLockedIn())
		{
			DrawText(TEXT("LOCKED IN"), FLinearColor::Green, TextX, CardTop + CardHeight - 30.f, nullptr, 1.3f);
		}
	}

	const FString Help = PC->IsHeroLockedIn()
		? FString(TEXT("Waiting for the other player..."))
		: FString(TEXT("1-4 or Up/Down: choose     Enter / Space: lock in     Gamepad: D-pad up/down, A"));
	DrawCentredText(Help, FLinearColor::Gray, CardTop + CardHeight + 20.f, 1.f);
}
