#include "Characters/Heroes/Fighter.h"
#include "Abilities/AreaAbility.h"
#include "Abilities/DashAbility.h"
#include "Abilities/StatusAbility.h"
#include "Combat/HealthComponent.h"

AFighter::AFighter()
{
	HeroClass = EHeroClass::Fighter;

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 850.f;
	BaseStats.MaxMana      = 280.f;
	BaseStats.AttackDamage = 65.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 35.f;
	BaseStats.AttackSpeed  = 0.7f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 500.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 125.f;
	GrowthPerLevel.MaxMana      = 35.f;
	GrowthPerLevel.AttackDamage = 4.f;
	GrowthPerLevel.AbilityPower = 0.f;
	GrowthPerLevel.Armor        = 4.f;

	// Q: Lunge
	UDashAbility* Lunge = AddAbility<UDashAbility>(TEXT("Lunge"));
	Lunge->AbilityName = FText::FromString(TEXT("Lunge"));
	Lunge->Cooldown = 8.f;
	Lunge->ManaCost = 40.f;
	Lunge->Range = 500.f;
	Lunge->DashSpeed = 2200.f;
	Lunge->ArrivalRadius = 200.f;
	Lunge->BaseDamage = 50.f;
	Lunge->AttackDamageRatio = 0.8f;

	// W: Cleave
	UAreaAbility* Cleave = AddAbility<UAreaAbility>(TEXT("Cleave"));
	Cleave->AbilityName = FText::FromString(TEXT("Cleave"));
	Cleave->Cooldown = 6.f;
	Cleave->ManaCost = 35.f;
	Cleave->bCenteredOnSelf = true;
	Cleave->Radius = 300.f;
	Cleave->BaseDamage = 40.f;
	Cleave->AttackDamageRatio = 1.f;

	// E: Battle Cry
	UStatusAbility* BattleCry = AddAbility<UStatusAbility>(TEXT("BattleCry"));
	BattleCry->AbilityName = FText::FromString(TEXT("Battle Cry"));
	BattleCry->Cooldown = 14.f;
	BattleCry->ManaCost = 50.f;
	BattleCry->bTargetSelf = true;
	BattleCry->Status = FStatusEffect(EStatusType::AttackBuff, 30.f, 4.f);
}

void AFighter::OnBasicAttackHit(AActor* Target, float DamageDealt)
{
	// Passive: Bloodthirst
	HealthComponent->Heal(DamageDealt * LifeStealFraction);
}
