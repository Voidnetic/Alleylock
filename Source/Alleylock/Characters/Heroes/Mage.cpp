#include "Characters/Heroes/Mage.h"
#include "Abilities/AreaAbility.h"
#include "Abilities/DashAbility.h"
#include "Abilities/ProjectileAbility.h"
#include "VFX/AfterimageEffect.h"

AMage::AMage()
{
	HeroClass = EHeroClass::Mage;
	PassiveDescription = FText::FromString(TEXT("Siphon: +15 mana when an ability hits"));
	HeroTitle = FText::FromString(TEXT("The Storm Technomancer"));
	HeroLore = FText::FromString(TEXT("Bends lightning with arcane tech. Fragile up close but devastating from range: keep your distance and let the storm do the work."));
	ThemeColour = FLinearColor(1.f, 0.4f, 0.75f);
	bRangedBasicAttack = true;

	// Level 1 stats. First-pass numbers; balance them in week 5.
	BaseStats.MaxHealth    = 420.f;
	BaseStats.MaxMana      = 450.f;
	BaseStats.AttackDamage = 50.f;
	BaseStats.AbilityPower = 50.f;
	BaseStats.Armor        = 20.f;
	BaseStats.AttackSpeed  = 0.85f;
	BaseStats.AttackRange  = 600.f;
	BaseStats.MoveSpeed    = 490.f;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 95.f;
	GrowthPerLevel.MaxMana      = 50.f;
	GrowthPerLevel.AttackDamage = 2.5f;
	GrowthPerLevel.AbilityPower = 8.f;
	GrowthPerLevel.Armor        = 3.5f;

	// Q: Arc Bolt
	UProjectileAbility* Bolt = AddAbility<UProjectileAbility>(TEXT("ArcBolt"));
	Bolt->AbilityName = FText::FromString(TEXT("Arc Bolt"));
	Bolt->Description = FText::FromString(TEXT("Fires a fast bolt of lightning that damages the first enemy in its path."));
	Bolt->Cooldown = 4.f;
	Bolt->ManaCost = 45.f;
	Bolt->Range = 1100.f;
	Bolt->ProjectileSpeed = 2200.f;
	Bolt->BaseDamage = 80.f;
	Bolt->AbilityPowerRatio = 0.7f;

	// W: Static Field
	UAreaAbility* Field = AddAbility<UAreaAbility>(TEXT("StaticField"));
	Field->AbilityName = FText::FromString(TEXT("Static Field"));
	Field->Description = FText::FromString(TEXT("Charges an area that bursts after a moment, damaging enemies and slowing them by 30% for 2 seconds."));
	Field->Cooldown = 9.f;
	Field->ManaCost = 70.f;
	Field->Range = 900.f;
	Field->Radius = 280.f;
	Field->Delay = 0.6f;
	Field->BaseDamage = 90.f;
	Field->AbilityPowerRatio = 0.8f;
	Field->bApplyStatus = true;
	Field->Status = FStatusEffect(EStatusType::Slow, 0.3f, 2.f);

	// E: Blink
	UDashAbility* Blink = AddAbility<UDashAbility>(TEXT("Blink"));
	Blink->AbilityName = FText::FromString(TEXT("Blink"));
	Blink->Description = FText::FromString(TEXT("Teleports a short distance in the aimed direction."));
	Blink->Cooldown = 14.f;
	Blink->ManaCost = 60.f;
	Blink->Range = 450.f;
	Blink->bTeleport = true;
	Blink->CastLockDuration = 0.f; // cast on the move: she never stops running
	Blink->AfterimageClass = AAfterimageEffect::StaticClass();

	// R (ultimate): Thunderstorm
	UAreaAbility* Storm = AddUltimate<UAreaAbility>(TEXT("Thunderstorm"));
	Storm->AbilityName = FText::FromString(TEXT("Thunderstorm"));
	Storm->Description = FText::FromString(TEXT("Calls a storm onto a large area: heavy damage after 1 second, then a 40% slow for 2 seconds."));
	Storm->Cooldown = 50.f;
	Storm->ManaCost = 120.f;
	Storm->Range = 1100.f;
	Storm->Radius = 450.f;
	Storm->Delay = 1.f;
	Storm->BaseDamage = 250.f;
	Storm->AbilityPowerRatio = 1.2f;
	Storm->bApplyStatus = true;
	Storm->Status = FStatusEffect(EStatusType::Slow, 0.4f, 2.f);
}

void AMage::OnAbilityHit(AActor* Target, float DamageDealt)
{
	// Passive: Siphon
	RestoreMana(ManaPerAbilityHit);
}
