#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MobaPrototypeHUD.generated.h"

/**
 * Temporary debug HUD for the prototype: crosshair (third-person only) and a
 * line of text with the player's hero, level, health and mana.
 * Rayyan's UMG widgets (health bars, cooldowns, gold) will replace it.
 */
UCLASS()
class ALLEYLOCK_API AMobaPrototypeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
