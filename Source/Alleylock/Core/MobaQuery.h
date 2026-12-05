#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "Combat/Damageable.h"
#include "GameFramework/Actor.h"

/**
 * Targeting helpers used by heroes, abilities, towers and minions.
 *
 * OOP: TEMPLATES. T is the kind of actor to search for: AActor (anything
 * damageable), AMobaCharacter (heroes + minions), AHero, ATower, ...
 * The same code works for all of them.
 */
namespace MobaQuery
{
	/** True if Candidate can be hit by From: damageable, alive and on the other team. */
	inline bool IsValidEnemy(const AActor* From, const AActor* Candidate)
	{
		const IDamageable* Damageable = Cast<IDamageable>(Candidate);
		return Damageable && Damageable->IsAlive() && !Candidate->IsHidden() && IDamageable::AreEnemies(From, Candidate);
	}

	/** The living enemy of type T closest to Origin, within MaxDistance. Null if none. */
	template <typename T = AActor>
	T* FindNearestEnemy(const AActor* From, const FVector& Origin, float MaxDistance)
	{
		if (!From || !From->GetWorld())
		{
			return nullptr;
		}

		T* Nearest = nullptr;
		float NearestDistSq = FMath::Square(MaxDistance);
		for (TActorIterator<T> It(From->GetWorld()); It; ++It)
		{
			T* Candidate = *It;
			if (!IsValidEnemy(From, Candidate))
			{
				continue;
			}
			const float DistSq = FVector::DistSquared2D(Origin, Candidate->GetActorLocation());
			if (DistSq <= NearestDistSq)
			{
				NearestDistSq = DistSq;
				Nearest = Candidate;
			}
		}
		return Nearest;
	}

	/** Every living enemy of type T within Radius of Center. */
	template <typename T = AActor>
	TArray<T*> FindEnemiesInRadius(const AActor* From, const FVector& Center, float Radius)
	{
		TArray<T*> Result;
		if (!From || !From->GetWorld())
		{
			return Result;
		}

		const float RadiusSq = FMath::Square(Radius);
		for (TActorIterator<T> It(From->GetWorld()); It; ++It)
		{
			T* Candidate = *It;
			if (IsValidEnemy(From, Candidate) && FVector::DistSquared2D(Center, Candidate->GetActorLocation()) <= RadiusSq)
			{
				Result.Add(Candidate);
			}
		}
		return Result;
	}
}
