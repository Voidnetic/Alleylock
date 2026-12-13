#include "Characters/Heroes/Tank.h"
#include "Abilities/AreaAbility.h"
#include "Abilities/ProjectileAbility.h"
#include "Abilities/StatusAbility.h"

ATank::ATank()
{
	HeroClass = EHeroClass::Tank;
	PassiveDescription = FText::FromString(TEXT("Plated: takes 10% less damage"));

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 700.f;
	BaseStats.MaxMana      = 300.f;
	BaseStats.AttackDamage = 55.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 45.f;
	BaseStats.AttackSpeed  = 0.65f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 480.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 150.f;
	GrowthPerLevel.MaxMana      = 30.f;
	GrowthPerLevel.AttackDamage = 3.f;
	GrowthPerLevel.AbilityPower = 0.f;
	GrowthPerLevel.Armor        = 4.5f;

	// Q: Seismic Slam
	UAreaAbility* Slam = AddAbility<UAreaAbility>(TEXT("SeismicSlam"));
	Slam->AbilityName = FText::FromString(TEXT("Seismic Slam"));
	Slam->Cooldown = 7.f;
	Slam->ManaCost = 50.f;
	Slam->bCenteredOnSelf = true;
	Slam->Radius = 350.f;
	Slam->BaseDamage = 60.f;
	Slam->AttackDamageRatio = 0.6f;
	Slam->bApplyStatus = true;
	Slam->Status = FStatusEffect(EStatusType::Slow, 0.4f, 1.5f);

	// W: Iron Skin
	UStatusAbility* IronSkin = AddAbility<UStatusAbility>(TEXT("IronSkin"));
	IronSkin->AbilityName = FText::FromString(TEXT("Iron Skin"));
	IronSkin->Cooldown = 12.f;
	IronSkin->ManaCost = 60.f;
	IronSkin->bTargetSelf = true;
	IronSkin->Status = FStatusEffect(EStatusType::Shield, 200.f, 3.f);

	// E: Grapple Bolt
	UProjectileAbility* Grapple = AddAbility<UProjectileAbility>(TEXT("GrappleBolt"));
	Grapple->AbilityName = FText::FromString(TEXT("Grapple Bolt"));
	Grapple->Cooldown = 12.f;
	Grapple->ManaCost = 70.f;
	Grapple->Range = 900.f;
	Grapple->ProjectileSpeed = 1600.f;
	Grapple->BaseDamage = 50.f;
	Grapple->AttackDamageRatio = 0.4f;
	Grapple->bApplyStatus = true;
	Grapple->Status = FStatusEffect(EStatusType::Stun, 0.f, 1.f);

	// R (ultimate): Earthshatter
	UAreaAbility* Quake = AddUltimate<UAreaAbility>(TEXT("Earthshatter"));
	Quake->AbilityName = FText::FromString(TEXT("Earthshatter"));
	Quake->Cooldown = 50.f;
	Quake->ManaCost = 100.f;
	Quake->bCenteredOnSelf = true;
	Quake->Radius = 500.f;
	Quake->BaseDamage = 150.f;
	Quake->AttackDamageRatio = 0.8f;
	Quake->bApplyStatus = true;
	Quake->Status = FStatusEffect(EStatusType::Stun, 0.f, 1.25f);
}

float ATank::ModifyIncomingDamage(float Amount, AActor* Attacker)
{
	// Passive: Plated
	return Amount * (1.f - DamageReduction);
}
