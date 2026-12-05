#include "Game/MobaGameMode.h"
#include "Characters/Hero.h"
#include "Characters/Heroes/Fighter.h"
#include "Characters/Heroes/Mage.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/GameStateBase.h"
#include "Player/MobaPlayerController.h"
#include "Player/MobaPlayerState.h"
#include "UI/MobaPrototypeHUD.h"

AMobaGameMode::AMobaGameMode()
{
	PlayerControllerClass = AMobaPlayerController::StaticClass();
	PlayerStateClass = AMobaPlayerState::StaticClass();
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

	GetWorldTimerManager().SetTimer(PassiveGoldTimer, this, &AMobaGameMode::GivePassiveGold, 1.f, true);
}

void AMobaGameMode::GivePassiveGold()
{
	if (!GameState)
	{
		return;
	}
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (AMobaPlayerState* MobaPlayerState = Cast<AMobaPlayerState>(PlayerState))
		{
			MobaPlayerState->AddGold(PassiveGoldPerSecond);
		}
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
	if (AActor* TeamStart = FindPlayerStartForTeam(GetTeamForPlayerIndex(GetPlayerIndex(Player))))
	{
		return TeamStart;
	}
	// No tagged starts in this level: fall back to any Player Start.
	return Super::ChoosePlayerStart_Implementation(Player);
}

AActor* AMobaGameMode::FindPlayerStartForTeam(ETeam Team) const
{
	const FName WantedTag = Team == ETeam::Blue ? FName(TEXT("Blue")) : FName(TEXT("Red"));
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == WantedTag)
		{
			return *It;
		}
	}
	return nullptr;
}

float AMobaGameMode::GetRespawnDelay(const AHero* Hero) const
{
	return Hero ? BaseRespawnTime + RespawnTimePerLevel * Hero->GetLevel() : BaseRespawnTime;
}

void AMobaGameMode::OnUnitKilled(AMobaCharacter* Victim, AActor* Killer)
{
	if (!Victim)
	{
		return;
	}

	// Gold: only the hero who landed the killing blow.
	AHero* KillerHero = Cast<AHero>(Killer);
	AHero* VictimHero = Cast<AHero>(Victim);
	if (AMobaPlayerState* KillerState = KillerHero ? KillerHero->GetPlayerState<AMobaPlayerState>() : nullptr)
	{
		KillerState->AddGold(Victim->GetGoldBounty());
		if (VictimHero)
		{
			KillerState->AddKill();
		}
	}

	// XP: every living hero on the killer's team close enough to the kill.
	// (So a hero still earns XP when their minions or tower get the last hit.)
	const ETeam KillerTeam = IDamageable::GetTeamOf(Killer);
	if (KillerTeam != ETeam::Neutral)
	{
		const float XP = Victim->GetXPBounty();
		for (TActorIterator<AHero> It(GetWorld()); It; ++It)
		{
			AHero* Hero = *It;
			if (Hero->GetTeam() == KillerTeam && Hero->IsAlive()
				&& FVector::Dist2D(Hero->GetActorLocation(), Victim->GetActorLocation()) <= XPShareRadius)
			{
				if (AMobaPlayerState* HeroState = Hero->GetPlayerState<AMobaPlayerState>())
				{
					HeroState->AddExperience(XP);
				}
			}
		}
	}

	if (VictimHero)
	{
		if (AMobaPlayerState* VictimState = VictimHero->GetPlayerState<AMobaPlayerState>())
		{
			VictimState->AddDeath();
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Red,
				FString::Printf(TEXT("%s was killed by %s - respawn in %.0fs"),
					*VictimHero->GetName(), *GetNameSafe(Killer), GetRespawnDelay(VictimHero)));
		}
		StartRespawnTimer(VictimHero);
	}
}

void AMobaGameMode::StartRespawnTimer(AHero* Hero)
{
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle,
		FTimerDelegate::CreateUObject(this, &AMobaGameMode::RespawnHero, TWeakObjectPtr<AHero>(Hero)),
		GetRespawnDelay(Hero), false);
}

void AMobaGameMode::RespawnHero(TWeakObjectPtr<AHero> WeakHero)
{
	AHero* Hero = WeakHero.Get();
	if (!Hero)
	{
		return;
	}

	FVector Location = Hero->GetActorLocation();
	FRotator Rotation = Hero->GetActorRotation();
	if (const AActor* Start = FindPlayerStartForTeam(Hero->GetTeam()))
	{
		Location = Start->GetActorLocation();
		Rotation = Start->GetActorRotation();
	}
	Hero->Respawn(Location, Rotation);
}
