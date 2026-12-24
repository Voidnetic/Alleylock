#include "Structures/Core.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "UObject/ConstructorHelpers.h"

ACore::ACore()
{
	MaxHealth = 3000.f;
	Armor = 50.f;
	DestroyedSound = ESfx::CoreDestroyed;

	// The model is a thin leaning stem under a very wide top: only the stem (up to hero height) blocks.
	BaseFootprintSize = FVector2D(256.f, 556.f);
	BaseFootprintCentre = FVector2D(0.f, -436.f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FinalTowerMesh(TEXT("/Game/Structures/FinalTower/SM_FinalTower.SM_FinalTower"));
	if (FinalTowerMesh.Succeeded())
	{
		Mesh->SetStaticMesh(FinalTowerMesh.Object);
	}
}

void ACore::HandleDestroyed(AActor* Killer)
{
	Super::HandleDestroyed(Killer);

	if (AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>())
	{
		GameMode->OnCoreDestroyed(GetTeam(), Killer); // the other team wins
	}
}
