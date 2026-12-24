#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Abilities/Ability.h"
#include "Characters/Heroes/Fighter.h"
#include "Characters/Heroes/Mage.h"
#include "Combat/HealthComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "Game/MobaGameState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "Structures/Core.h"

/**
 * Buys, equips, unequips and sells items in an empty world and checks the hero's stats after every step.
 * Run it with: UnrealEditor-Cmd.exe Alleylock.uproject -ExecCmds="Automation RunTests Alleylock.Shop;Quit" -unattended -nullrhi
 * or in the editor: Tools > Session Frontend > Automation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopTest, "Alleylock.Shop", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShopTest::RunTest(const FString& Parameters)
{
	// A small world of its own, with the real game mode, straight into the match.
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone(TEXT("ShopTest"));
	UWorld* World = GameInstance->GetWorld();
	World->GetWorldSettings()->DefaultGameMode = AMobaGameMode::StaticClass();
	World->SetGameMode(FURL());
	AMobaGameMode* GameMode = World->GetAuthGameMode<AMobaGameMode>();
	for (const TCHAR* Switch : { TEXT("bHeroSelect"), TEXT("bSpawnBotOpponent") })
	{
		FindFProperty<FBoolProperty>(AMobaGameMode::StaticClass(), Switch)->SetPropertyValue_InContainer(GameMode, false);
	}
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	if (!TestTrue(TEXT("The match runs"), GameMode->IsMatchInProgress()))
	{
		GameInstance->Shutdown();
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		return false;
	}

	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<ACore>(FVector::ZeroVector, FRotator::ZeroRotator, Always); // Blue by default
	ACore* RedCore = World->SpawnActor<ACore>(FVector(20000.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	const FEnumProperty* TeamProperty = FindFProperty<FEnumProperty>(AStructure::StaticClass(), TEXT("Team"));
	TeamProperty->GetUnderlyingProperty()->SetIntPropertyValue(TeamProperty->ContainerPtrToValuePtr<void>(RedCore), static_cast<int64>(ETeam::Red));
	AFighter* Hero = World->SpawnActor<AFighter>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	AMobaPlayerState* Player = World->SpawnActor<AMobaPlayerState>(Always);
	Hero->SetTeam(ETeam::Blue);
	Hero->SetPlayerState(Player);
	UInventoryComponent* Inventory = Player->GetInventory();

	const auto Find = [GameMode](const TCHAR* Id) { return GameMode->FindShopItemIndex(Id); };
	const auto Buy = [&](const TCHAR* Id) { return GameMode->TryBuyItem(Player, Find(Id)); };
	const FStatBlock Bare = Hero->GetStats();

	// ---- What is for sale
	const TArray<FShopItem>& Items = GameMode->GetShopItems();
	TestEqual(TEXT("25 items"), Items.Num(), 25);
	TestEqual(TEXT("Cheapest"), Items[0].Cost, 1000);
	TestEqual(TEXT("Dearest"), Items.Last().Cost, 5000);
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		TestEqual(TEXT("Five of each rarity, in order: ") + Items[Index].Id.ToString(), static_cast<int32>(Items[Index].Rarity), Index / 5);
		TestTrue(TEXT("Costs more than the one before: ") + Items[Index].Id.ToString(), Index == 0 || Items[Index].Cost > Items[Index - 1].Cost);
		TestNotNull(TEXT("Has a picture: ") + Items[Index].Id.ToString(), Items[Index].Icon.Get());
		TestTrue(TEXT("Does something: ") + Items[Index].Id.ToString(), Items[Index].GetEffects().Num() > 0 && Items[Index].GetEffects()[0].bBuff);
	}

	// ---- Rules
	TestEqual(TEXT("Starting gold isn't enough"), Buy(TEXT("SparkCell")), EShopResult::NotEnoughGold);
	Player->AddGold(100000);
	Hero->SetActorLocation(FVector(5000.f, 0.f, 0.f));
	TestEqual(TEXT("Too far from the final tower"), Buy(TEXT("SparkCell")), EShopResult::NotInShopRange);
	Hero->SetActorLocation(FVector(500.f, 0.f, 0.f));
	Hero->SetTeam(ETeam::Red);
	TestEqual(TEXT("Not at the enemy's final tower"), Buy(TEXT("SparkCell")), EShopResult::NotInShopRange);
	Hero->SetTeam(ETeam::Blue);

	// ---- Buying changes the stats
	const int32 GoldBefore = Player->GetGold();
	TestEqual(TEXT("Buy"), Buy(TEXT("VitalStim")), EShopResult::Success);
	TestEqual(TEXT("Paid"), Player->GetGold(), GoldBefore - 1300);
	TestEqual(TEXT("Only once"), Buy(TEXT("VitalStim")), EShopResult::AlreadyOwned);
	TestEqual(TEXT("+200 health"), Hero->GetHealthComponent()->GetMaxHealth(), Bare.MaxHealth + 200.f);
	Buy(TEXT("CrimsonReaver"));
	TestEqual(TEXT("+18% damage"), Hero->GetStats().DamageBoost, 0.18f);
	TestEqual(TEXT("+14% life steal"), Hero->GetStats().LifeSteal, 0.14f);
	TestEqual(TEXT("-18 armor"), Hero->GetStats().Armor, Bare.Armor - 18.f);
	Buy(TEXT("PhaseBoots"));
	TestEqual(TEXT("+50 speed"), Hero->GetCharacterMovement()->MaxWalkSpeed, Bare.MoveSpeed + 50.f);

	const UAbility* Q = Hero->GetAbility(0);
	TestEqual(TEXT("7% shorter cooldown"), Q->GetCurrentCooldown(), Q->Cooldown * 0.93f, 0.001f);
	Buy(TEXT("InfinityKey"));
	Buy(TEXT("ChronoLens"));
	TestEqual(TEXT("Cooldown reduction stops at 40%"), Q->GetCurrentCooldown(), Q->Cooldown * 0.6f, 0.001f);

	// ---- Damage and life steal
	AMage* Enemy = World->SpawnActor<AMage>(FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	Enemy->SetTeam(ETeam::Red);
	Hero->GetHealthComponent()->ApplyDamage(200.f, nullptr);
	const float HurtHealth = Hero->GetHealthComponent()->GetHealth();
	const float Dealt = Hero->DealDamage(Enemy, 100.f, EDamageKind::Ability);
	TestEqual(TEXT("100 damage + 23% through the Mage's armor"), Dealt, 123.f * 100.f / (100.f + Enemy->GetStats().Armor), 0.01f);
	TestEqual(TEXT("Life steal heals 14% of it"), Hero->GetHealthComponent()->GetHealth(), HurtHealth + Dealt * 0.14f, 0.01f);

	// ---- The loadout holds five; a sixth is owned but does nothing
	TestTrue(TEXT("Loadout full"), Inventory->IsLoadoutFull());
	const FStatBlock Full = Hero->GetStats();
	TestEqual(TEXT("A sixth can be bought"), Buy(TEXT("TitanCore")), EShopResult::Success);
	TestFalse(TEXT("but isn't equipped"), Inventory->IsEquipped(TEXT("TitanCore")));
	TestEqual(TEXT("and gives nothing"), Hero->GetStats().MaxHealth, Full.MaxHealth);
	TestEqual(TEXT("No free slot for it"), GameMode->TryEquipItem(Player, Find(TEXT("TitanCore"))), EShopResult::LoadoutFull);
	TestEqual(TEXT("Unequip"), GameMode->TryUnequipItem(Player, Find(TEXT("VitalStim"))), EShopResult::Success);
	TestEqual(TEXT("takes the health away"), Hero->GetStats().MaxHealth, Full.MaxHealth - 200.f);
	TestTrue(TEXT("but keeps the item"), Inventory->OwnsItem(TEXT("VitalStim")));
	TestEqual(TEXT("Now it fits"), GameMode->TryEquipItem(Player, Find(TEXT("TitanCore"))), EShopResult::Success);
	TestEqual(TEXT("+500 health"), Hero->GetStats().MaxHealth, Full.MaxHealth + 300.f);

	// ---- Regeneration
	Buy(TEXT("PhoenixHeart"));
	GameMode->TryUnequipItem(Player, Find(TEXT("TitanCore")));
	GameMode->TryEquipItem(Player, Find(TEXT("PhoenixHeart")));
	Hero->DispatchBeginPlay();
	const auto HealedInOneSecond = [Hero]()
	{
		const float Before = Hero->GetHealthComponent()->GetHealth();
		Hero->TickActor(1.f, LEVELTICK_All, Hero->PrimaryActorTick);
		return Hero->GetHealthComponent()->GetHealth() - Before;
	};
	Hero->ReceiveDamage(200.f, nullptr);
	TestEqual(TEXT("Just hit: only the item's 10 health per second"), HealedInOneSecond(), 10.f, 0.05f);
	World->TimeSeconds += 3.9;
	TestEqual(TEXT("Still in battle after 3.9 s"), HealedInOneSecond(), 10.f, 0.05f);
	World->TimeSeconds += 0.2;
	TestEqual(TEXT("Out of battle after 4 s: 2% of max health on top"), HealedInOneSecond(), 10.f + Hero->GetStats().MaxHealth * 0.02f, 0.05f);
	Hero->ReceiveDamage(20.f, nullptr);
	TestEqual(TEXT("Another hit stops it"), HealedInOneSecond(), 10.f, 0.05f);

	// ---- Selling everything leaves the bare hero
	const int32 GoldBeforeSale = Player->GetGold();
	TestEqual(TEXT("Sell one that isn't equipped"), GameMode->TrySellItem(Player, Find(TEXT("VitalStim"))), EShopResult::Success);
	TestEqual(TEXT("Half the price back"), Player->GetGold(), GoldBeforeSale + 650);
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		GameMode->TrySellItem(Player, Index);
	}
	const FStatBlock After = Hero->GetStats();
	TestEqual(TEXT("Health back to normal"), After.MaxHealth, Bare.MaxHealth, 0.01f);
	TestEqual(TEXT("Mana back to normal"), After.MaxMana, Bare.MaxMana, 0.01f);
	TestEqual(TEXT("Armor back to normal"), After.Armor, Bare.Armor, 0.01f);
	TestEqual(TEXT("Speed back to normal"), Hero->GetCharacterMovement()->MaxWalkSpeed, Bare.MoveSpeed, 0.01f);
	TestEqual(TEXT("Attack speed back to normal"), After.AttackSpeed, Bare.AttackSpeed, 0.001f);
	TestEqual(TEXT("No damage, life steal, regeneration or cooldown left"),
		After.DamageBoost + After.LifeSteal + After.HealthRegen + After.ManaRegen + After.CooldownReduction, 0.f, 0.0001f);
	TestEqual(TEXT("Nothing to sell"), GameMode->TrySellItem(Player, 0), EShopResult::NotOwned);

	World->EndPlay(EEndPlayReason::Quit);
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
