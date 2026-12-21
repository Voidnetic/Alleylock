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
#include "GlobalRenderResources.h"
#include "Game/MobaGameMode.h"
#include "Game/MobaGameState.h"
#include "Player/HeroBotController.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Characters/Minions/MinionWaveSpawner.h"
#include "Structures/Core.h"
#include "Structures/Structure.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Misc/PackageName.h"

AMobaPrototypeHUD::AMobaPrototypeHUD()
{
	// Roboto (ships with the engine) has a Bold typeface for the numbers next to the bars.
	static ConstructorHelpers::FObjectFinder<UFont> RobotoFont(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	if (RobotoFont.Succeeded())
	{
		BarValueFont = RobotoFont.Object;
	}

	// Hero select cards: a portrait and a colour per hero.
	static ConstructorHelpers::FObjectFinder<UTexture2D> TankPortrait(TEXT("/Game/UI/HeroIcons/T_Hero_Tank.T_Hero_Tank"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> FighterPortrait(TEXT("/Game/UI/HeroIcons/T_Hero_Fighter.T_Hero_Fighter"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> MagePortrait(TEXT("/Game/UI/HeroIcons/T_Hero_Mage.T_Hero_Mage"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> AssassinPortrait(TEXT("/Game/UI/HeroIcons/T_Hero_Assassin.T_Hero_Assassin"));
	HeroPortraits.Add(EHeroClass::Tank, TankPortrait.Object);
	HeroPortraits.Add(EHeroClass::Fighter, FighterPortrait.Object);
	HeroPortraits.Add(EHeroClass::Mage, MagePortrait.Object);
	HeroPortraits.Add(EHeroClass::Assassin, AssassinPortrait.Object);

	HeroAccentColours.Add(EHeroClass::Tank, FLinearColor(0.15f, 0.95f, 0.75f));     // crystal teal
	HeroAccentColours.Add(EHeroClass::Fighter, FLinearColor(0.2f, 0.55f, 1.f));     // electric blue
	HeroAccentColours.Add(EHeroClass::Mage, FLinearColor(0.75f, 0.4f, 1.f));        // violet
	HeroAccentColours.Add(EHeroClass::Assassin, FLinearColor(1.f, 0.15f, 0.2f));    // blood red

	// Display font for the hero select screen, if it has been imported (Roboto otherwise).
	HeroSelectFont = TSoftObjectPtr<UFont>(FSoftObjectPath(TEXT("/Game/UI/Fonts/F_HeroSelect.F_HeroSelect")));
}

void AMobaPrototypeHUD::BeginPlay()
{
	Super::BeginPlay();

	// Engine debug messages (kills, "ability not ready", level ups...) print in the
	// top-left corner. Hidden unless bShowDebugMessages is ticked on the HUD.
	if (GEngine)
	{
		GEngine->bEnableOnScreenDebugMessages = bShowDebugMessages;
	}
}

void AMobaPrototypeHUD::DrawHUD()
{
	Super::DrawHUD();

	const AMobaPlayerController* PC = Cast<AMobaPlayerController>(GetOwningPlayerController());
	if (!PC || !Canvas)
	{
		return;
	}

	if (const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>(); MobaGameState && MobaGameState->IsHeroSelect())
	{
		HandleHeroSelectMouse(Cast<AMobaPlayerController>(GetOwningPlayerController()));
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

	// No text in the top-left corner and no labels over units: the screen stays clean.
	const AMobaPlayerState* MobaPlayerState = PC->GetPlayerState<AMobaPlayerState>();
	if (MobaPlayerState && PC->IsShopOpen())
	{
		DrawShopPanel(PC, MobaPlayerState);
	}

	if (const AHero* Hero = PC->GetHero())
	{
		DrawAimPreview(PC, Hero);
		DrawAbilityBar(Hero);
		DrawPlayerBars(Hero, MobaPlayerState);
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
			// Text scales with the icon (1.4x at the original 56 px).
			const float CooldownScale = 1.4f * Size / 56.f;
			float TextWidth = 0.f;
			float TextHeight = 0.f;
			GetTextSize(Seconds, TextWidth, TextHeight, nullptr, CooldownScale);
			DrawText(Seconds, FLinearColor::White, X + (Size - TextWidth) * 0.5f, Top + (Size - TextHeight) * 0.5f, nullptr, CooldownScale);
		}

		// Key letter in the top-left corner (no box behind it, a drop shadow keeps it readable); ultimate in orange.
		const FLinearColor KeyColour = Ability->bIsUltimate ? FLinearColor(1.f, 0.6f, 0.2f) : FLinearColor::White;
		if (BarValueFont)
		{
			FCanvasTextItem KeyItem(FVector2D(X + 6.f, Top + 3.f), FText::FromString(Keys[Slot]),
				FSlateFontInfo(BarValueFont, FMath::RoundToInt(Size * 0.16f), BarValueTypeface), KeyColour);
			KeyItem.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.9f), FVector2D(2.f, 2.f));
			Canvas->DrawItem(KeyItem);
		}
		else
		{
			DrawText(Keys[Slot], FLinearColor::Black, X + 5.f, Top + 3.f, SmallFont, 1.5f);
			DrawText(Keys[Slot], KeyColour, X + 4.f, Top + 2.f, SmallFont, 1.5f);
		}

		// "+" above the icon when a skill point can go into it.
		if (Hero->GetSkillPoints() > 0 && Ability->CanRankUp(Hero->GetLevel()))
		{
			DrawText(TEXT("+"), FLinearColor(0.3f, 0.9f, 1.f), X + Size * 0.5f - 9.f, Top - 40.f, nullptr, 2.5f);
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

namespace
{
	/** Cuts a convex polygon with a vertical line, keeping the part left of X (bKeepLeft) or right of it. */
	TArray<FVector2D> ClipPolygonAtX(const TArray<FVector2D>& In, float X, bool bKeepLeft)
	{
		TArray<FVector2D> Out;
		const auto Inside = [X, bKeepLeft](const FVector2D& P) { return bKeepLeft ? P.X <= X : P.X >= X; };
		for (int32 Index = 0; Index < In.Num(); ++Index)
		{
			const FVector2D& A = In[Index];
			const FVector2D& B = In[(Index + 1) % In.Num()];
			if (Inside(A))
			{
				Out.Add(A);
			}
			if (Inside(A) != Inside(B))
			{
				const float T = (X - A.X) / (B.X - A.X);
				Out.Add(FMath::Lerp(A, B, T));
			}
		}
		return Out;
	}

	/** The part of a convex polygon between two x positions. */
	TArray<FVector2D> ClipPolygonBetweenX(const TArray<FVector2D>& In, float MinX, float MaxX)
	{
		return ClipPolygonAtX(ClipPolygonAtX(In, MaxX, true), MinX, false);
	}
}

TArray<FVector2D> AMobaPrototypeHUD::MakeBarShape(float Left, float Top, const FVector2D& Size, float Grow) const
{
	// Thinner bars get a proportionally shorter point and cut, so all three look alike.
	const float Scale = HealthBarSize.Y > 0.f ? Size.Y / HealthBarSize.Y : 1.f;
	const float Tip = HealthBarTipLength * Scale;
	const float Slant = HealthBarSlant * Scale;
	// Pentagon, clockwise: slanted left end, top edge, point on the right (toward the
	// middle of the screen), bottom edge. Left is the top-left corner; the point sits at Left + Size.X + Tip.
	return {
		FVector2D(Left - Grow * 1.3f, Top - Grow),
		FVector2D(Left + Size.X, Top - Grow),
		FVector2D(Left + Size.X + Tip + Grow * 1.6f, Top + Size.Y * 0.5f),
		FVector2D(Left + Size.X, Top + Size.Y + Grow),
		FVector2D(Left + Slant - Grow * 0.3f, Top + Size.Y + Grow),
	};
}

void AMobaPrototypeHUD::DrawConvexPolygon(const TArray<FVector2D>& Points, const FLinearColor& TopColour, const FLinearColor& BottomColour)
{
	if (Points.Num() < 3)
	{
		return;
	}
	float MinY = Points[0].Y;
	float MaxY = Points[0].Y;
	for (const FVector2D& P : Points)
	{
		MinY = FMath::Min(MinY, P.Y);
		MaxY = FMath::Max(MaxY, P.Y);
	}
	const auto ColourAt = [&](const FVector2D& P)
	{
		const float Alpha = MaxY > MinY ? (P.Y - MinY) / (MaxY - MinY) : 0.f;
		return FMath::Lerp(TopColour, BottomColour, Alpha);
	};

	// Convex, so a fan of triangles from the first point covers it.
	TArray<FCanvasUVTri> Triangles;
	for (int32 Index = 1; Index + 1 < Points.Num(); ++Index)
	{
		FCanvasUVTri& Tri = Triangles.AddDefaulted_GetRef();
		Tri.V0_Pos = Points[0];
		Tri.V1_Pos = Points[Index];
		Tri.V2_Pos = Points[Index + 1];
		Tri.V0_Color = ColourAt(Tri.V0_Pos);
		Tri.V1_Color = ColourAt(Tri.V1_Pos);
		Tri.V2_Color = ColourAt(Tri.V2_Pos);
	}
	FCanvasTriangleItem Item(Triangles, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

TArray<FVector2D> AMobaPrototypeHUD::DrawBarFrame(float Left, float Top, const FVector2D& Size, float BorderThickness, const FLinearColor& BorderColour)
{
	// A dark outer rim keeps the border readable on any floor.
	const FLinearColor Rim(0.f, 0.f, 0.f, 0.7f);
	DrawConvexPolygon(MakeBarShape(Left, Top, Size, BorderThickness + 1.5f), Rim, Rim);
	DrawConvexPolygon(MakeBarShape(Left, Top, Size, BorderThickness), BorderColour, BorderColour * 0.55f);

	TArray<FVector2D> Shape = MakeBarShape(Left, Top, Size, 0.f);
	DrawConvexPolygon(Shape, PlayerBarBackgroundColour, PlayerBarBackgroundColour);
	return Shape;
}

void AMobaPrototypeHUD::DrawBarValue(const FString& Text, float X, float CentreY, int32 FontSize, const FLinearColor& Colour)
{
	if (!BarValueFont)
	{
		// No font asset: fall back to the engine's default font.
		float Width = 0.f;
		float Height = 0.f;
		GetTextSize(Text, Width, Height);
		DrawText(Text, Colour, X, CentreY - Height * 0.5f);
		return;
	}

	const FSlateFontInfo FontInfo(BarValueFont, FontSize, BarValueTypeface);
	FCanvasTextItem Item(FVector2D(X, CentreY), FText::FromString(Text), FontInfo, Colour);
	Item.bCentreY = true;
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.85f), FVector2D(2.f, 2.f));
	Canvas->DrawItem(Item);
}

void AMobaPrototypeHUD::DrawPlayerBars(const AHero* Hero, const AMobaPlayerState* MobaPlayerState)
{
	const UHealthComponent* Health = Hero->GetHealthComponent();
	const float MaxHealth = FMath::Max(Health->GetMaxHealth(), 1.f);
	const float Fraction = FMath::Clamp(Health->GetHealth() / MaxHealth, 0.f, 1.f);
	const float ShieldFraction = FMath::Clamp(Hero->GetStatusComponent()->GetShield() / MaxHealth, 0.f, 1.f);

	// "Just lost" trail: jumps up with healing, holds after damage, then drains.
	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();
	if (Fraction >= HealthTrailFraction)
	{
		HealthTrailFraction = Fraction;
		HealthTrailHoldTime = 0.4f;
	}
	else if (HealthTrailHoldTime > 0.f)
	{
		HealthTrailHoldTime -= DeltaSeconds;
	}
	else
	{
		HealthTrailFraction = FMath::FInterpConstantTo(HealthTrailFraction, Fraction, DeltaSeconds, 0.6f);
	}

	// Layout, bottom-left of this player's part of the screen, from the bottom up: XP, health, mana.
	// Left is the outer (slanted) end of each bar; the point faces the middle of the screen.
	// The margin leaves room for the border.
	const FVector2D SmallSize(HealthBarSize.X, ResourceBarHeight);
	const float SmallBorder = HealthBarBorderThickness * 0.66f;
	const float Left = PlayerBarsMargin.X;
	const float XPTop = Canvas->ClipY - PlayerBarsMargin.Y - SmallSize.Y;
	const float HealthTop = XPTop - PlayerBarGap - HealthBarSize.Y;
	const float ManaTop = HealthTop - PlayerBarGap - SmallSize.Y;

	// Where a fraction of a bar ends on screen: fills from the outer end toward the point.
	const auto XAt = [Left](const FVector2D& Size, float Tip, float BarFraction)
	{
		return FMath::Lerp(Left, Left + Size.X + Tip + 1.f, BarFraction); // a hair past the point, so a full bar is fully covered
	};
	const float SmallTip = HealthBarTipLength * (HealthBarSize.Y > 0.f ? SmallSize.Y / HealthBarSize.Y : 1.f);
	// All three numbers line up just past the health bar's point.
	const float ValueX = Left + HealthBarSize.X + HealthBarTipLength + HealthBarBorderThickness * 1.6f + BarValueGap;

	// A thin bar with a plain fill (mana, XP).
	const auto DrawSmallBar = [&](float Top, float BarFraction, const FLinearColor& Colour, const FString& Value)
	{
		const TArray<FVector2D> Shape = DrawBarFrame(Left, Top, SmallSize, SmallBorder, PlayerBarBorderColour);
		const float Clamped = FMath::Clamp(BarFraction, 0.f, 1.f);
		DrawConvexPolygon(ClipPolygonAtX(Shape, XAt(SmallSize, SmallTip, Clamped), true),
			FMath::Lerp(Colour, FLinearColor::White, 0.35f), Colour * 0.6f);
		DrawBarValue(Value, ValueX, Top + SmallSize.Y * 0.5f, ResourceValueFontSize, FMath::Lerp(Colour, FLinearColor::White, 0.45f));
	};

	// Mana (blue), above the health bar.
	const float MaxMana = Hero->GetStats().MaxMana;
	DrawSmallBar(ManaTop, MaxMana > 0.f ? Hero->GetMana() / MaxMana : 0.f, ManaColour,
		FString::Printf(TEXT("%.0f"), Hero->GetMana()));

	// XP (gold), below the health bar: progress to the next level.
	if (MobaPlayerState)
	{
		const float Needed = MobaPlayerState->GetXPNeededForNextLevel();
		DrawSmallBar(XPTop, Needed > 0.f ? MobaPlayerState->GetXPIntoLevel() / Needed : 1.f, XPColour,
			FString::Printf(TEXT("%.0f"), MobaPlayerState->GetXPIntoLevel()));
	}

	// Health: border pulses red while low.
	FLinearColor Border = PlayerBarBorderColour;
	if (Fraction > 0.f && Fraction < HealthLowWarningFraction)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 8.f);
		Border = FMath::Lerp(PlayerBarBorderColour, FLinearColor(1.f, 0.15f, 0.1f), Pulse);
	}
	const TArray<FVector2D> Shape = DrawBarFrame(Left, HealthTop, HealthBarSize, HealthBarBorderThickness, Border);
	const auto HealthX = [&](float BarFraction) { return XAt(HealthBarSize, HealthBarTipLength, BarFraction); };

	if (HealthTrailFraction > Fraction)
	{
		DrawConvexPolygon(ClipPolygonBetweenX(Shape, HealthX(Fraction), HealthX(HealthTrailFraction)), HealthTrailColour, HealthTrailColour * 0.8f);
	}

	// Through yellow (HSV blend) rather than a muddy brown; lighter top, darker bottom so it looks rounded.
	const FLinearColor Fill = FLinearColor::LerpUsingHSV(HealthLowColour, HealthHighColour, Fraction);
	DrawConvexPolygon(ClipPolygonAtX(Shape, HealthX(Fraction), true), FMath::Lerp(Fill, FLinearColor::White, 0.3f), Fill * 0.65f);

	if (ShieldFraction > 0.f)
	{
		const float ShieldEnd = FMath::Min(Fraction + ShieldFraction, 1.f);
		DrawConvexPolygon(ClipPolygonBetweenX(Shape, HealthX(Fraction), HealthX(ShieldEnd)), HealthShieldColour, HealthShieldColour * 0.7f);
	}

	// Tick marks across the filled part, every HealthPerTick HP (skipped on the pointed and slanted ends).
	if (HealthPerTick > 0.f)
	{
		const float StraightLeft = Left + HealthBarSlant;
		const float StraightRight = Left + HealthBarSize.X;
		for (float TickHealth = HealthPerTick; TickHealth < Health->GetHealth(); TickHealth += HealthPerTick)
		{
			const float X = HealthX(TickHealth / MaxHealth);
			if (X > StraightLeft && X < StraightRight)
			{
				const bool bMajor = FMath::IsNearlyZero(FMath::Fmod(TickHealth, HealthPerTick * 10.f));
				DrawLine(X, HealthTop + (bMajor ? 0.f : HealthBarSize.Y * 0.45f), X, HealthTop + HealthBarSize.Y,
					FLinearColor(0.f, 0.f, 0.f, 0.55f), bMajor ? 2.f : 1.f);
			}
		}
	}

	DrawBarValue(FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Health->GetHealth())), ValueX,
		HealthTop + HealthBarSize.Y * 0.5f, HealthValueFontSize, FLinearColor::White);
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

FVector2D AMobaPrototypeHUD::MeasureBoldText(const FString& Text, int32 FontSize) const
{
	if (BarValueFont && FSlateApplication::IsInitialized())
	{
		const FSlateFontInfo FontInfo(BarValueFont, FontSize, BarValueTypeface);
		return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, FontInfo);
	}
	// Rough guess when the font can't be measured.
	return FVector2D(Text.Len() * FontSize * 0.75f, FontSize * 1.4f);
}

void AMobaPrototypeHUD::DrawBoldText(const FString& Text, float X, float Y, int32 FontSize, const FLinearColor& Colour)
{
	if (!BarValueFont)
	{
		DrawText(Text, Colour, X, Y, nullptr, FontSize / 12.f);
		return;
	}
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FSlateFontInfo(BarValueFont, FontSize, BarValueTypeface), Colour);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.85f), FVector2D(2.f, 2.f));
	Canvas->DrawItem(Item);
}

void AMobaPrototypeHUD::DrawDiamondOutline(float CentreX, float CentreY, float Radius, float Thickness, const FLinearColor& Colour)
{
	const FVector2D Points[4] = {
		FVector2D(CentreX, CentreY - Radius),
		FVector2D(CentreX + Radius, CentreY),
		FVector2D(CentreX, CentreY + Radius),
		FVector2D(CentreX - Radius, CentreY),
	};
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector2D& A = Points[Index];
		const FVector2D& B = Points[(Index + 1) % 4];
		FCanvasLineItem Line(A, B);
		Line.SetColor(Colour);
		Line.LineThickness = Thickness;
		Line.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Line);
	}
}

void AMobaPrototypeHUD::DrawStructureDiamonds(ETeam Team, float StartX, float Direction, float CentreY, const FLinearColor& Colour)
{
	// This team's towers, front one (closest to mid) first, so it sits next to the countdown; the core goes last.
	TArray<const AStructure*> Towers;
	const AStructure* Core = nullptr;
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		if (It->GetTeam() != Team)
		{
			continue;
		}
		if (It->IsA<ACore>())
		{
			Core = *It;
		}
		else
		{
			Towers.Add(*It);
		}
	}
	Towers.Sort([](const AStructure& A, const AStructure& B)
	{
		const FVector Centre = A.GetLaneCentre();
		return FVector::DistSquared2D(A.GetActorLocation(), Centre) < FVector::DistSquared2D(B.GetActorLocation(), Centre);
	});

	const auto Faded = [this, &Colour](const AStructure* Structure)
	{
		FLinearColor Result = Colour;
		if (!Structure->IsAlive())
		{
			Result.A *= DestroyedStructureAlpha;
		}
		return Result;
	};

	float X = StartX;
	for (const AStructure* Tower : Towers)
	{
		X += Direction * TowerDiamondRadius;
		DrawDiamond(X, CentreY, TowerDiamondRadius, Faded(Tower));
		X += Direction * (TowerDiamondRadius + TowerDiamondGap);
	}
	if (Core)
	{
		// Outline plus a faint fill, so it reads as "the big one".
		X += Direction * CoreDiamondRadius;
		const FLinearColor CoreColour = Faded(Core);
		FLinearColor Fill = CoreColour;
		Fill.A *= 0.25f;
		DrawDiamond(X, CentreY, CoreDiamondRadius, Fill);
		DrawDiamondOutline(X, CentreY, CoreDiamondRadius, 3.f, CoreColour);
	}
}

void AMobaPrototypeHUD::DrawTopBar(const AMobaPlayerController* PC, const AMobaGameState* MobaGameState)
{
	// Countdown from MatchDuration, stopping at 0:00. Turns red near the end.
	const float Remaining = FMath::Max(MatchDuration - MobaGameState->GetMatchTime(), 0.f);
	const int32 Seconds = FMath::CeilToInt(Remaining);
	const FString TimerText = FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60);
	const FLinearColor TimerColour = Remaining <= TimerWarningSeconds ? FLinearColor(1.f, 0.3f, 0.2f) : FLinearColor::White;

	const FVector2D TimerSize = MeasureBoldText(TimerText, TimerFontSize);
	const float CentreX = Canvas->ClipX * 0.5f;
	const float TimerTop = TimerTopMargin;
	DrawBoldText(TimerText, CentreX - TimerSize.X * 0.5f, TimerTop, TimerFontSize, TimerColour);

	// "Next wave: N" under the countdown.
	if (!WaveSpawner.IsValid())
	{
		TActorIterator<AMinionWaveSpawner> It(GetWorld());
		WaveSpawner = It ? *It : nullptr;
	}
	if (const AMinionWaveSpawner* Spawner = WaveSpawner.Get(); Spawner && Spawner->IsSpawningWaves() && !MobaGameState->IsMatchOver())
	{
		const FString WaveText = FString::Printf(TEXT("Next wave: %d"), FMath::CeilToInt(FMath::Max(Spawner->GetTimeUntilNextWave(), 0.f)));
		const FVector2D WaveSize = MeasureBoldText(WaveText, NextWaveFontSize);
		DrawBoldText(WaveText, CentreX - WaveSize.X * 0.5f, TimerTop + TimerSize.Y - 4.f, NextWaveFontSize, FLinearColor(0.85f, 0.85f, 0.85f));
	}

	// Structure diamonds level with the countdown: your team on the left, the enemy on the right.
	const ETeam OwnTeam = AMobaGameMode::GetTeamForPlayerIndex(PC->GetLocalPlayerIndex());
	const ETeam EnemyTeam = OwnTeam == ETeam::Red ? ETeam::Blue : ETeam::Red;
	const float DiamondY = TimerTop + TimerSize.Y * 0.5f;
	// Measured on a fixed "00:00" so the diamonds don't shift as the digits change width.
	const float HalfWidth = MeasureBoldText(TEXT("00:00"), TimerFontSize).X * 0.5f + TowerDiamondGap + 6.f;
	DrawStructureDiamonds(OwnTeam, CentreX - HalfWidth, -1.f, DiamondY, OwnStructureColour);
	DrawStructureDiamonds(EnemyTeam, CentreX + HalfWidth, 1.f, DiamondY, EnemyStructureColour);
}

void AMobaPrototypeHUD::DrawMatchStatus(const AMobaPlayerController* PC)
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	if (!MobaGameState)
	{
		return;
	}

	DrawTopBar(PC, MobaGameState);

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

	const float RestartIn = MobaGameState->GetRestartTimeRemaining();
	const FString RestartLine = RestartIn > 0.f
		? FString::Printf(TEXT("New match in %.0f s  (or type RestartMatch)"), FMath::CeilToFloat(RestartIn))
		: FString(TEXT("Type RestartMatch in the console to play again"));
	DrawCentredText(RestartLine, FLinearColor::Gray, CentreY + 50.f, 1.f);
}

void AMobaPrototypeHUD::DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Colour, (Canvas->ClipX - Width) * 0.5f, Y, Font, Scale);
}

namespace
{
	/** Keeps the part of a convex polygon where Dot(P, Normal) <= Offset. */
	TArray<FVector2D> ClipPolygonByLine(const TArray<FVector2D>& In, const FVector2D& Normal, float Offset)
	{
		TArray<FVector2D> Out;
		for (int32 Index = 0; Index < In.Num(); ++Index)
		{
			const FVector2D& A = In[Index];
			const FVector2D& B = In[(Index + 1) % In.Num()];
			const float DistA = FVector2D::DotProduct(A, Normal) - Offset;
			const float DistB = FVector2D::DotProduct(B, Normal) - Offset;
			if (DistA <= 0.f)
			{
				Out.Add(A);
			}
			if ((DistA <= 0.f) != (DistB <= 0.f))
			{
				Out.Add(FMath::Lerp(A, B, DistA / (DistA - DistB)));
			}
		}
		return Out;
	}

	/** Moves every edge of a convex polygon outward by Distance (negative shrinks it), keeping the corners sharp. */
	TArray<FVector2D> OffsetConvexPolygon(const TArray<FVector2D>& In, float Distance)
	{
		const int32 Num = In.Num();
		FVector2D Centroid = FVector2D::ZeroVector;
		for (const FVector2D& P : In)
		{
			Centroid += P / Num;
		}
		// Outward normal of the edge that starts at each point.
		TArray<FVector2D> Normals;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			const FVector2D& A = In[Index];
			const FVector2D& B = In[(Index + 1) % Num];
			FVector2D Normal = FVector2D(B.Y - A.Y, A.X - B.X).GetSafeNormal();
			if (FVector2D::DotProduct(Normal, (A + B) * 0.5f - Centroid) < 0.f)
			{
				Normal = -Normal;
			}
			Normals.Add(Normal);
		}
		TArray<FVector2D> Out;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			const FVector2D& N1 = Normals[(Index + Num - 1) % Num];
			const FVector2D& N2 = Normals[Index];
			// The corner moves along the bisector, far enough that both edges move by Distance.
			Out.Add(In[Index] + (N1 + N2) * (Distance / FMath::Max(1.f + FVector2D::DotProduct(N1, N2), 0.2f)));
		}
		return Out;
	}

	FLinearColor WithAlpha(FLinearColor Colour, float Alpha)
	{
		Colour.A = Alpha;
		return Colour;
	}
}

void AMobaPrototypeHUD::DrawSelectText(const FString& Text, float X, float Y, int32 FontSize, float Scale, const FLinearColor& Colour, bool bCentreX)
{
	UFont* Font = LoadedHeroSelectFont ? LoadedHeroSelectFont.Get() : BarValueFont.Get();
	if (!Font)
	{
		float Width = 0.f;
		float Height = 0.f;
		GetTextSize(Text, Width, Height, nullptr, Scale * FontSize / 12.f);
		DrawText(Text, Colour, bCentreX ? X - Width * 0.5f : X, Y - Height * 0.5f, nullptr, Scale * FontSize / 12.f);
		return;
	}
	FSlateFontInfo FontInfo(Font, FontSize, LoadedHeroSelectFont ? HeroSelectTypeface : BarValueTypeface);
	FontInfo.LetterSpacing = 40; // a little air between letters (thousandths of an em)
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Colour);
	Item.Scale = FVector2D(Scale, Scale);
	Item.bCentreX = bCentreX;
	Item.bCentreY = true;
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.85f * Colour.A), FVector2D(2.f, 2.f));
	Canvas->DrawItem(Item);
}

void AMobaPrototypeHUD::DrawDisc(const FVector2D& Centre, float Radius, const FLinearColor& TopColour, const FLinearColor& BottomColour)
{
	constexpr int32 NumSegments = 48;
	TArray<FVector2D> Points;
	for (int32 Index = 0; Index < NumSegments; ++Index)
	{
		const float Angle = 2.f * PI * Index / NumSegments;
		Points.Add(Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
	}
	DrawConvexPolygon(Points, TopColour, BottomColour);
}

void AMobaPrototypeHUD::DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Colour)
{
	constexpr int32 NumSegments = 64;
	for (int32 Index = 0; Index < NumSegments; ++Index)
	{
		const float A0 = 2.f * PI * Index / NumSegments;
		const float A1 = 2.f * PI * (Index + 1) / NumSegments;
		FCanvasLineItem Line(Centre + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * Radius,
			Centre + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * Radius);
		Line.SetColor(Colour);
		Line.LineThickness = Thickness;
		Line.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Line);
	}
}

void AMobaPrototypeHUD::DrawHeroSelect(const AMobaPlayerController* PC)
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	// Display font: loaded once, only if it has been imported (no warning when it hasn't).
	if (!LoadedHeroSelectFont && !HeroSelectFont.IsNull())
	{
		LoadedHeroSelectFont = HeroSelectFont.Get();
		if (!LoadedHeroSelectFont && FPackageName::DoesPackageExist(HeroSelectFont.ToSoftObjectPath().GetLongPackageName()))
		{
			LoadedHeroSelectFont = HeroSelectFont.LoadSynchronous();
		}
	}

	// Animation clock in real seconds, so it runs even if the game is paused or slowed.
	const float Now = GetWorld()->GetRealTimeSeconds();
	const float DeltaSeconds = LastHeroSelectTime < 0.f ? 0.f : FMath::Clamp(Now - LastHeroSelectTime, 0.f, 0.1f);
	LastHeroSelectTime = Now;

	const int32 Selected = PC->GetSelectedHeroIndex();
	if (Selected != LastSelectedHeroIndex)
	{
		LastSelectedHeroIndex = Selected;
		HeroSelectedAt = Now;
	}
	const bool bLockedIn = PC->IsHeroLockedIn();
	if (bLockedIn && !bWasLockedIn)
	{
		LockedInAt = Now;
	}
	bWasLockedIn = bLockedIn;

	constexpr int32 NumCards = 4;
	FLinearColor Wash = FLinearColor::Transparent;
	for (int32 Index = 0; Index < NumCards; ++Index)
	{
		HeroCardFocus[Index] = FMath::FInterpTo(HeroCardFocus[Index], Index == Selected ? 1.f : 0.f, DeltaSeconds, 10.f);
		if (const FLinearColor* Accent = HeroAccentColours.Find(static_cast<EHeroClass>(Index)))
		{
			Wash += *Accent * HeroCardFocus[Index];
		}
	}

	// Background: dark, tinted from below by the chosen hero's colour.
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	DrawConvexPolygon({ FVector2D(0.f, 0.f), FVector2D(W, 0.f), FVector2D(W, H), FVector2D(0.f, H) },
		FLinearColor(0.01f, 0.01f, 0.03f, 0.93f), FMath::Lerp(FLinearColor(0.02f, 0.02f, 0.04f, 0.93f), WithAlpha(Wash * 0.22f, 0.93f), 0.8f));

	// Title: player label in their team colour, then the heading.
	const ETeam Team = AMobaGameMode::GetTeamForPlayerIndex(PC->GetLocalPlayerIndex());
	const FLinearColor TeamColour = Team == ETeam::Red ? EnemyStructureColour : OwnStructureColour;
	DrawSelectText(FString::Printf(TEXT("PLAYER %d"), PC->GetLocalPlayerIndex() + 1), W * 0.5f, H * 0.065f,
		FMath::RoundToInt(HeroSelectTitleFontSize * 0.45f), 1.f, TeamColour, true);
	DrawSelectText(TEXT("CHOOSE YOUR HERO"), W * 0.5f, H * 0.11f, HeroSelectTitleFontSize, 1.f, FLinearColor::White, true);

	// Card size: four in a row, at most 2.9 times as tall as they are wide.
	const float SideMargin = W * 0.05f;
	const float Gap = W * 0.03f;
	const float CardWidth = FMath::Min((W - SideMargin * 2.f - Gap * (NumCards - 1)) / NumCards, H * 0.3f);
	const float CardHeight = FMath::Min(CardWidth * 2.9f, H * 0.62f);
	const float RowWidth = CardWidth * NumCards + Gap * (NumCards - 1);
	const float CentreY = H * 0.2f + CardHeight * 0.5f;

	// The chosen card is drawn last, so it grows over its neighbours.
	TArray<int32> DrawOrder = { 0, 1, 2, 3 };
	DrawOrder.Sort([this](int32 A, int32 B) { return HeroCardFocus[A] < HeroCardFocus[B]; });
	for (const int32 Index : DrawOrder)
	{
		const TSubclassOf<AHero> HeroClass = GameMode->GetHeroClass(static_cast<EHeroClass>(Index));
		const AHero* Hero = HeroClass ? HeroClass->GetDefaultObject<AHero>() : nullptr;
		if (!Hero)
		{
			continue;
		}
		const FVector2D Centre((W - RowWidth) * 0.5f + CardWidth * 0.5f + Index * (CardWidth + Gap), CentreY);
		const float Pop = Index == Selected ? Now - HeroSelectedAt : -1.f;
		DrawHeroCard(Hero, Index, Centre, FVector2D(CardWidth, CardHeight), HeroCardFocus[Index], Pop,
			bLockedIn && Index == Selected, Now - LockedInAt);
	}
}

void AMobaPrototypeHUD::HandleHeroSelectMouse(AMobaPlayerController* PC)
{
	// Only the keyboard + mouse player, and only while they can still choose.
	if (!PC || PC->UsesGamepad() || PC->IsHeroLockedIn() || !Canvas)
	{
		return;
	}
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->GetMousePosition(MouseX, MouseY))
	{
		return; // mouse outside the game window
	}

	// The mouse is in whole-window pixels; in split-screen this player's screen starts at their view's origin.
	FVector2D Mouse(MouseX, MouseY);
	if (const ULocalPlayer* LocalPlayer = PC->GetLocalPlayer(); LocalPlayer && LocalPlayer->ViewportClient)
	{
		FVector2D ViewportSize;
		LocalPlayer->ViewportClient->GetViewportSize(ViewportSize);
		Mouse -= LocalPlayer->Origin * ViewportSize;
	}

	// Topmost card first: the chosen one is drawn last and grows over its neighbours.
	int32 Hovered = INDEX_NONE;
	{
		const auto IsInside = [&Mouse](const TArray<FVector2D>& Shape)
		{
			// Inside a convex shape = on the same side of every edge.
			float Sign = 0.f;
			for (int32 Index = 0; Index < Shape.Num(); ++Index)
			{
				const FVector2D Edge = Shape[(Index + 1) % Shape.Num()] - Shape[Index];
				const float Cross = FVector2D::CrossProduct(Edge, Mouse - Shape[Index]);
				if (Sign == 0.f)
				{
					Sign = FMath::Sign(Cross);
				}
				else if (Cross * Sign < 0.f)
				{
					return false;
				}
			}
			return Shape.Num() >= 3;
		};
		const int32 Selected = PC->GetSelectedHeroIndex();
		if (Selected >= 0 && Selected < 4 && IsInside(HeroCardShapes[Selected]))
		{
			Hovered = Selected;
		}
		for (int32 Index = 0; Index < 4 && Hovered == INDEX_NONE; ++Index)
		{
			if (IsInside(HeroCardShapes[Index]))
			{
				Hovered = Index;
			}
		}
	}

	// Hovering picks the card only when the mouse moves, so a still cursor doesn't fight the 1-4 / arrow keys.
	const bool bMouseMoved = LastHeroSelectMouse.X >= 0.f && !Mouse.Equals(LastHeroSelectMouse, 0.5f);
	LastHeroSelectMouse = Mouse;
	if (Hovered == INDEX_NONE)
	{
		return;
	}
	if (bMouseMoved && Hovered != PC->GetSelectedHeroIndex())
	{
		PC->SelectHero(Hovered);
	}
	if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		PC->SelectHero(Hovered);
		PC->SkipHeroSelect(); // locks in the highlighted hero, same as Enter
	}
}

FVector2D AMobaPrototypeHUD::MeasureSelectText(const FString& Text, int32 FontSize) const
{
	UFont* Font = LoadedHeroSelectFont ? LoadedHeroSelectFont.Get() : BarValueFont.Get();
	if (Font && FSlateApplication::IsInitialized())
	{
		FSlateFontInfo FontInfo(Font, FontSize, LoadedHeroSelectFont ? HeroSelectTypeface : BarValueTypeface);
		FontInfo.LetterSpacing = 40;
		return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, FontInfo);
	}
	return FVector2D(Text.Len() * FontSize * 0.6f, FontSize * 1.3f);
}

void AMobaPrototypeHUD::DrawHeroCard(const AHero* Hero, int32 Index, const FVector2D& Centre, const FVector2D& Size,
	float Focus, float Pop, bool bLockedIn, float LockAge)
{
	const EHeroClass HeroClass = static_cast<EHeroClass>(Index);
	const FLinearColor* AccentPtr = HeroAccentColours.Find(HeroClass);
	const FLinearColor Accent = AccentPtr ? *AccentPtr : FLinearColor(0.9f, 0.72f, 0.35f);
	const float W = Size.X;
	const float H = Size.Y;
	const float HalfW = W * 0.5f;
	const float HalfH = H * 0.5f;

	// Selection animation, all from Pop (seconds since chosen): a springy bounce in size,
	// a light sweep across the card and a ring bursting out of the portrait.
	const bool bAnimating = Pop >= 0.f && Pop < HeroSelectAnimDuration;
	const float Anim = bAnimating ? Pop / HeroSelectAnimDuration : 1.f;
	const float Bounce = Pop >= 0.f ? 0.07f * FMath::Exp(-7.f * Pop) * FMath::Sin(16.f * Pop) : 0.f;
	const float Scale = FMath::Lerp(HeroCardIdleScale, HeroCardSelectedScale, Focus) + Bounce;
	const float Lift = -H * 0.03f * Focus;
	const float Dim = FMath::Lerp(0.45f, 1.f, Focus);

	// Card-space point (origin at the card's centre, before leaning) to screen.
	const auto ToScreen = [&](const FVector2D& Local)
	{
		return Centre + FVector2D(Local.X - Local.Y * HeroCardSlant, Local.Y) * Scale + FVector2D(0.f, Lift);
	};
	const auto ToScreenAll = [&](const TArray<FVector2D>& Points)
	{
		TArray<FVector2D> Out;
		for (const FVector2D& P : Points)
		{
			Out.Add(ToScreen(P));
		}
		return Out;
	};

	// Shape: a leaning card with its top-right and bottom-left corners cut off.
	const float Cut = W * HeroCardCorner;
	const TArray<FVector2D> LocalShape = {
		FVector2D(-HalfW, -HalfH),
		FVector2D(HalfW - Cut, -HalfH),
		FVector2D(HalfW, -HalfH + Cut),
		FVector2D(HalfW, HalfH),
		FVector2D(-HalfW + Cut, HalfH),
		FVector2D(-HalfW, HalfH - Cut),
	};
	const TArray<FVector2D> Shape = ToScreenAll(LocalShape);
	HeroCardShapes[Index] = Shape; // for the mouse

	// Glow (chosen card only), dark rim, border, body.
	if (Focus > 0.01f)
	{
		const float Pulse = 0.85f + 0.15f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 3.f);
		DrawConvexPolygon(OffsetConvexPolygon(Shape, 18.f), WithAlpha(Accent, 0.06f * Focus * Pulse), WithAlpha(Accent, 0.06f * Focus * Pulse));
		DrawConvexPolygon(OffsetConvexPolygon(Shape, 11.f), WithAlpha(Accent, 0.12f * Focus * Pulse), WithAlpha(Accent, 0.12f * Focus * Pulse));
		DrawConvexPolygon(OffsetConvexPolygon(Shape, 6.f), WithAlpha(Accent, 0.25f * Focus * Pulse), WithAlpha(Accent, 0.25f * Focus * Pulse));
	}
	DrawConvexPolygon(OffsetConvexPolygon(Shape, 4.5f), FLinearColor(0.f, 0.f, 0.f, 0.8f), FLinearColor(0.f, 0.f, 0.f, 0.8f));
	const FLinearColor Border = FMath::Lerp(FLinearColor(0.35f, 0.35f, 0.4f), Accent, Focus);
	DrawConvexPolygon(OffsetConvexPolygon(Shape, 3.f), WithAlpha(Border, 1.f), WithAlpha(Border * 0.45f, 1.f));
	const FLinearColor BodyTop = FMath::Lerp(FLinearColor(0.07f, 0.07f, 0.1f, 0.97f), WithAlpha(Accent * 0.28f, 0.97f), 0.5f * Focus + 0.15f);
	DrawConvexPolygon(Shape, BodyTop, FLinearColor(0.02f, 0.02f, 0.035f, 0.97f));

	// Light sweep: a slanted bright band crossing the card from left to right.
	if (bAnimating)
	{
		const FVector2D BandNormal(1.f, 0.45f);
		const float Travel = FMath::Lerp(-HalfW - HalfH * 0.45f - W * 0.3f, HalfW + HalfH * 0.45f + W * 0.3f, FMath::InterpEaseOut(0.f, 1.f, Anim, 2.f));
		const float BandHalf = W * 0.16f;
		TArray<FVector2D> Band = ClipPolygonByLine(LocalShape, BandNormal, Travel + BandHalf);
		Band = ClipPolygonByLine(Band, -BandNormal, -(Travel - BandHalf));
		if (Band.Num() >= 3)
		{
			const float Alpha = 0.28f * (1.f - Anim);
			DrawConvexPolygon(ToScreenAll(Band), FLinearColor(1.f, 1.f, 1.f, Alpha), FLinearColor(1.f, 1.f, 1.f, Alpha * 0.3f));
		}
	}

	// Hotkey number in the top-left corner.
	DrawSelectText(FString::FromInt(Index + 1), ToScreen(FVector2D(-HalfW + W * 0.11f, -HalfH + H * 0.045f)).X,
		ToScreen(FVector2D(-HalfW + W * 0.11f, -HalfH + H * 0.045f)).Y, 18, Scale, WithAlpha(Accent, 0.4f + 0.5f * Focus), true);

	// Portrait: a coloured circle, the hero cut-out over it (bigger than the circle, so the head
	// sticks out), lifted further out of the card when chosen.
	const float Radius = W * 0.4f * Scale;
	const FVector2D DiscCentre = ToScreen(FVector2D(0.f, -HalfH + H * 0.29f));
	DrawDisc(DiscCentre, Radius, WithAlpha(Accent * 0.55f * Dim, 0.95f), WithAlpha(Accent * 0.12f * Dim, 0.95f));
	DrawRing(DiscCentre, Radius, 2.f, WithAlpha(Accent, 0.4f + 0.5f * Focus));
	if (bAnimating)
	{
		DrawRing(DiscCentre, Radius * (1.f + 0.7f * FMath::InterpEaseOut(0.f, 1.f, Anim, 2.f)), 3.f * (1.f - Anim) + 1.f, WithAlpha(Accent, 1.f - Anim));
	}
	if (const TObjectPtr<UTexture2D>* Portrait = HeroPortraits.Find(HeroClass); Portrait && *Portrait)
	{
		const float PortraitSize = Radius * 2.15f * (1.f + 0.08f * Focus + Bounce);
		const FVector2D PortraitCentre = DiscCentre + FVector2D(0.f, -Radius * (0.04f + 0.08f * Focus));
		DrawTexture(*Portrait, PortraitCentre.X - PortraitSize * 0.5f, PortraitCentre.Y - PortraitSize * 0.5f, PortraitSize, PortraitSize,
			0.f, 0.f, 1.f, 1.f, FLinearColor(Dim, Dim, Dim, 1.f));
	}

	// Name in bold under the portrait, with a thin divider and a diamond under it.
	const float NameLocalY = -HalfH + H * 0.29f + W * 0.4f + H * 0.07f;
	const FVector2D NamePos = ToScreen(FVector2D(0.f, NameLocalY));
	DrawSelectText(UEnum::GetDisplayValueAsText(Hero->GetHeroClass()).ToString().ToUpper(), NamePos.X, NamePos.Y,
		HeroNameFontSize, Scale, FLinearColor(Dim, Dim, Dim, 1.f), true);
	const float DividerLocalY = NameLocalY + H * 0.05f;
	{
		const FVector2D A = ToScreen(FVector2D(-HalfW * 0.6f, DividerLocalY));
		const FVector2D B = ToScreen(FVector2D(HalfW * 0.6f, DividerLocalY));
		FCanvasLineItem Line(A, B);
		Line.SetColor(WithAlpha(Accent, 0.35f + 0.4f * Focus));
		Line.LineThickness = 1.5f;
		Line.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Line);
		const FVector2D Mid = ToScreen(FVector2D(0.f, DividerLocalY));
		DrawDiamond(Mid.X, Mid.Y, 5.f * Scale, WithAlpha(Accent, 0.6f + 0.4f * Focus));
	}

	// The four abilities: icon on the left, name beside it.
	const float RowsTop = DividerLocalY + H * 0.03f;
	const float RowsBottom = HalfH - H * 0.04f;
	const float RowHeight = (RowsBottom - RowsTop) / 4.f;
	const float IconSize = FMath::Min(RowHeight * 0.95f, W * HeroAbilityIconWidth);
	const float IconLeft = -HalfW + W * 0.08f;
	const float TextLeft = IconLeft + IconSize + W * 0.05f;
	const float TextRoom = HalfW - W * 0.04f - TextLeft; // up to just inside the right edge
	for (int32 Slot = 0; Slot < 4 && Slot < Hero->GetNumAbilities(); ++Slot)
	{
		const UAbility* Ability = Hero->GetAbility(Slot);
		if (!Ability)
		{
			continue;
		}
		const float RowCentreY = RowsTop + RowHeight * (Slot + 0.5f);
		const FVector2D IconCentre = ToScreen(FVector2D(IconLeft + IconSize * 0.5f, RowCentreY));
		const float ScaledIcon = IconSize * Scale;
		if (Ability->Icon)
		{
			DrawTexture(Ability->Icon, IconCentre.X - ScaledIcon * 0.5f, IconCentre.Y - ScaledIcon * 0.5f, ScaledIcon, ScaledIcon,
				0.f, 0.f, 1.f, 1.f, FLinearColor(Dim, Dim, Dim, 1.f));
		}
		else
		{
			// No icon yet: a diamond in the hero's colour with the ability's first letter.
			DrawDiamond(IconCentre.X, IconCentre.Y, ScaledIcon * 0.48f, WithAlpha(Accent * 0.5f * Dim, 1.f));
			DrawSelectText(Ability->AbilityName.ToString().Left(1).ToUpper(), IconCentre.X, IconCentre.Y,
				FMath::RoundToInt(IconSize * 0.42f), Scale, FLinearColor(Dim, Dim, Dim, 1.f), true);
		}
		const FLinearColor NameColour = Ability->bIsUltimate ? FLinearColor(1.f, 0.72f, 0.3f) : FLinearColor(0.92f, 0.92f, 0.95f);
		const FVector2D NamePosition = ToScreen(FVector2D(TextLeft, RowCentreY));
		// Long names shrink to fit the room left beside the bigger icon.
		const FString AbilityName = Ability->AbilityName.ToString();
		const float NameWidth = MeasureSelectText(AbilityName, HeroAbilityFontSize).X;
		const float Fit = NameWidth > TextRoom && NameWidth > 0.f ? TextRoom / NameWidth : 1.f;
		DrawSelectText(AbilityName, NamePosition.X, NamePosition.Y, HeroAbilityFontSize, Scale * Fit,
			NameColour * FLinearColor(Dim, Dim, Dim, 1.f), false);
	}

	// Locked in: a white flash over the card, then a green stamp that slams down over the portrait.
	if (bLockedIn)
	{
		const float Flash = 0.55f * FMath::Exp(-8.f * LockAge);
		if (Flash > 0.01f)
		{
			DrawConvexPolygon(Shape, FLinearColor(1.f, 1.f, 1.f, Flash), FLinearColor(1.f, 1.f, 1.f, Flash * 0.5f));
		}
		const float StampScale = Scale * (1.f + 0.9f * FMath::Exp(-14.f * LockAge));
		const float StampAlpha = FMath::Clamp(LockAge * 8.f, 0.f, 1.f);
		const float StampLocalY = -HalfH + H * 0.29f + W * 0.3f;
		const float BandHalfH = H * 0.03f;
		DrawConvexPolygon(ToScreenAll({
				FVector2D(-HalfW, StampLocalY - BandHalfH), FVector2D(HalfW, StampLocalY - BandHalfH),
				FVector2D(HalfW, StampLocalY + BandHalfH), FVector2D(-HalfW, StampLocalY + BandHalfH) }),
			FLinearColor(0.f, 0.f, 0.f, 0.75f * StampAlpha), FLinearColor(0.f, 0.f, 0.f, 0.75f * StampAlpha));
		const FVector2D StampPos = ToScreen(FVector2D(0.f, StampLocalY));
		DrawSelectText(TEXT("LOCKED IN"), StampPos.X, StampPos.Y, 20, StampScale, FLinearColor(0.35f, 1.f, 0.45f, StampAlpha), true);
	}
}
