#include "Characters/Heroes/Assassin.h"

AAssassin::AAssassin()
{
	HeroClass = EHeroClass::Assassin;

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 600.f;
	BaseStats.MaxMana      = 300.f;
	BaseStats.AttackDamage = 70.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 25.f;
	BaseStats.AttackSpeed  = 0.75f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 540.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 90.f;
	GrowthPerLevel.MaxMana      = 35.f;
	GrowthPerLevel.AttackDamage = 4.5f;
	GrowthPerLevel.AbilityPower = 0.f;
	GrowthPerLevel.Armor        = 3.5f;
}
