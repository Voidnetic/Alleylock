#include "Characters/MobaCharacter.h"
#include "Alleylock.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusComponent.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "GameFramework/Controller.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AMobaCharacter::AMobaCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	StatusComponent = CreateDefaultSubobject<UStatusComponent>(TEXT("StatusComponent"));
}

void AMobaCharacter::BeginPlay()
{
	Super::BeginPlay();

	HealthComponent->OnDeath.AddDynamic(this, &AMobaCharacter::OnHealthDepleted);
	StatusComponent->OnStatusesChanged.AddUObject(this, &AMobaCharacter::RefreshMoveSpeed);
}

float AMobaCharacter::ReceiveDamage(float Amount, AActor* Attacker)
{
	if (!IsAlive() || Amount <= 0.f)
	{
		return 0.f;
	}

	// No friendly fire.
	if (Attacker && Team != ETeam::Neutral && IDamageable::GetTeamOf(Attacker) == Team)
	{
		return 0.f;
	}

	LastDamagedTime = GetWorld()->GetTimeSeconds();

	// 1) Passive (virtual, each subclass can change it)
	float Damage = ModifyIncomingDamage(Amount, Attacker);

	// 2) Armor: 100 armor = take half damage
	Damage *= 100.f / (100.f + FMath::Max(0.f, Stats.Armor));

	// 3) Shields soak up what's left
	Damage = StatusComponent->AbsorbDamage(Damage);

	return HealthComponent->ApplyDamage(Damage, Attacker);
}

float AMobaCharacter::GetTimeSinceLastDamaged() const
{
	return static_cast<float>(GetWorld()->GetTimeSeconds() - LastDamagedTime);
}

float AMobaCharacter::DealDamage(AActor* Target, float Amount, EDamageKind Kind)
{
	if (IDamageable* Damageable = Cast<IDamageable>(Target))
	{
		return Damageable->ReceiveDamage(Amount, this);
	}
	return 0.f;
}

void AMobaCharacter::ApplyStatus(const FStatusEffect& Effect, AActor* Source)
{
	if (IsAlive())
	{
		StatusComponent->ApplyStatus(Effect, Source);
	}
}

bool AMobaCharacter::CanAct() const
{
	return IsAlive() && !IsStunned();
}

bool AMobaCharacter::IsStunned() const
{
	return StatusComponent->IsStunned();
}

float AMobaCharacter::GetAttackDamage() const
{
	return Stats.AttackDamage + StatusComponent->GetBonusAttackDamage();
}

bool AMobaCharacter::IsAlive() const
{
	return HealthComponent && !HealthComponent->IsDead();
}

void AMobaCharacter::SetTeam(ETeam NewTeam)
{
	if (Team != NewTeam)
	{
		Team = NewTeam;
		OnTeamChanged();
	}
}

void AMobaCharacter::ApplyStats(const FStatBlock& NewStats)
{
	Stats = NewStats;

	if (Stats.MaxHealth > 0.f)
	{
		HealthComponent->SetMaxHealth(Stats.MaxHealth, /*bKeepRatio=*/true);
	}
	RefreshMoveSpeed();
}

void AMobaCharacter::RefreshMoveSpeed()
{
	if (Stats.MoveSpeed > 0.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = Stats.MoveSpeed * StatusComponent->GetMoveSpeedMultiplier();
	}

	// A stun also cancels any path the unit was following.
	if (IsStunned())
	{
		if (AController* MyController = GetController())
		{
			MyController->StopMovement();
		}
	}
}

void AMobaCharacter::OnHealthDepleted(AActor* Killer)
{
	HandleDeath(Killer);
}

void AMobaCharacter::HandleDeath(AActor* Killer)
{
	UE_LOG(LogAlleylock, Log, TEXT("%s was killed by %s"), *GetName(), *GetNameSafe(Killer));

	StatusComponent->ClearAll();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Gold, XP, kill score and (for heroes) the respawn timer are match rules.
	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->OnUnitKilled(this, Killer);
	}
}
