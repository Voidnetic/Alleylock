#include "Combat/HealthComponent.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// Start at full health unless the owner already set it up.
	if (!bIsDead && CurrentHealth <= 0.f)
	{
		CurrentHealth = MaxHealth;
	}
	BroadcastHealthChanged();
}

float UHealthComponent::ApplyDamage(float Amount, AActor* Attacker)
{
	if (bIsDead || Amount <= 0.f)
	{
		return 0.f;
	}

	const float Dealt = FMath::Min(Amount, CurrentHealth);
	CurrentHealth -= Dealt;
	BroadcastHealthChanged();

	if (CurrentHealth <= KINDA_SMALL_NUMBER)
	{
		CurrentHealth = 0.f;
		bIsDead = true;
		OnDeath.Broadcast(Attacker);
	}
	return Dealt;
}

float UHealthComponent::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return 0.f;
	}

	const float Healed = FMath::Min(Amount, MaxHealth - CurrentHealth);
	CurrentHealth += Healed;
	BroadcastHealthChanged();
	return Healed;
}

void UHealthComponent::SetMaxHealth(float NewMaxHealth, bool bKeepRatio)
{
	NewMaxHealth = FMath::Max(1.f, NewMaxHealth);
	const float Ratio = (MaxHealth > 0.f && CurrentHealth > 0.f) ? CurrentHealth / MaxHealth : 1.f;

	MaxHealth = NewMaxHealth;
	if (!bIsDead)
	{
		CurrentHealth = bKeepRatio ? Ratio * MaxHealth : FMath::Min(CurrentHealth, MaxHealth);
	}
	BroadcastHealthChanged();
}

void UHealthComponent::Revive()
{
	bIsDead = false;
	CurrentHealth = MaxHealth;
	BroadcastHealthChanged();
}

void UHealthComponent::BroadcastHealthChanged()
{
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}
