#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

/** Why the bot wants to cast something. */
enum class EBotIntent : uint8
{
	Fight,  // hurt the enemy hero
	Farm,   // minions, camps and structures: cheap area damage only
	Escape  // get away from the enemy hero
};

/**
 * What the bot tells an ability when it asks "would you be useful now, and where should I aim?"
 * (UAbility::ChooseBotAim). It only holds things a player could see on the screen as well.
 */
struct FBotCast
{
	EBotIntent Intent = EBotIntent::Fight;

	/** The enemy hero, the minion or structure being farmed, or whoever the bot runs from. */
	const AActor* Target = nullptr;

	/** Where the bot is running to (Escape only). */
	FVector EscapeTo = FVector::ZeroVector;

	/** 0..1 */
	float TargetHealth = 1.f;
	float MyHealth = 1.f;

	/** The bot was hit a moment ago. */
	bool bUnderAttack = false;

	/** Jumping onto the target doesn't end under an enemy tower or in a losing fight. */
	bool bMayDashIn = false;

	bool bTargetIsStructure = false;

	/** Enemy minions nearby: they block skillshots, and make area damage worth it. */
	TArray<const AActor*> Minions;

	/** Seconds from now, where will Unit be if it keeps walking like this? */
	static FVector Predict(const AActor& Unit, float Seconds)
	{
		const FVector Velocity = Unit.GetVelocity();
		return Unit.GetActorLocation() + FVector(Velocity.X, Velocity.Y, 0.f) * Seconds;
	}

	/** How many of the minions stand within Radius of Centre. */
	int32 CountMinions(const FVector& Centre, float Radius) const
	{
		int32 Count = 0;
		for (const AActor* Minion : Minions)
		{
			Count += FVector::DistSquared2D(Minion->GetActorLocation(), Centre) <= FMath::Square(Radius) ? 1 : 0;
		}
		return Count;
	}

	/** Does a minion (other than the target) stand in the way of something HalfWidth wide going From -> To? */
	bool IsWayBlocked(const FVector& From, const FVector& To, float HalfWidth) const
	{
		const FVector Start(From.X, From.Y, 0.f);
		const FVector End(To.X, To.Y, 0.f);
		return Minions.ContainsByPredicate([&](const AActor* Minion)
		{
			const FVector At(Minion->GetActorLocation().X, Minion->GetActorLocation().Y, 0.f);
			return Minion != Target && FMath::PointDistToSegment(At, Start, End) < HalfWidth + Minion->GetSimpleCollisionRadius();
		});
	}
};
