#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerController;
class AMobaPlayerState;

/**
 * Temporary debug HUD for the prototype: crosshair (third-person only), a
 * line of text with the player's hero, level, health and mana, gold/XP,
 * owned items, the shop list while the shop is open (B), the match clock,
 * VICTORY / DEFEAT when the match ends, and the hero select screen before it starts.
 * Rayyan's UMG widgets (health bars, cooldowns, gold) will replace it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Item list on the right of this player's screen while their shop is open. */
	void DrawShopPanel(const AMobaPlayerController* PC, const AMobaPlayerState* MobaPlayerState);

	/** Four hero cards; replaces the rest of the HUD until the match starts. */
	void DrawHeroSelect(const AMobaPlayerController* PC);

	/** Match clock at the top, and the result banner once the match is over. */
	void DrawMatchStatus(const AMobaPlayerController* PC);

	/** Draws Text centred horizontally on this player's part of the screen. */
	void DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale);
};
