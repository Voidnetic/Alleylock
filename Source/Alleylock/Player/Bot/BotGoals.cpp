#include "Player/Bot/BotGoals.h"
#include "Abilities/BotCast.h"
#include "Characters/Hero.h"
#include "Characters/Minions/Camps/NeutralCamp.h"
#include "Characters/Minions/Minion.h"
#include "Combat/HealthComponent.h"
#include "EngineUtils.h"
#include "Game/MobaGameMode.h"
#include "Player/Bot/BotSituation.h"
#include "Player/HeroBotController.h"
#include "Stealth/BushVolume.h"
#include "Structures/Core.h"
#include "Structures/Structure.h"

// ---------------------------------------------------------------- Retreat

float UBotRetreatGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	if (IsRunning(Bot))
	{
		return Situation.Health < (Situation.bEnemyDead ? HealedHealthEnemyDead : HealedHealth) ? Priority : 0.f; // until healed, not just until above the limit
	}
	if (Bot.IsWorthDiving(Situation) && Situation.Health > RetreatHealth * 0.5f)
	{
		return 0.f; // one more hit
	}
	const bool bLosing = Situation.Enemy && Situation.EnemyDistance < 1200.f && Situation.Advantage < -0.2f;
	return Situation.Health < RetreatHealth || (bLosing && Situation.Health < LosingFightHealth) ? Priority : 0.f;
}

void UBotRetreatGoal::Start(const FBotSituation& Situation, AHeroBotController& Bot)
{
	NextSpotCheck = 0.0;
	Bush.Reset();
}

FVector UBotRetreatGoal::FindHealingSpot(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	const AMobaGameMode* GameMode = Bot.GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const float Speed = FMath::Max(100.f, Situation.Me->GetStats().MoveSpeed);
	const float Missing = 1.f - Situation.Health;

	FVector Best = Situation.MyLocation;
	float BestTime = TNumericLimits<float>::Max();
	const auto Consider = [&](const FVector& Spot, float HealPerSecond, float Wait)
	{
		if (HealPerSecond <= 0.f)
		{
			return;
		}
		// Seconds until healthy: walk there, wait, heal. An enemy near the spot, or nearer to it than the bot, makes it a bad one.
		const float Walk = FVector::Dist2D(Situation.MyLocation, Spot);
		float Time = Walk / Speed + Wait + Missing / HealPerSecond;
		if (Situation.LastSeenAge < 5.f)
		{
			const float EnemyWalk = FVector::Dist2D(Situation.LastSeen, Spot);
			Time += EnemyWalk < 900.f ? 15.f : (EnemyWalk < Walk ? 8.f : 0.f);
		}
		if (Time < BestTime)
		{
			BestTime = Time;
			Best = Spot;
		}
	};

	for (TActorIterator<AStructure> It(Bot.GetWorld()); It; ++It)
	{
		if (It->IsAlive() && It->GetTeam() == Situation.Me->GetTeam())
		{
			// On the far side from the enemy, well inside the ring.
			Consider(It->GetActorLocation() + Situation.HomeDirection * It->GetAttackRange() * 0.55f, It->GetHealPercentPerSecond() / 100.f, 0.f);
		}
	}
	FVector Base;
	if (GameMode && GameMode->GetBaseLocation(Situation.Me->GetTeam(), Base))
	{
		Consider(Base, GameMode->GetBaseHealPerSecond(), 4.f); // only starts some seconds after the last hit
	}
	return Best;
}

const ABushVolume* UBotRetreatGoal::FindBushOnTheWay(const FBotSituation& Situation, const FVector& Spot) const
{
	const float Direct = FVector::Dist2D(Situation.MyLocation, Spot);
	const ABushVolume* Best = nullptr;
	float BestDetour = BushDetour;
	for (TActorIterator<ABushVolume> It(Situation.Me->GetWorld()); It; ++It)
	{
		const FVector Centre = It->GetActorLocation();
		const float ToBush = FVector::Dist2D(Situation.MyLocation, Centre);
		const float Detour = ToBush + FVector::Dist2D(Centre, Spot) - Direct;
		if (ToBush < Direct && Detour < BestDetour && FVector::Dist2D(Situation.LastSeen, Centre) > ToBush)
		{
			BestDetour = Detour;
			Best = *It;
		}
	}
	return Best;
}

void UBotRetreatGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	const bool bChased = Situation.Enemy && Situation.EnemyDistance < 1200.f;
	if (Situation.Now >= NextSpotCheck)
	{
		HealingSpot = FindHealingSpot(Situation, Bot);
		NextSpotCheck = Situation.Now + 2.0; // not every think, or it could dither between two
		if (bChased && !Bush.IsValid())
		{
			Bush = FindBushOnTheWay(Situation, HealingSpot);
		}
	}

	if (FVector::Dist2D(Situation.MyLocation, HealingSpot) > 200.f)
	{
		FVector Next = HealingSpot;
		if (const ABushVolume* Grass = Bush.Get())
		{
			if (FVector::Dist2D(Situation.MyLocation, Grass->GetActorLocation()) > 150.f)
			{
				Next = Grass->GetActorLocation();
			}
			else
			{
				Bush.Reset(); // through it, now on to the healing spot
			}
		}
		if (bChased)
		{
			Bot.TryCast(Situation, EBotIntent::Escape, Situation.Enemy, Next);
		}
		Bot.WalkTo(Next);
		return;
	}

	// There. Hit back at whatever comes close, without walking after it.
	Bush.Reset();
	if (bChased)
	{
		Bot.TryCast(Situation, EBotIntent::Fight, Situation.Enemy);
	}
	if (!Bot.AttackInReach(Situation))
	{
		Bot.StandStill();
	}
}

// ---------------------------------------------------------------- Leave tower

float UBotLeaveTowerGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	const AStructure* Tower = Situation.DangerTower;
	if (!Tower || Bot.IsWorthDiving(Situation))
	{
		return 0.f;
	}
	if (Tower == Situation.EnemyFront)
	{
		const bool bAlmostDown = Tower->GetHealthComponent()->GetHealth() < Situation.Me->GetAttackDamage() * 2.f;
		const bool bCovered = Situation.MinionsTanking > 0 && !Situation.bTowerShootsMe;
		if (bCovered || (bAlmostDown && Situation.Health > 0.4f) || Bot.CanTankTower(Situation) || Bot.CanChipTower(Situation))
		{
			return 0.f;
		}
	}
	return Priority;
}

void UBotLeaveTowerGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	if (!Situation.DangerTower)
	{
		return;
	}
	// Straight out, but never deeper into enemy ground: from behind the tower it leaves sideways and back.
	const FVector Centre = Situation.DangerTower->GetActorLocation();
	FVector Out = (Situation.MyLocation - Centre).GetSafeNormal2D();
	const float Homeward = Out | Situation.HomeDirection;
	if (Homeward < 0.f)
	{
		Out = (Out - Situation.HomeDirection * Homeward).GetSafeNormal2D();
	}
	Out = (Out + Situation.HomeDirection * 0.5f).GetSafeNormal2D();
	Bot.WalkTo(Centre + Out * (Situation.DangerTower->GetAttackRange() + 200.f));
}

// ---------------------------------------------------------------- Fight

float UBotFightGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	const bool bRunning = IsRunning(Bot);
	if (!Situation.Enemy)
	{
		// Vanished into the grass during a good fight: go and look where they were.
		const bool bLook = bRunning && !Situation.bEnemyDead && Situation.LastSeenAge < SearchTime
			&& !Bot.IsInEnemyTowerRange(Situation.LastSeen) && FVector::Dist2D(Situation.MyLocation, Situation.LastSeen) > 100.f;
		return bLook ? Priority * 0.8f : 0.f;
	}

	// Waiting unseen in the grass: don't give it away too early.
	const float Reach = Cast<UBotAmbushGoal>(Bot.GetGoal()) && Bot.IsHidden() ? AmbushRange : FightRange * (bRunning ? 1.2f : 1.f);
	if (Situation.EnemyDistance > Reach || (Situation.bEnemyUnderTower && !Bot.IsWorthDiving(Situation)))
	{
		return 0.f;
	}
	const float Needed = MinAdvantage - (bRunning ? 0.15f : 0.f);
	return Situation.Advantage >= Needed ? Priority + FMath::Clamp(Situation.Advantage, -0.5f, 1.f) * 25.f : 0.f;
}

void UBotFightGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	if (!Situation.Enemy)
	{
		Bot.WalkTo(Situation.LastSeen);
		return;
	}
	Bot.TryCast(Situation, EBotIntent::Fight, Situation.Enemy);
	Bot.Attack(Situation.Enemy);
}

// ---------------------------------------------------------------- Siege

float UBotSiegeGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	if (!Situation.EnemyFront)
	{
		return 0.f;
	}
	if (Bot.CanTankTower(Situation) || Bot.CanChipTower(Situation))
	{
		return Priority;
	}
	if (Situation.bTowerShootsMe)
	{
		return 0.f;
	}
	const bool bCovered = Situation.MinionsTanking >= (IsRunning(Bot) ? 1 : MinionsNeeded);
	// The advantage counts the enemy's tower against the bot, but here the minions take its shots.
	const bool bLosing = Situation.Enemy && Situation.Advantage + (Situation.bEnemyUnderTower ? 0.4f : 0.f) < -0.2f;
	return bCovered && !bLosing ? Priority : 0.f;
}

void UBotSiegeGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	if (Situation.EnemyFront)
	{
		if (Situation.Enemy)
		{
			Bot.TryCast(Situation, EBotIntent::Fight, Situation.Enemy); // someone defends it
		}
		Bot.TryCast(Situation, EBotIntent::Farm, Situation.EnemyFront);
		Bot.Attack(Situation.EnemyFront);
	}
}

// ---------------------------------------------------------------- Shop

float UBotShopGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	if (!Bot.CanAffordNextItem() || (Situation.bEnemyDead && Situation.WaveFront)) // push first, the shop doesn't run away
	{
		return 0.f;
	}
	const bool bEnemyClose = Situation.Enemy && Situation.EnemyDistance < 1500.f;
	return !bEnemyClose && (!Situation.bLaneBusy || IsRunning(Bot)) ? Priority : 0.f;
}

void UBotShopGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	const AMobaGameMode* GameMode = Bot.GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (const ACore* Core = GameMode ? GameMode->FindCore(Situation.Me->GetTeam()) : nullptr)
	{
		Bot.WalkTo(Core->GetActorLocation() - Situation.HomeDirection * Core->GetAttackRange() * 0.6f); // the near side of its ring
	}
}

// ---------------------------------------------------------------- Camp

ANeutralCamp* UBotCampGoal::FindCamp(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	const AMobaGameMode* GameMode = Bot.GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const ETeam Team = Situation.Me->GetTeam();
	FVector OwnBase, EnemyBase;
	const bool bBases = GameMode && GameMode->GetBaseLocation(Team, OwnBase) && GameMode->GetBaseLocation(GetOpposingTeam(Team), EnemyBase);

	ANeutralCamp* Best = nullptr;
	float BestDistance = MaxDistance;
	for (TActorIterator<ANeutralCamp> It(Bot.GetWorld()); It; ++It)
	{
		const FVector Centre = It->GetActorLocation();
		const TArray<AMinion*> Minions = It->GetLivingMinions();
		if (Minions.IsEmpty() || Bot.IsInEnemyTowerRange(Centre))
		{
			continue;
		}
		// Rough health bill: how long do they take to kill, and how much do they hurt until then (fewer and fewer of them).
		float Health = 0.f;
		float Damage = 0.f;
		for (const AMinion* Minion : Minions)
		{
			Health += Minion->GetHealthComponent()->GetHealth();
			Damage += Minion->GetStats().AttackDamage * Minion->GetStats().AttackSpeed;
		}
		const float Shrinking = Minions.Num() > 1 ? 0.6f : 1.f;
		if (Bot.EstimateHealthCost(Health, 0.f, Damage * Shrinking) > MaxHealthCost)
		{
			continue;
		}
		// A camp on the enemy's side counts as further away.
		const bool bEnemySide = bBases && FVector::DistSquared2D(Centre, EnemyBase) < FVector::DistSquared2D(Centre, OwnBase);
		const float Distance = FVector::Dist2D(Situation.MyLocation, Centre) + (bEnemySide ? 2000.f : 0.f);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	return Best;
}

float UBotCampGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	if (Situation.Enemy && Situation.EnemyDistance < 1600.f)
	{
		return 0.f;
	}
	if (IsRunning(Bot))
	{
		// Once started, finish it, unless it goes badly.
		return Camp.IsValid() && Camp->IsCampAlive() && Situation.Now - StartTime < MaxTime && Situation.Health > MinHealth * 0.55f ? Priority + 6.f : 0.f;
	}
	const bool bFree = !Situation.bLaneBusy && !Situation.bEnemyDead && !Situation.WaveFront && Situation.Now - StartTime > Cooldown;
	return bFree && Situation.Health >= MinHealth && FindCamp(Situation, Bot) ? Priority : 0.f;
}

void UBotCampGoal::Start(const FBotSituation& Situation, AHeroBotController& Bot)
{
	Camp = FindCamp(Situation, Bot);
	StartTime = Situation.Now;
}

void UBotCampGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	const ANeutralCamp* Current = Camp.Get();
	if (!Current)
	{
		return;
	}
	// The nearest one still inside the camp's own ground: past its chase range they turn round and heal.
	AMinion* Target = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (AMinion* Minion : Current->GetLivingMinions())
	{
		const float Distance = FVector::Dist2D(Situation.MyLocation, Minion->GetActorLocation());
		if (Distance < BestDistance && FVector::Dist2D(Minion->GetActorLocation(), Current->GetActorLocation()) < Current->GetChaseRange())
		{
			BestDistance = Distance;
			Target = Minion;
		}
	}
	if (Target)
	{
		Bot.TryCast(Situation, EBotIntent::Farm, Target);
		Bot.Attack(Target);
	}
	else
	{
		Bot.WalkTo(Current->GetActorLocation());
	}
}

// ---------------------------------------------------------------- Ambush

const ABushVolume* UBotAmbushGoal::FindBush(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	const ABushVolume* Best = nullptr;
	float BestDistance = MaxDistance;
	for (TActorIterator<ABushVolume> It(Bot.GetWorld()); It; ++It)
	{
		const float Distance = FVector::Dist2D(Situation.MyLocation, It->GetActorLocation());
		if (Distance < BestDistance && !Bot.IsInEnemyTowerRange(It->GetActorLocation()))
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	return Best;
}

float UBotAmbushGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	if (Situation.bEnemyDead || Situation.bLaneBusy)
	{
		return 0.f;
	}
	if (IsRunning(Bot))
	{
		return Situation.Now - StartTime < MaxTime && Bush.IsValid() ? Priority : 0.f;
	}
	const bool bWatched = Situation.Enemy && Situation.EnemyDistance < 1400.f; // they would see it walk in
	return Situation.Now - StartTime > Cooldown && !bWatched && !Situation.WaveFront && Situation.LastSeenAge < SeenWithin && Situation.Health > 0.6f && Situation.Mana > 0.4f
		&& FindBush(Situation, Bot) ? Priority : 0.f;
}

void UBotAmbushGoal::Start(const FBotSituation& Situation, AHeroBotController& Bot)
{
	Bush = FindBush(Situation, Bot);
	StartTime = Situation.Now;
}

void UBotAmbushGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	if (const ABushVolume* Grass = Bush.Get())
	{
		Bot.WalkTo(Grass->GetActorLocation()); // stops by itself when it is there
	}
}

// ---------------------------------------------------------------- Lane

float UBotLaneGoal::Score(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	return Priority + FMath::Max(Situation.bLaneBusy ? BusyBonus : 0.f, Situation.WaveFront ? WaveBonus : 0.f);
}

AMinion* UBotLaneGoal::ChooseMinion(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	const bool bScared = Situation.Enemy && Situation.Advantage < ScaredAdvantage;
	const bool bTowerIsBusy = Situation.MinionsTanking >= 2 && !Situation.bTowerShootsMe;

	AMinion* Best = nullptr;
	float BestValue = TNumericLimits<float>::Max();
	for (AMinion* Minion : Situation.EnemyMinions)
	{
		const FVector At = Minion->GetActorLocation();
		if ((!bTowerIsBusy && Bot.IsInEnemyTowerRange(At))
			|| (bScared && FVector::Dist2D(At, Situation.Enemy->GetActorLocation()) < 700.f))
		{
			continue;
		}
		// Nearest first, but one that dies to the next hit is worth a few steps: only the last hit pays gold.
		float Value = FVector::Dist2D(Situation.MyLocation, At);
		if (Minion->GetHealthComponent()->GetHealth() <= Situation.Me->GetAttackDamage())
		{
			Value -= 500.f;
		}
		if (Minion == Situation.Me->GetAttackTarget())
		{
			Value -= 100.f; // don't switch for a few cm
		}
		if (Value < BestValue)
		{
			BestValue = Value;
			Best = Minion;
		}
	}
	return Best;
}

FVector UBotLaneGoal::GetWaitingSpot(const FBotSituation& Situation, const AHeroBotController& Bot) const
{
	FVector Spot = Situation.MyLocation;
	if (!Situation.WaveFront)
	{
		// No wave: in front of its own tower, inside the ring that protects and heals it.
		if (Situation.OwnFront)
		{
			Spot = Situation.OwnFront->GetActorLocation() - Situation.HomeDirection * Situation.OwnFront->GetAttackRange() * 0.6f;
			const FVector Across(-Situation.HomeDirection.Y, Situation.HomeDirection.X, 0.f);
			Spot += Across * (FMath::Fmod(Situation.Now, 4.0) < 2.0 ? PatrolWidth : -PatrolWidth);
		}
	}
	else
	{
		Spot = Situation.WaveFront->GetActorLocation() + Situation.HomeDirection * BehindWave;
	}
	for (int32 Step = 0; Step < 30 && Bot.IsInEnemyTowerRange(Spot, 150.f); ++Step)
	{
		Spot += Situation.HomeDirection * 100.f; // let the minions go in first
	}
	return Spot;
}

void UBotLaneGoal::Run(const FBotSituation& Situation, AHeroBotController& Bot)
{
	// Trade with abilities when the enemy hero is in range, also while farming.
	if (Situation.Enemy)
	{
		Bot.TryCast(Situation, EBotIntent::Fight, Situation.Enemy);
	}
	if (AMinion* Minion = ChooseMinion(Situation, Bot))
	{
		Bot.TryCast(Situation, EBotIntent::Farm, Minion);
		Bot.Attack(Minion);
		return;
	}
	Bot.WalkTo(GetWaitingSpot(Situation, Bot));
}
