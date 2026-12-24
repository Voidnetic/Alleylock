#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "NeonPainter.generated.h"

class UCanvas;
class APlayerController;
class UFont;
class UTexture2D;
struct FCanvasUVTri;

/** Small maths helpers for animated screens. */
namespace Neon
{
	inline FLinearColor Faded(FLinearColor Colour, float Alpha)
	{
		Colour.A = FMath::Clamp(Alpha, 0.f, 1.f);
		return Colour;
	}

	/** 0..1 from Start, lasting Seconds. */
	inline float Ramp(float Time, float Start, float Seconds)
	{
		return FMath::Clamp((Time - Start) / Seconds, 0.f, 1.f);
	}

	/** Points along a circle. 0 degrees = right, then clockwise on screen. */
	TArray<FVector2D> MakeArc(const FVector2D& Centre, float Radius, float StartDegrees, float SweepDegrees);

	/** Corners of Box, cut off at the top right and bottom left, like the hero cards. */
	TArray<FVector2D> CutBox(const FBox2D& Box, float Cut);

	/** One of these keys went down this frame. */
	bool AnyJustPressed(const APlayerController* PC, std::initializer_list<FKey> Keys);

	void AddTriangle(TArray<FCanvasUVTri>& Out, const FVector2D& A, const FVector2D& B, const FVector2D& C,
		const FLinearColor& ColourA, const FLinearColor& ColourB, const FLinearColor& ColourC);
}

/**
 * Base of the screens drawn in the game's neon style: glowing lines, soft gradients and text on the HUD canvas.
 *
 * OOP: INHERITANCE + ABSTRACTION. It can't be used by itself; UTitleScreen and UMatchCountdown inherit the
 * drawing tools and colours and only add what they show.
 */
UCLASS(Abstract)
class ALLEYLOCK_API UNeonPainter : public UObject
{
	GENERATED_BODY()

public:
	/** The two neon colours (the same as the logo's). */
	UPROPERTY(EditAnywhere, Category = "Neon")
	FLinearColor ColourA = FLinearColor(0.1f, 0.8f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Neon")
	FLinearColor ColourB = FLinearColor(0.7f, 0.2f, 1.f);

protected:
	/** Call before drawing: takes the canvas and loads the font. False when there is nothing to draw on. */
	bool Begin(UCanvas* Canvas);
	/** Call when done; the canvas is only valid in between. */
	void End();

	/** A line along Points that is Mid in the middle and fades to nothing at HalfWidth: a neon glow, or a smooth line when thin. */
	void DrawGlowLine(const TArray<FVector2D>& Points, bool bClosed, float HalfWidth, TFunctionRef<FLinearColor(const FVector2D&)> Mid, bool bFadeEnds = false);

	/** Wide soft glow, coloured tube and white-hot middle. */
	void DrawNeon(const TArray<FVector2D>& Points, bool bClosed, float Thickness, float Alpha, TFunctionRef<FLinearColor(const FVector2D&)> Colour);

	void DrawQuad(const FVector2D& Min, const FVector2D& Max, const FLinearColor& Top, const FLinearColor& Bottom);
	void DrawTriangles(const TArray<FCanvasUVTri>& Triangles);

	/** Fills a convex shape, blending from Top to Bottom. */
	void FillShape(const TArray<FVector2D>& Points, const FLinearColor& Top, const FLinearColor& Bottom);

	/** A picture, stretched over Box. */
	void DrawPicture(const UTexture2D* Picture, const FBox2D& Box, const FLinearColor& Tint);

	/** DrawLabel, but starting at LeftMiddle. */
	void DrawLeftLabel(const FString& Text, const FVector2D& LeftMiddle, int32 FontSize, const FLinearColor& Colour);

	void DrawLabel(const FString& Text, const FVector2D& Centre, int32 FontSize, float Scale, const FLinearColor& Colour);

	/** DrawLabel with a glow of Colour around it. Face = colour of the letters, GlowSize in pixels. */
	void DrawGlowLabel(const FString& Text, const FVector2D& Centre, int32 FontSize, float Scale, const FLinearColor& Face, const FLinearColor& Glow, float GlowSize, float GlowAlpha);

	/** The same with Gap extra pixels between the letters (canvas text ignores the font's letter spacing). Returns the width. */
	float DrawSpacedLabel(const FString& Text, const FVector2D& Centre, int32 FontSize, float Gap, const FLinearColor& Colour);
	FVector2D Measure(const FString& Text, int32 FontSize) const;

private:
	UPROPERTY(Transient)
	TObjectPtr<UFont> Font;

	UPROPERTY(Transient)
	TObjectPtr<UCanvas> Target;
};
