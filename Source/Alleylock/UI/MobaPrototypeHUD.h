#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MobaPrototypeHUD.generated.h"

class AMobaPlayerController;
class AMobaPlayerState;

/**
 * Temporary debug HUD for the prototype: crosshair (third-person only), a
 * line of text with the player's hero, level, health and mana, gold/XP,
 * owned items, and the shop list while the shop is open (B).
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
};
