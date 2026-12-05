#include "UI/MobaPrototypeHUD.h"
#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusComponent.h"
#include "Controls/ControlScheme.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"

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

		const float Shield = Hero->GetStatusComponent()->GetShield();
		if (Shield > 0.f)
		{
			Info += FString::Printf(TEXT("   Shield %.0f"), Shield);
		}
		if (Hero->IsStunned())
		{
			Info += TEXT("   STUNNED");
		}
	}
	DrawText(Info, FLinearColor::White, 20.f, 20.f);

	if (const AMobaPlayerState* MobaPlayerState = PC->GetPlayerState<AMobaPlayerState>())
	{
		const FString Economy = FString::Printf(TEXT("Gold %d   XP %.0f / %.0f   K/D %d / %d"),
			MobaPlayerState->GetGold(),
			MobaPlayerState->GetXPIntoLevel(), MobaPlayerState->GetXPNeededForNextLevel(),
			MobaPlayerState->GetKills(), MobaPlayerState->GetDeaths());
		DrawText(Economy, FLinearColor::Yellow, 20.f, 110.f);
	}

	// A label over every living unit: team, class name and health.
	// (Stands in for team colours until real models are in.)
	const AHero* MyHero = PC->GetHero();
	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		const AMobaCharacter* Unit = *It;
		if (!Unit->IsAlive() || Unit->IsHidden())
		{
			continue;
		}
		const FVector Screen = Project(Unit->GetActorLocation() + FVector(0.f, 0.f, 130.f), true);
		if (Screen.Z <= 0.f)
		{
			continue; // behind the camera
		}

		FLinearColor Colour = FLinearColor::White;
		FString TeamName = TEXT("NEUTRAL");
		switch (Unit->GetTeam())
		{
		case ETeam::Blue: Colour = FLinearColor(0.2f, 0.5f, 1.f); TeamName = TEXT("Blue"); break;
		case ETeam::Red:  Colour = FLinearColor(1.f, 0.2f, 0.1f); TeamName = TEXT("Red");  break;
		default: break;
		}

		FString Label = FString::Printf(TEXT("%s %s  %.0f HP"), *TeamName, *Unit->GetClass()->GetName(),
			Unit->GetHealthComponent()->GetHealth());
		if (Unit == MyHero)
		{
			Label = TEXT("(you) ") + Label;
		}
		else if (MyHero && MyHero->GetAttackTarget() == Unit)
		{
			Label = TEXT("> ") + Label + TEXT(" <");
		}
		if (Unit->IsStunned())
		{
			Label += TEXT("  STUNNED");
		}
		DrawText(Label, Colour, Screen.X - 60.f, Screen.Y);
	}

	// One line per ability: name and cooldown.
	if (const AHero* Hero = PC->GetHero())
	{
		for (int32 Slot = 0; Slot < Hero->GetNumAbilities(); ++Slot)
		{
			const UAbility* Ability = Hero->GetAbility(Slot);
			if (!Ability)
			{
				continue;
			}
			const bool bReady = Ability->IsReady();
			const FString Line = FString::Printf(TEXT("[%d] %s  %s  (%.0f mana)"), Slot + 1,
				*Ability->AbilityName.ToString(),
				bReady ? TEXT("ready") : *FString::Printf(TEXT("%.1fs"), Ability->GetCooldownRemaining()),
				Ability->ManaCost);
			DrawText(Line, bReady ? FLinearColor::Green : FLinearColor::Gray, 20.f, 45.f + 20.f * Slot);
		}
	}
}
