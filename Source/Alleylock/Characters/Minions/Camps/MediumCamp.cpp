#include "Characters/Minions/Camps/MediumCamp.h"
#include "Characters/Minions/BigMinion.h"

AMediumCamp::AMediumCamp()
{
	Minions = { ABigMinion::StaticClass() };
	RespawnTime = 20.f;
}
