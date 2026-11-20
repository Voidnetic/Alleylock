#include "Game/MobaGameMode.h"
#include "Characters/Hero.h"
#include "Characters/Heroes/Fighter.h"
#include "Characters/Heroes/Mage.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Player/MobaPlayerController.h"
#include "UI/MobaPrototypeHUD.h"

AMobaGameMode::AMobaGameMode()
{
	PlayerControllerClass = AMobaPlayerController::StaticClass();
	HUDClass = AMobaPrototypeHUD::StaticClass();
	DefaultPawnClass = AFighter::StaticClass();

	Player1Hero = AFighter::StaticClass();
	Player2Hero = AMage::StaticClass();
}

void AMobaGameMode::BeginPlay()
{
	Super::BeginPlay();

	const UGameInstance* GameInstance = GetGameInstance();
	if (bSpawnSecondLocalPlayer && GameInstance && GameInstance->GetNumLocalPlayers() < 2)
	{
		// -1 = next free controller id. The screen splits automatically.
		UGameplayStatics::CreatePlayer(this, -1, /*bSpawnPlayerController=*/true);
	}
}

int32 AMobaGameMode::GetPlayerIndex(const AController* Controller)
{
	const AMobaPlayerController* PC = Cast<AMobaPlayerController>(Controller);
	return PC ? PC->GetLocalPlayerIndex() : 0;
}

ETeam AMobaGameMode::GetTeamForPlayerIndex(int32 PlayerIndex)
{
	return PlayerIndex == 0 ? ETeam::Blue : ETeam::Red;
}

UClass* AMobaGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	const TSubclassOf<AHero> HeroClass = GetPlayerIndex(InController) == 0 ? Player1Hero : Player2Hero;
	if (HeroClass)
	{
		return HeroClass;
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* AMobaGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	APawn* Pawn = Super::SpawnDefaultPawnAtTransform_Implementation(NewPlayer, SpawnTransform);
	if (AMobaCharacter* Character = Cast<AMobaCharacter>(Pawn))
	{
		Character->SetTeam(GetTeamForPlayerIndex(GetPlayerIndex(NewPlayer)));
	}
	return Pawn;
}

AActor* AMobaGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const FName WantedTag = GetTeamForPlayerIndex(GetPlayerIndex(Player)) == ETeam::Blue ? FName(TEXT("Blue")) : FName(TEXT("Red"));
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == WantedTag)
		{
			return *It;
		}
	}
	// No tagged starts in this level: fall back to any Player Start.
	return Super::ChoosePlayerStart_Implementation(Player);
}
