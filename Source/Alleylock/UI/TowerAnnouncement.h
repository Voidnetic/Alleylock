#pragma once

#include "CoreMinimal.h"
#include "UI/NeonPainter.h"
#include "TowerAnnouncement.generated.h"

/**
 * The popup when a tower falls: the tower's diamond (as in the top bar) slams in and breaks in two, with
 * what happened under it. Blue when you lost one of yours, red when an enemy tower was destroyed, so in
 * split-screen the two halves show the same tower in different colours.
 *
 * Like the other neon screens it depends only on the numbers it is given; the HUD decides when it plays.
 *
 * OOP: INHERITANCE. The glow, line and text drawing comes from UNeonPainter.
 */
UCLASS(EditInlineNew)
class ALLEYLOCK_API UTowerAnnouncement : public UNeonPainter
{
	GENERATED_BODY()

public:
	/** Age: seconds since it appeared. bFriendly: the tower belonged to this player's team. TowersLeft: how many that team still has. */
	UFUNCTION(BlueprintCallable, Category = "Announcement")
	void Draw(UCanvas* Canvas, float Age, bool bFriendly, int32 TowersLeft);

	/** Seconds it stays on screen. */
	UPROPERTY(EditAnywhere, Category = "Announcement", meta = (ClampMin = "1"))
	float Duration = 2.8f;

	UPROPERTY(EditAnywhere, Category = "Announcement")
	FLinearColor FriendlyColour = FLinearColor(0.08f, 0.42f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Announcement")
	FLinearColor EnemyColour = FLinearColor(1.f, 0.07f, 0.09f);

	UPROPERTY(EditAnywhere, Category = "Announcement")
	FString FriendlyText = TEXT("YOUR TOWER HAS FALLEN");

	UPROPERTY(EditAnywhere, Category = "Announcement")
	FString EnemyText = TEXT("ENEMY TOWER DESTROYED");

	/** Height of the text, as a share of the screen's height: under the top bar and above the hero. */
	UPROPERTY(EditAnywhere, Category = "Announcement", meta = (ClampMin = "0", ClampMax = "1"))
	float TextHeight = 0.265f;

private:
	/** The diamond: whole until it cracks, then two halves drifting apart, with splinters. */
	void DrawDiamond(const FVector2D& Centre, float S, float Age, float Alpha, const FLinearColor& Colour);
};
