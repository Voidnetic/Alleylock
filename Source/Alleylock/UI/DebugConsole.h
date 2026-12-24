#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Widgets/SCompoundWidget.h"

class AMobaPlayerController;
class SEditableText;
class SScrollBox;

/**
 * The debugging console: a translucent box on the left of the screen where the player types the same commands
 * as in Unreal's own console (GiveGold 1000, SetHeroLevel 6...). There while Debugging is on in the escape menu.
 *
 * Click the box or press / to type. Enter runs the command, Up / Down bring back earlier ones, and Escape,
 * Enter on an empty line or a click on the game gives the keys back to the hero. "help" lists our commands.
 *
 * It is a Slate widget, not canvas drawing like the other screens: a real text field takes the keyboard while
 * you type, so the letters don't also move the hero or cast abilities. The HUD makes it and calls Update().
 *
 * OOP: INHERITANCE. SCompoundWidget is the engine's base for widgets built out of other widgets.
 * OOP: ENCAPSULATION. The text field, the lines and the history are private; others can only Update() or Print().
 */
class ALLEYLOCK_API SDebugConsole : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDebugConsole) {}
	SLATE_END_ARGS()

	SDebugConsole();
	void Construct(const FArguments& InArgs, AMobaPlayerController* InPlayer);

	/** Every frame: slides the box in or out. bCanType is false while the game is paused. */
	void Update(bool bShow, bool bCanType, float DeltaSeconds);

	/** Adds a line under the earlier ones. */
	void Print(const FString& Text, const FLinearColor& Colour);

	/** Puts the cursor in the text field. */
	void StartTyping();

	/** Gives the keyboard back to the game, if the console has it. */
	void StopTyping();

	bool IsTyping() const;

private:
	void OnCommitted(const FText& Text, ETextCommit::Type CommitType);
	FReply OnInputKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent);
	FReply OnPanelClicked(const FGeometry& Geometry, const FPointerEvent& MouseEvent);

	void Run(const FString& Command);
	/** Lists every Exec function of the player controller, so new commands show up by themselves. */
	void PrintHelp();
	/** Older (-1) or newer (+1) command from the history. */
	void ShowHistory(int32 Step);

	TWeakObjectPtr<AMobaPlayerController> Player;
	TSharedPtr<SWidget> Panel;
	TSharedPtr<SScrollBox> Lines;
	TSharedPtr<SEditableText> Input;

	FSlateColorBrush PanelBrush;
	FSlateColorBrush InputBrush;

	TArray<FString> History;
	/** Entry shown in the text field; History.Num() = a new command. */
	int32 HistoryIndex = 0;

	/** 0 = gone, 1 = fully in. */
	float Openness = 0.f;
	bool bWasTyping = false;
};
