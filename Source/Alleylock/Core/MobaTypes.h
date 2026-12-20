#pragma once

#include "CoreMinimal.h"
#include "MobaTypes.generated.h"

/** Chosen in the lobby: who Player 1 plays against. */
UENUM(BlueprintType)
enum class EMatchMode : uint8
{
	VsBot,      // one player against the computer
	TwoPlayers  // split-screen; Player 2 uses a gamepad
};

/** Which side an actor fights for. Neutral = belongs to nobody (props, test dummies). */
UENUM(BlueprintType)
enum class ETeam : uint8
{
	Neutral,
	Blue,
	Red
};

/** The four core hero classes (Marksman is a stretch goal). */
UENUM(BlueprintType)
enum class EHeroClass : uint8
{
	Tank,
	Fighter,
	Mage,
	Assassin
};

/** What caused some damage, so heroes can react differently (e.g. heal on basic attacks). */
UENUM(BlueprintType)
enum class EDamageKind : uint8
{
	BasicAttack,
	Ability,
	DamageOverTime
};

/** The kinds of status effect a UStatusAbility (or an on-hit effect) can apply. */
UENUM(BlueprintType)
enum class EStatusType : uint8
{
	Stun,           // can't move, attack or cast
	Slow,           // Magnitude = fraction of speed lost (0.3 = 30% slower)
	Shield,         // Magnitude = damage absorbed
	DamageOverTime, // Magnitude = damage per second
	AttackBuff,     // Magnitude = flat attack damage added
	SpeedBuff       // Magnitude = fraction of speed gained (0.4 = 40% faster)
};

/** One status effect: what it does, how strong, how long. */
USTRUCT(BlueprintType)
struct FStatusEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	EStatusType Type = EStatusType::Slow;

	/** Meaning depends on Type (see EStatusType). Unused for Stun. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	float Magnitude = 0.f;

	/** Seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = "0"))
	float Duration = 1.f;

	FStatusEffect() = default;
	FStatusEffect(EStatusType InType, float InMagnitude, float InDuration)
		: Type(InType), Magnitude(InMagnitude), Duration(InDuration) {}
};

/** True if A and B are on opposite, non-neutral teams. */
inline bool AreEnemyTeams(ETeam A, ETeam B)
{
	return A != ETeam::Neutral && B != ETeam::Neutral && A != B;
}

/** Blue <-> Red. Neutral stays Neutral. */
inline ETeam GetOpposingTeam(ETeam Team)
{
	switch (Team)
	{
	case ETeam::Blue: return ETeam::Red;
	case ETeam::Red:  return ETeam::Blue;
	default:          return ETeam::Neutral;
	}
}
