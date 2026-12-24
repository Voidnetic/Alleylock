#include "Combat/Projectile.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/MobaCharacter.h"
#include "Combat/Damageable.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

AProjectile::AProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	// Overlaps units (so it passes through allies), but is blocked by walls.
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(15.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Overlap);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.3f));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 0.f;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
}

void AProjectile::Launch(const FProjectileLaunchParams& Params)
{
	LaunchParams = Params;
	Attacker = Params.Attacker;
	HomingTarget = Params.HomingTarget;

	Collision->OnComponentBeginOverlap.AddDynamic(this, &AProjectile::OnOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &AProjectile::OnStopped);

	const FVector Direction = Params.Direction.GetSafeNormal();
	Movement->MaxSpeed = Params.Speed;
	Movement->Velocity = Direction * Params.Speed;

	if (AActor* Target = Params.HomingTarget)
	{
		Movement->bIsHomingProjectile = true;
		Movement->HomingTargetComponent = Target->GetRootComponent();
		Movement->HomingAccelerationMagnitude = Params.Speed * 20.f;
		SetLifeSpan(3.f);
	}
	else
	{
		SetLifeSpan(Params.MaxRange / FMath::Max(1.f, Params.Speed));
	}

	// Fired point-blank into an enemy? It was already overlapping before we started listening.
	// No early exit: a piercing wave hits all of them, a normal shot is used up by the first (see CanHit).
	TArray<AActor*> AlreadyOverlapping;
	Collision->GetOverlappingActors(AlreadyOverlapping);
	for (AActor* Other : AlreadyOverlapping)
	{
		if (CanHit(Other))
		{
			HandleImpact(Other);
		}
	}
}

float AProjectile::GetCollisionRadius() const
{
	return Collision ? Collision->GetUnscaledSphereRadius() : 0.f;
}

bool AProjectile::CanHit(const AActor* Target) const
{
	if (bHasHit || !Target || Target == Attacker.Get())
	{
		return false;
	}
	// A homing shot only hits the unit it was fired at.
	if (HomingTarget.IsValid() && Target != HomingTarget.Get())
	{
		return false;
	}
	return MobaQuery::IsValidEnemy(Attacker.Get(), Target);
}

void AProjectile::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (CanHit(OtherActor))
	{
		HandleImpact(OtherActor);
	}
}

void AProjectile::OnStopped(const FHitResult& ImpactResult)
{
	AActor* HitActor = ImpactResult.GetActor();
	if (CanHit(HitActor))
	{
		HandleImpact(HitActor);
	}
	else
	{
		Destroy(); // hit a wall
	}
}

void AProjectile::HandleImpact(AActor* Target)
{
	bHasHit = true;
	ApplyHit(Target);
	Destroy();
}

void AProjectile::ApplyHit(AActor* Target)
{
	// Route through the attacker so its passives apply (polymorphism).
	AActor* Shooter = Attacker.Get();
	float Dealt = 0.f;
	if (AMobaCharacter* ShooterCharacter = Cast<AMobaCharacter>(Shooter))
	{
		Dealt = ShooterCharacter->DealDamage(Target, LaunchParams.Damage, LaunchParams.Kind);
	}
	else if (IDamageable* Damageable = Cast<IDamageable>(Target))
	{
		Dealt = Damageable->ReceiveDamage(LaunchParams.Damage, Shooter);
	}

	if (Dealt > 0.f)
	{
		USfxSubsystem::Play(this, LaunchParams.HitSound, GetActorLocation()); // here, and not at the middle of a large tower
	}

	if (LaunchParams.bApplyStatus)
	{
		if (AMobaCharacter* TargetCharacter = Cast<AMobaCharacter>(Target))
		{
			TargetCharacter->ApplyStatus(LaunchParams.Status, Shooter);
		}
	}
}
