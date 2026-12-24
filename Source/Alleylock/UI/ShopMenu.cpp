#include "UI/ShopMenu.h"
#include "Audio/SfxSubsystem.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor ShopTextColour(0.68f, 0.7f, 0.82f);
	const FLinearColor ShopDimColour(0.42f, 0.44f, 0.56f);

	int32 ShopFont(float Pixels, float S)
	{
		return FMath::Max(6, FMath::RoundToInt(Pixels * S));
	}

	FBox2D BoxAround(const FVector2D& Centre, float HalfSize)
	{
		return FBox2D(Centre - FVector2D(HalfSize, HalfSize), Centre + FVector2D(HalfSize, HalfSize));
	}

	FBox2D Grown(const FBox2D& Box, float Scale)
	{
		const FVector2D Half = Box.GetExtent() * Scale;
		return FBox2D(Box.GetCenter() - Half, Box.GetCenter() + Half);
	}

	/** 0 to 1 with a small overshoot before it settles. */
	float Springy(float Alpha)
	{
		const float T = Alpha - 1.f;
		return Alpha <= 0.f ? 0.f : 1.f + 2.7f * T * T * T + 1.7f * T * T;
	}

	FString WithCommas(int32 Number)
	{
		return FText::AsNumber(Number, &FNumberFormattingOptions::DefaultWithGrouping()).ToString();
	}

	int32 FindSlotOf(const FShopMenuView& View, FName Id)
	{
		return View.Slots.IndexOfByPredicate([Id](const FShopItem& Slot) { return Slot.Id == Id; });
	}
}

UShopMenu::UShopMenu()
{
	RarityColours = {
		FLinearColor(0.62f, 0.69f, 0.78f), // common: steel
		FLinearColor(0.25f, 0.88f, 0.48f), // uncommon: green
		FLinearColor(0.18f, 0.66f, 1.f),   // rare: blue
		FLinearColor(0.71f, 0.36f, 1.f),   // epic: violet
		FLinearColor(1.f, 0.71f, 0.15f),   // legendary: gold
	};
	static ConstructorHelpers::FObjectFinder<UTexture2D> GoldTexture(TEXT("/Game/UI/HudIcons/T_HUD_Gold.T_HUD_Gold"));
	GoldIcon = GoldTexture.Object;
}

FLinearColor UShopMenu::GetColour(const FShopItem& Item) const
{
	const int32 Index = static_cast<int32>(Item.Rarity);
	return RarityColours.IsValidIndex(Index) ? RarityColours[Index] : ColourA;
}

// ---------------------------------------------------------------- Input

void UShopMenu::Update(UCanvas* Canvas, AMobaPlayerController* PC, const FVector2D* Mouse, float HudTop)
{
	const UWorld* World = PC ? PC->GetWorld() : nullptr;
	if (!Canvas || !World)
	{
		return;
	}

	// Real time, like the escape menu.
	const float Now = World->GetRealTimeSeconds();
	const float DeltaSeconds = LastTime < 0.f ? 0.f : FMath::Clamp(Now - LastTime, 0.f, 0.1f);
	LastTime = Now;

	const bool bOpen = PC->IsShopOpen();
	PromptShown = FMath::FInterpConstantTo(PromptShown, !bOpen && PC->CanUseShop() ? 1.f : 0.f, DeltaSeconds, 4.f);
	DrawPrompt(Canvas, PromptShown, Now, HudTop, PC->UsesGamepad());

	Shown.Openness = FMath::FInterpConstantTo(Shown.Openness, bOpen ? 1.f : 0.f, DeltaSeconds, 1.f / FMath::Max(FadeTime, 0.01f));
	if (bOpen)
	{
		const bool bJustOpened = !bWasOpen;
		if (bJustOpened)
		{
			const float Openness = Shown.Openness;
			Shown = FShopMenuView();
			Shown.Openness = Openness;
			Shown.Age = 0.f;
			LastClicked = INDEX_NONE;
		}
		// Not on the frame it opened: the same press must not also do something in the shop.
		else if (!World->IsPaused())
		{
			HandleKeys(PC, Shown);
			if (Mouse && PC->IsShopOpen())
			{
				HandleMouse(PC, Shown, *Mouse, MakeLayout(FVector2D(Canvas->ClipX, Canvas->ClipY), 0.f));
			}
		}

		Shown.Age += DeltaSeconds;
		Shown.SelectedAge += DeltaSeconds;
		for (int32 Index = Shown.Flights.Num() - 1; Index >= 0; --Index)
		{
			Shown.Flights[Index].Age += DeltaSeconds;
			if (Shown.Flights[Index].Age > FlightTime + 0.5f) // the landing ring is over too
			{
				Shown.Flights.RemoveAt(Index);
			}
		}

		// Anything new in a slot flies there from its place in the shop.
		const TArray<FShopItem> OldSlots = Shown.Slots;
		const int32 OldSelected = Shown.Selected;
		ReadGame(*PC, Shown);
		for (int32 Slot = 0; Slot < Shown.Slots.Num(); ++Slot)
		{
			const FName Id = Shown.Slots[Slot].Id;
			if (OldSlots.IsValidIndex(Slot) && OldSlots[Slot].Id == Id)
			{
				continue;
			}
			Shown.Flights.RemoveAll([Slot](const FShopFlight& Flight) { return Flight.Slot == Slot; });
			if (!bJustOpened && !Id.IsNone())
			{
				FShopFlight& Flight = Shown.Flights.AddDefaulted_GetRef();
				Flight.Slot = Slot;
				Flight.Item = Shown.Items.IndexOfByPredicate([Id](const FShopItem& Item) { return Item.Id == Id; });
			}
		}
		if (bJustOpened || Shown.Selected != OldSelected)
		{
			Shown.SelectedAge = 0.f;
		}
		ShownGold = bJustOpened ? Shown.Gold : FMath::FInterpTo(ShownGold, Shown.Gold, DeltaSeconds, 10.f);
	}
	bWasOpen = PC->IsShopOpen();

	if (Shown.Openness > 0.f)
	{
		Draw(Canvas, Shown);
	}
}

void UShopMenu::ReadGame(const AMobaPlayerController& PC, FShopMenuView& View) const
{
	const AMobaGameMode* GameMode = PC.GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const AMobaPlayerState* PlayerState = PC.GetPlayerState<AMobaPlayerState>();
	if (!GameMode || !PlayerState)
	{
		return;
	}
	if (View.Items.IsEmpty()) // what is for sale doesn't change while the shop is open
	{
		View.Items = GameMode->GetShopItems();
		View.Items.SetNum(FMath::Min(View.Items.Num(), Columns * MaxRows));
	}
	View.Slots = PlayerState->GetInventory()->GetSlots();
	View.Stored.Reset();
	for (const FShopItem& Item : PlayerState->GetInventory()->GetStoredItems())
	{
		View.Stored.Add(Item.Id);
	}
	View.Gold = PlayerState->GetGold();
	View.Selected = PC.GetSelectedShopItem();
	View.SellPrice = View.Items.IsValidIndex(View.Selected) ? GameMode->GetSellPrice(View.Items[View.Selected]) : 0;
	View.Message = PC.GetShopMessage(View.bMessageGood, View.MessageAge).ToString();
	View.bGamepad = PC.UsesGamepad();
}

void UShopMenu::HandleKeys(AMobaPlayerController* PC, const FShopMenuView& View)
{
	const int32 Num = View.Items.Num();
	if (Num == 0)
	{
		return;
	}
	const int32 Selected = PC->GetSelectedShopItem();
	const int32 Row = Selected / Columns;
	const int32 Column = Selected % Columns;
	const int32 NumRows = FMath::DivideAndRoundUp(Num, Columns);

	// Left / right stay in the row, up / down in the column; both wrap around.
	const auto Go = [&](int32 NewRow, int32 NewColumn)
	{
		PC->SelectShopItem(FMath::Min(((NewRow + NumRows) % NumRows) * Columns + (NewColumn + Columns) % Columns, Num - 1));
	};
	if (Neon::AnyJustPressed(PC, { EKeys::Left, EKeys::Gamepad_DPad_Left }))
	{
		Go(Row, Column - 1);
	}
	else if (Neon::AnyJustPressed(PC, { EKeys::Right, EKeys::Gamepad_DPad_Right }))
	{
		Go(Row, Column + 1);
	}
	else if (Neon::AnyJustPressed(PC, { EKeys::Up, EKeys::Gamepad_DPad_Up }))
	{
		Go(Row - 1, Column);
	}
	else if (Neon::AnyJustPressed(PC, { EKeys::Down, EKeys::Gamepad_DPad_Down }))
	{
		Go(Row + 1, Column);
	}

	const FKey SlotKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
	for (int32 Slot = 0; Slot < FMath::Min(View.Slots.Num(), MaxLoadout); ++Slot)
	{
		if (PC->WasInputKeyJustPressed(SlotKeys[Slot]) && !View.Slots[Slot].IsEmpty())
		{
			const FName Id = View.Slots[Slot].Id;
			PC->SelectShopItem(View.Items.IndexOfByPredicate([Id](const FShopItem& Item) { return Item.Id == Id; }));
		}
	}

	if (Neon::AnyJustPressed(PC, { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }))
	{
		PC->UseShopItem(PC->GetSelectedShopItem());
	}
	else if (Neon::AnyJustPressed(PC, { EKeys::BackSpace, EKeys::Gamepad_FaceButton_Left }))
	{
		PC->SellItem(PC->GetSelectedShopItem());
	}
	else if (PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) // Escape: see UEscapeMenu
	{
		PC->CloseShop();
	}
}

void UShopMenu::HandleMouse(AMobaPlayerController* PC, FShopMenuView& View, const FVector2D& Mouse, const FLayout& Layout)
{
	int32 Hovered = INDEX_NONE;
	for (int32 Index = 0; Index < View.Items.Num(); ++Index)
	{
		if (Layout.Cards[Index].IsInside(Mouse))
		{
			Hovered = Index;
		}
	}
	for (int32 Slot = 0; Slot < FMath::Min(View.Slots.Num(), MaxLoadout); ++Slot)
	{
		if (Layout.Slots[Slot].IsInside(Mouse) && !View.Slots[Slot].IsEmpty())
		{
			const FName Id = View.Slots[Slot].Id;
			Hovered = View.Items.IndexOfByPredicate([Id](const FShopItem& Item) { return Item.Id == Id; });
		}
	}
	const EShopButton Button = Layout.UseButton.IsInside(Mouse) ? EShopButton::Use
		: Layout.SellButton.IsInside(Mouse) ? EShopButton::Sell : EShopButton::None;

	if ((Hovered != View.Hovered && Hovered != INDEX_NONE) || (Button != View.HoveredButton && Button != EShopButton::None))
	{
		USfxSubsystem::Play(this, ESfx::UiHover);
	}
	View.Hovered = Hovered;
	View.HoveredButton = Button;

	if (!PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		return;
	}
	if (Button == EShopButton::Use)
	{
		PC->UseShopItem(PC->GetSelectedShopItem());
	}
	else if (Button == EShopButton::Sell)
	{
		const FName Id = View.Items.IsValidIndex(View.Selected) ? View.Items[View.Selected].Id : NAME_None;
		if (FindSlotOf(View, Id) != INDEX_NONE || View.Stored.Contains(Id)) // the button isn't there otherwise
		{
			PC->SellItem(PC->GetSelectedShopItem());
		}
	}
	else if (Hovered != INDEX_NONE)
	{
		const bool bDoubleClick = Hovered == LastClicked && LastTime - LastClickTime < 0.35f;
		PC->SelectShopItem(Hovered);
		if (bDoubleClick)
		{
			PC->UseShopItem(Hovered);
		}
		LastClicked = bDoubleClick ? INDEX_NONE : Hovered;
		LastClickTime = LastTime;
	}
}

// ---------------------------------------------------------------- Drawing

UShopMenu::FLayout UShopMenu::MakeLayout(const FVector2D& Screen, float Rise)
{
	FLayout Layout;
	const float S = FMath::Min(Screen.Y / 1040.f, Screen.X / 990.f);
	Layout.S = S;
	const FVector2D Size(960.f, 978.f);
	const FVector2D Origin = Screen * 0.5f - Size * 0.5f * S + FVector2D(0.f, Rise * S);
	const auto At = [&](float X, float Y, float Width, float Height)
	{
		return FBox2D(Origin + FVector2D(X, Y) * S, Origin + FVector2D(X + Width, Y + Height) * S);
	};

	Layout.Shop = At(0.f, 0.f, 960.f, 782.f);
	for (int32 Index = 0; Index < Columns * MaxRows; ++Index)
	{
		Layout.Cards[Index] = At(32.f + 114.f * (Index % Columns), 116.f + 132.f * (Index / Columns), 104.f, 104.f);
	}
	Layout.Details = At(620.f, 98.f, 308.f, 654.f);
	Layout.UseButton = At(636.f, 618.f, 276.f, 56.f);
	Layout.SellButton = At(636.f, 686.f, 276.f, 46.f);
	Layout.Loadout = At(0.f, 796.f, 960.f, 182.f);
	for (int32 Slot = 0; Slot < MaxLoadout; ++Slot)
	{
		Layout.Slots[Slot] = At(32.f + 181.f * Slot, 796.f + 48.f, 172.f, 92.f);
	}
	return Layout;
}

void UShopMenu::DrawPrompt(UCanvas* Canvas, float PromptAlpha, float Time, float HudTop, bool bGamepad)
{
	if (PromptAlpha <= 0.f || !Begin(Canvas))
	{
		return;
	}
	const float S = FMath::Min(Canvas->ClipY / 1080.f, Canvas->ClipX / 860.f);
	const float Alpha = FMath::Clamp(PromptAlpha, 0.f, 1.f);
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Time * 3.2f);
	const FVector2D Centre(Canvas->ClipX * 0.5f, HudTop - 96.f * S + 40.f * S * (1.f - Springy(Alpha)));

	const FString Key = bGamepad ? TEXT("VIEW") : TEXT("B");
	const FString Text = TEXT("OPEN ITEM SHOP");
	const int32 TextSize = ShopFont(17.f, S);
	const int32 KeySize = ShopFont(bGamepad ? 12.f : 18.f, S);
	const float KeyWidth = FMath::Max(40.f * S, Measure(Key, KeySize).X + 20.f * S);
	const float Width = KeyWidth + Measure(Text, TextSize).X + 58.f * S;
	const FBox2D Box(Centre - FVector2D(Width * 0.5f, 30.f * S), Centre + FVector2D(Width * 0.5f, 30.f * S));

	// Dark glass with a border from cyan to violet that breathes.
	const TArray<FVector2D> Shape = Neon::CutBox(Box, 14.f * S);
	FillShape(Shape, FLinearColor(0.022f, 0.024f, 0.058f, 0.88f * Alpha), FLinearColor(0.009f, 0.009f, 0.026f, 0.88f * Alpha));
	const auto Border = [&](const FVector2D& P) { return FMath::Lerp(ColourA, ColourB, FMath::Clamp((P.X - Box.Min.X) / Width, 0.0, 1.0)); };
	DrawGlowLine(Shape, true, (9.f + 6.f * Pulse) * S, [&](const FVector2D& P) { return Neon::Faded(Border(P), (0.2f + 0.25f * Pulse) * Alpha); });
	DrawGlowLine(Shape, true, 1.8f * S, [&](const FVector2D& P) { return Neon::Faded(Border(P), Alpha); });

	// The key.
	const FVector2D KeyCentre(Box.Min.X + 16.f * S + KeyWidth * 0.5f, Centre.Y);
	const FVector2D KeyHalf(KeyWidth * 0.5f, 20.f * S);
	const TArray<FVector2D> KeyShape = Neon::CutBox(FBox2D(KeyCentre - KeyHalf, KeyCentre + KeyHalf), 7.f * S);
	FillShape(KeyShape, Neon::Faded(FLinearColor::White, Alpha), FLinearColor(0.7f, 0.85f, 1.f, Alpha));
	DrawLabel(Key, KeyCentre, KeySize, 1.f, FLinearColor(0.01f, 0.012f, 0.04f, Alpha));
	DrawLeftLabel(Text, FVector2D(KeyCentre.X + KeyHalf.X + 16.f * S, Centre.Y), TextSize, Neon::Faded(FLinearColor::White, Alpha));
	End();
}

void UShopMenu::Draw(UCanvas* Canvas, const FShopMenuView& View)
{
	if (!Begin(Canvas))
	{
		return;
	}
	const FVector2D Screen(Canvas->ClipX, Canvas->ClipY);
	const float Alpha = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(View.Openness, 0.f, 1.f), 2.f);
	const FLinearColor Dark(0.004f, 0.004f, 0.016f, Darkness * Alpha);
	DrawQuad(FVector2D::ZeroVector, Screen, Dark, Dark);

	const FLayout Layout = MakeLayout(Screen, 26.f * (1.f - Alpha));
	const float S = Layout.S;
	DrawPanel(Layout.Shop, S, Alpha);

	// Title on the left, gold on the right, a line under both.
	const float HeaderY = Layout.Shop.Min.Y + 46.f * S;
	const int32 TitleSize = ShopFont(29.f, S);
	const FString Title = TEXT("ITEM SHOP");
	DrawGlowLabel(Title, FVector2D(Layout.Shop.Min.X + 34.f * S + Measure(Title, TitleSize).X * 0.5f, HeaderY), TitleSize, 1.f,
		Neon::Faded(FLinearColor::White, Alpha), ColourA, 3.f * S, Alpha);
	const FString Gold = WithCommas(bWasOpen || ShownGold > 0.f ? FMath::RoundToInt(ShownGold) : View.Gold);
	const int32 GoldSize = ShopFont(23.f, S);
	const float GoldWidth = Measure(Gold, GoldSize).X;
	const float Right = Layout.Shop.Max.X - 40.f * S;
	DrawLeftLabel(Gold, FVector2D(Right - GoldWidth, HeaderY), GoldSize, Neon::Faded(GoldColour, Alpha));
	DrawPicture(GoldIcon, BoxAround(FVector2D(Right - GoldWidth - 28.f * S, HeaderY), 18.f * S), Neon::Faded(FLinearColor::White, Alpha));
	TArray<FVector2D> Line;
	for (int32 Index = 0; Index <= 24; ++Index)
	{
		Line.Add(FVector2D(FMath::Lerp(Layout.Shop.Min.X + 20.f * S, Layout.Shop.Max.X - 20.f * S, Index / 24.0), Layout.Shop.Min.Y + 82.f * S));
	}
	DrawGlowLine(Line, false, 2.f * S, [&](const FVector2D& P)
	{
		return Neon::Faded(FMath::Lerp(ColourA, ColourB, float((P.X - Layout.Shop.Min.X) / Layout.Shop.GetSize().X)), 0.9f * Alpha);
	}, true);

	// The chosen card last, so its glow lies over its neighbours.
	const int32 NumCards = FMath::Min(View.Items.Num(), Columns * MaxRows);
	for (int32 Index = 0; Index < NumCards; ++Index)
	{
		if (Index % Columns == 0)
		{
			const FBox2D& First = Layout.Cards[Index];
			const FString Rarity = GetRarityName(View.Items[Index].Rarity);
			const int32 Size = ShopFont(9.f, S);
			const float RowAlpha = Alpha * Neon::Ramp(View.Age, 0.05f * (Index / Columns), 0.2f);
			const FLinearColor Colour = GetColour(View.Items[Index]);
			DrawLeftLabel(Rarity, FVector2D(First.Min.X, First.Min.Y - 11.f * S), Size, Neon::Faded(Colour, RowAlpha));
			const float LineY = First.Min.Y - 11.f * S;
			DrawGlowLine({ FVector2D(First.Min.X + Measure(Rarity, Size).X + 10.f * S, LineY), FVector2D(Layout.Cards[Index + Columns - 1].Max.X, LineY) },
				false, 1.2f * S, [&](const FVector2D&) { return Neon::Faded(Colour, 0.35f * RowAlpha); });
		}
		if (Index != View.Selected)
		{
			DrawCard(Layout, View, Index, Alpha);
		}
	}
	if (View.Selected >= 0 && View.Selected < NumCards)
	{
		DrawCard(Layout, View, View.Selected, Alpha);
		DrawDetails(Layout, View, Alpha);
	}
	DrawLoadout(Layout, View, Alpha);

	// New items on their way into the loadout: along an arc, shrinking to the slot's size, with a short trail.
	for (const FShopFlight& Flight : View.Flights)
	{
		if (!View.Items.IsValidIndex(Flight.Item) || Flight.Item >= NumCards || Flight.Slot < 0 || Flight.Slot >= MaxLoadout)
		{
			continue;
		}
		const FBox2D& Slot = Layout.Slots[Flight.Slot];
		const FVector2D From = Layout.Cards[Flight.Item].GetCenter();
		const FVector2D To(Slot.Min.X + 46.f * S, Slot.GetCenter().Y);
		const FLinearColor Colour = GetColour(View.Items[Flight.Item]);
		if (Flight.Age >= FlightTime)
		{
			const float Land = Neon::Ramp(Flight.Age, FlightTime, 0.45f);
			if (Land < 1.f)
			{
				DrawNeon(Neon::MakeArc(To, FMath::Lerp(30.f, 74.f, FMath::InterpEaseOut(0.f, 1.f, Land, 2.f)) * S, 0.f, 356.f), true, 3.f * S * (1.f - Land),
					0.9f * FMath::Square(1.f - Land) * Alpha, [&](const FVector2D&) { return Colour; });
			}
			continue;
		}
		for (int32 Ghost = 4; Ghost >= 0; --Ghost)
		{
			const float T = FMath::InterpEaseInOut(0.f, 1.f, Neon::Ramp(Flight.Age - Ghost * 0.022f, 0.f, FlightTime), 2.f);
			const FVector2D Place = FMath::Lerp(From, To, double(T)) - FVector2D(0.f, FMath::Sin(T * PI) * 46.f * S);
			DrawPicture(View.Items[Flight.Item].Icon, BoxAround(Place, FMath::Lerp(46.f, 38.f, T) * S),
				Neon::Faded(FLinearColor::White, Alpha * (Ghost == 0 ? 1.f : 0.22f - 0.04f * Ghost)));
		}
	}
	End();
}

void UShopMenu::DrawPanel(const FBox2D& Box, float S, float Alpha)
{
	// The same glass as the escape menu, with a border from cyan (left) to violet (right).
	const TArray<FVector2D> Shape = Neon::CutBox(Box, 30.f * S);
	FillShape(Shape, FLinearColor(0.022f, 0.024f, 0.058f, 0.95f * Alpha), FLinearColor(0.009f, 0.009f, 0.026f, 0.95f * Alpha));
	const auto Border = [&](const FVector2D& P) { return FMath::Lerp(ColourA, ColourB, FMath::Clamp((P.X - Box.Min.X) / Box.GetSize().X, 0.0, 1.0)); };
	DrawGlowLine(Shape, true, 12.f * S, [&](const FVector2D& P) { return Neon::Faded(Border(P), 0.3f * Alpha); });
	DrawGlowLine(Shape, true, 2.2f * S, [&](const FVector2D& P) { return Neon::Faded(FMath::Lerp(Border(P), FLinearColor::White, 0.3f), Alpha); });
}

void UShopMenu::DrawCard(const FLayout& Layout, const FShopMenuView& View, int32 Index, float Alpha)
{
	const FShopItem& Item = View.Items[Index];
	const float S = Layout.S;
	const bool bSelected = Index == View.Selected;
	const bool bHovered = Index == View.Hovered;
	const bool bEquipped = FindSlotOf(View, Item.Id) != INDEX_NONE;
	const bool bStored = View.Stored.Contains(Item.Id);
	const bool bOwned = bEquipped || bStored;
	const bool bAffordable = bOwned || View.Gold >= Item.Cost;
	const FLinearColor Colour = GetColour(Item);

	// The cards pop in one after another; the chosen one bounces.
	const float In = Neon::Ramp(View.Age, 0.05f * (Index / Columns) + 0.025f * (Index % Columns), 0.24f);
	Alpha *= In;
	if (Alpha <= 0.f)
	{
		return;
	}
	const float Pop = bSelected ? 0.06f * FMath::Exp(-7.f * View.SelectedAge) * FMath::Cos(View.SelectedAge * 22.f) : 0.f;
	const FBox2D Box = Grown(Layout.Cards[Index], FMath::Lerp(0.8f, 1.f, Springy(In)) * (1.f + (bSelected ? 0.05f : bHovered ? 0.025f : 0.f) + Pop));

	const TArray<FVector2D> Shape = Neon::CutBox(Box, 14.f * S);
	const float Body = bSelected ? 0.26f : bHovered ? 0.18f : 0.09f;
	FillShape(Shape, FLinearColor(0.012f, 0.013f, 0.034f, Alpha), FLinearColor(0.012f, 0.013f, 0.034f, Alpha));
	FillShape(Shape, Neon::Faded(Colour, Body * 0.35f * Alpha), Neon::Faded(Colour, Body * Alpha));
	if (bSelected)
	{
		DrawGlowLine(Shape, true, 13.f * S, [&](const FVector2D&) { return Neon::Faded(Colour, 0.5f * Alpha); });
	}
	const FLinearColor Edge = bSelected ? FMath::Lerp(Colour, FLinearColor::White, 0.45f) : Colour;
	DrawGlowLine(Shape, true, (bSelected ? 2.4f : 1.5f) * S, [&](const FVector2D&) { return Neon::Faded(Edge, (bSelected || bHovered ? 1.f : 0.45f) * Alpha); });

	// Too expensive: the picture is dimmed.
	const float Light = bAffordable ? 1.f : 0.42f;
	const float Scale = Box.GetSize().X / Layout.Cards[Index].GetSize().X;
	const FVector2D Middle(Box.GetCenter().X, Box.Min.Y + 41.f * S * Scale);
	DrawPicture(Item.Icon, BoxAround(Middle, 37.f * S * Scale), FLinearColor(Light, Light, Light, Alpha));

	const FVector2D Bottom(Box.GetCenter().X, Box.Max.Y - 14.f * S);
	if (bOwned)
	{
		const FLinearColor State = bEquipped ? ColourA : ShopTextColour;
		DrawQuad(FVector2D(Box.Min.X + 14.f * S, Box.Max.Y - 24.f * S), FVector2D(Box.Max.X, Box.Max.Y), Neon::Faded(State, 0.12f * Alpha), Neon::Faded(State, 0.22f * Alpha));
		DrawLabel(bEquipped ? TEXT("EQUIPPED") : TEXT("OWNED"), Bottom, ShopFont(9.5f, S), 1.f, Neon::Faded(State, Alpha));
	}
	else
	{
		DrawPrice(WithCommas(Item.Cost), Bottom, ShopFont(12.f, S), Neon::Faded(bAffordable ? GoldColour : ShopDimColour, Alpha));
	}

	// A light runs across the card when it is chosen.
	const float Sweep = bSelected ? Neon::Ramp(View.SelectedAge, 0.f, 0.4f) : 1.f;
	if (Sweep < 1.f)
	{
		const float X = FMath::Lerp(Box.Min.X + 8.f * S, Box.Max.X - 8.f * S, double(Sweep));
		DrawGlowLine({ FVector2D(X, Box.Min.Y + 2.f * S), FVector2D(X, Box.Max.Y - 2.f * S) }, false, 8.f * S,
			[&](const FVector2D&) { return Neon::Faded(FLinearColor::White, 0.5f * FMath::Sin(Sweep * PI) * Alpha); });
	}
}

void UShopMenu::DrawDetails(const FLayout& Layout, const FShopMenuView& View, float Alpha)
{
	const FShopItem& Item = View.Items[View.Selected];
	const float S = Layout.S;
	const FBox2D& Box = Layout.Details;
	const FLinearColor Colour = GetColour(Item);
	const bool bEquipped = FindSlotOf(View, Item.Id) != INDEX_NONE;
	const bool bOwned = bEquipped || View.Stored.Contains(Item.Id);

	const TArray<FVector2D> Shape = Neon::CutBox(Box, 20.f * S);
	FillShape(Shape, Neon::Faded(Colour, 0.13f * Alpha), Neon::Faded(Colour, 0.02f * Alpha));
	DrawGlowLine(Shape, true, 1.5f * S, [&](const FVector2D&) { return Neon::Faded(Colour, 0.55f * Alpha); });

	// The picture, with two arcs turning slowly around it. It changes with a little jump.
	const float In = Neon::Ramp(View.SelectedAge, 0.f, 0.28f);
	const FVector2D Middle(Box.GetCenter().X, Box.Min.Y + 104.f * S);
	for (int32 Arc = 0; Arc < 2; ++Arc)
	{
		DrawNeon(Neon::MakeArc(Middle, 90.f * S, View.Age * 24.f + Arc * 180.f, 118.f), false, 1.7f * S, 0.6f * Alpha, [&](const FVector2D&) { return Colour; });
	}
	const FVector2D Float(0.f, FMath::Sin(View.Age * 1.7f) * 3.f * S);
	DrawPicture(Item.Icon, BoxAround(Middle + Float, 74.f * S * FMath::Lerp(0.75f, 1.f, Springy(In))), Neon::Faded(FLinearColor::White, Alpha));

	const FString Name = Item.DisplayName.ToString().ToUpper();
	const float Inside = Box.GetSize().X - 36.f * S;
	DrawGlowLabel(Name, FVector2D(Middle.X, Box.Min.Y + 222.f * S), FitText(Name, ShopFont(20.f, S), Inside), 1.f, Neon::Faded(FLinearColor::White, Alpha), Colour, 2.5f * S, Alpha);
	DrawSpacedLabel(GetRarityName(Item.Rarity), FVector2D(Middle.X, Box.Min.Y + 249.f * S), ShopFont(9.5f, S), 3.f * S, Neon::Faded(Colour, Alpha));

	// Effects: a green arrow up for every bonus, a red one down for a downside. They slide in one after another.
	float Y = Box.Min.Y + 288.f * S;
	const TArray<FItemEffect> Effects = Item.GetEffects();
	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		const float LineIn = FMath::InterpEaseOut(0.f, 1.f, Neon::Ramp(View.SelectedAge, 0.04f * Index, 0.2f), 2.f);
		const FLinearColor EffectColour = Neon::Faded(Effects[Index].bBuff ? BuffColour : DownsideColour, LineIn * Alpha);
		const float X = Box.Min.X + 24.f * S + 14.f * S * (1.f - LineIn);
		const float Up = Effects[Index].bBuff ? 1.f : -1.f;
		const TArray<FVector2D> Arrow = { FVector2D(X + 6.f * S, Y - 6.f * S * Up), FVector2D(X + 12.f * S, Y + 5.f * S * Up), FVector2D(X, Y + 5.f * S * Up) };
		FillShape(Arrow, EffectColour, EffectColour);
		const int32 Size = FitText(Effects[Index].Text, ShopFont(13.f, S), Box.Max.X - X - 40.f * S);
		DrawLeftLabel(Effects[Index].Text, FVector2D(X + 24.f * S, Y), Size, Neon::Faded(FMath::Lerp(EffectColour, FLinearColor::White, 0.35f), LineIn * Alpha));
		Y += 28.f * S;
	}

	// The last action's result takes the place of the flavour text for a moment.
	const float NoteY = Box.Min.Y + 464.f * S;
	const float Said = View.MessageAge < 0.f ? 0.f : 1.f - Neon::Ramp(View.MessageAge, 2.2f, 0.3f);
	if (Said > 0.f)
	{
		const float Shake = View.bMessageGood ? 0.f : 7.f * S * FMath::Exp(-7.f * View.MessageAge) * FMath::Sin(View.MessageAge * 50.f);
		const TArray<FString> Lines = Wrap(View.Message, ShopFont(12.f, S), Inside);
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			DrawLabel(Lines[Index], FVector2D(Middle.X + Shake, NoteY + Index * 21.f * S), ShopFont(12.f, S), 1.f, Neon::Faded(View.bMessageGood ? BuffColour : DownsideColour, Said * Alpha));
		}
	}
	else
	{
		const TArray<FString> Lines = Wrap(Item.Description.ToString(), ShopFont(10.5f, S), Inside);
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			DrawLabel(Lines[Index], FVector2D(Middle.X, NoteY + Index * 19.f * S), ShopFont(10.5f, S), 1.f, Neon::Faded(ShopTextColour, 0.85f * Alpha));
		}
	}

	const FString UseKey = View.bGamepad ? TEXT("A") : TEXT("ENTER");
	const bool bFull = !View.Slots.ContainsByPredicate([](const FShopItem& Slot) { return Slot.IsEmpty(); });
	if (bEquipped)
	{
		DrawButton(Layout.UseButton, S, TEXT("UNEQUIP"), UseKey, ColourA, true, View.HoveredButton == EShopButton::Use, Alpha);
	}
	else if (bOwned)
	{
		DrawButton(Layout.UseButton, S, bFull ? TEXT("LOADOUT FULL") : TEXT("EQUIP"), UseKey, ColourA, !bFull, View.HoveredButton == EShopButton::Use, Alpha);
	}
	else
	{
		const bool bAffordable = View.Gold >= Item.Cost;
		DrawButton(Layout.UseButton, S, bAffordable ? FString::Printf(TEXT("BUY  %s"), *WithCommas(Item.Cost)) : FString::Printf(TEXT("%s MORE GOLD"), *WithCommas(Item.Cost - View.Gold)),
			UseKey, GoldColour, bAffordable, View.HoveredButton == EShopButton::Use, Alpha);
	}
	if (bOwned)
	{
		DrawButton(Layout.SellButton, S, FString::Printf(TEXT("SELL  +%s"), *WithCommas(View.SellPrice)), View.bGamepad ? TEXT("X") : TEXT("BACKSPACE"),
			DownsideColour, true, View.HoveredButton == EShopButton::Sell, Alpha);
	}
}

void UShopMenu::DrawButton(const FBox2D& Box, float S, const FString& Text, const FString& Key, const FLinearColor& Colour, bool bEnabled, bool bHovered, float Alpha)
{
	const FLinearColor Accent = bEnabled ? Colour : ShopDimColour;
	bHovered = bHovered && bEnabled;
	const TArray<FVector2D> Shape = Neon::CutBox(Box, 12.f * S);
	FillShape(Shape, Neon::Faded(Accent, (bHovered ? 0.42f : 0.2f) * Alpha), Neon::Faded(Accent, (bHovered ? 0.25f : 0.09f) * Alpha));
	if (bHovered)
	{
		DrawGlowLine(Shape, true, 9.f * S, [&](const FVector2D&) { return Neon::Faded(Accent, 0.5f * Alpha); });
	}
	DrawGlowLine(Shape, true, 1.8f * S, [&](const FVector2D&) { return Neon::Faded(Accent, (bEnabled ? 1.f : 0.5f) * Alpha); });

	const int32 KeySize = ShopFont(8.f, S);
	const float KeyWidth = Measure(Key, KeySize).X;
	DrawLeftLabel(Key, FVector2D(Box.Max.X - KeyWidth - 14.f * S, Box.GetCenter().Y), KeySize, Neon::Faded(ShopTextColour, 0.8f * Alpha));
	const float Room = Box.GetSize().X - KeyWidth - 46.f * S;
	const FLinearColor Face = bEnabled ? FMath::Lerp(Accent, FLinearColor::White, 0.7f) : ShopTextColour;
	DrawLeftLabel(Text, FVector2D(Box.Min.X + 18.f * S, Box.GetCenter().Y), FitText(Text, ShopFont(15.f, S), Room), Neon::Faded(Face, Alpha));
}

void UShopMenu::DrawLoadout(const FLayout& Layout, const FShopMenuView& View, float Alpha)
{
	const float S = Layout.S;
	const FBox2D& Panel = Layout.Loadout;
	DrawPanel(Panel, S, Alpha);

	const int32 NumSlots = FMath::Min(View.Slots.Num(), MaxLoadout);
	int32 NumEquipped = 0;
	for (const FShopItem& Slot : View.Slots)
	{
		NumEquipped += Slot.IsEmpty() ? 0 : 1;
	}
	const float TitleY = Panel.Min.Y + 26.f * S;
	DrawLeftLabel(TEXT("YOUR LOADOUT"), FVector2D(Panel.Min.X + 32.f * S, TitleY), ShopFont(14.f, S), Neon::Faded(FLinearColor::White, Alpha));
	const FString Count = FString::Printf(TEXT("%d / %d EQUIPPED"), NumEquipped, View.Slots.Num());
	const int32 CountSize = ShopFont(11.f, S);
	DrawLeftLabel(Count, FVector2D(Panel.Max.X - 40.f * S - Measure(Count, CountSize).X, TitleY), CountSize, Neon::Faded(NumEquipped == View.Slots.Num() ? GoldColour : ShopTextColour, Alpha));

	for (int32 Index = 0; Index < NumSlots; ++Index)
	{
		const FShopItem& Item = View.Slots[Index];
		const FBox2D& Box = Layout.Slots[Index];
		const TArray<FVector2D> Shape = Neon::CutBox(Box, 13.f * S);
		const FShopFlight* Flight = View.Flights.FindByPredicate([Index](const FShopFlight& Candidate) { return Candidate.Slot == Index; });
		if (Item.IsEmpty() || (Flight && Flight->Age < FlightTime)) // still on its way
		{
			const FLinearColor Empty(0.3f, 0.32f, 0.48f);
			FillShape(Shape, Neon::Faded(Empty, 0.08f * Alpha), Neon::Faded(Empty, 0.16f * Alpha));
			DrawGlowLine(Shape, true, 1.3f * S, [&](const FVector2D&) { return Neon::Faded(Empty, 0.8f * Alpha); });
			DrawLabel(FString::FromInt(Index + 1), Box.GetCenter() - FVector2D(0.f, 9.f * S), ShopFont(18.f, S), 1.f, Neon::Faded(Empty, Alpha));
			DrawLabel(TEXT("EMPTY"), Box.GetCenter() + FVector2D(0.f, 19.f * S), ShopFont(8.5f, S), 1.f, Neon::Faded(Empty, Alpha));
			continue;
		}

		const FLinearColor Colour = GetColour(Item);
		const bool bSelected = View.Items.IsValidIndex(View.Selected) && View.Items[View.Selected].Id == Item.Id;
		const float Landed = Flight ? 1.f + 0.22f * FMath::Exp(-9.f * (Flight->Age - FlightTime)) : 1.f;
		FillShape(Shape, Neon::Faded(Colour, 0.06f * Alpha), Neon::Faded(Colour, (bSelected ? 0.3f : 0.18f) * Alpha));
		if (bSelected)
		{
			DrawGlowLine(Shape, true, 9.f * S, [&](const FVector2D&) { return Neon::Faded(Colour, 0.4f * Alpha); });
		}
		DrawGlowLine(Shape, true, 1.6f * S, [&](const FVector2D&) { return Neon::Faded(Colour, (bSelected ? 1.f : 0.75f) * Alpha); });
		DrawPicture(Item.Icon, BoxAround(FVector2D(Box.Min.X + 46.f * S, Box.GetCenter().Y), 38.f * S * Landed), Neon::Faded(FLinearColor::White, Alpha));

		// The name beside it, one word per line.
		TArray<FString> Words;
		Item.DisplayName.ToString().ToUpper().ParseIntoArray(Words, TEXT(" "));
		const FVector2D TextAt(Box.Min.X + 90.f * S, Box.GetCenter().Y - (Words.Num() - 1) * 8.5f * S);
		for (int32 Word = 0; Word < Words.Num(); ++Word)
		{
			DrawLeftLabel(Words[Word], TextAt + FVector2D(0.f, Word * 17.f * S), FitText(Words[Word], ShopFont(10.5f, S), Box.Max.X - TextAt.X - 8.f * S), Neon::Faded(FLinearColor::White, Alpha));
		}
	}

	DrawLabel(View.bGamepad ? TEXT("D-PAD  SELECT      A  BUY / EQUIP / UNEQUIP      X  SELL      B  CLOSE")
		: TEXT("ARROWS / CLICK  SELECT      ENTER / DOUBLE-CLICK  BUY, EQUIP, UNEQUIP      BACKSPACE  SELL      B  CLOSE"),
		FVector2D(Panel.GetCenter().X, Panel.Max.Y - 20.f * S), ShopFont(8.5f, S), 1.f, Neon::Faded(ShopTextColour, 0.75f * Alpha));
}

void UShopMenu::DrawPrice(const FString& Text, const FVector2D& Centre, int32 FontSize, const FLinearColor& Colour)
{
	const FVector2D Size = Measure(Text, FontSize);
	const float Coin = FontSize * 0.72f;
	const float Gap = FontSize * 0.4f;
	const float Left = Centre.X - (Size.X + Coin * 2.f + Gap) * 0.5f;
	const float Light = FMath::Max3(Colour.R, Colour.G, Colour.B) < 0.8f ? 0.5f : 1.f;
	DrawPicture(GoldIcon, BoxAround(FVector2D(Left + Coin, Centre.Y), Coin), FLinearColor(Light, Light, Light, Colour.A));
	DrawLeftLabel(Text, FVector2D(Left + Coin * 2.f + Gap, Centre.Y), FontSize, Colour);
}

TArray<FString> UShopMenu::Wrap(const FString& Text, int32 FontSize, float Width) const
{
	TArray<FString> Words;
	Text.ParseIntoArray(Words, TEXT(" "));
	TArray<FString> Lines;
	for (const FString& Word : Words)
	{
		if (Lines.IsEmpty() || Measure(Lines.Last() + TEXT(" ") + Word, FontSize).X > Width)
		{
			Lines.Add(Word);
		}
		else
		{
			Lines.Last() += TEXT(" ") + Word;
		}
	}
	return Lines;
}

int32 UShopMenu::FitText(const FString& Text, int32 FontSize, float Width) const
{
	while (FontSize > 6 && Measure(Text, FontSize).X > Width)
	{
		--FontSize;
	}
	return FontSize;
}
