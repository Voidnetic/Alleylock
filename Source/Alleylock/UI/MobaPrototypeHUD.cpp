#include "UI/MobaPrototypeHUD.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Controls/ControlScheme.h"
#include "Engine/Canvas.h"
#include "Player/MobaPlayerController.h"

void AMobaPrototypeHUD::DrawHUD()
{
	Super::DrawHUD();

	const AMobaPlayerController* PC = Cast<AMobaPlayerController>(GetOwningPlayerController());
	if (!PC || !Canvas)
	{
		return;
	}

	// In split-screen each player's HUD canvas covers only their half.
	const UControlScheme* Scheme = PC->GetControlScheme();
	if (Scheme && Scheme->WantsCrosshair())
	{
		const float CentreX = Canvas->ClipX * 0.5f;
		const float CentreY = Canvas->ClipY * 0.5f;
		DrawLine(CentreX - 10.f, CentreY, CentreX + 10.f, CentreY, FLinearColor::White, 2.f);
		DrawLine(CentreX, CentreY - 10.f, CentreX, CentreY + 10.f, FLinearColor::White, 2.f);
	}

	FString Info = FString::Printf(TEXT("P%d  [%s]"), PC->GetLocalPlayerIndex() + 1,
		Scheme ? *Scheme->GetClass()->GetName() : TEXT("no controls"));

	if (const AHero* Hero = PC->GetHero())
	{
		Info += FString::Printf(TEXT("   %s  Lv %d   HP %.0f / %.0f   Mana %.0f / %.0f"),
			*UEnum::GetDisplayValueAsText(Hero->GetHeroClass()).ToString(),
			Hero->GetLevel(),
			Hero->GetHealthComponent()->GetHealth(), Hero->GetHealthComponent()->GetMaxHealth(),
			Hero->GetMana(), Hero->GetStats().MaxMana);
	}
	DrawText(Info, FLinearColor::White, 20.f, 20.f);
}
