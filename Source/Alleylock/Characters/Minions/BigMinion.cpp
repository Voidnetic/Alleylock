#include "Characters/Minions/BigMinion.h"
#include "Animation/AnimationAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"

ABigMinion::ABigMinion()
{
	const float HalfHeight = 100.f;
	GetCapsuleComponent()->InitCapsuleSize(70.f, HalfHeight);

	BaseStats.MaxHealth = 350.f;
	BaseStats.AttackDamage = 60.f;
	BaseStats.AttackSpeed = 0.4f;   // slow, heavy shots
	BaseStats.AttackRange = 550.f;
	BaseStats.MoveSpeed = 325.f;    // same as the small ones so the wave stays together

	GoldBounty = 40;
	XPBounty = 60.f;
	DeathSound = ESfx::BigMinionDeath;

	// A bigger, slower ball so its heavy shot reads differently from the small minions'.
	ProjectileScale = 1.3f;
	ProjectileSpeed = 1300.f;
	MuzzleOffset = FVector(80.f, 0.f, 40.f);

	// The model's feet are 28 cm under its pivot; this leaves it floating ~15 cm off the floor.
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight + 43.f));

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Model(TEXT("/Game/Minions/BigMinion/SK_BigMinion.SK_BigMinion"));
	if (Model.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(Model.Object);
	}

	static ConstructorHelpers::FObjectFinder<UAnimationAsset> Idle(TEXT("/Game/Minions/BigMinion/SK_BigMinion_Anim.SK_BigMinion_Anim"));
	if (Idle.Succeeded())
	{
		IdleAnimation = Idle.Object;
	}
}

void ABigMinion::BeginPlay()
{
	Super::BeginPlay();

	if (IdleAnimation)
	{
		GetMesh()->PlayAnimation(IdleAnimation, /*bLooping=*/true);
	}
}

USceneComponent* ABigMinion::GetBodyComponent() const
{
	return GetMesh();
}
