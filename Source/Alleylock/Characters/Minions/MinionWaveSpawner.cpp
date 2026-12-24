#include "Characters/Minions/MinionWaveSpawner.h"
#include "Audio/SfxSubsystem.h"
#include "Alleylock.h"
#include "Characters/Minions/BigMinion.h"
#include "Characters/Minions/Minion.h"
#include "Characters/Minions/SmallMinion.h"
#include "Components/BillboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "NavigationSystem.h"
#include "Structures/Structure.h"
#include "TimerManager.h"

AMinionWaveSpawner::AMinionWaveSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* Icon = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icon")))
	{
		Icon->SetupAttachment(RootComponent);
	}
#endif

	// Default line-ups: 3 small, then 1 big + 2 small (big in the middle).
	FMinionWave& SmallWave = Waves.AddDefaulted_GetRef();
	SmallWave.Minions = { ASmallMinion::StaticClass(), ASmallMinion::StaticClass(), ASmallMinion::StaticClass() };
	FMinionWave& BigWave = Waves.AddDefaulted_GetRef();
	BigWave.Minions = { ASmallMinion::StaticClass(), ABigMinion::StaticClass(), ASmallMinion::StaticClass() };
}

void AMinionWaveSpawner::BeginPlay()
{
	Super::BeginPlay();

	TimeUntilNextWave = FirstWaveDelay;
	NextWaveIndex = 0;
	if (bSpawnWaves)
	{
		GetWorldTimerManager().SetTimer(CountdownTimer, this, &AMinionWaveSpawner::UpdateCountdown, CountdownStep, /*bLoop=*/true);
	}
}

void AMinionWaveSpawner::UpdateCountdown()
{
	// Only match time counts: nothing during hero select, and no more waves once someone has won.
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && GameMode->IsMatchOver())
	{
		GetWorldTimerManager().ClearTimer(CountdownTimer);
		return;
	}
	if (GameMode && !GameMode->IsMatchInProgress())
	{
		return;
	}

	TimeUntilNextWave -= CountdownStep;
	if (TimeUntilNextWave <= KINDA_SMALL_NUMBER)
	{
		SpawnNextWave();
		TimeUntilNextWave += WaveInterval;
	}
}

void AMinionWaveSpawner::SpawnNextWave()
{
	if (Waves.Num() == 0)
	{
		return;
	}

	const FMinionWave& Wave = Waves[NextWaveIndex % Waves.Num()];
	NextWaveIndex = (NextWaveIndex + 1) % Waves.Num();

	SpawnWaveForTeam(Wave, ETeam::Blue);
	SpawnWaveForTeam(Wave, ETeam::Red);
	USfxSubsystem::Play(this, ESfx::WaveSpawn);
}

void AMinionWaveSpawner::SpawnWaveForTeam(const FMinionWave& Wave, ETeam Team)
{
	UWorld* World = GetWorld();
	const AStructure* Home = AStructure::FindActiveStructure(World, Team);
	if (!Home)
	{
		return; // this team has nothing left to spawn from
	}

	// "Forward" = from the tower toward the middle of the lane; the row runs across it.
	FVector Forward = Home->GetLaneCentre() - Home->GetActorLocation();
	Forward.Z = 0.f;
	if (!Forward.Normalize())
	{
		// Tower stands on the lane centre (or there are no Player Starts): face the enemy's active structure.
		const AStructure* Enemy = AStructure::FindActiveStructure(World, GetOpposingTeam(Team));
		Forward = Enemy ? (Enemy->GetActorLocation() - Home->GetActorLocation()).GetSafeNormal2D() : FVector::ForwardVector;
	}
	const FVector Across(-Forward.Y, Forward.X, 0.f);
	const FVector RowCentre = Home->GetActorLocation() + Forward * SpawnDistanceInFront;

	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const int32 Count = Wave.Minions.Num();

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const TSubclassOf<AMinion> MinionClass = Wave.Minions[Index];
		if (!MinionClass)
		{
			continue;
		}

		FVector Location = RowCentre + Across * (Index - (Count - 1) * 0.5f) * SpawnSpacing;

		// Snap to the walkable floor, then lift by the capsule so it stands on it.
		FNavLocation NavLocation;
		if (NavSystem && NavSystem->ProjectPointToNavigation(Location, NavLocation, FVector(300.f, 300.f, 1000.f)))
		{
			Location = NavLocation.Location;
		}
		const AMinion* Defaults = MinionClass->GetDefaultObject<AMinion>();
		Location.Z += Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f;

		const FTransform SpawnTransform(Forward.Rotation(), Location);
		AMinion* Minion = World->SpawnActorDeferred<AMinion>(MinionClass, SpawnTransform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Minion)
		{
			continue;
		}
		Minion->SetTeam(Team); // before BeginPlay, so it starts life on the right side
		Minion->FinishSpawning(SpawnTransform);
	}

	UE_LOG(LogAlleylock, Log, TEXT("Minion wave (%d) spawned for %s at %s"), Count, *UEnum::GetValueAsString(Team), *Home->GetName());
}
