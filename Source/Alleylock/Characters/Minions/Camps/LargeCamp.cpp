#include "Characters/Minions/Camps/LargeCamp.h"
#include "Characters/Minions/BigMinion.h"
#include "Characters/Minions/SmallMinion.h"

ALargeCamp::ALargeCamp()
{
	// The big one stands in front.
	Minions = { ABigMinion::StaticClass(), ASmallMinion::StaticClass(), ASmallMinion::StaticClass() };
	RespawnTime = 30.f;
}
