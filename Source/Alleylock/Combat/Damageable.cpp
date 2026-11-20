#include "Combat/Damageable.h"
#include "GameFramework/Actor.h"

ETeam IDamageable::GetTeamOf(const AActor* Actor)
{
	if (const IDamageable* Damageable = Cast<IDamageable>(Actor))
	{
		return Damageable->GetTeam();
	}
	return ETeam::Neutral;
}

bool IDamageable::AreEnemies(const AActor* A, const AActor* B)
{
	return AreEnemyTeams(GetTeamOf(A), GetTeamOf(B));
}
