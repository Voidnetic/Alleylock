#include "UI/EscapeMenu.h"
#include "Alleylock.h"
#include "Audio/SfxSubsystem.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/GameSettingsSubsystem.h"
#include "Game/MobaGameState.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/MobaPlayerController.h"
#if WITH_EDITOR
#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UICommandInfo.h"
#endif

using namespace Neon;

namespace EscapeMenu
{
	int32 Size(float Pixels, float S)
	{
		return FMath::Max(7, FMath::RoundToInt(Pixels * S));
	}
}

using namespace EscapeMenu;

// ---------------------------------------------------------------- Input

void UEscapeMenu::Update(UCanvas* Canvas, AMobaPlayerController* PC, const FVector2D* Mouse, bool bShowButton)
{
	UWorld* World = PC ? PC->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameSettingsSubsystem* Settings = GameInstance ? GameInstance->GetSubsystem<UGameSettingsSubsystem>() : nullptr;
	if (!Canvas || !Settings)
	{
		return;
	}

	// Real time: the world's own clock stands still while the game is paused.
	const float Now = World->GetRealTimeSeconds();
	const float DeltaSeconds = LastTime < 0.f ? 0.f : FMath::Clamp(Now - LastTime, 0.f, 0.1f);
	LastTime = Now;

	const AMobaGameState* GameState = World->GetGameState<AMobaGameState>();
	const bool bInMatch = GameState && (GameState->IsMatchInProgress() || GameState->IsCountdown());
	ReserveEscapeKey(PC, bInMatch);

	// The controller has to know, or the click on the button would also swing the hero's weapon.
	bShowButton = bShowButton && bInMatch;
	const bool bOnButton = bShowButton && !bOpen && !World->IsPaused() && Mouse && PC->ShouldShowMouseCursor()
		&& MakeButtonBox(FVector2D(Canvas->ClipX, Canvas->ClipY)).IsInside(*Mouse);
	PC->SetCursorOnButton(bOnButton);
	if (bOnButton && !bWasOnButton)
	{
		USfxSubsystem::Play(this, ESfx::UiHover);
	}
	bWasOnButton = bOnButton;

	if (bOpen && !bInMatch)
	{
		Close(PC); // e.g. WinMatch was typed while it was open
	}
	else if (AnyJustPressed(PC, { EKeys::Escape, EKeys::Gamepad_Special_Right }) || (bOpen && PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)))
	{
		if (bOpen)
		{
			Close(PC);
		}
		else if (PC->IsShopOpen() && !World->IsPaused())
		{
			PC->CloseShop();
		}
		else if (bInMatch && !World->IsPaused()) // paused already: it is the other player's menu
		{
			Open(PC);
		}
	}
	else if (bOnButton && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		Open(PC);
	}
	else if (bOpen)
	{
		HandleKeys(PC, *Settings, DeltaSeconds);
		if (bOpen && Mouse)
		{
			HandleMouse(PC, *Settings, *Mouse, MakeLayout(FVector2D(Canvas->ClipX, Canvas->ClipY)));
		}
	}

	const bool bWaiting = !bOpen && bInMatch && World->IsPaused();
	if (bOpen || bWaiting)
	{
		bShowWaiting = bWaiting;
	}
	Openness = FMath::FInterpConstantTo(Openness, bOpen || bWaiting ? 1.f : 0.f, DeltaSeconds, 1.f / FMath::Max(FadeTime, 0.01f));
	if (bShowButton && Openness < 1.f)
	{
		DrawButton(Canvas, bOnButton, PC->UsesGamepad(), 1.f - Openness);
	}
	if (Openness <= 0.f)
	{
		return;
	}

	FEscapeMenuView View;
	View.Openness = Openness;
	View.Selected = static_cast<EEscapeMenuRow>(SelectedRow);
	View.Volume = Settings->GetMasterVolume();
	View.bMuted = Settings->IsMuted();
	View.bDebugging = Settings->IsDebuggingEnabled();
	View.bConfirm = bConfirm;
	View.bGamepad = PC->UsesGamepad();
	View.bWaiting = bShowWaiting;
	Draw(Canvas, View);
}

void UEscapeMenu::Open(AMobaPlayerController* PC)
{
	if (!PC->SetPause(true))
	{
		return;
	}
	bOpen = true;
	USfxSubsystem::Play(this, ESfx::UiOpen);
	PC->SetCursorOnButton(false);
	SelectedRow = 0;
	bConfirm = false;
	PressedRow = INDEX_NONE;
	bDraggingVolume = false;
	LastMouse = FVector2D(-1.f, -1.f);
	PC->CancelAiming(); // or the ability would fire when its key comes up

	if (!PC->UsesGamepad())
	{
		PreviousCursor = PC->DefaultMouseCursor;
		PC->DefaultMouseCursor = EMouseCursor::Default;
		bCursorWasHidden = !PC->ShouldShowMouseCursor();
		if (bCursorWasHidden)
		{
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			PC->SetInputMode(InputMode);
			PC->SetShowMouseCursor(true);
		}
	}
	PC->FlushPressedKeys();
}

void UEscapeMenu::Close(AMobaPlayerController* PC)
{
	bOpen = false;
	USfxSubsystem::Play(this, ESfx::UiBack);
	if (const UGameInstance* GameInstance = PC->GetGameInstance())
	{
		if (UGameSettingsSubsystem* Settings = GameInstance->GetSubsystem<UGameSettingsSubsystem>())
		{
			Settings->Save();
		}
	}
	if (!PC->UsesGamepad())
	{
		PC->DefaultMouseCursor = PreviousCursor;
		// After the match the cursor stays, for PLAY AGAIN.
		if (bCursorWasHidden && !PC->IsMatchOver())
		{
			PC->SetShowMouseCursor(false);
			PC->SetInputMode(FInputModeGameOnly());
		}
	}
	PC->SetPause(false);
	PC->FlushPressedKeys(); // the key that closed the menu must not also attack or buy something
}

void UEscapeMenu::Shutdown()
{
	ReserveEscapeKey(nullptr, false);
}

void UEscapeMenu::HandleKeys(AMobaPlayerController* PC, UGameSettingsSubsystem& Settings, float DeltaSeconds)
{
	if (AnyJustPressed(PC, { EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up }))
	{
		Select((SelectedRow + NumRows - 1) % NumRows);
	}
	if (AnyJustPressed(PC, { EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down }))
	{
		Select((SelectedRow + 1) % NumRows);
	}

	for (const float Direction : { -1.f, 1.f })
	{
		const TArray<FKey> Keys = Direction < 0.f
			? TArray<FKey>{ EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left }
			: TArray<FKey>{ EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right };
		bool bPressed = false;
		bool bHeld = false;
		for (const FKey& Key : Keys)
		{
			bPressed |= PC->WasInputKeyJustPressed(Key);
			bHeld |= PC->IsInputKeyDown(Key);
		}
		if (bPressed)
		{
			Adjust(Settings, Direction);
			RepeatIn = 0.35f;
		}
		else if (bHeld && SelectedRow == static_cast<int32>(EEscapeMenuRow::Volume))
		{
			RepeatIn -= DeltaSeconds;
			if (RepeatIn <= 0.f)
			{
				Adjust(Settings, Direction);
				RepeatIn = 0.06f;
			}
		}
	}

	if (AnyJustPressed(PC, { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }))
	{
		Activate(PC, Settings);
	}
}

void UEscapeMenu::HandleMouse(AMobaPlayerController* PC, UGameSettingsSubsystem& Settings, const FVector2D& Mouse, const FLayout& Layout)
{
	int32 Hovered = INDEX_NONE;
	for (int32 Row = 0; Row < NumRows; ++Row)
	{
		if (Layout.Rows[Row].IsInside(Mouse))
		{
			Hovered = Row;
		}
	}

	// A cursor that lies still doesn't override the keys.
	const bool bMoved = LastMouse.X >= 0.f && !Mouse.Equals(LastMouse, 0.5f);
	LastMouse = Mouse;
	if (bMoved && Hovered != INDEX_NONE && !bDraggingVolume)
	{
		Select(Hovered);
	}

	if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		PressedRow = Hovered;
		if (Hovered != INDEX_NONE)
		{
			Select(Hovered);
		}
		const float Reach = 16.f * Layout.S;
		bDraggingVolume = Hovered == static_cast<int32>(EEscapeMenuRow::Volume)
			&& Mouse.X >= Layout.Track.Min.X - Reach && Mouse.X <= Layout.Track.Max.X + Reach;
	}
	if (bDraggingVolume)
	{
		const float Wanted = (Mouse.X - Layout.Track.Min.X) / FMath::Max(Layout.Track.GetSize().X, 1.0);
		ChangeVolume(Settings, FMath::RoundToFloat(FMath::Clamp(Wanted, 0.f, 1.f) * 100.f) / 100.f);
	}
	if (!PC->IsInputKeyDown(EKeys::LeftMouseButton))
	{
		const bool bClicked = PressedRow != INDEX_NONE && PressedRow == Hovered && !bDraggingVolume;
		PressedRow = INDEX_NONE;
		bDraggingVolume = false;
		if (bClicked)
		{
			Activate(PC, Settings);
		}
	}
}

void UEscapeMenu::Select(int32 Row)
{
	if (SelectedRow != Row)
	{
		SelectedRow = Row;
		USfxSubsystem::Play(this, ESfx::UiHover);
		bConfirm = false;
	}
}

void UEscapeMenu::Activate(AMobaPlayerController* PC, UGameSettingsSubsystem& Settings)
{
	switch (static_cast<EEscapeMenuRow>(SelectedRow))
	{
	case EEscapeMenuRow::Resume:
		Close(PC);
		break;
	case EEscapeMenuRow::Mute:
		Settings.SetMuted(!Settings.IsMuted());
		PlayToggle(true); // not heard when it was just muted
		break;
	case EEscapeMenuRow::Debugging:
		Settings.SetDebuggingEnabled(!Settings.IsDebuggingEnabled());
		PlayToggle(true);
		break;
	case EEscapeMenuRow::Restart:
	case EEscapeMenuRow::Exit:
		if (bConfirm)
		{
			const bool bExit = SelectedRow == static_cast<int32>(EEscapeMenuRow::Exit);
			Close(PC); // also saves the settings
			if (bExit)
			{
				// In the editor this only stops Play-In-Editor.
				UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
			}
			else
			{
				PC->RestartMatch();
			}
		}
		else
		{
			bConfirm = true; // throws the match away, so ask once more
			USfxSubsystem::Play(this, ESfx::UiWarning);
		}
		break;
	default:
		break;
	}
}

void UEscapeMenu::Adjust(UGameSettingsSubsystem& Settings, float Direction)
{
	switch (static_cast<EEscapeMenuRow>(SelectedRow))
	{
	case EEscapeMenuRow::Volume:
		ChangeVolume(Settings, Settings.GetMasterVolume() + Direction * VolumeStep);
		break;
	case EEscapeMenuRow::Mute:
	{
		const bool bWasMuted = Settings.IsMuted();
		Settings.SetMuted(Direction > 0.f);
		PlayToggle(Settings.IsMuted() != bWasMuted);
		break;
	}
	case EEscapeMenuRow::Debugging:
	{
		const bool bWasEnabled = Settings.IsDebuggingEnabled();
		Settings.SetDebuggingEnabled(Direction > 0.f);
		PlayToggle(Settings.IsDebuggingEnabled() != bWasEnabled);
		break;
	}
	default:
		break;
	}
}

void UEscapeMenu::PlayToggle(bool bChanged) const
{
	if (bChanged)
	{
		USfxSubsystem::Play(this, ESfx::UiToggle);
	}
}

void UEscapeMenu::ChangeVolume(UGameSettingsSubsystem& Settings, float NewVolume)
{
	// Turning the volume while muted means you want to hear it.
	if (Settings.IsMuted() && !FMath::IsNearlyEqual(NewVolume, Settings.GetMasterVolume(), 0.001f))
	{
		Settings.SetMuted(false);
	}
	const float OldVolume = Settings.GetMasterVolume();
	Settings.SetMasterVolume(NewVolume);
	if (!FMath::IsNearlyEqual(Settings.GetMasterVolume(), OldVolume, 0.001f))
	{
		USfxSubsystem::Play(this, ESfx::UiSlider); // at the new volume, so you hear what you set
	}
}

void UEscapeMenu::ReserveEscapeKey(const AMobaPlayerController* PC, bool bReserve)
{
#if WITH_EDITOR
	if (bReserve == bEscapeReserved)
	{
		return;
	}
	// Only for the keyboard player, and only in a play session inside the editor.
	if (bReserve && (!PC || PC->UsesGamepad() || PC->GetWorld()->WorldType != EWorldType::PIE))
	{
		return;
	}
	const TSharedPtr<FUICommandInfo> Stop = FInputBindingManager::Get().FindCommandInContext(FName(TEXT("PlayWorld")), FName(TEXT("StopPlaySession")));
	if (!Stop.IsValid())
	{
		UE_LOG(LogAlleylock, Warning, TEXT("Escape menu: the editor's stop shortcut was not found, so Escape may stop playing. Use a gamepad's Start, or change the shortcut in Editor Preferences."));
		bEscapeReserved = bReserve; // warn once
		return;
	}
	const FInputChord Escape(EKeys::Escape);
	const FInputChord ShiftEscape(EKeys::Escape, EModifierKey::Shift);
	const FInputChord& From = bReserve ? Escape : ShiftEscape;
	const FInputChord& To = bReserve ? ShiftEscape : Escape;
	// A shortcut the developer changed to something else is left alone.
	if (*Stop->GetActiveChord(EMultipleKeyBindingIndex::Primary) == From)
	{
		Stop->SetActiveChord(To, EMultipleKeyBindingIndex::Primary);
	}
	bEscapeReserved = bReserve;
#endif
}

// ---------------------------------------------------------------- Drawing

UEscapeMenu::FLayout UEscapeMenu::MakeLayout(const FVector2D& Screen)
{
	FLayout Layout;
	const float S = FMath::Min(Screen.Y / 1080.f, Screen.X / 860.f);
	Layout.S = S;
	Layout.Centre = Screen * 0.5f;

	const FVector2D Half = FVector2D(330.f, 370.f) * S;
	Layout.Panel = FBox2D(Layout.Centre - Half, Layout.Centre + Half);

	const float RowHeight = 68.f * S;
	const float RowStep = 80.f * S;
	float Y = Layout.Panel.Min.Y + 154.f * S;
	for (FBox2D& Row : Layout.Rows)
	{
		Row = FBox2D(FVector2D(Layout.Panel.Min.X + 40.f * S, Y), FVector2D(Layout.Panel.Max.X - 40.f * S, Y + RowHeight));
		Y += RowStep;
	}

	const FBox2D& Volume = Layout.Rows[static_cast<int32>(EEscapeMenuRow::Volume)];
	const float Middle = Volume.GetCenter().Y;
	Layout.Track = FBox2D(FVector2D(Volume.Min.X + 205.f * S, Middle - 3.f * S), FVector2D(Volume.Max.X - 105.f * S, Middle + 3.f * S));
	return Layout;
}

FBox2D UEscapeMenu::MakeButtonBox(const FVector2D& Screen) const
{
	const float S = FMath::Min(Screen.Y / 1080.f, Screen.X / 860.f);
	const FVector2D Corner = FVector2D(ButtonMargin, ButtonMargin) * S;
	return FBox2D(Corner, Corner + FVector2D(ButtonSize, ButtonSize) * S);
}

void UEscapeMenu::DrawButton(UCanvas* Canvas, bool bHovered, bool bGamepad, float Alpha)
{
	if (!Begin(Canvas))
	{
		return;
	}
	const FBox2D Box = MakeButtonBox(FVector2D(Canvas->ClipX, Canvas->ClipY));
	const float S = Box.GetSize().X / FMath::Max(ButtonSize, 1.f);
	const FLinearColor Dark(0.009f, 0.009f, 0.026f);
	const FLinearColor Lines = bHovered ? FLinearColor::White : FLinearColor(0.75f, 0.78f, 0.88f);

	const TArray<FVector2D> Shape = CutBox(Box, 10.f * S);
	FillShape(Shape, Faded(bHovered ? FMath::Lerp(Dark, ColourA, 0.3f) : Dark, 0.65f * Alpha), Faded(Dark, 0.65f * Alpha));
	if (bHovered)
	{
		DrawGlowLine(Shape, true, 7.f * S, [&](const FVector2D&) { return Faded(ColourA, 0.4f * Alpha); });
	}
	DrawGlowLine(Shape, true, 1.6f * S, [&](const FVector2D&) { return Faded(ColourA, (bHovered ? 1.f : 0.6f) * Alpha); });

	const FVector2D Half = Box.GetSize() * FVector2D(0.24f, 0.035f);
	for (int32 Index = -1; Index <= 1; ++Index)
	{
		const FVector2D Middle = Box.GetCenter() + FVector2D(0.f, Index * Box.GetSize().Y * 0.18f);
		DrawQuad(Middle - Half, Middle + Half, Faded(Lines, Alpha), Faded(Lines, Alpha));
	}
	DrawLabel(bGamepad ? TEXT("START") : TEXT("ESC"), FVector2D(Box.GetCenter().X, Box.Max.Y + 12.f * S), Size(10.f, S), 1.f, Faded(Lines, 0.85f * Alpha));
	End();
}

void UEscapeMenu::Draw(UCanvas* Canvas, const FEscapeMenuView& View)
{
	if (!Begin(Canvas))
	{
		return;
	}
	const FVector2D Screen(Canvas->ClipX, Canvas->ClipY);
	const float Alpha = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(View.Openness, 0.f, 1.f), 2.f);

	const FLinearColor Dark(0.004f, 0.004f, 0.016f, Darkness * Alpha);
	DrawQuad(FVector2D::ZeroVector, Screen, Dark, Dark);

	FLayout Layout = MakeLayout(Screen);
	const float S = Layout.S;
	if (View.bWaiting)
	{
		DrawGlowLabel(TEXT("PAUSED"), Layout.Centre, Size(46.f, S), 1.f, Faded(FLinearColor::White, Alpha), ColourA, 4.f * S, Alpha);
		DrawLabel(TEXT("THE OTHER PLAYER OPENED THE MENU"), Layout.Centre + FVector2D(0.f, 58.f * S), Size(13.f, S), 1.f, FLinearColor(0.6f, 0.62f, 0.75f, Alpha));
		End();
		return;
	}

	// Rises a little into place.
	const FVector2D Rise(0.f, 18.f * S * (1.f - Alpha));
	const auto Shift = [&Rise](FBox2D& Box) { Box = Box.ShiftBy(Rise); };
	Shift(Layout.Panel);
	Shift(Layout.Track);
	for (FBox2D& Row : Layout.Rows)
	{
		Shift(Row);
	}

	// Panel with a thin border from cyan (left) to violet (right).
	const FBox2D& Panel = Layout.Panel;
	const TArray<FVector2D> Shape = CutBox(Panel, 34.f * S);
	FillShape(Shape, FLinearColor(0.022f, 0.024f, 0.058f, 0.94f * Alpha), FLinearColor(0.009f, 0.009f, 0.026f, 0.94f * Alpha));
	const auto Border = [&](const FVector2D& P)
	{
		return FMath::Lerp(ColourA, ColourB, FMath::Clamp((P.X - Panel.Min.X) / Panel.GetSize().X, 0.0, 1.0));
	};
	DrawGlowLine(Shape, true, 12.f * S, [&](const FVector2D& P) { return Faded(Border(P), 0.3f * Alpha); });
	DrawGlowLine(Shape, true, 2.2f * S, [&](const FVector2D& P) { return Faded(FMath::Lerp(Border(P), FLinearColor::White, 0.3f), Alpha); });

	const FVector2D Title(Panel.GetCenter().X, Panel.Min.Y + 70.f * S);
	DrawGlowLabel(TEXT("PAUSED"), Title, Size(36.f, S), 1.f, Faded(FLinearColor::White, Alpha), ColourA, 3.5f * S, Alpha);
	TArray<FVector2D> Line;
	for (int32 Index = 0; Index <= 16; ++Index)
	{
		Line.Add(FVector2D(Title.X + 200.f * S * (Index / 8.f - 1.f), Panel.Min.Y + 122.f * S));
	}
	DrawGlowLine(Line, false, 2.f * S, [&](const FVector2D& P) { return Faded(Border(P), 0.9f * Alpha); }, true);

	for (int32 Row = 0; Row < NumRows; ++Row)
	{
		DrawRow(Layout, static_cast<EEscapeMenuRow>(Row), View, Alpha);
	}

	DrawLabel(View.bGamepad ? TEXT("D-PAD  SELECT AND CHANGE      A  CONFIRM      B  CLOSE") : TEXT("ARROWS / MOUSE  SELECT AND CHANGE      ENTER  CONFIRM      ESC  CLOSE"),
		FVector2D(Title.X, Panel.Max.Y - 45.f * S), Size(10.f, S), 1.f, FLinearColor(0.5f, 0.52f, 0.66f, Alpha));
	End();
}

void UEscapeMenu::DrawRow(const FLayout& Layout, EEscapeMenuRow Row, const FEscapeMenuView& View, float Alpha)
{
	const float S = Layout.S;
	const FBox2D& Box = Layout.Rows[static_cast<int32>(Row)];
	const float Middle = Box.GetCenter().Y;
	const float Right = Box.Max.X - 24.f * S;
	const bool bSelected = View.Selected == Row;
	const bool bDanger = Row == EEscapeMenuRow::Restart || Row == EEscapeMenuRow::Exit;
	const FLinearColor Accent = bDanger ? DangerColour : ColourA;

	// Body; the selected row glows and gets a bar on its left edge.
	const TArray<FVector2D> Shape = CutBox(Box, 14.f * S);
	const float Body = bSelected ? 0.2f : 0.05f;
	FillShape(Shape, Faded(bSelected ? Accent : FLinearColor(0.5f, 0.55f, 0.9f), Body * Alpha), Faded(bSelected ? Accent : FLinearColor(0.5f, 0.55f, 0.9f), Body * 0.5f * Alpha));
	if (bSelected)
	{
		DrawGlowLine(Shape, true, 1.8f * S, [&](const FVector2D&) { return Faded(Accent, 0.85f * Alpha); });
		DrawQuad(Box.Min, FVector2D(Box.Min.X + 5.f * S, Box.Max.Y - 14.f * S), Faded(Accent, Alpha), Faded(Accent, Alpha));
	}

	const FLinearColor TextColour = bSelected ? Faded(FLinearColor::White, Alpha) : FLinearColor(0.68f, 0.7f, 0.82f, Alpha);
	const FVector2D TextAt(Box.Min.X + 28.f * S, Middle);
	const int32 FontSize = Size(19.f, S);

	switch (Row)
	{
	case EEscapeMenuRow::Resume:
		DrawLeftLabel(TEXT("RESUME"), TextAt, FontSize, TextColour);
		break;

	case EEscapeMenuRow::Volume:
	{
		DrawLeftLabel(TEXT("VOLUME"), TextAt, FontSize, TextColour);
		const float Shown = FMath::Clamp(View.Volume, 0.f, 1.f);
		const float Light = Alpha * (View.bMuted ? 0.3f : 1.f);
		const FBox2D& Track = Layout.Track;
		const float KnobX = FMath::Lerp(Track.Min.X, Track.Max.X, double(Shown));
		const FLinearColor Empty(0.3f, 0.32f, 0.48f, 0.55f * Alpha);
		DrawQuad(Track.Min, Track.Max, Empty, Empty);
		DrawQuad(Track.Min, FVector2D(KnobX, Track.Max.Y), Faded(ColourA, Light), Faded(ColourA, Light));

		// Diamond knob.
		const FVector2D Knob(KnobX, Middle);
		const float R = (bSelected ? 13.f : 11.f) * S;
		const TArray<FVector2D> Diamond = { Knob + FVector2D(0.f, -R), Knob + FVector2D(R, 0.f), Knob + FVector2D(0.f, R), Knob + FVector2D(-R, 0.f) };
		DrawGlowLine(Diamond, true, 7.f * S, [&](const FVector2D&) { return Faded(ColourA, 0.5f * Light); });
		const FLinearColor Face = View.bMuted ? FLinearColor(0.42f, 0.44f, 0.55f, Alpha) : Faded(FLinearColor::White, Alpha);
		FillShape(Diamond, Face, Face);

		const FString Value = FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Shown * 100.f));
		const int32 ValueSize = Size(16.f, S);
		DrawLeftLabel(Value, FVector2D(Right - Measure(Value, ValueSize).X, Middle), ValueSize, Faded(TextColour, Alpha * (View.bMuted ? 0.45f : 1.f)));
		break;
	}

	case EEscapeMenuRow::Mute:
		DrawLeftLabel(TEXT("MUTE"), TextAt, FontSize, TextColour);
		DrawSwitch(FVector2D(Right, Middle), S, View.bMuted, Alpha);
		break;

	case EEscapeMenuRow::Debugging:
		DrawLeftLabel(TEXT("DEBUGGING"), TextAt, FontSize, TextColour);
		DrawSwitch(FVector2D(Right, Middle), S, View.bDebugging, Alpha);
		break;

	case EEscapeMenuRow::Restart:
	case EEscapeMenuRow::Exit:
	{
		const bool bAsk = View.bConfirm && bSelected;
		const bool bExit = Row == EEscapeMenuRow::Exit;
		const TCHAR* Label = bExit ? TEXT("EXIT GAME") : TEXT("RESTART MATCH");
		const TCHAR* AskLabel = bExit ? TEXT("PRESS AGAIN TO EXIT") : TEXT("PRESS AGAIN TO RESTART");
		DrawLeftLabel(bAsk ? AskLabel : Label, TextAt, FontSize,
			bSelected ? TextColour : Faded(FMath::Lerp(DangerColour, FLinearColor::White, 0.35f), Alpha));
		break;
	}

	default:
		break;
	}
}

void UEscapeMenu::DrawSwitch(const FVector2D& RightMiddle, float S, bool bOn, float Alpha)
{
	const FVector2D Half(31.f * S, 15.f * S);
	const FVector2D Centre = RightMiddle - FVector2D(Half.X, 0.f);
	const FLinearColor Colour = bOn ? ColourA : FLinearColor(0.35f, 0.37f, 0.52f);
	const TArray<FVector2D> Shape = CutBox(FBox2D(Centre - Half, Centre + Half), 8.f * S);
	FillShape(Shape, Faded(Colour, (bOn ? 0.45f : 0.15f) * Alpha), Faded(Colour, (bOn ? 0.25f : 0.1f) * Alpha));
	DrawGlowLine(Shape, true, 1.6f * S, [&](const FVector2D&) { return Faded(Colour, Alpha); });

	const FVector2D KnobHalf(11.f * S, 9.f * S);
	const FVector2D Knob = Centre + FVector2D((bOn ? 1.f : -1.f) * (Half.X - KnobHalf.X - 5.f * S), 0.f);
	const FLinearColor Face = bOn ? Faded(FLinearColor::White, Alpha) : FLinearColor(0.5f, 0.52f, 0.66f, Alpha);
	FillShape(CutBox(FBox2D(Knob - KnobHalf, Knob + KnobHalf), 5.f * S), Face, Face);

	const FString Text = bOn ? TEXT("ON") : TEXT("OFF");
	const int32 FontSize = Size(14.f, S);
	DrawLeftLabel(Text, FVector2D(Centre.X - Half.X - 16.f * S - Measure(Text, FontSize).X, Centre.Y), FontSize, Face);
}
