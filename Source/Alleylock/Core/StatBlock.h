#pragma once

#include "CoreMinimal.h"
#include "StatBlock.generated.h"

/**
 * A bundle of combat stats.
 *
 * OOP: OPERATOR OVERLOADING. Because + and * are overloaded, a hero's final
 * stats are written the way you would say them:
 *
 *     Stats = BaseStats + GrowthPerLevel * (Level - 1) + ItemStats;
 *
 * The same struct is used for base stats, per-level growth and item bonuses.
 */
USTRUCT(BlueprintType)
struct ALLEYLOCK_API FStatBlock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxHealth = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MaxMana = 0.f;

	/** Damage of a basic attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float AttackDamage = 0.f;

	/** Scales ability damage (mostly for the Mage). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float AbilityPower = 0.f;

	/** Damage taken is multiplied by 100 / (100 + Armor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float Armor = 0.f;

	/** Basic attacks per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float AttackSpeed = 0.f;

	/** Basic attack reach in cm (melee ~175, ranged ~600). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float AttackRange = 0.f;

	/** Walk speed in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	float MoveSpeed = 0.f;

	FStatBlock operator+(const FStatBlock& Other) const
	{
		FStatBlock Result;
		Result.MaxHealth    = MaxHealth    + Other.MaxHealth;
		Result.MaxMana      = MaxMana      + Other.MaxMana;
		Result.AttackDamage = AttackDamage + Other.AttackDamage;
		Result.AbilityPower = AbilityPower + Other.AbilityPower;
		Result.Armor        = Armor        + Other.Armor;
		Result.AttackSpeed  = AttackSpeed  + Other.AttackSpeed;
		Result.AttackRange  = AttackRange  + Other.AttackRange;
		Result.MoveSpeed    = MoveSpeed    + Other.MoveSpeed;
		return Result;
	}

	FStatBlock operator*(float Scale) const
	{
		FStatBlock Result;
		Result.MaxHealth    = MaxHealth    * Scale;
		Result.MaxMana      = MaxMana      * Scale;
		Result.AttackDamage = AttackDamage * Scale;
		Result.AbilityPower = AbilityPower * Scale;
		Result.Armor        = Armor        * Scale;
		Result.AttackSpeed  = AttackSpeed  * Scale;
		Result.AttackRange  = AttackRange  * Scale;
		Result.MoveSpeed    = MoveSpeed    * Scale;
		return Result;
	}

	FStatBlock& operator+=(const FStatBlock& Other)
	{
		*this = *this + Other;
		return *this;
	}
};

/** Lets you also write Scale * Stats, not only Stats * Scale. */
inline FStatBlock operator*(float Scale, const FStatBlock& Stats)
{
	return Stats * Scale;
}
