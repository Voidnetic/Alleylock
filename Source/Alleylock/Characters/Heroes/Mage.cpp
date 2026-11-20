#include "Characters/Heroes/Mage.h"

AMage::AMage()
{
	HeroClass = EHeroClass::Mage;

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 560.f;
	BaseStats.MaxMana      = 450.f;
	BaseStats.AttackDamage = 50.f;
	BaseStats.AbilityPower = 50.f;
	BaseStats.Armor        = 20.f;
	BaseStats.AttackSpeed  = 0.65f;
	BaseStats.AttackRange  = 600.f;
	BaseStats.MoveSpeed    = 490.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 85.f;
	GrowthPerLevel.MaxMana      = 50.f;
	GrowthPerLevel.AttackDamage = 2.5f;
	GrowthPerLevel.AbilityPower = 8.f;
	GrowthPerLevel.Armor        = 3.5f;
}
