#pragma once

#include "CoreMinimal.h"
#include "UI/NeonPainter.h"
#include "MatchCountdown.generated.h"

/**
 * The 3 - 2 - 1 - FIGHT! over the map before a match. Each number slams in inside a neon ring that empties
 * during its second, while the lock's outer ring (from the title screen) clicks one notch further.
 *
 * Like UTitleScreen it depends only on the numbers it is given, so any moment can be drawn into an image.
 */
UCLASS(EditInlineNew)
class ALLEYLOCK_API UMatchCountdown : public UNeonPainter
{
	GENERATED_BODY()

public:
	/** Seconds that FIGHT! stays on screen after the start. */
	static constexpr float FightTime = 1.1f;

	/** Time: seconds since the match started, negative while still counting (-3 = "3" appears). Seconds: number it counts from. */
	UFUNCTION(BlueprintCallable, Category = "Countdown")
	void Draw(UCanvas* Canvas, float Time, int32 Seconds);

	UPROPERTY(EditAnywhere, Category = "Countdown")
	FString Caption = TEXT("MATCH BEGINS IN");

	UPROPERTY(EditAnywhere, Category = "Countdown")
	FString StartText = TEXT("FIGHT!");

	/** Middle of it, as a share of the screen's height: above the hero. */
	UPROPERTY(EditAnywhere, Category = "Countdown", meta = (ClampMin = "0", ClampMax = "1"))
	float CentreHeight = 0.33f;

private:
	void DrawNumber(const FVector2D& Centre, float S, int32 Number, float Age, int32 Seconds);
	void DrawStart(const FVector2D& Centre, float S, float Age);

	/** Two thin lines running outward from the middle, fading at the tips. */
	void DrawSideLines(const FVector2D& Centre, float Inner, float Outer, float Thickness, float Alpha);
};
