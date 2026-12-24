#include "Structures/Tower.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ATower::ATower()
{
	MaxHealth = 2000.f;
	Armor = 50.f;
	XPBountyLevels = 2.5f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MonolithMesh(TEXT("/Game/Structures/Monolith/SM_Monolith.SM_Monolith"));
	if (MonolithMesh.Succeeded())
	{
		Mesh->SetStaticMesh(MonolithMesh.Object);
	}
}
