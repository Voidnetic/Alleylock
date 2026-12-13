#include "Characters/Heroes/Assassin.h"
#include "Abilities/DashAbility.h"
#include "Abilities/StatusAbility.h"
#include "Combat/HealthComponent.h"

AAssassin::AAssassin()
{
	HeroClass = EHeroClass::Assassin;
	PassiveDescription = FText::FromString(TEXT("Execute: +25% damage to enemies under 40% HP"));

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 450.f;
	BaseStats.MaxMana      = 300.f;
	BaseStats.AttackDamage = 70.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 25.f;
	BaseStats.AttackSpeed  = 0.75f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 540.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 105.f;
	GrowthPerLevel.MaxMana      = 35.f;
	GrowthPerLevel.AttackDamage = 4.5f;
	GrowthPerLevel.AbilityPower = 0.f;
	GrowthPerLevel.Armor        = 3.5f;

	// Q: Shadow Strike
	UDashAbility* Strike = AddAbility<UDashAbility>(TEXT("ShadowStrike"));
	Strike->AbilityName = FText::FromString(TEXT("Shadow Strike"));
	Strike->Cooldown = 7.f;
	Strike->ManaCost = 40.f;
	Strike->Range = 550.f;
	Strike->DashSpeed = 2600.f;
	Strike->ArrivalRadius = 180.f;
	Strike->BaseDamage = 60.f;
	Strike->AttackDamageRatio = 0.9f;

	// W: Venom
	UStatusAbility* Venom = AddAbility<UStatusAbility>(TEXT("Venom"));
	Venom->AbilityName = FText::FromString(TEXT("Venom"));
	Venom->Cooldown = 9.f;
	Venom->ManaCost = 45.f;
	Venom->Range = 250.f;
	Venom->bTargetSelf = false;
	Venom->BaseDamage = 30.f;
	Venom->AttackDamageRatio = 0.5f;
	Venom->Status = FStatusEffect(EStatusType::DamageOverTime, 30.f, 4.f);

	// E: Smoke Veil
	UStatusAbility* Smoke = AddAbility<UStatusAbility>(TEXT("SmokeVeil"));
	Smoke->AbilityName = FText::FromString(TEXT("Smoke Veil"));
	Smoke->Cooldown = 12.f;
	Smoke->ManaCost = 40.f;
	Smoke->bTargetSelf = true;
	Smoke->Status = FStatusEffect(EStatusType::SpeedBuff, 0.4f, 2.5f);

	// R (ultimate): Death Mark
	UStatusAbility* Mark = AddUltimate<UStatusAbility>(TEXT("DeathMark"));
	Mark->AbilityName = FText::FromString(TEXT("Death Mark"));
	Mark->Cooldown = 45.f;
	Mark->ManaCost = 90.f;
	Mark->Range = 450.f;
	Mark->bTargetSelf = false;
	Mark->BaseDamage = 150.f;
	Mark->AttackDamageRatio = 1.2f;
	Mark->Status = FStatusEffect(EStatusType::DamageOverTime, 50.f, 5.f);
}

float AAssassin::ModifyOutgoingDamage(float Amount, AActor* Target, EDamageKind Kind)
{
	// Passive: Execute
	if (const AMobaCharacter* Character = Cast<AMobaCharacter>(Target))
	{
		if (Character->GetHealthComponent()->GetHealthPercent() < ExecuteHealthThreshold)
		{
			return Amount * ExecuteDamageMultiplier;
		}
	}
	return Amount;
}
