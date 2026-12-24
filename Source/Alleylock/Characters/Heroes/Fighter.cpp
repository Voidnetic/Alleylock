#include "Characters/Heroes/Fighter.h"
#include "Abilities/AreaAbility.h"
#include "Abilities/BladeFlurryAbility.h"
#include "Abilities/DashAbility.h"
#include "Abilities/StatusAbility.h"
#include "Combat/HealthComponent.h"

AFighter::AFighter()
{
	HeroClass = EHeroClass::Fighter;
	PassiveDescription = FText::FromString(TEXT("Bloodthirst: basic attacks heal 12% of damage"));

	// Level 1 stats. First-pass numbers
	BaseStats.MaxHealth    = 600.f;
	BaseStats.MaxMana      = 280.f;
	BaseStats.AttackDamage = 65.f;
	BaseStats.AbilityPower = 0.f;
	BaseStats.Armor        = 35.f;
	BaseStats.AttackSpeed  = 0.9f;
	BaseStats.AttackRange  = 175.f;
	BaseStats.MoveSpeed    = 500.f;

	SwingSound = ESfx::SwingBlade;
	HitSound = ESfx::HitBlade;

	// Added per level.
	GrowthPerLevel.MaxHealth    = 140.f;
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
	Lunge->CastSound = ESfx::LungeDash;
	Lunge->ImpactSound = ESfx::LungeHit;

	// W: Cleave
	UAreaAbility* Cleave = AddAbility<UAreaAbility>(TEXT("Cleave"));
	Cleave->AbilityName = FText::FromString(TEXT("Cleave"));
	Cleave->Cooldown = 6.f;
	Cleave->ManaCost = 35.f;
	Cleave->bCenteredOnSelf = true;
	Cleave->Radius = 300.f;
	Cleave->Delay = 0.62f;            // when the foot sweeps round in AM_Fighter_W (the blade arcs start at 0.58 s)
	Cleave->CastLockDuration = 0.75f; // stay planted until the kick has landed
	Cleave->BaseDamage = 40.f;
	Cleave->AttackDamageRatio = 1.f;
	Cleave->CastSound = ESfx::CleaveWindup;
	Cleave->bStopCastSoundOnDeath = true;
	Cleave->ImpactSound = ESfx::CleaveHit;

	// E: Battle Cry
	UStatusAbility* BattleCry = AddAbility<UStatusAbility>(TEXT("BattleCry"));
	BattleCry->AbilityName = FText::FromString(TEXT("Battle Cry"));
	BattleCry->Cooldown = 14.f;
	BattleCry->ManaCost = 50.f;
	BattleCry->bTargetSelf = true;
	BattleCry->CastSound = ESfx::BattleCry;
	BattleCry->Status = FStatusEffect(EStatusType::AttackBuff, 30.f, 4.f);

	// R (ultimate): Decimate - vanish, 20 slashes around the cast point over 2 s, reappear with one slash that tears the screen.
	// Base Damage + Attack Damage Ratio are per slash: about 18.5 x 20 + 205 = ~575 at level 6 (85 attack damage).
	UBladeFlurryAbility* Decimate = AddUltimate<UBladeFlurryAbility>(TEXT("Decimate"));
	Decimate->AbilityName = FText::FromString(TEXT("Decimate"));
	Decimate->Cooldown = 45.f;
	Decimate->ManaCost = 100.f;
	Decimate->SlashCount = 20;
	Decimate->Duration = 2.f;
	Decimate->Radius = 450.f;
	Decimate->BaseDamage = 10.f;
	Decimate->AttackDamageRatio = 0.1f;
	Decimate->FinalHitBaseDamage = 120.f;
	Decimate->FinalHitAttackDamageRatio = 1.f;
	Decimate->CastSound = ESfx::DecimateVanish;
	Decimate->StepSound = ESfx::DecimateSlash;
	Decimate->ImpactSound = ESfx::DecimateFinish;
}

void AFighter::OnBasicAttackHit(AActor* Target, float DamageDealt)
{
	// Passive: Bloodthirst
	HealthComponent->Heal(DamageDealt * LifeStealFraction);
}
