#include "Characters/Minions/Camps/SmallCamp.h"
#include "Characters/Minions/SmallMinion.h"

ASmallCamp::ASmallCamp()
{
	Minions = { ASmallMinion::StaticClass(), ASmallMinion::StaticClass(), ASmallMinion::StaticClass() };
	RespawnTime = 15.f;
}
