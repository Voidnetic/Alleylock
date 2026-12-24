#pragma once

#include "CoreMinimal.h"

class AHero;
class AMinion;
class AStructure;

/**
 * What the bot sees at this moment: filled in by AHeroBotController at the start of every
 * think and handed to its goals, so they all judge the same picture.
 *
 * Fair play: it only holds what a player in its place would see too. The enemy hero is
 * null while it hides in tall grass or is too far away; then there is only the spot
 * where it was last seen.
 *
 * The pointers are only valid during the think they were made for: never store one.
 */
struct FBotSituation
{
	AHero* Me = nullptr;
	FVector MyLocation = FVector::ZeroVector;
	double Now = 0.0;

	/** 0..1 */
	float Health = 1.f;
	float Mana = 1.f;

	/** Hit less than two seconds ago. */
	bool bUnderAttack = false;

	// ---- The enemy hero ----
	/** Null when dead, hidden or out of sight. */
	AHero* Enemy = nullptr;
	float EnemyDistance = TNumericLimits<float>::Max();
	float EnemyHealth = 1.f;
	bool bEnemyDead = false;

	/** The enemy hero stands inside the range of one of its own towers. */
	bool bEnemyUnderTower = false;

	/** Where the enemy hero was last seen, and how many seconds ago (0 = now, huge = never). */
	FVector LastSeen = FVector::ZeroVector;
	float LastSeenAge = TNumericLimits<float>::Max();

	/**
	 * Would the bot win a fight now? 0 = even, above = probably, below = probably not (roughly -1..1).
	 * From both heroes' health, levels, nearby minions and towers. 0 without a visible enemy.
	 */
	float Advantage = 0.f;

	// ---- Minions in sight (camp minions are not in these) ----
	TArray<AMinion*> EnemyMinions;
	TArray<AMinion*> AllyMinions;

	/** Camp minions in sight. They only matter for aiming, and while the bot takes a camp. */
	TArray<AMinion*> CampMinions;

	/**
	 * Its own lane minion that is furthest forward, however far away: a player knows where their wave is too.
	 * Null = no wave on the way.
	 */
	const AMinion* WaveFront = nullptr;

	// ---- Structures ----
	/** The front structure of each team, the only one that can be damaged. Null = none left. */
	AStructure* OwnFront = nullptr;
	AStructure* EnemyFront = nullptr;

	/** The enemy structure whose range the bot stands in, or null. */
	AStructure* DangerTower = nullptr;
	bool bTowerShootsMe = false;

	/** Allied minions inside the range of EnemyFront: they take its shots instead of the bot. */
	int32 MinionsTanking = 0;

	/** Flat direction along the lane from the enemy's base to the bot's own. */
	FVector HomeDirection = FVector::ForwardVector;

	/** Enemy minions close to the bot. */
	bool bLaneBusy = false;
};
