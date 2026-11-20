#include "Characters/MobaCharacter.h"
#include "Alleylock.h"
#include "Combat/HealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AMobaCharacter::AMobaCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

void AMobaCharacter::BeginPlay()
{
	Super::BeginPlay();

	HealthComponent->OnDeath.AddDynamic(this, &AMobaCharacter::OnHealthDepleted);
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

	// 1) Passive (virtual, each subclass can change it)
	float Damage = ModifyIncomingDamage(Amount, Attacker);

	// 2) Armor: 100 armor = take half damage
	Damage *= 100.f / (100.f + FMath::Max(0.f, Stats.Armor));

	return HealthComponent->ApplyDamage(Damage, Attacker);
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
	if (Stats.MoveSpeed > 0.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = Stats.MoveSpeed;
	}
}

void AMobaCharacter::OnHealthDepleted(AActor* Killer)
{
	HandleDeath(Killer);
}

void AMobaCharacter::HandleDeath(AActor* Killer)
{
	UE_LOG(LogAlleylock, Log, TEXT("%s was killed by %s"), *GetName(), *GetNameSafe(Killer));

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
