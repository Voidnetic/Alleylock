#include "Characters/Minions/Minion.h"
#include "Characters/Minions/MinionAIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Structures/Structure.h"

AMinion::AMinion()
{
	PrimaryActorTick.bCanEverTick = true; // only for the hover bob

	AIControllerClass = AMinionAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Face the way it walks, not the way the controller looks.
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 360.f, 0.f);

	// Both minion models face -Y, Unreal's forward is +X.
	GetMesh()->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GoldBounty = 20;
	XPBounty = 30.f;
}

void AMinion::BeginPlay()
{
	Super::BeginPlay();

	ApplyStats(BaseStats); // full health, walk speed

	if (const USceneComponent* Body = GetBodyComponent())
	{
		BodyRestLocation = Body->GetRelativeLocation();
	}
	HoverPhase = FMath::FRandRange(0.f, 2.f * PI);
}

void AMinion::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	USceneComponent* Body = GetBodyComponent();
	if (Body && HoverBobHeight > 0.f && IsAlive())
	{
		const float Time = GetWorld()->GetTimeSeconds();
		const float Offset = FMath::Sin(Time * HoverBobSpeed * 2.f * PI + HoverPhase) * HoverBobHeight;
		Body->SetRelativeLocation(BodyRestLocation + FVector(0.f, 0.f, Offset));
	}
}

AStructure* AMinion::GetLaneGoal() const
{
	return AStructure::FindActiveStructure(GetWorld(), GetOpposingTeam(GetTeam()));
}

float AMinion::GetStopDistance() const
{
	return FMath::Max(10.f, GetStats().AttackRange - StopInsideRange);
}

void AMinion::HandleDeath(AActor* Killer)
{
	Super::HandleDeath(Killer); // rewards, stops movement, turns off collision

	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	SetLifeSpan(FMath::Max(0.01f, CorpseTime));
}
