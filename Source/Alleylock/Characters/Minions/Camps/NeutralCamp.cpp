#include "Characters/Minions/Camps/NeutralCamp.h"
#include "Alleylock.h"
#include "Characters/Minions/Camps/CampMinionAIController.h"
#include "Characters/Minions/Minion.h"
#include "Combat/HealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Navigation/DangerArea.h"
#include "NavigationSystem.h"
#include "UObject/ConstructorHelpers.h"

ANeutralCamp::ANeutralCamp()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f; // often enough for a smooth timer ring

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	DangerArea = CreateDefaultSubobject<UDangerAreaComponent>(TEXT("DangerArea"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CircleMat(TEXT("/Game/Structures/VFX/M_TowerRange.M_TowerRange"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> TimerMat(TEXT("/Game/Structures/VFX/M_TowerHealthRing.M_TowerHealthRing"));
	CircleMaterial = CircleMat.Object;
	TimerMaterial = TimerMat.Object;

	Circle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Circle"));
	TimerRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TimerRing"));
	for (UStaticMeshComponent* Ring : { Circle.Get(), TimerRing.Get() })
	{
		Ring->SetupAttachment(RootComponent);
		Ring->SetUsingAbsoluteLocation(true); // placed in PlaceRings
		Ring->SetUsingAbsoluteRotation(true);
		Ring->SetUsingAbsoluteScale(true);
		Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ring->SetCanEverAffectNavigation(false);
		Ring->SetCastShadow(false);
		Ring->SetStaticMesh(Plane.Object);
	}
}

void ANeutralCamp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PlaceRings();
	UpdateTimerRing(false, 0.f);
}

void ANeutralCamp::BeginPlay()
{
	Super::BeginPlay();
	PlaceRings(); // again now the whole level is loaded
	DangerArea->Mark(UNavArea_Camp::StaticClass(), CampRadius, Circle->GetComponentLocation().Z);
	SpawnMinions();
}

void ANeutralCamp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Only match time counts: nothing happens in hero select or once someone has won.
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && !GameMode->IsMatchInProgress())
	{
		return;
	}

	Members.RemoveAll([](const TWeakObjectPtr<AMinion>& Member) { return !Member.IsValid() || !Member->IsAlive(); });

	if (!bRespawning && Members.IsEmpty() && !Minions.IsEmpty())
	{
		bRespawning = true;
		RespawnRemaining = RespawnTime;
		Intruders.Reset();
	}

	if (bRespawning)
	{
		RespawnRemaining -= DeltaSeconds;
		if (RespawnRemaining <= 0.f)
		{
			SpawnMinions();
		}
		UpdateTimerRing(bRespawning, 1.f - RespawnRemaining / FMath::Max(0.1f, RespawnTime));
		return;
	}

	UpdateIntruders();
	HealMinions(DeltaSeconds);
}

// ---------------------------------------------------------------- Minions

void ANeutralCamp::SpawnMinions()
{
	bRespawning = false;
	Members.Reset();
	Intruders.Reset();
	LastAttackedTime = -1000.0;

	UWorld* World = GetWorld();
	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const FRotator Facing(0.f, GetActorRotation().Yaw, 0.f);

	for (int32 Index = 0; Index < Minions.Num(); ++Index)
	{
		const TSubclassOf<AMinion> MinionClass = Minions[Index];
		if (!MinionClass)
		{
			continue;
		}

		// The first one stands at the front of the ring, the others evenly around it.
		FVector Home = GetActorLocation();
		if (Minions.Num() > 1)
		{
			Home += (Facing + FRotator(0.f, 360.f * Index / Minions.Num(), 0.f)).Vector() * MinionSpacing;
		}

		// Snap to the walkable floor, then lift by the capsule so it stands on it.
		FNavLocation NavLocation;
		if (NavSystem && NavSystem->ProjectPointToNavigation(Home, NavLocation, FVector(100.f, 100.f, 500.f)))
		{
			Home = NavLocation.Location;
		}
		else
		{
			UE_LOG(LogAlleylock, Warning, TEXT("%s: no nav mesh under minion %d, it won't be able to walk"), *GetName(), Index);
		}
		FVector Location = Home;
		Location.Z += MinionClass->GetDefaultObject<AMinion>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f;

		const FTransform SpawnTransform(Facing, Location);
		AMinion* Minion = World->SpawnActorDeferred<AMinion>(MinionClass, SpawnTransform, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Minion)
		{
			continue;
		}
		Minion->SetTeam(ETeam::Camp);
		Minion->SetBountyMultiplier(BountyMultiplier);
		Minion->AIControllerClass = ACampMinionAIController::StaticClass(); // same body, different brain
		Minion->OnAttacked.AddUObject(this, &ANeutralCamp::OnMinionAttacked);
		Minion->FinishSpawning(SpawnTransform);

		if (ACampMinionAIController* Brain = Cast<ACampMinionAIController>(Minion->GetController()))
		{
			Brain->SetCamp(this, Home, Facing);
		}
		Members.Add(Minion);
	}
}

void ANeutralCamp::HealMinions(float DeltaSeconds)
{
	if (!Intruders.IsEmpty() || GetWorld()->GetTimeSeconds() - LastAttackedTime < HealDelay)
	{
		return;
	}
	for (const TWeakObjectPtr<AMinion>& Member : Members)
	{
		UHealthComponent* Health = Member->GetHealthComponent();
		const bool bHome = FVector::DistSquared2D(Member->GetActorLocation(), GetActorLocation()) <= FMath::Square(CampRadius);
		if (bHome && Health->GetHealth() < Health->GetMaxHealth())
		{
			Health->Heal(Health->GetMaxHealth() * HealPercentPerSecond / 100.f * DeltaSeconds);
		}
	}
}

TArray<AMinion*> ANeutralCamp::GetLivingMinions() const
{
	TArray<AMinion*> Living;
	for (const TWeakObjectPtr<AMinion>& Member : Members)
	{
		if (Member.IsValid() && Member->IsAlive())
		{
			Living.Add(Member.Get());
		}
	}
	return Living;
}

// ---------------------------------------------------------------- Intruders

bool ANeutralCamp::IsFairGame(const AMinion& Member, const AActor* Candidate) const
{
	return Candidate && Candidate->IsA<AMobaCharacter>() && MobaQuery::CanTarget(&Member, Candidate)
		&& FVector::DistSquared2D(GetActorLocation(), Candidate->GetActorLocation()) <= FMath::Square(FMath::Max(CampRadius, ChaseRange));
}

void ANeutralCamp::UpdateIntruders()
{
	if (Members.IsEmpty())
	{
		return;
	}
	const AMinion& Lookout = *Members[0]; // the camp shares one pair of eyes

	Intruders.RemoveAll([this, &Lookout](const TWeakObjectPtr<AMobaCharacter>& Intruder)
	{
		return !IsFairGame(Lookout, Intruder.Get());
	});

	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		if (FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation()) <= FMath::Square(CampRadius)
			&& IsFairGame(Lookout, *It))
		{
			Intruders.AddUnique(*It);
		}
	}
}

void ANeutralCamp::OnMinionAttacked(AActor* Attacker)
{
	LastAttackedTime = GetWorld()->GetTimeSeconds();

	// Towers hit camp minions too, but they are not worth running at: only heroes and minions count.
	// Out-of-reach attackers are dropped again by UpdateIntruders.
	AMobaCharacter* Unit = Cast<AMobaCharacter>(Attacker);
	if (bRetaliates && Unit && Unit->GetTeam() != ETeam::Camp)
	{
		Intruders.AddUnique(Unit);
	}
}

AActor* ANeutralCamp::ChooseTargetFor(const AMinion& Member, AActor* Current) const
{
	AActor* Nearest = nullptr;
	float NearestDistSq = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AMobaCharacter>& Intruder : Intruders)
	{
		AMobaCharacter* Unit = Intruder.Get();
		if (!IsFairGame(Member, Unit))
		{
			continue;
		}
		if (Unit == Current)
		{
			return Current; // sticks to it until it dies or gets away
		}
		const float DistSq = FVector::DistSquared2D(Member.GetActorLocation(), Unit->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = Unit;
		}
	}
	return Nearest;
}

// ---------------------------------------------------------------- Rings

void ANeutralCamp::PlaceRings()
{
	// On the floor under the camp, just above it so it doesn't flicker.
	FVector Centre = GetActorLocation();
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(CampFloor), false, this);
	if (GetWorld() && GetWorld()->LineTraceSingleByObjectType(Hit, Centre + FVector(0.f, 0.f, 100.f), Centre - FVector(0.f, 0.f, 1000.f),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		Centre.Z = Hit.ImpactPoint.Z;
	}

	const float Size = CampRadius * 2.f / 100.f; // the engine plane is 100 cm across
	Circle->SetWorldLocationAndRotation(Centre + FVector(0.f, 0.f, 3.f), FRotator::ZeroRotator);
	Circle->SetWorldScale3D(FVector(Size, Size, 1.f));
	TimerRing->SetWorldLocationAndRotation(Centre + FVector(0.f, 0.f, 4.f), FRotator::ZeroRotator);
	TimerRing->SetWorldScale3D(FVector(Size, Size, 1.f));

	if (CircleMaterial)
	{
		UMaterialInstanceDynamic* Material = Circle->CreateDynamicMaterialInstance(0, CircleMaterial);
		Material->SetVectorParameterValue(TEXT("Colour"), CircleColour);
		Material->SetScalarParameterValue(TEXT("Alpha"), CircleAlpha);
		Material->SetScalarParameterValue(TEXT("RingWidth"), CircleWidth / CampRadius); // a share of the radius
	}
	if (TimerMaterial)
	{
		// Just inside the circle's line, like a tower's health ring inside its range ring.
		const float Outer = FMath::Clamp(1.f - 2.f * CircleWidth / CampRadius, 0.f, 1.f);
		UMaterialInstanceDynamic* Material = TimerRing->CreateDynamicMaterialInstance(0, TimerMaterial);
		Material->SetVectorParameterValue(TEXT("Colour"), TimerColour);
		Material->SetScalarParameterValue(TEXT("Outer"), Outer);
		Material->SetScalarParameterValue(TEXT("Inner"), FMath::Clamp(Outer - TimerThickness / CampRadius, 0.f, Outer));
		Material->SetScalarParameterValue(TEXT("EmptyAlpha"), TimerEmptyAlpha);
		Material->SetScalarParameterValue(TEXT("Alpha"), 1.f);
	}
	UpdateTimerRing(false, 0.f);
}

void ANeutralCamp::UpdateTimerRing(bool bShow, float Fraction)
{
	TimerRing->SetVisibility(bShow && TimerMaterial);
	if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(TimerRing->GetMaterial(0)))
	{
		Material->SetScalarParameterValue(TEXT("Health"), FMath::Clamp(Fraction, 0.f, 1.f));
	}
}
