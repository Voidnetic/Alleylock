#include "Player/MobaPlayerState.h"
#include "Characters/Hero.h"
#include "Engine/Engine.h"
#include "Shop/InventoryComponent.h"

AMobaPlayerState::AMobaPlayerState()
{
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
}

void AMobaPlayerState::BeginPlay()
{
	Super::BeginPlay();

	Inventory->OnInventoryChanged.AddDynamic(this, &AMobaPlayerState::HandleInventoryChanged);

	Gold = StartingGold;
	OnGoldChanged.Broadcast(Gold);
	BroadcastExperience();
}

void AMobaPlayerState::AddGold(int32 Amount)
{
	if (Amount > 0)
	{
		Gold += Amount;
		OnGoldChanged.Broadcast(Gold);
	}
}

bool AMobaPlayerState::SpendGold(int32 Amount)
{
	if (Amount < 0 || Amount > Gold)
	{
		return false;
	}
	Gold -= Amount;
	OnGoldChanged.Broadcast(Gold);
	return true;
}

float AMobaPlayerState::GetTotalXPForLevel(int32 Level)
{
	// Each level costs 100 more than the last: 200, 300, 400, ...
	const int32 LevelsGained = FMath::Max(0, Level - 1);
	return 200.f * LevelsGained + 50.f * LevelsGained * (LevelsGained - 1);
}

float AMobaPlayerState::GetXPIntoLevel() const
{
	return TotalXP - GetTotalXPForLevel(HeroLevel);
}

float AMobaPlayerState::GetXPNeededForNextLevel() const
{
	if (HeroLevel >= AHero::MaxLevel)
	{
		return 0.f;
	}
	return GetTotalXPForLevel(HeroLevel + 1) - GetTotalXPForLevel(HeroLevel);
}

void AMobaPlayerState::AddExperience(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	TotalXP += Amount;

	const int32 OldLevel = HeroLevel;
	while (HeroLevel < AHero::MaxLevel && TotalXP >= GetTotalXPForLevel(HeroLevel + 1))
	{
		++HeroLevel;
	}

	if (HeroLevel != OldLevel)
	{
		if (AHero* Hero = GetHero())
		{
			Hero->SetLevel(HeroLevel);
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Yellow,
				FString::Printf(TEXT("%s reached level %d!"), *GetPlayerName(), HeroLevel));
		}
	}
	BroadcastExperience();
}

void AMobaPlayerState::SetHeroLevel(int32 NewLevel)
{
	HeroLevel = FMath::Clamp(NewLevel, 1, AHero::MaxLevel);
	TotalXP = GetTotalXPForLevel(HeroLevel);

	if (AHero* Hero = GetHero())
	{
		Hero->SetLevel(HeroLevel);
	}
	BroadcastExperience();
}

void AMobaPlayerState::BroadcastExperience()
{
	OnExperienceChanged.Broadcast(HeroLevel, GetXPIntoLevel(), GetXPNeededForNextLevel());
}

AHero* AMobaPlayerState::GetHero() const
{
	return GetPawn<AHero>();
}

void AMobaPlayerState::ApplyItemsToHero()
{
	if (AHero* Hero = GetHero())
	{
		Hero->SetItemStats(Inventory->GetTotalBonus());
	}
}

void AMobaPlayerState::HandleInventoryChanged()
{
	ApplyItemsToHero();
}
