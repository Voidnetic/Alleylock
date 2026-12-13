#include "Player/HeroBotController.h"
#include "Abilities/Ability.h"
#include "Characters/Hero.h"
#include "Combat/HealthComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "Player/MobaPlayerState.h"
#include "TimerManager.h"

AHeroBotController::AHeroBotController()
{
	// Gives the bot its own AMobaPlayerState: gold, XP, level, items, K/D.
	bWantsPlayerState = true;

	TankBuild     = { TEXT("VitalGem"), TEXT("PlatedVest"), TEXT("SwiftBoots"), TEXT("VitalGem"), TEXT("PlatedVest"), TEXT("IronBlade") };
	FighterBuild  = { TEXT("IronBlade"), TEXT("SwiftBoots"), TEXT("QuickGlove"), TEXT("VitalGem"), TEXT("IronBlade"), TEXT("PlatedVest") };
	MageBuild     = { TEXT("SparkTome"), TEXT("SwiftBoots"), TEXT("SparkTome"), TEXT("VitalGem"), TEXT("SparkTome"), TEXT("PlatedVest") };
	AssassinBuild = { TEXT("IronBlade"), TEXT("SwiftBoots"), TEXT("IronBlade"), TEXT("QuickGlove"), TEXT("IronBlade"), TEXT("VitalGem") };
}

void AHeroBotController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (AHero* Hero = Cast<AHero>(InPawn))
	{
		// Turn to face where it walks (players get the same from their control scheme).
		Hero->bUseControllerRotationYaw = false;
		Hero->GetCharacterMovement()->bOrientRotationToMovement = true;
		Hero->GetCharacterMovement()->bUseControllerDesiredRotation = false;
	}

	if (AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>())
	{
		MobaPlayerState->ApplyItemsToHero();
	}

	SetBotState(EBotState::Pushing);
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &AHeroBotController::Think, ThinkInterval, true);
}

void AHeroBotController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Super::OnUnPossess();
}

void AHeroBotController::SetBotState(EBotState NewState)
{
	if (BotState != NewState)
	{
		BotState = NewState;
		CurrentMoveGoal = FVector(FLT_MAX); // forget the old walk order
	}
}

void AHeroBotController::Think()
{
	AHero* Hero = GetPawn<AHero>();
	AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (!Hero || !GameMode)
	{
		return;
	}
	if (!GameMode->IsMatchInProgress()) // hero select, or the match is over
	{
		StopMovement();
		return;
	}

	SpendSkillPoints(Hero);

	// ---- Pick a state ----
	if (!Hero->IsAlive())
	{
		SetBotState(EBotState::Dead);
		TryBuyItems(Hero, GameMode);
		return;
	}
	if (BotState == EBotState::Dead)
	{
		SetBotState(EBotState::Pushing); // just respawned
	}

	const UHealthComponent* Health = Hero->GetHealthComponent();
	const float HealthRatio = Health->GetMaxHealth() > 0.f ? Health->GetHealth() / Health->GetMaxHealth() : 1.f;
	if (HealthRatio < RetreatHealthRatio)
	{
		SetBotState(EBotState::Retreating);
	}

	if (BotState == EBotState::Retreating)
	{
		UpdateRetreating(Hero, GameMode);
		return;
	}

	AActor* Target = MobaQuery::FindNearestEnemy<AActor>(Hero, Hero->GetActorLocation(), AggroRange);
	if (Target)
	{
		SetBotState(EBotState::Fighting);
		UpdateFighting(Hero, Target);
	}
	else
	{
		SetBotState(EBotState::Pushing);
		UpdatePushing(Hero, GameMode);
	}
}

void AHeroBotController::UpdatePushing(AHero* Hero, AMobaGameMode* GameMode)
{
	Hero->ClearAttackTarget();

	FVector EnemyBase;
	if (GameMode->GetBaseLocation(GetOpposingTeam(Hero->GetTeam()), EnemyBase))
	{
		MoveToward(EnemyBase);
	}
}

void AHeroBotController::UpdateFighting(AHero* Hero, AActor* Target)
{
	// The hero walks into range and basic-attacks by itself once it has a target.
	if (Hero->GetAttackTarget() != Target)
	{
		Hero->SetAttackTarget(Target);
	}
	TryCastAbility(Hero, Target);
}

void AHeroBotController::UpdateRetreating(AHero* Hero, AMobaGameMode* GameMode)
{
	// Home: heal up (the game mode heals heroes in their base) and shop.
	if (GameMode->IsInOwnBase(Hero))
	{
		// Chased into base: fight back instead of standing still.
		if (Hero->GetTimeSinceLastDamaged() < 2.f)
		{
			if (AActor* Chaser = MobaQuery::FindNearestEnemy<AActor>(Hero, Hero->GetActorLocation(), AggroRange))
			{
				UpdateFighting(Hero, Chaser);
				return;
			}
		}

		Hero->ClearAttackTarget();
		StopMovement();
		CurrentMoveGoal = FVector(FLT_MAX);
		TryBuyItems(Hero, GameMode);

		const UHealthComponent* Health = Hero->GetHealthComponent();
		if (Health->GetHealth() >= Health->GetMaxHealth() * ReturnHealthRatio)
		{
			SetBotState(EBotState::Pushing);
		}
		return;
	}

	Hero->ClearAttackTarget();
	FVector HomeBase;
	if (GameMode->GetBaseLocation(Hero->GetTeam(), HomeBase))
	{
		MoveToward(HomeBase);
	}
	else
	{
		SetBotState(EBotState::Pushing); // no base to run to
	}
}

void AHeroBotController::TryCastAbility(AHero* Hero, AActor* Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextCastTime)
	{
		return;
	}

	const float Distance = FVector::Dist2D(Hero->GetActorLocation(), Target->GetActorLocation());
	for (int32 Slot = 0; Slot < Hero->GetNumAbilities(); ++Slot)
	{
		const UAbility* Ability = Hero->GetAbility(Slot);
		if (!Ability || !Ability->IsLearned() || !Ability->IsReady() || Hero->GetMana() < Ability->ManaCost || Distance > Ability->GetEffectiveRange())
		{
			continue;
		}
		if (Hero->TryActivateAbility(Slot, Target->GetActorLocation()))
		{
			NextCastTime = Now + MinTimeBetweenCasts;
			return;
		}
	}
}

void AHeroBotController::TryBuyItems(AHero* Hero, AMobaGameMode* GameMode)
{
	AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>();
	const TArray<FName>& Build = GetBuild(Hero);
	if (!MobaPlayerState || Build.IsEmpty())
	{
		return;
	}

	// Buy as many items in a row as the gold allows.
	for (int32 Attempt = 0; Attempt < Build.Num(); ++Attempt)
	{
		const int32 ItemIndex = GameMode->FindShopItemIndex(Build[NextBuildIndex % Build.Num()]);
		if (ItemIndex == INDEX_NONE)
		{
			++NextBuildIndex; // unknown Id in the build: skip it
			continue;
		}
		if (GameMode->TryBuyItem(MobaPlayerState, ItemIndex) != EShopResult::Success)
		{
			return; // not enough gold, inventory full, or not in base
		}
		++NextBuildIndex;
	}
}

void AHeroBotController::SpendSkillPoints(AHero* Hero)
{
	while (Hero->GetSkillPoints() > 0)
	{
		int32 BestSlot = INDEX_NONE;
		for (int32 Slot = 0; Slot < Hero->GetNumAbilities(); ++Slot)
		{
			const UAbility* Ability = Hero->GetAbility(Slot);
			if (Ability && Ability->CanRankUp(Hero->GetLevel())
				&& (BestSlot == INDEX_NONE || Ability->GetRank() < Hero->GetAbility(BestSlot)->GetRank()))
			{
				BestSlot = Slot;
			}
		}
		if (BestSlot == INDEX_NONE || !Hero->TryRankUpAbility(BestSlot))
		{
			return; // every ability is at its limit for this level
		}
	}
}

const TArray<FName>& AHeroBotController::GetBuild(const AHero* Hero) const
{
	switch (Hero->GetHeroClass())
	{
	case EHeroClass::Tank:     return TankBuild;
	case EHeroClass::Mage:     return MageBuild;
	case EHeroClass::Assassin: return AssassinBuild;
	default:                   return FighterBuild;
	}
}

void AHeroBotController::MoveToward(const FVector& Location)
{
	const bool bSameGoal = FVector::Dist2D(CurrentMoveGoal, Location) < 50.f;
	if (bSameGoal && GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}
	MoveToLocation(Location, /*AcceptanceRadius=*/150.f);
	CurrentMoveGoal = Location;
}
