#include "Characters/Heroes/Fighter.h"
#include "Abilities/AreaAbility.h"
#include "Abilities/DashAbility.h"
#include "Abilities/StatusAbility.h"
#include "Combat/HealthComponent.h"

AFighter::AFighter()
{
	HeroClass = EHeroClass::Fighter;
	PassiveDescription = FText::FromString(TEXT("Bloodthirst: basic attacks heal 12% of damage"));
	HeroTitle = FText::FromString(TEXT("The Cyberblade"));
	HeroLore = FText::FromString(TEXT("A duelist with a humming cyber-sword who wins the long fights. Every swing heals a little, so the longer the brawl lasts, the better the odds."));
	ThemeColour = FLinearColor(0.25f, 0.55f, 1.f);

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 600.f;
	BaseStats.MaxMana      = 280.f;
	BaseStats.AttackDamage = 65.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 35.f;
	BaseStats.AttackSpeed  = 0.9f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 500.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 140.f;
	GrowthPerLevel.MaxMana      = 35.f;
	GrowthPerLevel.AttackDamage = 4.f;
	GrowthPerLevel.AbilityPower = 0.f;
	GrowthPerLevel.Armor        = 4.f;

	// Q: Lunge
	UDashAbility* Lunge = AddAbility<UDashAbility>(TEXT("Lunge"));
	Lunge->AbilityName = FText::FromString(TEXT("Lunge"));
	Lunge->Description = FText::FromString(TEXT("Dashes forward and strikes every enemy where the dash ends."));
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
	Cleave->Description = FText::FromString(TEXT("Spins the blade in a wide circle, hitting every enemy around."));
	Cleave->Cooldown = 6.f;
	Cleave->ManaCost = 35.f;
	Cleave->bCenteredOnSelf = true;
	Cleave->Radius = 300.f;
	Cleave->BaseDamage = 40.f;
	Cleave->AttackDamageRatio = 1.f;

	// E: Battle Cry
	UStatusAbility* BattleCry = AddAbility<UStatusAbility>(TEXT("BattleCry"));
	BattleCry->AbilityName = FText::FromString(TEXT("Battle Cry"));
	BattleCry->Description = FText::FromString(TEXT("Roars for power: +30 attack damage for 4 seconds."));
	BattleCry->Cooldown = 14.f;
	BattleCry->ManaCost = 50.f;
	BattleCry->bTargetSelf = true;
	BattleCry->Status = FStatusEffect(EStatusType::AttackBuff, 30.f, 4.f);

	// R (ultimate): Decimate
	UDashAbility* Decimate = AddUltimate<UDashAbility>(TEXT("Decimate"));
	Decimate->AbilityName = FText::FromString(TEXT("Decimate"));
	Decimate->Description = FText::FromString(TEXT("A long, fast dash that slams down, dealing heavy damage and slowing enemies by 50% for 2 seconds."));
	Decimate->Cooldown = 45.f;
	Decimate->ManaCost = 100.f;
	Decimate->Range = 800.f;
	Decimate->DashSpeed = 3000.f;
	Decimate->ArrivalRadius = 300.f;
	Decimate->BaseDamage = 180.f;
	Decimate->AttackDamageRatio = 1.5f;
	Decimate->bApplyStatus = true;
	Decimate->Status = FStatusEffect(EStatusType::Slow, 0.5f, 2.f);
}

void AFighter::OnBasicAttackHit(AActor* Target, float DamageDealt)
{
	// Passive: Bloodthirst
	HealthComponent->Heal(DamageDealt * LifeStealFraction);
}
