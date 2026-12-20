#include "Characters/Minions/SmallMinion.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ASmallMinion::ASmallMinion()
{
	const float HalfHeight = 65.f;
	GetCapsuleComponent()->InitCapsuleSize(45.f, HalfHeight);

	BaseStats.MaxHealth = 200.f;
	BaseStats.AttackDamage = 30.f;
	BaseStats.AttackSpeed = 0.8f;   // shots per second
	BaseStats.AttackRange = 550.f;
	BaseStats.MoveSpeed = 325.f;

	GoldBounty = 20;
	XPBounty = 30.f;

	// No skeleton: the model is a plain static mesh.
	GetMesh()->SetVisibility(false);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
	// The model's pivot sits 53 cm under its legs; this leaves it floating ~20 cm off the floor.
	Body->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight - 33.f));
	Body->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // model faces -Y

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Model(TEXT("/Game/Minions/SmallMinion/SM_SmallMinion.SM_SmallMinion"));
	if (Model.Succeeded())
	{
		Body->SetStaticMesh(Model.Object);
	}
}

USceneComponent* ASmallMinion::GetBodyComponent() const
{
	return Body;
}
