#include "UI/MobaPrototypeHUD.h"
#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusComponent.h"
#include "Controls/ControlScheme.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Game/MobaGameMode.h"
#include "Game/MobaGameState.h"
#include "Player/HeroBotController.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"

void AMobaPrototypeHUD::DrawHUD()
{
	Super::DrawHUD();

	const AMobaPlayerController* PC = Cast<AMobaPlayerController>(GetOwningPlayerController());
	if (!PC || !Canvas)
	{
		return;
	}

	if (const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>(); MobaGameState && MobaGameState->IsHeroSelect())
	{
		DrawHeroSelect(PC);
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
		DrawText(Economy, FLinearColor::Yellow, 20.f, 130.f);

		const UInventoryComponent* Inventory = MobaPlayerState->GetInventory();
		FString ItemsLine = FString::Printf(TEXT("Items %d/%d: "), Inventory->GetItems().Num(), Inventory->GetMaxSlots());
		if (Inventory->GetItems().IsEmpty())
		{
			ItemsLine += TEXT("none (press B to open the shop)");
		}
		for (int32 Index = 0; Index < Inventory->GetItems().Num(); ++Index)
		{
			ItemsLine += (Index > 0 ? TEXT(", ") : TEXT("")) + Inventory->GetItems()[Index].DisplayName.ToString();
		}
		DrawText(ItemsLine, FLinearColor(1.f, 0.85f, 0.4f), 20.f, 155.f);

		if (PC->IsShopOpen())
		{
			DrawShopPanel(PC, MobaPlayerState);
		}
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
		if (const AHeroBotController* Bot = Cast<AHeroBotController>(Unit->GetController()))
		{
			Label += FString::Printf(TEXT("  [bot: %s]"), *UEnum::GetDisplayValueAsText(Bot->GetBotState()).ToString());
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
			const float LineY = 45.f + 20.f * Slot;
			const FString Upgrade = Ability->CanRankUp(Hero->GetLevel()) && Hero->GetSkillPoints() > 0 ? TEXT("  [+]") : TEXT("");
			const FString Name = Ability->bIsUltimate ? Ability->AbilityName.ToString() + TEXT(" (ULT)") : Ability->AbilityName.ToString();
			if (!Ability->IsLearned())
			{
				const FString Unlock = Ability->CanRankUp(Hero->GetLevel()) ? FString()
					: FString::Printf(TEXT(" (unlocks at level %d)"), Ability->GetLevelRequiredForRank(1));
				DrawText(FString::Printf(TEXT("[%d] %s  not learned%s%s"), Slot + 1, *Name, *Unlock, *Upgrade),
					FLinearColor(0.5f, 0.5f, 0.5f), 20.f, LineY);
				continue;
			}
			const bool bReady = Ability->IsReady();
			const FString Line = FString::Printf(TEXT("[%d] %s  rank %d/%d  %s  (%.0f mana)%s"), Slot + 1,
				*Name, Ability->GetRank(), Ability->GetMaxRank(),
				bReady ? TEXT("ready") : *FString::Printf(TEXT("%.1fs"), Ability->GetCooldownRemaining()),
				Ability->ManaCost, *Upgrade);
			DrawText(Line, bReady ? FLinearColor::Green : FLinearColor::Gray, 20.f, LineY);
		}

		if (Hero->GetSkillPoints() > 0)
		{
			DrawText(FString::Printf(TEXT("Skill points: %d   hold Ctrl (gamepad: LB) + ability key to learn/upgrade"),
				Hero->GetSkillPoints()), FLinearColor(0.3f, 0.9f, 1.f), 20.f, 180.f);
		}
	}

	DrawMatchStatus(PC);
}

void AMobaPrototypeHUD::DrawShopPanel(const AMobaPlayerController* PC, const AMobaPlayerState* MobaPlayerState)
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	const TArray<FShopItem>& Items = GameMode->GetShopItems();
	const bool bCanShop = GameMode->CanUseShop(PC->GetHero());
	const UInventoryComponent* Inventory = MobaPlayerState->GetInventory();

	const float LineHeight = 22.f;
	const float Width = 520.f;
	const float X = Canvas->ClipX - Width - 20.f;
	float Y = 180.f;

	// Dark background behind the list.
	const float Height = LineHeight * (Items.Num() + (bCanShop ? 5 : 6));
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.65f), X - 10.f, Y - 8.f, Width + 20.f, Height);

	DrawText(FString::Printf(TEXT("SHOP   Gold %d"), MobaPlayerState->GetGold()), FLinearColor::Yellow, X, Y);
	Y += LineHeight;
	if (!bCanShop)
	{
		DrawText(TEXT("Go back to your base to buy or sell"), FLinearColor(1.f, 0.5f, 0.1f), X, Y);
		Y += LineHeight;
	}

	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FShopItem& Item = Items[Index];
		const bool bSelected = Index == PC->GetSelectedShopItem();
		const bool bAffordable = MobaPlayerState->GetGold() >= Item.Cost;

		FString Line = FString::Printf(TEXT("%s%d. %s   %dg   %s"), bSelected ? TEXT("> ") : TEXT("   "),
			Index + 1, *Item.DisplayName.ToString(), Item.Cost, *Item.Description.ToString());
		const int32 Owned = Inventory->CountOf(Item.Id);
		if (Owned > 0)
		{
			Line += FString::Printf(TEXT("   (own %d, sells for %dg)"), Owned, GameMode->GetSellPrice(Item));
		}

		FLinearColor Colour = (bAffordable && bCanShop) ? FLinearColor::White : FLinearColor::Gray;
		if (bSelected)
		{
			Colour = FLinearColor::Yellow;
		}
		DrawText(Line, Colour, X, Y);
		Y += LineHeight;
	}

	Y += LineHeight * 0.5f;
	DrawText(TEXT("Keyboard: 1-6 or Enter buy, Up/Down choose, Backspace sell, B close"), FLinearColor::Gray, X, Y);
	Y += LineHeight;
	DrawText(TEXT("Gamepad: D-pad up/down choose, right buy, left sell, View close"), FLinearColor::Gray, X, Y);
}

void AMobaPrototypeHUD::DrawMatchStatus(const AMobaPlayerController* PC)
{
	const AMobaGameState* MobaGameState = GetWorld()->GetGameState<AMobaGameState>();
	if (!MobaGameState)
	{
		return;
	}

	const int32 Seconds = FMath::FloorToInt(MobaGameState->GetMatchTime());
	DrawCentredText(FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60), FLinearColor::White, 15.f, 1.f);

	if (!MobaGameState->IsMatchOver())
	{
		return;
	}

	// Darken this player's screen and say whether they won.
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);

	const ETeam Winner = MobaGameState->GetWinningTeam();
	const bool bWon = AMobaGameMode::GetTeamForPlayerIndex(PC->GetLocalPlayerIndex()) == Winner;
	const float CentreY = Canvas->ClipY * 0.5f;

	DrawCentredText(bWon ? TEXT("VICTORY") : TEXT("DEFEAT"),
		bWon ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.9f, 0.2f, 0.2f), CentreY - 70.f, 3.f);
	DrawCentredText(FString::Printf(TEXT("%s team wins"), *UEnum::GetDisplayValueAsText(Winner).ToString()),
		FLinearColor::White, CentreY + 10.f, 1.5f);

	const float RestartIn = MobaGameState->GetRestartTimeRemaining();
	const FString RestartLine = RestartIn > 0.f
		? FString::Printf(TEXT("New match in %.0f s  (or type RestartMatch)"), FMath::CeilToFloat(RestartIn))
		: FString(TEXT("Type RestartMatch in the console to play again"));
	DrawCentredText(RestartLine, FLinearColor::Gray, CentreY + 50.f, 1.f);
}

void AMobaPrototypeHUD::DrawCentredText(const FString& Text, const FLinearColor& Colour, float Y, float Scale)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Colour, (Canvas->ClipX - Width) * 0.5f, Y, Font, Scale);
}

void AMobaPrototypeHUD::DrawHeroSelect(const AMobaPlayerController* PC)
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!GameMode)
	{
		return;
	}

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	DrawCentredText(FString::Printf(TEXT("PLAYER %d - CHOOSE YOUR HERO"), PC->GetLocalPlayerIndex() + 1),
		FLinearColor::White, Canvas->ClipY * 0.08f, 2.f);

	const int32 NumCards = 4;
	const float Margin = 20.f;
	const float CardWidth = (Canvas->ClipX - Margin * (NumCards + 1)) / NumCards;
	const float CardTop = Canvas->ClipY * 0.2f;
	const float CardHeight = Canvas->ClipY * 0.6f;
	const float LineHeight = 20.f;

	for (int32 Index = 0; Index < NumCards; ++Index)
	{
		const TSubclassOf<AHero> HeroClass = GameMode->GetHeroClass(static_cast<EHeroClass>(Index));
		const AHero* Hero = HeroClass ? HeroClass->GetDefaultObject<AHero>() : nullptr;
		if (!Hero)
		{
			continue;
		}

		const bool bSelected = Index == PC->GetSelectedHeroIndex();
		const float X = Margin + Index * (CardWidth + Margin);
		const FLinearColor CardColour = bSelected
			? (PC->IsHeroLockedIn() ? FLinearColor(0.1f, 0.45f, 0.15f, 0.9f) : FLinearColor(0.35f, 0.3f, 0.05f, 0.9f))
			: FLinearColor(0.12f, 0.12f, 0.15f, 0.9f);
		DrawRect(CardColour, X, CardTop, CardWidth, CardHeight);

		const FStatBlock& Base = Hero->GetBaseStats();
		const FStatBlock& Growth = Hero->GetGrowthPerLevel();
		const FLinearColor TitleColour = bSelected ? FLinearColor::Yellow : FLinearColor::White;
		float Y = CardTop + 10.f;
		const float TextX = X + 10.f;

		DrawText(FString::Printf(TEXT("%d. %s"), Index + 1, *UEnum::GetDisplayValueAsText(Hero->GetHeroClass()).ToString()),
			TitleColour, TextX, Y, nullptr, 1.5f);
		Y += LineHeight * 1.8f;
		DrawText(Hero->HasRangedBasicAttack() ? TEXT("Ranged") : TEXT("Melee"), FLinearColor::Gray, TextX, Y);
		Y += LineHeight * 1.5f;

		DrawText(FString::Printf(TEXT("HP %.0f (+%.0f/lvl)"), Base.MaxHealth, Growth.MaxHealth), FLinearColor::White, TextX, Y);
		Y += LineHeight;
		DrawText(FString::Printf(TEXT("Attack %.0f   Power %.0f"), Base.AttackDamage, Base.AbilityPower), FLinearColor::White, TextX, Y);
		Y += LineHeight;
		DrawText(FString::Printf(TEXT("Armor %.0f   Speed %.0f"), Base.Armor, Base.MoveSpeed), FLinearColor::White, TextX, Y);
		Y += LineHeight * 1.5f;

		DrawText(Hero->GetPassiveDescription().ToString(), FLinearColor(0.6f, 0.85f, 1.f), TextX, Y);
		Y += LineHeight * 1.5f;

		const TCHAR* Keys[] = { TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R") };
		for (int32 Slot = 0; Slot < Hero->GetNumAbilities() && Slot < 4; ++Slot)
		{
			if (const UAbility* Ability = Hero->GetAbility(Slot))
			{
				DrawText(FString::Printf(TEXT("%s  %s"), Keys[Slot], *Ability->AbilityName.ToString()),
					Ability->bIsUltimate ? FLinearColor(1.f, 0.6f, 0.2f) : FLinearColor::White, TextX, Y);
				Y += LineHeight;
			}
		}

		if (bSelected && PC->IsHeroLockedIn())
		{
			DrawText(TEXT("LOCKED IN"), FLinearColor::Green, TextX, CardTop + CardHeight - 30.f, nullptr, 1.3f);
		}
	}

	const FString Help = PC->IsHeroLockedIn()
		? FString(TEXT("Waiting for the other player..."))
		: FString(TEXT("1-4 or Up/Down: choose     Enter / Space: lock in     Gamepad: D-pad up/down, A"));
	DrawCentredText(Help, FLinearColor::Gray, CardTop + CardHeight + 20.f, 1.f);
}
