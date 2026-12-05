#include "Player/MobaPlayerController.h"
#include "Alleylock.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Controls/ControlScheme.h"
#include "Controls/ThirdPersonControls.h"
#include "Controls/TopDownControls.h"
#include "Core/MobaQuery.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/MobaPlayerState.h"
#include "EnhancedInputComponent.h"

AMobaPlayerController::AMobaPlayerController()
{
	DefaultControlScheme = UTopDownControls::StaticClass();
	AlternateControlScheme = UThirdPersonControls::StaticClass();
}

void AMobaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// The input component exists now, so the scheme can bind to it.
	SetControlScheme(ControlScheme ? ControlScheme->GetClass() : DefaultControlScheme.Get());
}

void AMobaPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (ControlScheme)
	{
		ControlScheme->ConfigureHero(GetHero());
	}
}

void AMobaPlayerController::SetControlScheme(TSubclassOf<UControlScheme> NewSchemeClass)
{
	if (!NewSchemeClass)
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogAlleylock, Warning, TEXT("%s: no Enhanced Input component. Check Config/DefaultInput.ini."), *GetName());
		return;
	}

	if (ControlScheme)
	{
		ControlScheme->Deactivate();
	}
	StopMovement(); // cancel any click-to-move path

	ControlScheme = NewObject<UControlScheme>(this, NewSchemeClass);
	ControlScheme->Activate(this, EnhancedInput);

	if (AHero* Hero = GetHero())
	{
		ControlScheme->ConfigureHero(Hero);
	}
}

AHero* AMobaPlayerController::GetHero() const
{
	return Cast<AHero>(GetPawn());
}

int32 AMobaPlayerController::GetLocalPlayerIndex() const
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UGameInstance* GameInstance = GetGameInstance();
	if (!LocalPlayer || !GameInstance)
	{
		return 0;
	}
	return FMath::Max(0, GameInstance->GetLocalPlayers().IndexOfByKey(LocalPlayer));
}

void AMobaPlayerController::RequestBasicAttack(AActor* Target)
{
	AHero* Hero = GetHero();
	if (!Hero)
	{
		return;
	}

	if (!Target)
	{
		const float SearchRange = Hero->GetStats().AttackRange + GamepadAutoTargetExtraRange;
		Target = MobaQuery::FindNearestEnemy<AActor>(Hero, Hero->GetActorLocation(), SearchRange);
	}
	if (Target)
	{
		Hero->SetAttackTarget(Target);
	}
}

void AMobaPlayerController::RequestAbility(int32 Slot)
{
	AHero* Hero = GetHero();
	if (!Hero || !ControlScheme)
	{
		return;
	}

	if (!Hero->TryActivateAbility(Slot, ControlScheme->GetAimTarget()) && GEngine)
	{
		// Quick feedback until the HUD shows cooldowns properly.
		GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Silver,
			FString::Printf(TEXT("P%d: ability %d not ready"), GetLocalPlayerIndex() + 1, Slot + 1));
	}
}

void AMobaPlayerController::SwitchControls()
{
	// Switch every local player so both halves of the split-screen match.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (AMobaPlayerController* PC = Cast<AMobaPlayerController>(It->Get()))
		{
			const bool bOnDefault = PC->ControlScheme && PC->ControlScheme->IsA(PC->DefaultControlScheme);
			PC->SetControlScheme(bOnDefault ? PC->AlternateControlScheme : PC->DefaultControlScheme);
		}
	}
}

void AMobaPlayerController::DamageSelf(float Amount)
{
	if (AHero* Hero = GetHero())
	{
		const float Dealt = Hero->ReceiveDamage(Amount, nullptr);
		UE_LOG(LogAlleylock, Log, TEXT("DamageSelf: dealt %.1f, health now %.1f"), Dealt, Hero->GetHealthComponent()->GetHealth());
	}
}

void AMobaPlayerController::SetHeroLevel(int32 NewLevel)
{
	if (AHero* Hero = GetHero())
	{
		Hero->SetLevel(NewLevel);
	}
}

void AMobaPlayerController::GiveGold(int32 Amount)
{
	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->AddGold(Amount);
	}
}

void AMobaPlayerController::GiveXP(float Amount)
{
	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->AddExperience(Amount);
	}
}
