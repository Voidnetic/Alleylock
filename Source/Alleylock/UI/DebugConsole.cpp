#include "UI/DebugConsole.h"
#include "Framework/Application/SlateApplication.h"
#include "Player/MobaPlayerController.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace DebugConsole
{
	constexpr float Width = 420.f;
	constexpr float LinesHeight = 240.f;
	constexpr float LeftMargin = 24.f;
	constexpr float SlideTime = 0.18f;
	constexpr int32 MaxLines = 100;
	constexpr int32 MaxHistory = 50;
	constexpr int32 FontSize = 11;

	const FLinearColor TextColour(0.8f, 0.84f, 0.92f);
	const FLinearColor CommandColour(0.1f, 0.8f, 1.f);
}

SDebugConsole::SDebugConsole()
	: PanelBrush(FLinearColor(0.005f, 0.006f, 0.02f, 0.6f))
	, InputBrush(FLinearColor(0.f, 0.f, 0.f, 0.45f))
{
}

void SDebugConsole::Construct(const FArguments& InArgs, AMobaPlayerController* InPlayer)
{
	Player = InPlayer;
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Mono", DebugConsole::FontSize);

	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Center)
	.Padding(DebugConsole::LeftMargin, 0.f, 0.f, 0.f)
	[
		SAssignNew(Panel, SBorder)
		.BorderImage(&PanelBrush)
		.Padding(10.f)
		.OnMouseButtonDown(this, &SDebugConsole::OnPanelClicked)
		[
			SNew(SBox)
			.WidthOverride(DebugConsole::Width)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SBox)
					.HeightOverride(DebugConsole::LinesHeight)
					[
						SAssignNew(Lines, SScrollBox)
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(SBorder)
					.BorderImage(&InputBrush)
					.Padding(8.f, 6.f)
					[
						SAssignNew(Input, SEditableText)
						.Font(Font)
						.ColorAndOpacity(FLinearColor::White)
						.HintText(INVTEXT("Press / to type a command"))
						.ClearKeyboardFocusOnCommit(false)
						.RevertTextOnEscape(false)
						.AllowContextMenu(false)
						.OnTextCommitted(this, &SDebugConsole::OnCommitted)
						.OnKeyDownHandler(this, &SDebugConsole::OnInputKeyDown)
					]
				]
			]
		]
	];

	SetVisibility(EVisibility::Collapsed);
	Print(TEXT("Debugging console. Type help for the commands."), DebugConsole::TextColour);
}

void SDebugConsole::Update(bool bShow, bool bCanType, float DeltaSeconds)
{
	if (!bShow || !bCanType)
	{
		StopTyping();
	}

	Openness = FMath::FInterpConstantTo(Openness, bShow ? 1.f : 0.f, DeltaSeconds, 1.f / DebugConsole::SlideTime);
	// The part of the screen around the box must not catch the mouse.
	SetVisibility(Openness > 0.f ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	Panel->SetVisibility(bShow && bCanType ? EVisibility::Visible : EVisibility::HitTestInvisible);

	const float Eased = FMath::InterpEaseOut(0.f, 1.f, Openness, 2.f);
	SetRenderTransform(FSlateRenderTransform(FVector2D((Eased - 1.f) * (DebugConsole::Width + DebugConsole::LeftMargin * 2.f), 0.f)));
	SetRenderOpacity(Eased);

	// The game won't hear a key come up while the console has the keyboard, so let go of all of them now.
	const bool bTyping = IsTyping();
	if (bTyping && !bWasTyping && Player.IsValid())
	{
		Player->CancelAiming(); // or the held ability would fire
		Player->FlushPressedKeys();
	}
	bWasTyping = bTyping;
}

void SDebugConsole::Print(const FString& Text, const FLinearColor& Colour)
{
	Lines->AddSlot()
	[
		SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(FCoreStyle::GetDefaultFontStyle("Mono", DebugConsole::FontSize))
		.ColorAndOpacity(Colour)
		.AutoWrapText(true)
	];
	while (Lines->GetChildren()->Num() > DebugConsole::MaxLines)
	{
		Lines->RemoveSlot(Lines->GetChildren()->GetChildAt(0));
	}
	Lines->ScrollToEnd();
}

void SDebugConsole::StartTyping()
{
	FSlateApplication::Get().SetKeyboardFocus(Input, EFocusCause::SetDirectly);
}

void SDebugConsole::StopTyping()
{
	if (IsTyping())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

bool SDebugConsole::IsTyping() const
{
	return Input->HasKeyboardFocus();
}

FReply SDebugConsole::OnPanelClicked(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled().SetUserFocus(Input.ToSharedRef(), EFocusCause::Mouse);
}

FReply SDebugConsole::OnInputKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	const FKey Key = KeyEvent.GetKey();
	if (Key == EKeys::Escape)
	{
		// Handled here, so it neither opens the escape menu nor stops Play-In-Editor.
		StopTyping();
		return FReply::Handled();
	}
	if (Key == EKeys::Up || Key == EKeys::Down)
	{
		ShowHistory(Key == EKeys::Up ? -1 : 1);
		return FReply::Handled();
	}
	if (Key == EKeys::Tab)
	{
		return FReply::Handled(); // would move the keyboard to some other widget
	}
	return FReply::Unhandled();
}

void SDebugConsole::OnCommitted(const FText& Text, ETextCommit::Type CommitType)
{
	if (CommitType != ETextCommit::OnEnter)
	{
		return; // clicked away: keep what was typed
	}

	// The / that opened the console can end up in the text.
	FString Command = Text.ToString().TrimStartAndEnd();
	Command.RemoveFromStart(TEXT("/"));
	Input->SetText(FText::GetEmpty());
	if (Command.IsEmpty())
	{
		StopTyping();
		return;
	}

	if (History.IsEmpty() || History.Last() != Command)
	{
		History.Add(Command);
		if (History.Num() > DebugConsole::MaxHistory)
		{
			History.RemoveAt(0);
		}
	}
	HistoryIndex = History.Num();
	Run(Command);
}

void SDebugConsole::Run(const FString& Command)
{
	Print(TEXT("> ") + Command, DebugConsole::CommandColour);
	if (Command.Equals(TEXT("help"), ESearchCase::IgnoreCase))
	{
		PrintHelp();
		return;
	}
	if (!Player.IsValid())
	{
		return;
	}

	// The same call Unreal's own console makes, so every command that works there works here.
	const FString Output = Player->ConsoleCommand(Command, false).TrimStartAndEnd();
	if (!Output.IsEmpty())
	{
		Print(Output, DebugConsole::TextColour);
	}
}

void SDebugConsole::PrintHelp()
{
	for (TFieldIterator<UFunction> It(AMobaPlayerController::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		if (!It->HasAnyFunctionFlags(FUNC_Exec))
		{
			continue;
		}
		FString Line = It->GetName();
		for (TFieldIterator<FProperty> Parameter(*It); Parameter; ++Parameter)
		{
			Line += FString::Printf(TEXT(" <%s>"), *Parameter->GetName());
		}
		Print(Line, DebugConsole::TextColour);
	}
}

void SDebugConsole::ShowHistory(int32 Step)
{
	HistoryIndex = FMath::Clamp(HistoryIndex + Step, 0, History.Num());
	Input->SetText(FText::FromString(History.IsValidIndex(HistoryIndex) ? History[HistoryIndex] : FString()));
	Input->GoTo(ETextLocation::EndOfDocument);
}
