#include "Abilities/ThunderstormAbility.h"
#include "Audio/SfxSubsystem.h"
#include "Characters/Hero.h"
#include "Core/MobaQuery.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "VFX/AimPreviewSubsystem.h"
#include "VFX/UltimateBlackoutSubsystem.h"

UThunderstormAbility::UThunderstormAbility()
{
	// The small bolts use the struct's own defaults; the grand one is bigger in every way.
	GrandBoltLook.Height = 2600.f;
	GrandBoltLook.CoreRadius = 15.f;
	GrandBoltLook.Jaggedness = 0.07f;
	GrandBoltLook.Branches = 10;
	GrandBoltLook.SideStrands = 3;
	GrandBoltLook.GroundArcs = 14;
	GrandBoltLook.Flashes = 5;
	GrandBoltLook.FlashTime = 0.08f;
	GrandBoltLook.FadeTime = 0.35f;
	GrandBoltLook.LightIntensity = 250.f;
}

bool UThunderstormAbility::Activate(const FVector& AimTarget)
{
	// The grand bolt with its warning and delay is the ordinary area ability.
	if (!Super::Activate(AimTarget))
	{
		return false;
	}

	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (RingBolts <= 0 || !Hero || !World)
	{
		return true;
	}

	RingCentre = Hero->GetActorLocation();
	RingForward = GetAimDirection(AimTarget);
	RingBoltsDone = 0;
	World->GetTimerManager().SetTimer(RingTimer, this, &UThunderstormAbility::StrikeNextRingBolt, RingInterval, true, RingStartDelay);

	if (UAimPreviewSubsystem* Preview = World->GetSubsystem<UAimPreviewSubsystem>())
	{
		for (int32 Index = 0; Index < RingBolts; ++Index)
		{
			FAbilityAimPreview Spot;
			Spot.TargetStyle = EAimTargetStyle::Area;
			Spot.TargetCentre = GetRingPoint(Index);
			Spot.TargetRadius = RingBoltRadius;
			Preview->ShowWarning(*Hero, *this, Spot, RingStartDelay + RingInterval * Index);
		}
	}
	return true;
}

void UThunderstormAbility::StrikeNextRingBolt()
{
	AHero* Hero = GetOwnerHero();
	UWorld* World = GetWorld();
	if (!Hero || !World)
	{
		return;
	}

	const FVector Point = GetRingPoint(RingBoltsDone);
	++RingBoltsDone;
	if (RingBoltsDone >= RingBolts)
	{
		World->GetTimerManager().ClearTimer(RingTimer);
	}

	const float Damage = CalculateDamage() * RingDamageShare;
	if (Damage > 0.f)
	{
		for (AActor* Enemy : MobaQuery::FindEnemiesInRadius<AActor>(Hero, Point, RingBoltRadius))
		{
			Hero->DealDamage(Enemy, Damage, EDamageKind::Ability);
		}
	}

	SpawnBolt(Point, RingBoltLook, RingBoltRadius);
	USfxSubsystem::Play(Hero, StepSound, Point);
	ShakeCamera(RingShake, 0.12f);
}

void UThunderstormAbility::PlayHitEffects(const FVector& Center)
{
	SpawnBolt(Center, GrandBoltLook, Radius);
	ShakeCamera(GrandShake, 0.5f);
	SpawnImpactEffect(Center, Radius); // an extra Niagara effect, if one is set
}

FVector UThunderstormAbility::GetRingPoint(int32 Index) const
{
	// Half a step off the aim direction, so no small bolt stands in line with the grand one.
	const float Angle = 360.f * (Index + 0.5f) / FMath::Max(1, RingBolts);
	return RingCentre + RingForward.RotateAngleAxis(Angle, FVector::UpVector) * RingRadius;
}

void UThunderstormAbility::SpawnBolt(const FVector& Location, FLightningStrikeSettings Look, float GroundRadius) const
{
	Look.GroundRadius = GroundRadius;
	ALightningStrike::Spawn(GetWorld(), FindGround(Location), Look, EffectColour);
}

void UThunderstormAbility::ShakeCamera(float Strength, float Seconds) const
{
	const AHero* Hero = GetOwnerHero();
	const UWorld* World = GetWorld();
	if (UUltimateBlackoutSubsystem* Blackout = Hero && World ? World->GetSubsystem<UUltimateBlackoutSubsystem>() : nullptr)
	{
		Blackout->ShakeCamera(*Hero, Strength, Seconds);
	}
}
