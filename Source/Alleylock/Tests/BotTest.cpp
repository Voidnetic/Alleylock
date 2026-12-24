#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Abilities/Ability.h"
#include "Abilities/BotCast.h"
#include "Characters/Heroes/Fighter.h"
#include "Characters/Heroes/Tank.h"
#include "Characters/Minions/Camps/NeutralCamp.h"
#include "Characters/Minions/Camps/SmallCamp.h"
#include "Characters/Minions/SmallMinion.h"
#include "Combat/HealthComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MobaGameMode.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Navigation/DangerArea.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "Player/Bot/BotGoal.h"
#include "Player/HeroBotController.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "Structures/Core.h"
#include "Structures/Tower.h"

/**
 * Checks the bot without playing: what it decides in made-up situations, when it uses its
 * abilities, what it buys, and which way its paths go on the real map. Run them with:
 *   UnrealEditor-Cmd.exe Alleylock.uproject -ExecCmds="Automation RunTests Alleylock.Bot;Quit" -unattended -nullrhi
 */
namespace
{
	void SetStructureTeam(AStructure* Structure, ETeam Team)
	{
		const FEnumProperty* Property = FindFProperty<FEnumProperty>(AStructure::StaticClass(), TEXT("Team"));
		Property->GetUnderlyingProperty()->SetIntPropertyValue(Property->ContainerPtrToValuePtr<void>(Structure), static_cast<int64>(Team));
	}

	/** What the bot would do now: the goal with the highest score. */
	FString BestGoal(const AHeroBotController& Bot, const FBotSituation& Situation)
	{
		const UBotGoal* Best = nullptr;
		float BestScore = 0.f;
		for (const UBotGoal* Goal : Bot.GetGoals())
		{
			if (const float Score = Goal->Score(Situation, Bot); Score > BestScore)
			{
				BestScore = Score;
				Best = Goal;
			}
		}
		return Best ? Best->GetGoalName() : TEXT("nothing");
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBotDecisionTest, "Alleylock.Bot.Decisions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBotDecisionTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone(TEXT("BotTest"));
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

	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// Red is the bot's side, at X = 0. Blue's tower stands at X = 8000.
	ACore* RedCore = World->SpawnActor<ACore>(FVector::ZeroVector, FRotator::ZeroRotator, Always);
	SetStructureTeam(RedCore, ETeam::Red);
	ATower* BlueTower = World->SpawnActor<ATower>(FVector(8000.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	AFighter* Me = World->SpawnActor<AFighter>(FVector(4000.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	Me->SetTeam(ETeam::Red);
	AFighter* Enemy = World->SpawnActor<AFighter>(FVector(4500.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	Enemy->SetTeam(ETeam::Blue);
	AHeroBotController* Bot = World->SpawnActor<AHeroBotController>(Always);
	Bot->Possess(Me);

	FBotSituation Quiet;
	Quiet.Me = Me;
	Quiet.MyLocation = Me->GetActorLocation();
	Quiet.Now = 10.0;
	Quiet.HomeDirection = FVector(-1.f, 0.f, 0.f);
	Quiet.OwnFront = RedCore;
	Quiet.EnemyFront = BlueTower;

	FBotSituation Duel = Quiet;
	Duel.Enemy = Enemy;
	Duel.EnemyDistance = 500.f;
	Duel.LastSeen = Enemy->GetActorLocation();
	Duel.LastSeenAge = 0.f;

	// ---- Decisions
	TestEqual(TEXT("Nothing going on"), BestGoal(*Bot, Quiet), TEXT("Lane"));
	TestEqual(TEXT("An even fight"), BestGoal(*Bot, Duel), TEXT("Fight"));

	FBotSituation S = Duel;
	S.Health = 0.2f;
	TestEqual(TEXT("Nearly dead"), BestGoal(*Bot, S), TEXT("Retreat"));
	S.Health = 0.45f;
	S.Advantage = -0.4f;
	TestEqual(TEXT("Losing at half health"), BestGoal(*Bot, S), TEXT("Retreat"));
	S.Health = 0.9f;
	TestEqual(TEXT("Stronger enemy, still healthy: farms carefully"), BestGoal(*Bot, S), TEXT("Lane"));
	S = Duel;
	S.bEnemyUnderTower = true;
	TestEqual(TEXT("Doesn't follow a healthy enemy under its tower"), BestGoal(*Bot, S), TEXT("Lane"));
	S.EnemyHealth = 0.1f;
	TestEqual(TEXT("but finishes a dying one"), BestGoal(*Bot, S), TEXT("Fight"));

	S = Quiet;
	S.DangerTower = BlueTower;
	TestEqual(TEXT("In tower range alone"), BestGoal(*Bot, S), TEXT("LeaveTower"));
	S.MinionsTanking = 3;
	TestEqual(TEXT("In tower range behind minions"), BestGoal(*Bot, S), TEXT("Siege"));
	S.bTowerShootsMe = true;
	TestEqual(TEXT("The tower turns on the bot"), BestGoal(*Bot, S), TEXT("LeaveTower"));

	ASmallCamp* Camp = World->SpawnActor<ASmallCamp>(FVector(3000.f, 1500.f, 0.f), FRotator::ZeroRotator, Always);
	TestEqual(TEXT("The camp has minions"), Camp->GetLivingMinions().Num(), 3);
	TestEqual(TEXT("A level 1 hero leaves the camp alone"), BestGoal(*Bot, Quiet), TEXT("Lane"));
	Me->SetLevel(8);
	TestEqual(TEXT("A stronger one takes it"), BestGoal(*Bot, Quiet), TEXT("Camp"));
	const ASmallMinion* OwnMinion = World->SpawnActor<ASmallMinion>(FVector(1000.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	S = Quiet;
	S.WaveFront = OwnMinion;
	TestEqual(TEXT("but not while its own wave is out"), BestGoal(*Bot, S), TEXT("Lane"));
	S.LastSeenAge = 3.f;
	TestEqual(TEXT("nor does it hide in the grass then"), BestGoal(*Bot, S), TEXT("Lane"));
	S.MinionsTanking = 1;
	TestEqual(TEXT("One minion at the enemy tower is enough to attack it"), BestGoal(*Bot, S), TEXT("Siege"));
	S.Enemy = Enemy;
	S.EnemyDistance = 900.f;
	S.bEnemyUnderTower = true;
	S.Advantage = -0.4f; // an even fight, minus their tower
	TestEqual(TEXT("also with the enemy hero defending it"), BestGoal(*Bot, S), TEXT("Siege"));
	S = Quiet;
	S.MyLocation = FVector(7500.f, 0.f, 0.f);
	S.DangerTower = BlueTower;
	S.bTowerShootsMe = true;
	TestEqual(TEXT("Its minions died, the enemy hero is out of sight: keeps hitting the tower while healthy"), BestGoal(*Bot, S), TEXT("Siege"));
	S.Enemy = Enemy;
	S.EnemyDistance = 1500.f;
	S.LastSeenAge = 0.f;
	TestEqual(TEXT("and leaves when they show up"), BestGoal(*Bot, S), TEXT("LeaveTower"));
	Me->SetLevel(1);
	S = Quiet;
	S.bEnemyDead = true;
	TestEqual(TEXT("Enemy hero dead: hits the tower alone, even at level 1"), BestGoal(*Bot, S), TEXT("Siege"));
	Me->GetHealthComponent()->ApplyDamage(Me->GetHealthComponent()->GetMaxHealth() * 0.5f, nullptr);
	S.Health = 0.5f;
	TestNotEqual(TEXT("but not when that would kill it"), BestGoal(*Bot, S), FString(TEXT("Siege")));
	Me->GetHealthComponent()->Heal(10000.f);
	Me->SetLevel(8);
	S = Quiet;
	S.bEnemyDead = true;
	TestEqual(TEXT("Enemy hero dead and strong enough: goes for the tower alone"), BestGoal(*Bot, S), TEXT("Siege"));
	S = Quiet;
	S.bLaneBusy = true;
	TestEqual(TEXT("but not while the lane needs it"), BestGoal(*Bot, S), TEXT("Lane"));

	// ---- Respawn time: 5 s, half a second more per death, never above 10 s
	if (AMobaPlayerState* Deaths = Bot->GetPlayerState<AMobaPlayerState>())
	{
		for (const float Expected : { 5.f, 5.5f, 6.f })
		{
			Deaths->AddDeath();
			TestEqual(TEXT("Respawn time"), GameMode->GetRespawnDelay(Me), Expected);
		}
		for (int32 Death = 0; Death < 20; ++Death)
		{
			Deaths->AddDeath();
		}
		TestEqual(TEXT("Longest respawn time"), GameMode->GetRespawnDelay(Me), 10.f);
	}

	// ---- Shopping
	AMobaPlayerState* Player = Bot->GetPlayerState<AMobaPlayerState>();
	if (TestNotNull(TEXT("The bot has a player state"), Player))
	{
		for (const TPair<EHeroClass, FBotHeroPlan>& Plan : Bot->GetHeroPlans())
		{
			for (const FName& Item : Plan.Value.Items)
			{
				TestTrue(TEXT("For sale: ") + Item.ToString(), GameMode->FindShopItemIndex(Item) != INDEX_NONE);
			}
		}
		TestFalse(TEXT("No gold, no shopping"), Bot->CanAffordNextItem());
		Player->AddGold(1400);
		TestTrue(TEXT("Enough for the first item"), Bot->CanAffordNextItem());
		TestEqual(TEXT("goes shopping"), BestGoal(*Bot, Quiet), TEXT("Shop"));
		const int32 Gold = Player->GetGold();
		Me->SetActorLocation(FVector(500.f, 0.f, 0.f));
		for (int32 Frame = 0; Frame < 5; ++Frame)
		{
			World->GetTimerManager().Tick(0.1f); // lets it think
			++GFrameCounter;
		}
		TestTrue(TEXT("Bought at its own final tower"), Player->GetInventory()->OwnsItem(TEXT("HonedShard")));
		TestEqual(TEXT("and paid for it"), Player->GetGold(), Gold - 1400);
	}

	// ---- Abilities
	const auto Wants = [](const AHero* Hero, int32 Slot, const FBotCast& Cast)
	{
		FVector Aim;
		return Hero->GetAbility(Slot)->ChooseBotAim(Cast, Aim);
	};
	Me->SetActorLocation(FVector(4000.f, 0.f, 0.f));
	FBotCast Cast;
	Cast.Target = Enemy; // 500 cm away
	TestFalse(TEXT("Lunge: not into danger"), Wants(Me, 0, Cast));
	Cast.bMayDashIn = true;
	TestTrue(TEXT("Lunge: at the enemy"), Wants(Me, 0, Cast));
	const ASmallMinion* Minion = World->SpawnActor<ASmallMinion>(FVector(4250.f, 0.f, 0.f), FRotator::ZeroRotator, Always);
	Cast.Minions = { Minion };
	TestFalse(TEXT("Lunge: a minion is in the way"), Wants(Me, 0, Cast));
	Cast.Minions.Reset();
	TestFalse(TEXT("Cleave: too far"), Wants(Me, 1, Cast));
	Enemy->SetActorLocation(FVector(4200.f, 0.f, 0.f));
	TestTrue(TEXT("Cleave: in reach"), Wants(Me, 1, Cast));
	TestFalse(TEXT("Decimate: not on a healthy enemy"), Wants(Me, 3, Cast));
	Cast.TargetHealth = 0.5f;
	TestTrue(TEXT("Decimate: on a wounded one"), Wants(Me, 3, Cast));
	Cast.Intent = EBotIntent::Farm;
	TestFalse(TEXT("Decimate: never on minions"), Wants(Me, 3, Cast));

	ATank* Tank = World->SpawnActor<ATank>(FVector(4000.f, 200.f, 0.f), FRotator::ZeroRotator, Always);
	Tank->SetTeam(ETeam::Red);
	Cast.Intent = EBotIntent::Fight;
	TestFalse(TEXT("Iron Skin: nobody is hitting it"), Wants(Tank, 1, Cast));
	Cast.bUnderAttack = true;
	TestTrue(TEXT("Iron Skin: under attack"), Wants(Tank, 1, Cast));

	World->EndPlay(EEndPlayReason::Quit);
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBotPathTest, "Alleylock.Bot.Paths", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBotPathTest::RunTest(const FString& Parameters)
{
	// Uses the map that is open in the editor (garden_lane at startup). Marks the danger circles the way BeginPlay
	// does, looks for paths, and takes the marks off again. Nothing is saved.
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Editor)
		{
			World = Context.World();
		}
	}
	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const ANavigationData* NavData = NavSystem ? NavSystem->GetDefaultNavDataInstance() : nullptr;
	if (!NavData || !World->GetName().Contains(TEXT("garden_lane")))
	{
		AddError(TEXT("Open garden_lane first"));
		return false;
	}

	TArray<const AStructure*> Structures;
	TArray<const ANeutralCamp*> Camps;
	TArray<UDangerAreaComponent*> Marks;
	FVector Blue = FVector::ZeroVector;
	FVector Red = FVector::ZeroVector;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (It->PlayerStartTag == TEXT("Blue"))
		{
			Blue = It->GetActorLocation();
		}
		else if (It->PlayerStartTag == TEXT("Red"))
		{
			Red = It->GetActorLocation();
		}
	}
	const float FloorZ = Blue.Z - 90.f;
	for (TActorIterator<AStructure> It(World); It; ++It)
	{
		Structures.Add(*It);
		UDangerAreaComponent* Mark = It->FindComponentByClass<UDangerAreaComponent>();
		Mark->Mark(It->GetTeam() == ETeam::Blue ? UNavArea_BlueTower::StaticClass() : UNavArea_RedTower::StaticClass(), It->GetAttackRange(), FloorZ);
		Marks.Add(Mark);
	}
	for (TActorIterator<ANeutralCamp> It(World); It; ++It)
	{
		Camps.Add(*It);
		UDangerAreaComponent* Mark = It->FindComponentByClass<UDangerAreaComponent>();
		Mark->Mark(UNavArea_Camp::StaticClass(), It->GetCampRadius(), FloorZ);
		Marks.Add(Mark);
	}
	const auto Rebuild = [NavSystem]()
	{
		const double End = FPlatformTime::Seconds() + 30.0;
		do
		{
			NavSystem->Tick(0.1f);
			FPlatformProcess::Sleep(0.01f);
		}
		while (NavSystem->IsNavigationBuildInProgress() && FPlatformTime::Seconds() < End);
	};
	Rebuild();

	FActorSpawnParameters Temporary;
	Temporary.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Temporary.ObjectFlags |= RF_Transient;
	AFighter* Hero = World->SpawnActor<AFighter>(Red, FRotator::ZeroRotator, Temporary);
	Hero->SetTeam(ETeam::Red);
	AHeroBotController* Bot = World->SpawnActor<AHeroBotController>(Temporary);
	Bot->SetPawn(Hero);

	const auto FindPath = [&](const FVector& From, const FVector& To, bool bAsBot)
	{
		const FSharedConstNavQueryFilter Filter = bAsBot
			? UNavigationQueryFilter::GetQueryFilter(*NavData, Bot, UBotPathFilter::StaticClass()) : NavData->GetDefaultQueryFilter();
		FNavLocation Start, End;
		NavSystem->ProjectPointToNavigation(From, Start, FVector(100.f, 100.f, 300.f));
		NavSystem->ProjectPointToNavigation(To, End, FVector(100.f, 100.f, 300.f));
		return NavSystem->FindPathSync(FPathFindingQuery(Bot, *NavData, Start.Location, End.Location, Filter)).Path;
	};
	// Metres of the path inside a circle, sampled every 20 cm.
	const auto LengthInside = [](const FNavPathSharedPtr& Path, const FVector& Centre, float Radius)
	{
		float Inside = 0.f;
		for (int32 Index = 1; Path.IsValid() && Index < Path->GetPathPoints().Num(); ++Index)
		{
			const FVector A = Path->GetPathPoints()[Index - 1].Location;
			const FVector B = Path->GetPathPoints()[Index].Location;
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(A, B) / 20.f));
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				Inside += FVector::Dist2D(FMath::Lerp(A, B, (Step + 0.5f) / Steps), Centre) < Radius ? FVector::Dist2D(A, B) / Steps : 0.f;
			}
		}
		return Inside / 100.f;
	};
	const auto InsideEnemyTowers = [&](const FNavPathSharedPtr& Path)
	{
		float Inside = 0.f;
		for (const AStructure* Structure : Structures)
		{
			Inside += Structure->GetTeam() == ETeam::Blue && !Structure->IsA<ACore>()
				? LengthInside(Path, Structure->GetActorLocation(), Structure->GetAttackRange() - 60.f) : 0.f;
		}
		return Inside;
	};
	const auto InsideCamps = [&](const FNavPathSharedPtr& Path)
	{
		float Inside = 0.f;
		for (const ANeutralCamp* Camp : Camps)
		{
			Inside += LengthInside(Path, Camp->GetActorLocation(), Camp->GetCampRadius() - 60.f);
		}
		return Inside;
	};

	// ---- Red base to Blue base: the ordinary path runs past the towers' feet, the bot's goes round.
	const FNavPathSharedPtr Plain = FindPath(Red, Blue, false);
	const FNavPathSharedPtr Careful = FindPath(Red, Blue, true);
	if (TestTrue(TEXT("Both paths exist and are complete"), Plain.IsValid() && Careful.IsValid() && !Plain->IsPartial() && !Careful->IsPartial()))
	{
		AddInfo(FString::Printf(TEXT("Base to base: plain %.0f m with %.1f m in tower range, bot %.0f m with %.1f m in tower range, %.1f m in camps"),
			Plain->GetLength() / 100.f, InsideEnemyTowers(Plain), Careful->GetLength() / 100.f, InsideEnemyTowers(Careful), InsideCamps(Careful)));
		TestTrue(TEXT("The plain path crosses tower ranges"), InsideEnemyTowers(Plain) > 10.f);
		TestTrue(TEXT("The bot's path stays out of them"), InsideEnemyTowers(Careful) < 2.f);
		TestTrue(TEXT("and out of the camps"), InsideCamps(Careful) < 1.f);
		TestTrue(TEXT("without a silly detour"), Careful->GetLength() < Plain->GetLength() * 1.3f);
	}

	// ---- Across a camp: from one side to the other of each.
	for (const ANeutralCamp* Camp : Camps)
	{
		const FVector Side(700.f, 0.f, 0.f);
		const FVector Centre = Camp->GetActorLocation();
		const FNavPathSharedPtr Path = FindPath(Centre - Side, Centre + Side, true);
		TestTrue(TEXT("Round the camp: ") + Camp->GetActorLabel(), Path.IsValid() && !Path->IsPartial() && LengthInside(Path, Centre, Camp->GetCampRadius() - 60.f) < 1.f);
	}

	// ---- It still gets to a tower it wants to attack.
	for (const AStructure* Structure : Structures)
	{
		if (Structure->GetTeam() == ETeam::Blue)
		{
			const FNavPathSharedPtr Path = FindPath(Red, Structure->GetApproachPoint(Red, 42.f), true);
			TestTrue(TEXT("Reaches ") + Structure->GetActorLabel(), Path.IsValid() && !Path->IsPartial());
		}
	}

	// ---- And to the spots beside its own structures where it heals, waits and shops.
	const FVector Home = (Red - Blue).GetSafeNormal2D();
	for (const AStructure* Structure : Structures)
	{
		for (const float Side : { -0.6f, 0.55f })
		{
			const FVector Spot = Structure->GetActorLocation() + Home * Structure->GetAttackRange() * Side;
			FVector Floor;
			const bool bFloor = Structure->GetTeam() != ETeam::Red || Bot->FindFloor(Spot, Floor);
			if (Structure->GetTeam() == ETeam::Red && TestTrue(TEXT("Floor beside ") + Structure->GetActorLabel(), bFloor))
			{
				const FNavPathSharedPtr Path = FindPath(Blue, Floor, true);
				TestTrue(TEXT("Walks to its own ") + Structure->GetActorLabel(), Path.IsValid() && !Path->IsPartial());
				TestTrue(TEXT("and is inside its ring there"), FVector::Dist2D(Floor, Structure->GetActorLocation()) < Structure->GetAttackRange() - 50.f);
				AddInfo(FString::Printf(TEXT("%s: origin %.0f cm above the floor"), *Structure->GetActorLabel(), Structure->GetActorLocation().Z - Floor.Z));
			}
		}
	}

	Bot->SetPawn(nullptr);
	Bot->Destroy();
	Hero->Destroy();
	for (UDangerAreaComponent* Mark : Marks)
	{
		Mark->Clear();
	}
	Rebuild();
	return true;
}

#endif
