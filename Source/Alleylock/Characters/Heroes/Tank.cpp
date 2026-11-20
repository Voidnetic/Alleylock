#include "Characters/Heroes/Tank.h"

ATank::ATank()
{
	HeroClass = EHeroClass::Tank;

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 1000.f;
	BaseStats.MaxMana      = 300.f;
	BaseStats.AttackDamage = 55.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 45.f;
	BaseStats.AttackSpeed  = 0.65f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 480.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 110.f;
	GrowthPerLevel.MaxMana      = 30.f;
	GrowthPerLevel.AttackDamage = 3.f;
	GrowthPerLevel.AbilityPower = 0.f;
	GrowthPerLevel.Armor        = 4.5f;
}
