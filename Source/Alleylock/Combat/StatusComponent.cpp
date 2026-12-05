#include "Combat/StatusComponent.h"
#include "Characters/MobaCharacter.h"
#include "Combat/Damageable.h"

UStatusComponent::UStatusComponent()
{
	// Only ticks while there is at least one effect.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UStatusComponent::ApplyStatus(const FStatusEffect& Effect, AActor* Source)
{
	if (Effect.Duration <= 0.f)
	{
		return;
	}

	FActiveStatus& Status = ActiveStatuses.AddDefaulted_GetRef();
	Status.Effect = Effect;
	Status.TimeLeft = Effect.Duration;
	Status.ShieldLeft = Effect.Type == EStatusType::Shield ? Effect.Magnitude : 0.f;
	Status.Source = Source;

	SetComponentTickEnabled(true);
	OnStatusesChanged.Broadcast();
}

void UStatusComponent::ClearAll()
{
	if (ActiveStatuses.Num() > 0)
	{
		ActiveStatuses.Reset();
		SetComponentTickEnabled(false);
		OnStatusesChanged.Broadcast();
	}
}

void UStatusComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Collect damage first and deal it after the loop: dealing damage can kill
	// the owner, which calls ClearAll() and would change the array mid-loop.
	struct FPendingDamage { TWeakObjectPtr<AActor> Source; float Amount; };
	TArray<FPendingDamage> PendingDamage;

	for (FActiveStatus& Status : ActiveStatuses)
	{
		const float Step = FMath::Min(DeltaTime, Status.TimeLeft);
		Status.TimeLeft -= DeltaTime;

		if (Status.Effect.Type == EStatusType::DamageOverTime)
		{
			Status.TimeSinceDamage += Step;
			if (Status.TimeSinceDamage >= DamageTickInterval || Status.TimeLeft <= 0.f)
			{
				PendingDamage.Add({ Status.Source, Status.Effect.Magnitude * Status.TimeSinceDamage });
				Status.TimeSinceDamage = 0.f;
			}
		}
	}

	const int32 Removed = ActiveStatuses.RemoveAll([](const FActiveStatus& Status)
	{
		return Status.TimeLeft <= 0.f || (Status.Effect.Type == EStatusType::Shield && Status.ShieldLeft <= 0.f);
	});

	if (ActiveStatuses.Num() == 0)
	{
		SetComponentTickEnabled(false);
	}
	if (Removed > 0)
	{
		OnStatusesChanged.Broadcast();
	}

	for (const FPendingDamage& Damage : PendingDamage)
	{
		// Go through the attacker if possible so its passives (e.g. Assassin) apply.
		if (AMobaCharacter* Attacker = Cast<AMobaCharacter>(Damage.Source.Get()))
		{
			Attacker->DealDamage(GetOwner(), Damage.Amount, EDamageKind::DamageOverTime);
		}
		else if (IDamageable* Owner = Cast<IDamageable>(GetOwner()))
		{
			Owner->ReceiveDamage(Damage.Amount, Damage.Source.Get());
		}
	}
}

bool UStatusComponent::IsStunned() const
{
	return ActiveStatuses.ContainsByPredicate([](const FActiveStatus& Status)
	{
		return Status.Effect.Type == EStatusType::Stun;
	});
}

float UStatusComponent::GetMoveSpeedMultiplier() const
{
	if (IsStunned())
	{
		return 0.f;
	}

	// Slows don't stack: only the strongest counts. Speed buffs add up.
	float StrongestSlow = 0.f;
	float TotalSpeedBuff = 0.f;
	for (const FActiveStatus& Status : ActiveStatuses)
	{
		if (Status.Effect.Type == EStatusType::Slow)
		{
			StrongestSlow = FMath::Max(StrongestSlow, Status.Effect.Magnitude);
		}
		else if (Status.Effect.Type == EStatusType::SpeedBuff)
		{
			TotalSpeedBuff += Status.Effect.Magnitude;
		}
	}
	return FMath::Clamp(1.f - StrongestSlow, 0.1f, 1.f) * (1.f + TotalSpeedBuff);
}

float UStatusComponent::GetBonusAttackDamage() const
{
	float Bonus = 0.f;
	for (const FActiveStatus& Status : ActiveStatuses)
	{
		if (Status.Effect.Type == EStatusType::AttackBuff)
		{
			Bonus += Status.Effect.Magnitude;
		}
	}
	return Bonus;
}

float UStatusComponent::GetShield() const
{
	float Total = 0.f;
	for (const FActiveStatus& Status : ActiveStatuses)
	{
		Total += Status.ShieldLeft;
	}
	return Total;
}

float UStatusComponent::AbsorbDamage(float Damage)
{
	for (FActiveStatus& Status : ActiveStatuses)
	{
		if (Damage <= 0.f)
		{
			break;
		}
		if (Status.Effect.Type == EStatusType::Shield && Status.ShieldLeft > 0.f)
		{
			const float Absorbed = FMath::Min(Damage, Status.ShieldLeft);
			Status.ShieldLeft -= Absorbed;
			Damage -= Absorbed;
		}
	}
	return Damage;
}
