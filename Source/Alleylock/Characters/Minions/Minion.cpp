#include "Characters/Minions/Minion.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Minions/MinionAIController.h"
#include "Characters/Minions/MinionProjectile.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Structures/Structure.h"

AMinion::AMinion()
{
	PrimaryActorTick.bCanEverTick = true; // for the hover bob, spawn growth and death shrink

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

	ProjectileClass = AMinionProjectile::StaticClass();

	GoldBounty = 20;
	XPBounty = 30.f;
}

void AMinion::BeginPlay()
{
	Super::BeginPlay();

	ApplyStats(BaseStats); // full health, walk speed

	HoverPhase = FMath::FRandRange(0.f, 2.f * PI);
	if (USceneComponent* Body = GetBodyComponent())
	{
		BodyRestLocation = Body->GetRelativeLocation();
		BodyRestScale = Body->GetRelativeScale3D();

		SpawnTime = GetWorld()->GetTimeSeconds();
		bGrowingIn = SpawnGrowTime > 0.f;
		if (bGrowingIn)
		{
			// Start tiny right away, so it never flashes at full size before the first Tick.
			const float Below = TickSpawnGrow(*Body);
			Body->SetRelativeLocation(BodyRestLocation - FVector(0.f, 0.f, Below));
		}
	}
}

void AMinion::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsAlive())
	{
		TickDeathFade();
		return;
	}

	USceneComponent* Body = GetBodyComponent();
	if (Body && (bGrowingIn || HoverBobHeight > 0.f))
	{
		const float Time = GetWorld()->GetTimeSeconds();
		float Offset = FMath::Sin(Time * HoverBobSpeed * 2.f * PI + HoverPhase) * HoverBobHeight;
		if (bGrowingIn)
		{
			Offset -= TickSpawnGrow(*Body);
		}
		Body->SetRelativeLocation(BodyRestLocation + FVector(0.f, 0.f, Offset));
	}
}

float AMinion::TickSpawnGrow(USceneComponent& Body)
{
	const float Alpha = FMath::Clamp(float(GetWorld()->GetTimeSeconds() - SpawnTime) / SpawnGrowTime, 0.f, 1.f);
	bGrowingIn = Alpha < 1.f;

	// TickDeathFade played backwards: pops up quickly, then settles into full size.
	const float Shrink = FMath::InterpEaseIn(0.f, 1.f, 1.f - Alpha, 2.f);
	Body.SetRelativeScale3D(BodyRestScale * FMath::Max(0.01f, 1.f - Shrink));
	return SpawnRiseDepth * Shrink;
}

float AMinion::ReceiveDamage(float Amount, AActor* Attacker)
{
	const bool bWasAlive = IsAlive();
	const float Dealt = Super::ReceiveDamage(Amount, Attacker);
	if (bWasAlive && Amount > 0.f && IDamageable::AreEnemies(this, Attacker))
	{
		OnAttacked.Broadcast(Attacker);
	}
	return Dealt;
}

int32 AMinion::GetGoldBounty() const
{
	return FMath::RoundToInt32(Super::GetGoldBounty() * BountyMultiplier);
}

float AMinion::GetXPBounty() const
{
	return Super::GetXPBounty() * BountyMultiplier;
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
	USfxSubsystem::Play(this, DeathSound, GetActorLocation());

	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}

	if (CorpseTime <= 0.f)
	{
		Destroy();
		return;
	}

	DeathTime = GetWorld()->GetTimeSeconds();
	if (const USceneComponent* Body = GetBodyComponent())
	{
		BodyDeathScale = Body->GetRelativeScale3D();
		BodyDeathLocation = Body->GetRelativeLocation();
	}
	SetLifeSpan(CorpseTime + 0.5f); // safety net in case Tick stops
}

void AMinion::TickDeathFade()
{
	const float Alpha = FMath::Clamp(float(GetWorld()->GetTimeSeconds() - DeathTime) / CorpseTime, 0.f, 1.f);
	if (Alpha >= 1.f)
	{
		Destroy();
		return;
	}

	if (USceneComponent* Body = GetBodyComponent())
	{
		// Ease in: starts slow so the kill reads, then collapses quickly.
		const float Shrink = FMath::InterpEaseIn(0.f, 1.f, Alpha, 2.f);
		Body->SetRelativeScale3D(BodyDeathScale * FMath::Max(0.01f, 1.f - Shrink));
		Body->SetRelativeLocation(BodyDeathLocation - FVector(0.f, 0.f, DeathSinkDepth * Shrink));
	}
}

float AMinion::GetEdgeDistanceTo(const AActor* Target) const
{
	if (!Target)
	{
		return TNumericLimits<float>::Max();
	}
	// GetSimpleCollisionRadius is the capsule for units and the hit box footprint for structures.
	return FVector::Dist2D(GetActorLocation(), Target->GetActorLocation())
		- GetSimpleCollisionRadius() - Target->GetSimpleCollisionRadius();
}

bool AMinion::IsInAttackRange(const AActor* Target, float Leeway) const
{
	return GetEdgeDistanceTo(Target) <= GetStats().AttackRange + Leeway;
}

bool AMinion::TryAttack(AActor* Target)
{
	if (!CanAct() || !MobaQuery::IsValidEnemy(this, Target) || !IsInAttackRange(Target, AttackRangeLeeway))
	{
		return false;
	}

	// Face it even while reloading, so it doesn't stand side-on between shots.
	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (!ToTarget.IsNearlyZero())
	{
		SetActorRotation(ToTarget.Rotation());
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextAttackTime)
	{
		return false;
	}

	PerformAttack(Target);
	NextAttackTime = Now + 1.0 / FMath::Max(0.1f, GetStats().AttackSpeed);
	return true;
}

void AMinion::PerformAttack(AActor* Target)
{
	if (!ProjectileClass)
	{
		// No shot set: hit instantly so the minion still works.
		DealDamage(Target, GetAttackDamage(), EDamageKind::BasicAttack);
		return;
	}

	const FVector Muzzle = GetActorLocation() + GetActorRotation().RotateVector(MuzzleOffset);
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform SpawnTransform((Target->GetActorLocation() - Muzzle).Rotation(), Muzzle, FVector(ProjectileScale));
	if (AMinionProjectile* Shot = GetWorld()->SpawnActor<AMinionProjectile>(ProjectileClass, SpawnTransform, Params))
	{
		USfxSubsystem::Play(this, ShotSound, Muzzle);
		Shot->LaunchAt(this, Target, GetAttackDamage(), ProjectileSpeed, GetTeam());
	}
}
