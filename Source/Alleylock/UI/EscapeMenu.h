#pragma once

#include "CoreMinimal.h"
#include "UI/NeonPainter.h"
#include "EscapeMenu.generated.h"

class AMobaPlayerController;
class UGameSettingsSubsystem;

/** The rows of the menu, from top to bottom. */
UENUM(BlueprintType)
enum class EEscapeMenuRow : uint8
{
	Resume,
	Volume,
	Mute,
	Debugging,
	Restart,
	Exit,
	Count UMETA(Hidden)
};

/** Everything one picture of the menu depends on. */
USTRUCT(BlueprintType)
struct FEscapeMenuView
{
	GENERATED_BODY()

	/** 0 = closed, 1 = open. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	float Openness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	EEscapeMenuRow Selected = EEscapeMenuRow::Resume;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	float Volume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	bool bMuted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	bool bDebugging = false;

	/** Restart or Exit was chosen once and waits for the second press. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	bool bConfirm = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	bool bGamepad = false;

	/** The other split-screen player has the menu: only PAUSED is shown here. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape Menu")
	bool bWaiting = false;
};

/**
 * The menu behind Escape (gamepad: Start / Menu): resume, volume, mute, debugging, restart the match and exit the game.
 * Only opens during a match, countdown included. The game is paused and darkened while it is up.
 *
 * Keys: Up / Down or W / S choose, Left / Right change, Enter / Space confirm, Escape closes.
 * The button in the top-left corner opens it too, when there is a cursor to click it with.
 * Mouse: hover, click, drag the volume. Gamepad: D-pad, A, and B or Start to close.
 *
 * The HUD calls Update() every frame. The settings themselves live in UGameSettingsSubsystem. Draw() depends
 * only on the FEscapeMenuView it is given, so Tools/TitleScreen/preview.py can make pictures of it.
 *
 * In the editor Escape normally stops Play-In-Editor before the game sees the key. During a match that
 * shortcut moves to Shift + Escape; it is put back when the match or the play session ends.
 *
 * OOP: INHERITANCE. The glow, line and text drawing comes from UNeonPainter.
 */
UCLASS(EditInlineNew)
class ALLEYLOCK_API UEscapeMenu : public UNeonPainter
{
	GENERATED_BODY()

public:
	/**
	 * Reads the keys and mouse, changes what was asked for, and draws the menu. Mouse is null for a player without one.
	 * bShowButton: also draw the menu button in the top-left corner while the menu is closed.
	 */
	void Update(UCanvas* Canvas, AMobaPlayerController* PC, const FVector2D* Mouse, bool bShowButton);

	/** The HUD goes away (level reload or end of play): gives Escape back to the editor. */
	void Shutdown();

	UFUNCTION(BlueprintCallable, Category = "Escape Menu")
	void Draw(UCanvas* Canvas, const FEscapeMenuView& View);

	/** How dark the game gets behind the menu (0 = not at all, 1 = black). */
	UPROPERTY(EditAnywhere, Category = "Escape Menu", meta = (ClampMin = "0", ClampMax = "1"))
	float Darkness = 0.78f;

	/** Seconds to fade in or out. */
	UPROPERTY(EditAnywhere, Category = "Escape Menu", meta = (ClampMin = "0.01"))
	float FadeTime = 0.16f;

	/** How much one press of Left or Right changes the volume. */
	UPROPERTY(EditAnywhere, Category = "Escape Menu", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float VolumeStep = 0.05f;

	/** Width and height of the button in the top-left corner, and its distance from the edges (pixels on a 1080p screen). */
	UPROPERTY(EditAnywhere, Category = "Escape Menu", meta = (ClampMin = "16"))
	float ButtonSize = 48.f;

	UPROPERTY(EditAnywhere, Category = "Escape Menu", meta = (ClampMin = "0"))
	float ButtonMargin = 22.f;

	/** Restart and Exit, which throw the match away. */
	UPROPERTY(EditAnywhere, Category = "Escape Menu")
	FLinearColor DangerColour = FLinearColor(1.f, 0.12f, 0.16f);

private:
	static constexpr int32 NumRows = static_cast<int32>(EEscapeMenuRow::Count);

	/** Where everything is on a screen of this size; drawing and the mouse both use it. */
	struct FLayout
	{
		/** Size compared with a 1080p screen. */
		float S = 1.f;
		FVector2D Centre = FVector2D::ZeroVector;
		FBox2D Panel;
		FBox2D Rows[NumRows];
		/** The volume slider's line. */
		FBox2D Track;
	};
	static FLayout MakeLayout(const FVector2D& Screen);

	/** Where the top-left button is on a screen of this size. */
	FBox2D MakeButtonBox(const FVector2D& Screen) const;
	/** Three lines in a small box, with the key that does the same under it. */
	void DrawButton(UCanvas* Canvas, bool bHovered, bool bGamepad, float Alpha);

	void Open(AMobaPlayerController* PC);
	void Close(AMobaPlayerController* PC);
	void HandleKeys(AMobaPlayerController* PC, UGameSettingsSubsystem& Settings, float DeltaSeconds);
	void HandleMouse(AMobaPlayerController* PC, UGameSettingsSubsystem& Settings, const FVector2D& Mouse, const FLayout& Layout);
	void Select(int32 Row);
	/** Enter or a click on the selected row. */
	void Activate(AMobaPlayerController* PC, UGameSettingsSubsystem& Settings);
	/** Left or Right on the selected row. */
	void Adjust(UGameSettingsSubsystem& Settings, float Direction);
	void ChangeVolume(UGameSettingsSubsystem& Settings, float NewVolume);

	void DrawRow(const FLayout& Layout, EEscapeMenuRow Row, const FEscapeMenuView& View, float Alpha);
	void DrawSwitch(const FVector2D& RightMiddle, float S, bool bOn, float Alpha);

	/** Moves the editor's stop-playing shortcut off Escape, or back. Does nothing outside the editor. */
	void ReserveEscapeKey(const AMobaPlayerController* PC, bool bReserve);

	/** A switch was set: clicks only if that changed something. */
	void PlayToggle(bool bChanged) const;

	bool bOpen = false;
	bool bConfirm = false;
	bool bEscapeReserved = false;
	int32 SelectedRow = 0;
	float Openness = 0.f;
	/** The closing picture is PAUSED (true) or the menu (false). */
	bool bShowWaiting = false;
	float LastTime = -1.f;
	/** Seconds until a held Left / Right changes the volume again. */
	float RepeatIn = 0.f;

	/** The cursor was on the menu button last frame. */
	bool bWasOnButton = false;

	/** Row the mouse button went down on; it only counts when it also comes up there. */
	int32 PressedRow = INDEX_NONE;
	bool bDraggingVolume = false;
	FVector2D LastMouse = FVector2D(-1.f, -1.f);

	/** Third person hides the cursor; it is hidden again when the menu closes. */
	bool bCursorWasHidden = false;
	TEnumAsByte<EMouseCursor::Type> PreviousCursor = EMouseCursor::Default;
};
