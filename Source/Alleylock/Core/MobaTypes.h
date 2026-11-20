#pragma once

#include "CoreMinimal.h"
#include "MobaTypes.generated.h"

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

/** True if A and B are on opposite, non-neutral teams. */
inline bool AreEnemyTeams(ETeam A, ETeam B)
{
	return A != ETeam::Neutral && B != ETeam::Neutral && A != B;
}
