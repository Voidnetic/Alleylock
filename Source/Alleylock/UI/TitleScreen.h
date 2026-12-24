#pragma once

#include "CoreMinimal.h"
#include "UI/NeonPainter.h"
#include "TitleScreen.generated.h"

/**
 * What the title screen draws over ATitleScene: a neon lock (rings of a tumbler turning around a glowing
 * keyhole), the name ALLEYLOCK with a small keyhole in its O, rising sparks and PRESS TO PLAY.
 *
 * When play is pressed the rings turn until their gaps line up, the lock clicks open, and the keyhole
 * grows until its dark inside fills the screen. That dark is hero select's background, so the hero cards
 * can slide straight in: there is no cut between the two screens.
 *
 * Everything depends only on the numbers given to Draw(), nothing is remembered between frames, so any
 * moment of it can also be drawn into an image (Tools/TitleScreen/preview.py).
 *
 * OOP: COMPOSITION. The HUD owns one of these and hands it the canvas, instead of growing by another screen.
 */
UCLASS(EditInlineNew)
class ALLEYLOCK_API UTitleScreen : public UNeonPainter
{
	GENERATED_BODY()

public:
	/** Middle of the lock, as a share of the screen's height. ATitleScene puts the core there. */
	static constexpr float LockHeight = 0.37f;

	/** Colour of hero select's background, which the keyhole fills the screen with. */
	static const FLinearColor InsideColour;

	/**
	 * Age: seconds the title has been up. PressAge: seconds since play was pressed (negative = not yet).
	 * EnterDuration: seconds from the press to hero select. Flash: 0-1, how strongly lightning lights the screen.
	 */
	UFUNCTION(BlueprintCallable, Category = "Title")
	void Draw(UCanvas* Canvas, float Age, float PressAge, float EnterDuration, float Flash);

	UPROPERTY(EditAnywhere, Category = "Title")
	FString TitleText = TEXT("ALLEYLOCK");

	UPROPERTY(EditAnywhere, Category = "Title")
	FString PromptText = TEXT("PRESS TO PLAY");

	/** Sparks drifting up. 0 = none. */
	UPROPERTY(EditAnywhere, Category = "Title", meta = (ClampMin = "0", ClampMax = "200"))
	int32 SparkCount = 46;

private:
	/** Numbers shared by the parts of one frame. */
	struct FTitleFrame
	{
		float W = 0.f;
		float H = 0.f;
		/** Size compared with a 1080p screen. */
		float S = 1.f;
		float Age = 0.f;
		float PressAge = -1.f;
		float Flash = 0.f;
		/** 0-1: how far the keyhole has grown. */
		float Zoom = 0.f;
		/** What that growth multiplies sizes by. */
		float Scale = 1.f;
		FVector2D Lock = FVector2D::ZeroVector;
	};

	void DrawSparks(const FTitleFrame& Frame);
	void DrawName(const FTitleFrame& Frame);
	void DrawPrompt(const FTitleFrame& Frame);
	void DrawLock(const FTitleFrame& Frame);

	/** The keyhole's outline: a round head at Head with radius Unit, and a widening foot. */
	static TArray<FVector2D> MakeKeyhole(const FVector2D& Head, float Unit);
	void FillKeyhole(const FVector2D& Head, float Unit, const FLinearColor& Colour);
};
