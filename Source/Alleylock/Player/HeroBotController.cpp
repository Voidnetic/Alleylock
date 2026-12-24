#include "Player/HeroBotController.h"
#include "Abilities/Ability.h"
#include "Abilities/BotCast.h"
#include "Alleylock.h"
#include "Characters/Hero.h"
#include "Characters/Minions/Minion.h"
#include "Combat/HealthComponent.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/DangerArea.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Player/Bot/BotGoals.h"
#include "Player/MobaPlayerState.h"
#include "Shop/InventoryComponent.h"
#include "Structures/Structure.h"
#include "TimerManager.h"

AHeroBotController::AHeroBotController()
{
	// Gives the bot its own AMobaPlayerState: gold, XP, level, items, K/D.
	bWantsPlayerState = true;
	PathFilter = UBotPathFilter::StaticClass();

	Goals.Add(CreateDefaultSubobject<UBotRetreatGoal>(TEXT("Retreat")));
	Goals.Add(CreateDefaultSubobject<UBotLeaveTowerGoal>(TEXT("LeaveTower")));
	Goals.Add(CreateDefaultSubobject<UBotFightGoal>(TEXT("Fight")));
	Goals.Add(CreateDefaultSubobject<UBotSiegeGoal>(TEXT("Siege")));
	Goals.Add(CreateDefaultSubobject<UBotShopGoal>(TEXT("Shop")));
	Goals.Add(CreateDefaultSubobject<UBotCampGoal>(TEXT("Camp")));
	Goals.Add(CreateDefaultSubobject<UBotAmbushGoal>(TEXT("Ambush")));
	Goals.Add(CreateDefaultSubobject<UBotLaneGoal>(TEXT("Lane")));

	// Cheap items that help straight away first, the big ones later.
	FBotHeroPlan& Tank = HeroPlans.Add(EHeroClass::Tank);
	Tank.Items = { TEXT("ScrapPlating"), TEXT("VitalStim"), TEXT("BulwarkShield"), TEXT("HeartReactor"), TEXT("TitanCore"), TEXT("AlleyAegis"), TEXT("PhoenixHeart") };
	Tank.SkillOrder = { 0, 2, 1 };
	Tank.Courage = 0.05f;

	FBotHeroPlan& Fighter = HeroPlans.Add(EHeroClass::Fighter);
	Fighter.Items = { TEXT("HonedShard"), TEXT("LeechFang"), TEXT("RiotVest"), TEXT("VampireSignet"), TEXT("StormGauntlets"), TEXT("CrimsonReaver"), TEXT("AlleyCrown") };
	Fighter.SkillOrder = { 0, 1, 2 };

	FBotHeroPlan& Mage = HeroPlans.Add(EHeroClass::Mage);
	Mage.Items = { TEXT("SparkCell"), TEXT("HonedShard"), TEXT("ManaBattery"), TEXT("PhaseBoots"), TEXT("ChronoLens"), TEXT("InfinityKey"), TEXT("AlleyCrown") };
	Mage.SkillOrder = { 0, 1, 2 };
	Mage.Courage = -0.05f;

	FBotHeroPlan& Assassin = HeroPlans.Add(EHeroClass::Assassin);
	Assassin.Items = { TEXT("HonedShard"), TEXT("AlleyRunners"), TEXT("QuickdrawGrips"), TEXT("RazorFan"), TEXT("GhostCloak"), TEXT("StormGauntlets"), TEXT("CrimsonReaver") };
	Assassin.SkillOrder = { 0, 1, 2 };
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

	SetGoal(nullptr, nullptr);
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &AHeroBotController::Think, ThinkInterval, true);
}

void AHeroBotController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Super::OnUnPossess();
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
		SetGoal(nullptr, nullptr);
		StandStill();
		return;
	}

	SpendSkillPoints(*Hero);
	if (!Hero->IsAlive())
	{
		SetGoal(nullptr, nullptr);
		return;
	}
	TryBuyItems(*Hero, *GameMode); // whenever it is at the shop anyway: after a respawn, or back home to heal
	if (!Hero->CanAct())
	{
		ProgressTime = GetWorld()->GetTimeSeconds(); // stunned isn't stuck
		return;
	}

	const FBotSituation Situation = LookAround(*Hero, *GameMode);
	if (HandleStuck(*Hero))
	{
		return;
	}
	if (UBotGoal* Best = ChooseGoal(Situation); Best != CurrentGoal)
	{
		SetGoal(Best, &Situation);
	}
	if (CurrentGoal)
	{
		CurrentGoal->Run(Situation, *this); // polymorphic call
	}
}

// ---------------------------------------------------------------- Looking around

FBotSituation AHeroBotController::LookAround(AHero& Hero, const AMobaGameMode& GameMode)
{
	FBotSituation Situation;
	Situation.Me = &Hero;
	Situation.MyLocation = Hero.GetActorLocation();
	Situation.Now = GetWorld()->GetTimeSeconds();
	Situation.Health = Hero.GetHealthComponent()->GetHealthPercent();
	Situation.Mana = Hero.GetStats().MaxMana > 0.f ? Hero.GetMana() / Hero.GetStats().MaxMana : 1.f;
	Situation.bUnderAttack = Hero.GetTimeSinceLastDamaged() < 2.f;

	const ETeam Team = Hero.GetTeam();
	const ETeam EnemyTeam = GetOpposingTeam(Team);
	FVector OwnBase, EnemyBase;
	if (GameMode.GetBaseLocation(Team, OwnBase) && GameMode.GetBaseLocation(EnemyTeam, EnemyBase))
	{
		Situation.HomeDirection = (OwnBase - EnemyBase).GetSafeNormal2D();
	}

	// ---- Structures ----
	Situation.OwnFront = AStructure::FindActiveStructure(GetWorld(), Team);
	Situation.EnemyFront = AStructure::FindActiveStructure(GetWorld(), EnemyTeam);
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		if (It->IsAlive() && It->GetTeam() == EnemyTeam && It->IsInsideRangeRing(&Hero))
		{
			Situation.DangerTower = *It;
			Situation.bTowerShootsMe |= It->GetCurrentTarget() == &Hero;
		}
	}

	// ---- Heroes and minions ----
	const float SightSq = FMath::Square(SightRange);
	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		AMobaCharacter* Unit = *It;
		if (Unit == &Hero)
		{
			continue;
		}
		AHero* OtherHero = Cast<AHero>(Unit);
		if (!Unit->IsAlive())
		{
			Situation.bEnemyDead |= OtherHero && OtherHero->GetTeam() == EnemyTeam;
			continue;
		}
		if (const AMinion* Own = Cast<AMinion>(Unit); Own && Own->GetTeam() == Team && (!Situation.WaveFront
			|| ((Situation.WaveFront->GetActorLocation() - Own->GetActorLocation()) | Situation.HomeDirection) > 0.f))
		{
			Situation.WaveFront = Own; // further from home
		}
		if (FVector::DistSquared2D(Unit->GetActorLocation(), Situation.MyLocation) > SightSq)
		{
			continue;
		}
		if (OtherHero)
		{
			// CanTarget is false for a hero hidden in tall grass, by the same rule as for everyone else.
			if (OtherHero->GetTeam() == EnemyTeam && MobaQuery::CanTarget(&Hero, OtherHero))
			{
				Situation.Enemy = OtherHero;
			}
		}
		else if (AMinion* Minion = Cast<AMinion>(Unit))
		{
			TArray<AMinion*>& List = Minion->GetTeam() == Team ? Situation.AllyMinions
				: (Minion->GetTeam() == ETeam::Camp ? Situation.CampMinions : Situation.EnemyMinions);
			List.Add(Minion);
			Situation.bLaneBusy |= Minion->GetTeam() == EnemyTeam
				&& FVector::DistSquared2D(Minion->GetActorLocation(), Situation.MyLocation) < FMath::Square(LaneRange);
			if (Minion->GetTeam() == Team && Situation.EnemyFront && Situation.EnemyFront->IsInsideRangeRing(Minion))
			{
				++Situation.MinionsTanking;
			}
		}
	}

	if (Situation.Enemy)
	{
		const FVector EnemyLocation = Situation.Enemy->GetActorLocation();
		LastSeen = EnemyLocation;
		LastSeenTime = Situation.Now;
		Situation.EnemyDistance = FVector::Dist2D(EnemyLocation, Situation.MyLocation);
		Situation.EnemyHealth = Situation.Enemy->GetHealthComponent()->GetHealthPercent();
		Situation.bEnemyUnderTower = IsInEnemyTowerRange(EnemyLocation);
		Situation.Advantage = EstimateAdvantage(Situation);
	}
	else if (Situation.bEnemyDead)
	{
		LastSeenTime = -1.e6; // no use looking for them there
	}
	Situation.LastSeen = LastSeen;
	Situation.LastSeenAge = static_cast<float>(Situation.Now - LastSeenTime);
	return Situation;
}

float AHeroBotController::EstimateAdvantage(const FBotSituation& Situation) const
{
	// Only things both players can see: health, levels, minions, towers. Items stay a surprise.
	float Advantage = Situation.Health - Situation.EnemyHealth + Courage + GetPlan().Courage;
	Advantage += 0.15f * FMath::Clamp(Situation.Me->GetLevel() - Situation.Enemy->GetLevel(), -4, 4);

	const FVector There = Situation.Enemy->GetActorLocation();
	const auto CountNear = [&There](const TArray<AMinion*>& Minions)
	{
		return Minions.FilterByPredicate([&There](const AMinion* Minion)
		{
			return FVector::DistSquared2D(Minion->GetActorLocation(), There) < FMath::Square(800.f);
		}).Num();
	};
	Advantage += 0.05f * FMath::Clamp(CountNear(Situation.AllyMinions) - CountNear(Situation.EnemyMinions), -4, 4);

	// Its own abilities: with everything on cooldown it is weaker than its health says.
	int32 Ready = 0;
	int32 Learned = 0;
	for (int32 Slot = 0; Slot < Situation.Me->GetNumAbilities(); ++Slot)
	{
		const UAbility* Ability = Situation.Me->GetAbility(Slot);
		if (Ability && Ability->IsLearned())
		{
			++Learned;
			Ready += Ability->IsReady() && Situation.Me->GetMana() >= Ability->ManaCost ? 1 : 0;
		}
	}
	if (Learned > 0)
	{
		Advantage += 0.2f * (static_cast<float>(Ready) / Learned - 0.5f);
	}

	if (Situation.bEnemyUnderTower)
	{
		Advantage -= 0.4f;
	}
	if (Situation.OwnFront && Situation.OwnFront->IsInsideRangeRing(Situation.Enemy))
	{
		Advantage += 0.3f;
	}
	return Advantage;
}

bool AHeroBotController::IsInEnemyTowerRange(const FVector& Location, float Margin) const
{
	const ETeam EnemyTeam = GetOpposingTeam(IDamageable::GetTeamOf(GetPawn()));
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		if (It->IsAlive() && It->GetTeam() == EnemyTeam
			&& FVector::DistSquared2D(It->GetActorLocation(), Location) < FMath::Square(It->GetAttackRange() + Margin))
		{
			return true;
		}
	}
	return false;
}

bool AHeroBotController::IsHidden() const
{
	return UStealthSubsystem::IsHiddenFromTeam(GetPawn(), GetOpposingTeam(IDamageable::GetTeamOf(GetPawn())));
}

bool AHeroBotController::IsWorthDiving(const FBotSituation& Situation) const
{
	return Situation.Enemy && Situation.EnemyHealth < 0.2f && Situation.Health > 0.55f
		&& Situation.EnemyDistance < Situation.Me->GetStats().AttackRange + 450.f;
}

bool AHeroBotController::CanTankTower(const FBotSituation& Situation) const
{
	const AStructure* Tower = Situation.EnemyFront;
	if (!Tower || Situation.Enemy || Situation.bLaneBusy)
	{
		return false;
	}
	// While the enemy is dead it can afford a lot. If they are only out of sight they may jump on it, so then the tower has to be nearly harmless.
	const float Affordable = Situation.bEnemyDead ? 0.5f : (Situation.LastSeenAge > 6.f ? 0.2f : 0.f);
	return EstimateHealthCost(Tower->GetHealthComponent()->GetHealth(), Tower->GetArmor(), Tower->GetHeroDamagePerSecond()) < Affordable;
}

bool AHeroBotController::CanChipTower(const FBotSituation& Situation) const
{
	const AStructure* Tower = Situation.EnemyFront;
	// Behind the front tower stands the next one: never take shots from two.
	if (!Tower || Situation.bLaneBusy || (Situation.DangerTower && Situation.DangerTower != Tower))
	{
		return false;
	}
	// The enemy hero is alive but nowhere to be seen: stay when it is there anyway (its minions just died), with more health in reserve.
	const bool bUnseen = !Situation.bEnemyDead && !Situation.Enemy && Situation.LastSeenAge > 4.f
		&& FVector::Dist2D(Situation.MyLocation, Tower->GetActorLocation()) < Tower->GetAttackRange() + 300.f;
	if (!Situation.bEnemyDead && !bUnseen)
	{
		return false;
	}
	const float ShotsPerSecond = Tower->GetHeroDamagePerSecond() * 100.f / (100.f + FMath::Max(0.f, Situation.Me->GetStats().Armor));
	const float Seconds = Situation.Me->GetHealthComponent()->GetHealth() / FMath::Max(1.f, ShotsPerSecond);
	return Seconds > (Cast<UBotSiegeGoal>(CurrentGoal) ? ChipStopSeconds : ChipStartSeconds) + (bUnseen ? ChipReserveSeconds : 0.f);
}

float AHeroBotController::EstimateHealthCost(float TargetHealth, float TargetArmor, float TargetDamagePerSecond) const
{
	const AHero* Hero = GetPawn<AHero>();
	if (!Hero)
	{
		return TNumericLimits<float>::Max();
	}
	const FStatBlock& Stats = Hero->GetStats();
	const float MyDamagePerSecond = Hero->GetAttackDamage() * FMath::Max(0.1f, Stats.AttackSpeed) * (1.f + Stats.DamageBoost) * 100.f / (100.f + FMath::Max(0.f, TargetArmor));
	const float Seconds = TargetHealth / FMath::Max(1.f, MyDamagePerSecond);
	const float Taken = Seconds * TargetDamagePerSecond * 100.f / (100.f + FMath::Max(0.f, Stats.Armor));
	return Taken / FMath::Max(1.f, Hero->GetHealthComponent()->GetHealth());
}

// ---------------------------------------------------------------- Goals

UBotGoal* AHeroBotController::ChooseGoal(const FBotSituation& Situation) const
{
	UBotGoal* Best = nullptr;
	float BestScore = 0.f;
	float CurrentScore = 0.f;
	for (UBotGoal* Goal : Goals)
	{
		float Score = Goal ? Goal->Score(Situation, *this) : 0.f; // polymorphic call
		if (Goal == CurrentGoal && Score > 0.f)
		{
			Score += StickyBonus;
			CurrentScore = Score;
		}
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Goal;
		}
	}
	const bool bTooSoon = Situation.Now - GoalStartTime < MinGoalTime;
	if (CurrentScore > 0.f && bTooSoon && Best && !Best->IsUrgent())
	{
		return CurrentGoal;
	}
	return Best;
}

void AHeroBotController::SetGoal(UBotGoal* NewGoal, const FBotSituation* Situation)
{
	if (NewGoal == CurrentGoal)
	{
		return;
	}
	if (NewGoal && Situation)
	{
		// Output Log, filter "Bot:". Handy to see why it does something.
		UE_LOG(LogAlleylock, Log, TEXT("Bot: %s -> %s (health %.0f%%, advantage %.2f)"),
			CurrentGoal ? *CurrentGoal->GetGoalName() : TEXT("nothing"), *NewGoal->GetGoalName(), Situation->Health * 100.f, Situation->Advantage);
		NewGoal->Start(*Situation, *this);
		GoalStartTime = Situation->Now;
	}
	CurrentGoal = NewGoal;
	WalkGoal = FVector(FLT_MAX); // forget the old walk order
}

// ---------------------------------------------------------------- Walking

bool AHeroBotController::FindFloor(const FVector& Location, FVector& OutFloor) const
{
	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FVector AtMyHeight(Location.X, Location.Y, GetPawn() ? GetPawn()->GetActorLocation().Z : Location.Z);
	for (const float Reach : { 60.f, 400.f }) // exactly there if possible, else beside whatever is in the way
	{
		FNavLocation Floor;
		if (NavSystem && NavSystem->ProjectPointToNavigation(AtMyHeight, Floor, FVector(Reach, Reach, 400.f)))
		{
			OutFloor = Floor.Location;
			return true;
		}
	}
	return false;
}

void AHeroBotController::WalkTo(const FVector& Location)
{
	AHero* Hero = GetPawn<AHero>();
	if (!Hero)
	{
		return;
	}
	if (Hero->GetAttackTarget())
	{
		Hero->ClearAttackTarget(); // or the hero would keep walking after it
		WalkGoal = FVector(FLT_MAX);
	}
	if (FVector::Dist2D(Hero->GetActorLocation(), Location) < 80.f)
	{
		StandStill();
		return;
	}
	if (FVector::Dist2D(WalkGoal, Location) < 100.f && GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return; // already on its way
	}

	FVector Floor = Location;
	const bool bFloor = FindFloor(Location, Floor);
	if (FVector::Dist2D(Hero->GetActorLocation(), Floor) < 80.f)
	{
		StandStill(); // as close as it gets
		return;
	}
	const EPathFollowingRequestResult::Type Result = MoveToLocation(Floor, /*AcceptanceRadius=*/40.f, /*bStopOnOverlap=*/false,
		/*bUsePathfinding=*/true, /*bProjectDestinationToNavigation=*/true, /*bCanStrafe=*/false, PathFilter, /*bAllowPartialPath=*/true);
	WalkGoal = Location;
	if (Result != EPathFollowingRequestResult::Failed)
	{
		return;
	}

	if (FVector::Dist2D(WarnedGoal, Location) > 100.f)
	{
		WarnedGoal = Location;
		UE_LOG(LogAlleylock, Warning, TEXT("Bot: no way to %s (%s, goal %s)"), *Location.ToCompactString(),
			bFloor ? TEXT("no path") : TEXT("no floor there"), CurrentGoal ? *CurrentGoal->GetGoalName() : TEXT("none"));
	}
	// No path: usually the hero was pushed or landed just off the nav mesh. Step back onto it, the next think tries again.
	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation MyFloor;
	if (NavSystem && NavSystem->ProjectPointToNavigation(Hero->GetActorLocation(), MyFloor, FVector(500.f, 500.f, 500.f)))
	{
		MoveToLocation(MyFloor.Location, /*AcceptanceRadius=*/10.f, /*bStopOnOverlap=*/false, /*bUsePathfinding=*/false);
		WalkGoal = FVector(FLT_MAX);
	}
}

void AHeroBotController::StandStill()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->ClearAttackTarget();
	}
	if (GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		StopMovement();
	}
	WalkGoal = FVector(FLT_MAX);
}

bool AHeroBotController::HandleStuck(const AHero& Hero)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Here = Hero.GetActorLocation();
	const bool bWalking = GetMoveStatus() == EPathFollowingStatus::Moving && !Hero.IsCastLocked() && !Hero.IsAttackLocked();
	if (!bWalking || FVector::Dist2D(Here, ProgressLocation) > 60.f)
	{
		ProgressLocation = Here;
		ProgressTime = Now;
	}
	if (Now < SideStepUntil)
	{
		return true;
	}
	if (Now - ProgressTime < StuckTime)
	{
		return false;
	}

	// Pushing against a minion or a corner: walk somewhere else nearby for a moment, then look for a new path.
	StandStill();
	ProgressTime = Now;
	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Aside;
	if (NavSystem && NavSystem->GetRandomReachablePointInRadius(Here, 400.f, Aside))
	{
		SideStepUntil = Now + 0.6;
		MoveToLocation(Aside.Location, /*AcceptanceRadius=*/20.f, /*bStopOnOverlap=*/false);
		return true;
	}
	return false;
}

// ---------------------------------------------------------------- Attacking

void AHeroBotController::Attack(AActor* Target)
{
	AHero* Hero = GetPawn<AHero>();
	if (!Hero || !MobaQuery::CanTarget(Hero, Target))
	{
		return;
	}
	if (Hero->GetAttackTarget() == Target && !IsInEnemyTowerRange(Hero->GetActorLocation(), 300.f))
	{
		return; // the hero follows it and swings by itself
	}

	// The hero's own chase takes the shortest way. For anything further off the bot finds the way itself, round towers and camps.
	const float EdgeDistance = FVector::Dist2D(Hero->GetActorLocation(), Target->GetActorLocation())
		- Hero->GetSimpleCollisionRadius() - Target->GetSimpleCollisionRadius();
	if (EdgeDistance <= Hero->GetStats().AttackRange + 200.f)
	{
		if (Hero->GetAttackTarget() != Target)
		{
			Hero->SetAttackTarget(Target);
			WalkGoal = FVector(FLT_MAX);
		}
		return;
	}
	const AStructure* Structure = Cast<AStructure>(Target);
	WalkTo(Structure ? Structure->GetApproachPoint(Hero->GetActorLocation(), Hero->GetSimpleCollisionRadius()) : Target->GetActorLocation());
}

bool AHeroBotController::AttackInReach(const FBotSituation& Situation)
{
	const auto InReach = [&Situation](const AActor* Target)
	{
		return FVector::Dist2D(Situation.MyLocation, Target->GetActorLocation()) - Situation.Me->GetSimpleCollisionRadius()
			- Target->GetSimpleCollisionRadius() <= Situation.Me->GetStats().AttackRange;
	};
	AActor* Target = Situation.Enemy && InReach(Situation.Enemy) ? Situation.Enemy : nullptr;
	for (int32 Index = 0; !Target && Index < Situation.EnemyMinions.Num(); ++Index)
	{
		Target = InReach(Situation.EnemyMinions[Index]) ? Situation.EnemyMinions[Index] : nullptr;
	}
	if (Target && Situation.Me->GetAttackTarget() != Target)
	{
		Situation.Me->SetAttackTarget(Target);
	}
	return Target != nullptr;
}

bool AHeroBotController::TryCast(const FBotSituation& Situation, EBotIntent Intent, AActor* Target, const FVector& EscapeTo)
{
	AHero* Hero = Situation.Me;
	if (!Target || Hero->IsCastLocked() || Situation.Now < NextCastTime
		|| (Intent == EBotIntent::Farm && Situation.Mana < FarmManaRatio))
	{
		return false;
	}

	FBotCast Cast;
	Cast.Intent = Intent;
	Cast.Target = Target;
	Cast.EscapeTo = EscapeTo;
	Cast.MyHealth = Situation.Health;
	Cast.bUnderAttack = Situation.bUnderAttack;
	Cast.bTargetIsStructure = Target->IsA<AStructure>();
	if (Target == Situation.Enemy)
	{
		Cast.TargetHealth = Situation.EnemyHealth;
		Cast.bMayDashIn = Situation.Advantage > 0.f && (!Situation.bEnemyUnderTower || IsWorthDiving(Situation));
	}
	Cast.Minions.Append(Situation.EnemyMinions);
	Cast.Minions.Append(Situation.CampMinions);

	// Ultimate first, then E, W, Q: the setup (stun, buff, slow) before the plain damage.
	for (int32 Slot = Hero->GetNumAbilities() - 1; Slot >= 0; --Slot)
	{
		const UAbility* Ability = Hero->GetAbility(Slot);
		FVector Aim;
		if (!Ability || !Ability->IsLearned() || !Ability->IsReady() || Hero->GetMana() < Ability->ManaCost
			|| !Ability->ChooseBotAim(Cast, Aim)) // polymorphic call
		{
			continue;
		}
		if (Intent == EBotIntent::Fight)
		{
			Aim += FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(0.f, AimError);
		}
		if (Hero->TryActivateAbility(Slot, Aim))
		{
			NextCastTime = Situation.Now + MinTimeBetweenCasts;
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------- Items and skill points

const FBotHeroPlan& AHeroBotController::GetPlan() const
{
	static const FBotHeroPlan NoPlan;
	const AHero* Hero = GetPawn<AHero>();
	const FBotHeroPlan* Plan = Hero ? HeroPlans.Find(Hero->GetHeroClass()) : nullptr;
	return Plan ? *Plan : NoPlan;
}

int32 AHeroBotController::GetNextItem(const AMobaGameMode& GameMode) const
{
	const AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>();
	for (const FName& ItemId : GetPlan().Items)
	{
		const int32 ItemIndex = GameMode.FindShopItemIndex(ItemId);
		if (ItemIndex != INDEX_NONE && !BoughtItems.Contains(ItemId) && MobaPlayerState && !MobaPlayerState->GetInventory()->OwnsItem(ItemId))
		{
			return ItemIndex;
		}
	}
	return INDEX_NONE;
}

int32 AHeroBotController::GetItemToReplace(const AMobaGameMode& GameMode) const
{
	const AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>();
	if (!MobaPlayerState || !MobaPlayerState->GetInventory()->IsLoadoutFull())
	{
		return INDEX_NONE;
	}
	FName Cheapest;
	int32 LowestCost = MAX_int32;
	for (const FShopItem& Item : MobaPlayerState->GetInventory()->GetSlots())
	{
		if (!Item.IsEmpty() && Item.Cost < LowestCost)
		{
			LowestCost = Item.Cost;
			Cheapest = Item.Id;
		}
	}
	return GameMode.FindShopItemIndex(Cheapest);
}

bool AHeroBotController::CanAffordNextItem() const
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>();
	const int32 Next = GameMode ? GetNextItem(*GameMode) : INDEX_NONE;
	if (Next == INDEX_NONE || !MobaPlayerState)
	{
		return false;
	}
	const int32 Replaced = GetItemToReplace(*GameMode);
	const int32 Refund = Replaced != INDEX_NONE ? GameMode->GetSellPrice(GameMode->GetShopItems()[Replaced]) : 0;
	return MobaPlayerState->GetGold() + Refund >= GameMode->GetShopItems()[Next].Cost;
}

void AHeroBotController::TryBuyItems(AHero& Hero, AMobaGameMode& GameMode)
{
	AMobaPlayerState* MobaPlayerState = GetPlayerState<AMobaPlayerState>();
	if (!MobaPlayerState || !GameMode.CanUseShop(&Hero))
	{
		return;
	}
	while (CanAffordNextItem())
	{
		const int32 Next = GetNextItem(GameMode);
		if (const int32 Replaced = GetItemToReplace(GameMode); Replaced != INDEX_NONE)
		{
			GameMode.TrySellItem(MobaPlayerState, Replaced);
		}
		if (GameMode.TryBuyItem(MobaPlayerState, Next) != EShopResult::Success)
		{
			return;
		}
		BoughtItems.Add(GameMode.GetShopItems()[Next].Id);
	}
}

void AHeroBotController::SpendSkillPoints(AHero& Hero)
{
	while (Hero.GetSkillPoints() > 0)
	{
		int32 BestSlot = INDEX_NONE;
		int32 BestValue = MIN_int32;
		for (int32 Slot = 0; Slot < Hero.GetNumAbilities(); ++Slot)
		{
			const UAbility* Ability = Hero.GetAbility(Slot);
			if (!Ability || !Ability->CanRankUp(Hero.GetLevel()))
			{
				continue;
			}
			const int32 Place = GetPlan().SkillOrder.Find(Slot);
			const int32 Value = (Ability->bIsUltimate ? 1000 : 0) + (Ability->IsLearned() ? 0 : 100) - (Place != INDEX_NONE ? Place : 50);
			if (Value > BestValue)
			{
				BestValue = Value;
				BestSlot = Slot;
			}
		}
		if (BestSlot == INDEX_NONE || !Hero.TryRankUpAbility(BestSlot))
		{
			return; // every ability is at its limit for this level
		}
	}
}
