#include "Characters/Hero.h"
#include "Alleylock.h"
#include "Audio/SfxSubsystem.h"
#include "Abilities/Ability.h"
#include "Animation/AnimMontage.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Combat/HealthComponent.h"
#include "Combat/Projectile.h"
#include "Combat/StatusComponent.h"
#include "Combat/SwordWave.h"
#include "Core/MobaQuery.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Controller.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Stealth/StealthSubsystem.h"
#include "Structures/Structure.h"
#include "UObject/ConstructorHelpers.h"

AHero::AHero()
{
	// Heroes tick for mana regen and the basic attack loop.
	PrimaryActorTick.bCanEverTick = true;
	BasicAttackProjectileClass = AProjectile::StaticClass();
	SwordWaveClass = ASwordWave::StaticClass();

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// Paragon / mannequin meshes face +Y and have their origin at the feet.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);

	// Camera boom + camera. The control scheme decides angle, distance, etc.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Placeholder shapes so we can prototype before the art is ready.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(GetCapsuleComponent());
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderBody->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.9f));
	if (CylinderMesh.Succeeded())
	{
		PlaceholderBody->SetStaticMesh(CylinderMesh.Object);
	}

	PlaceholderNose = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderNose"));
	PlaceholderNose->SetupAttachment(GetCapsuleComponent());
	PlaceholderNose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderNose->SetRelativeLocation(FVector(45.f, 0.f, 50.f));
	PlaceholderNose->SetRelativeScale3D(FVector(0.3f, 0.2f, 0.2f));
	if (CubeMesh.Succeeded())
	{
		PlaceholderNose->SetStaticMesh(CubeMesh.Object);
	}
}

void AHero::BeginPlay()
{
	Super::BeginPlay();

	RecalculateStats();
	CurrentMana = Stats.MaxMana;
	UpdatePlaceholder();
}

void AHero::SetLevel(int32 NewLevel)
{
	Level = FMath::Clamp(NewLevel, 1, MaxLevel);
	RecalculateStats();
}

void AHero::SetItemStats(const FStatBlock& NewItemStats)
{
	ItemStats = NewItemStats;
	RecalculateStats();
}

void AHero::RecalculateStats()
{
	// Operator overloading in action (see FStatBlock).
	FStatBlock NewStats = BaseStats + GrowthPerLevel * static_cast<float>(Level - 1) + ItemStats;
	NewStats.CooldownReduction = FMath::Clamp(NewStats.CooldownReduction, 0.f, MaxCooldownReduction);
	NewStats.LifeSteal = FMath::Clamp(NewStats.LifeSteal, 0.f, MaxLifeSteal);
	NewStats.DamageBoost = FMath::Max(NewStats.DamageBoost, -0.9f);
	NewStats.MaxHealth = FMath::Max(NewStats.MaxHealth, MinMaxHealth);
	NewStats.MoveSpeed = FMath::Max(NewStats.MoveSpeed, MinMoveSpeed);
	ApplyStats(NewStats);
	CurrentMana = FMath::Min(CurrentMana, Stats.MaxMana);
}

bool AHero::TrySpendMana(float Cost)
{
	if (Cost < 0.f || Cost > CurrentMana)
	{
		return false;
	}
	CurrentMana -= Cost;
	return true;
}

void AHero::RestoreMana(float Amount)
{
	if (Amount > 0.f)
	{
		CurrentMana = FMath::Min(CurrentMana + Amount, Stats.MaxMana);
	}
}

void AHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsAlive())
	{
		return;
	}
	RestoreMana((ManaRegenPerSecond + Stats.ManaRegen) * DeltaSeconds);
	float HealthPerSecond = Stats.HealthRegen; // from items, also in battle
	if (GetTimeSinceLastDamaged() >= OutOfCombatDelay)
	{
		HealthPerSecond += HealthComponent->GetMaxHealth() * OutOfCombatHealPercent / 100.f;
	}
	if (HealthPerSecond > 0.f && HealthComponent->GetHealth() < HealthComponent->GetMaxHealth())
	{
		HealthComponent->Heal(HealthPerSecond * DeltaSeconds);
	}
	UpdateBasicAttack();
}

// ---------------------------------------------------------------- Abilities

int32 AHero::GetSkillPoints() const
{
	int32 RanksLearned = 0;
	for (const UAbility* Ability : Abilities)
	{
		RanksLearned += Ability ? Ability->GetRank() : 0;
	}
	return FMath::Max(0, Level - RanksLearned);
}

bool AHero::TryRankUpAbility(int32 Slot)
{
	UAbility* Ability = GetAbility(Slot);
	return Ability && GetSkillPoints() > 0 && Ability->RankUp(Level);
}

bool AHero::TryActivateAbility(int32 Slot, const FVector& AimTarget)
{
	UAbility* Ability = GetAbility(Slot);
	if (!Ability || !Ability->TryActivate(AimTarget)) // polymorphic call
	{
		return false;
	}

	if (AbilityMontages.IsValidIndex(Slot) && AbilityMontages[Slot])
	{
		PlayAnimMontage(AbilityMontages[Slot]);
	}
	const float CastLock = Ability->GetCastLockDuration(); // polymorphic: dashes lock for the whole dash
	if (CastLock <= 0.f)
	{
		EndAttackLock(); // cast on the move (Blink): a swing just before it doesn't hold the hero either
	}
	StartCastLock(CastLock);
	GiveAwayPosition(/*bAbility=*/true);
	return true;
}

bool AHero::IsCastLocked() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < CastLockEndTime;
}

void AHero::StartCastLock(float Duration)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.f)
	{
		return;
	}
	CastLockEndTime = FMath::Max(CastLockEndTime, World->GetTimeSeconds() + Duration);

	// Stop dead, but keep any move order: path following just waits at speed 0 and carries on after.
	GetCharacterMovement()->StopMovementImmediately();
	RefreshMoveSpeed();

	const float Remaining = static_cast<float>(CastLockEndTime - World->GetTimeSeconds());
	World->GetTimerManager().SetTimer(CastLockTimer, this, &AHero::EndCastLock, Remaining, false);
}

void AHero::EndCastLock()
{
	CastLockEndTime = 0.0;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(CastLockTimer);
	}
	RefreshMoveSpeed();
}

bool AHero::IsAttackLocked() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < AttackLockEndTime;
}

void AHero::StartAttackLock(float MinDuration)
{
	UWorld* World = GetWorld();
	// Stand still at least until the blade lands, but never longer than most of the gap between
	// attacks, or a fast attacker could never walk.
	const float Duration = FMath::Min(FMath::Max(AttackMoveLockDuration, MinDuration),
		0.8f / FMath::Max(0.1f, Stats.AttackSpeed));
	if (!World || Duration <= 0.f)
	{
		return;
	}
	AttackLockEndTime = World->GetTimeSeconds() + Duration;

	// Same as a cast lock: stop dead, keep any move order, carry on once the swing is over.
	GetCharacterMovement()->StopMovementImmediately();
	RefreshMoveSpeed();
	World->GetTimerManager().SetTimer(AttackLockTimer, this, &AHero::EndAttackLock, Duration, false);
}

void AHero::EndAttackLock()
{
	AttackLockEndTime = 0.0;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(AttackLockTimer);
	}
	RefreshMoveSpeed();
}

void AHero::RefreshMoveSpeed()
{
	Super::RefreshMoveSpeed();
	if (IsCastLocked() || IsAttackLocked())
	{
		GetCharacterMovement()->MaxWalkSpeed = 0.f;
	}
}

UAbility* AHero::GetAbility(int32 Slot) const
{
	return Abilities.IsValidIndex(Slot) ? Abilities[Slot].Get() : nullptr;
}

UAnimMontage* AHero::GetAbilityMontage(const UAbility* Ability) const
{
	const int32 Slot = Abilities.IndexOfByKey(Ability);
	return AbilityMontages.IsValidIndex(Slot) ? AbilityMontages[Slot].Get() : nullptr;
}

// ---------------------------------------------------------------- Damage + passives

float AHero::GetLevelAdvantageMultiplier(const AActor* Target) const
{
	const AHero* Enemy = Cast<AHero>(Target);
	if (!Enemy)
	{
		return 1.f;
	}

	const int32 LevelsAhead = Level - Enemy->GetLevel();
	const float Advantage = 1.f + LevelAdvantagePerLevel * FMath::Min(FMath::Abs(LevelsAhead), MaxLevelAdvantage);
	return LevelsAhead >= 0 ? Advantage : 1.f / Advantage;
}

float AHero::DealDamage(AActor* Target, float Amount, EDamageKind Kind)
{
	const float Modified = ModifyOutgoingDamage(Amount, Target, Kind) * GetLevelAdvantageMultiplier(Target) * (1.f + Stats.DamageBoost);
	const float Dealt = Super::DealDamage(Target, Modified, Kind);

	if (Dealt > 0.f)
	{
		if (Stats.LifeSteal > 0.f && !Target->IsA<AStructure>())
		{
			HealthComponent->Heal(Dealt * Stats.LifeSteal); // from items; does nothing once dead
		}

		if (Kind == EDamageKind::BasicAttack)
		{
			// A structure's own location can be far above the part that is hit.
			const bool bStructure = Target->IsA<AStructure>();
			USfxSubsystem::Play(this, bStructure ? StructureHitSound : HitSound, bStructure ? GetActorLocation() : Target->GetActorLocation());
			OnBasicAttackHit(Target, Dealt);
		}
		else if (Kind == EDamageKind::Ability)
		{
			OnAbilityHit(Target, Dealt);
		}
	}
	return Dealt;
}

// ---------------------------------------------------------------- Basic attack

void AHero::GiveAwayPosition(bool bAbility) const
{
	if (UStealthSubsystem* Stealth = GetWorld() ? GetWorld()->GetSubsystem<UStealthSubsystem>() : nullptr)
	{
		Stealth->OnHeroAttacked(*this, bAbility);
	}
}

void AHero::SetAttackTarget(AActor* Target)
{
	if (MobaQuery::CanTarget(this, Target))
	{
		AttackTarget = Target;
		LastChaseTime = -1.0; // start chasing straight away
		bChasingAttackTarget = true;
	}
}

void AHero::ClearAttackTarget()
{
	AttackTarget.Reset();
	bChasingAttackTarget = false;
}

void AHero::UpdateBasicAttack()
{
	AActor* Target = AttackTarget.Get();
	if (!Target)
	{
		return;
	}
	if (!MobaQuery::IsValidEnemy(this, Target))
	{
		ClearAttackTarget(); // it died or vanished
		return;
	}
	if (!MobaQuery::CanTarget(this, Target))
	{
		// It disappeared into tall grass: walk to where it was last seen instead of following it in there.
		if (bChasingAttackTarget && GetController())
		{
			UAIBlueprintHelperLibrary::SimpleMoveToLocation(GetController(), Target->GetActorLocation());
		}
		ClearAttackTarget();
		return;
	}
	if (IsStunned() || IsCastLocked())
	{
		return; // the target is kept: chasing and swinging resume afterwards
	}

	const UWorld* World = GetWorld();
	const double Now = World->GetTimeSeconds();
	AController* MyController = GetController();

	// Distance between the edges of the two units, not their centres.
	const float EdgeDistance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation())
		- GetCapsuleComponent()->GetScaledCapsuleRadius()
		- Target->GetSimpleCollisionRadius();

	// Two thresholds so the hero doesn't stop-start at the range edge: while chasing it closes
	// in a little past the edge; once swinging it keeps going until the target is clearly out.
	const float Reach = bChasingAttackTarget
		? FMath::Max(0.f, Stats.AttackRange - ChaseStopInset)
		: Stats.AttackRange + AttackRangeLeeway;

	if (EdgeDistance > Reach)
	{
		// Out of range: walk toward it, re-pathing a few times a second as it moves.
		bChasingAttackTarget = true;
		if (MyController && Now - LastChaseTime > 0.25)
		{
			// A structure's centre sits in a hole in the nav mesh (its hit box), so a path to it fails:
			// walk to a spot just outside it instead.
			if (const AStructure* Structure = Cast<AStructure>(Target))
			{
				UAIBlueprintHelperLibrary::SimpleMoveToLocation(MyController,
					Structure->GetApproachPoint(GetActorLocation(), GetCapsuleComponent()->GetScaledCapsuleRadius()));
			}
			else
			{
				UAIBlueprintHelperLibrary::SimpleMoveToActor(MyController, Target);
			}
			LastChaseTime = Now;
		}
		return;
	}

	// In range: stop (once, when the chase ends), face it, and swing when the attack timer allows.
	if (bChasingAttackTarget)
	{
		bChasingAttackTarget = false;
		if (MyController)
		{
			MyController->StopMovement();
		}
	}
	SetActorRotation((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation());

	if (Now >= NextAttackTime)
	{
		PerformBasicAttack(Target);
		NextAttackTime = Now + 1.0 / FMath::Max(0.1f, Stats.AttackSpeed);
	}
}

void AHero::PerformBasicAttack(AActor* Target)
{
	UWorld* World = GetWorld();
	if (!World || !Target)
	{
		return;
	}

	GiveAwayPosition(/*bAbility=*/false);
	const float HitDelay = PlayBasicAttackSwing();

	if (!bRangedBasicAttack || !BasicAttackProjectileClass)
	{
		// Melee: the damage and the sword wave wait for the blade to come round.
		StartAttackLock(HitDelay + 0.1f);
		QueueMeleeHit(Target, (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(), HitDelay);
		return;
	}

	// Ranged: the shot leaves the hand RangedReleasePoint of the way through the cast.
	StartAttackLock(HitDelay + 0.1f);
	QueueRangedShot(Target, (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal(), HitDelay);
}

float AHero::PlayBasicAttackSwing()
{
	if (!BasicAttackMontage)
	{
		return 0.f;
	}
	// With an alternate montage set, every other attack plays it instead.
	UAnimMontage* Montage = BasicAttackMontage;
	if (AltBasicAttackMontage && (BasicAttackSwingCount++ % 2) == 1)
	{
		Montage = AltBasicAttackMontage;
	}
	// Real seconds the montage takes at its own speed (RateScale), times how far in the blade lands.
	float PlayLength = Montage->GetPlayLength() / FMath::Max(0.01f, Montage->RateScale);
	const float SpeedUp = bScaleSwingWithAttackSpeed ? FMath::Max(1.f, PlayLength * Stats.AttackSpeed) : 1.f;
	PlayLength /= SpeedUp;
	PlayAnimMontage(Montage, SpeedUp);
	const bool bRangedShot = bRangedBasicAttack && BasicAttackProjectileClass;
	return PlayLength * (bRangedShot ? RangedReleasePoint : MeleeHitPoint);
}

void AHero::QueueRangedShot(AActor* Target, const FVector& Direction, float Delay)
{
	UWorld* World = GetWorld();
	if (World && World->GetTimerManager().IsTimerActive(RangedShotTimer))
	{
		// Attacking faster than the cast: don't lose the previous shot, send it now.
		World->GetTimerManager().ClearTimer(RangedShotTimer);
		ReleaseRangedShot();
	}

	PendingShotTarget = Target;
	bPendingShotHoming = Target != nullptr;
	PendingShotDirection = Direction;

	if (!World || Delay <= 0.f)
	{
		ReleaseRangedShot();
		return;
	}
	World->GetTimerManager().SetTimer(RangedShotTimer, this, &AHero::ReleaseRangedShot, Delay, false);
}

void AHero::ReleaseRangedShot()
{
	AActor* Target = PendingShotTarget.Get();
	PendingShotTarget.Reset();
	if (bPendingShotHoming && Target)
	{
		IDamageable* Damageable = Cast<IDamageable>(Target);
		if (Damageable && Damageable->IsAlive())
		{
			FireBasicAttackProjectile((Target->GetActorLocation() - GetActorLocation()).GetSafeNormal(), Target);
			return;
		}
	}
	// No target, or it died during the cast: the shot still flies where we aimed.
	FireBasicAttackProjectile(PendingShotDirection, nullptr);
}

void AHero::QueueMeleeHit(AActor* Target, const FVector& Direction, float Delay)
{
	PendingHitTarget = Target;
	PendingHitDirection = Direction;

	UWorld* World = GetWorld();
	if (!World || Delay <= SwingSoundLead)
	{
		PlaySwingSound();
	}
	else
	{
		World->GetTimerManager().SetTimer(SwingSoundTimer, this, &AHero::PlaySwingSound, Delay - SwingSoundLead, false);
	}
	if (!World || Delay <= 0.f)
	{
		LandMeleeHit();
		return;
	}
	// A new swing replaces one still winding up (the timer is simply restarted).
	World->GetTimerManager().SetTimer(MeleeHitTimer, this, &AHero::LandMeleeHit, Delay, false);
}

void AHero::PlaySwingSound()
{
	if (CanAct())
	{
		USfxSubsystem::Play(this, SwingSound, GetActorLocation());
	}
}

void AHero::LandMeleeHit()
{
	AActor* Target = PendingHitTarget.Get();
	PendingHitTarget.Reset();

	// Stunned or killed during the wind-up: the swing never lands.
	if (!CanAct())
	{
		return;
	}

	FVector Direction = PendingHitDirection;
	if (Target && MobaQuery::IsValidEnemy(this, Target))
	{
		DealDamage(Target, GetAttackDamage(), EDamageKind::BasicAttack);
		Direction = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (Direction.IsNearlyZero())
		{
			Direction = PendingHitDirection;
		}
	}
	else
	{
		Target = nullptr; // it died or vanished mid-swing: the wave still flies where we aimed
	}
	FireSwordWave(Direction, Target);
}

bool AHero::TryFreeBasicAttack(const FVector& AimTarget)
{
	UWorld* World = GetWorld();
	if (!World || !CanAct() || IsCastLocked() || World->GetTimeSeconds() < NextAttackTime)
	{
		return false;
	}

	FVector Direction = (AimTarget - GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}

	// Swinging at the air replaces any attack order (no chasing someone else afterwards).
	ClearAttackTarget();
	SetActorRotation(Direction.Rotation());
	NextAttackTime = World->GetTimeSeconds() + 1.0 / FMath::Max(0.1f, Stats.AttackSpeed);

	GiveAwayPosition(/*bAbility=*/false);
	const float HitDelay = PlayBasicAttackSwing();

	if (bRangedBasicAttack && BasicAttackProjectileClass)
	{
		StartAttackLock(HitDelay + 0.1f);
		QueueRangedShot(nullptr, Direction, HitDelay); // flies straight, hits the first enemy in its way
	}
	else
	{
		// Melee swing at nobody: the sword wave (released as the blade lands) is what can still hit something.
		StartAttackLock(HitDelay + 0.1f);
		QueueMeleeHit(nullptr, Direction, HitDelay);
	}
	return true;
}

void AHero::FireSwordWave(const FVector& Direction, AActor* AlreadyHit)
{
	UWorld* World = GetWorld();
	if (!World || !bSwordWave || bRangedBasicAttack || !SwordWaveClass || Direction.IsNearlyZero())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASwordWave* Wave = World->SpawnActor<ASwordWave>(SwordWaveClass,
		GetActorLocation() + Direction * GetCapsuleComponent()->GetScaledCapsuleRadius(),
		Direction.Rotation(), SpawnParams);
	if (Wave)
	{
		Wave->SetPassThrough(AlreadyHit);

		FProjectileLaunchParams Params;
		Params.Attacker = this;
		Params.Direction = Direction;
		Params.Speed = SwordWaveSpeed;
		Params.MaxRange = SwordWaveRange;
		Params.Damage = GetAttackDamage(); // same as the swing itself
		Params.Kind = EDamageKind::BasicAttack;
		Wave->Launch(Params);
	}
}

void AHero::FireBasicAttackProjectile(const FVector& Direction, AActor* HomingTarget)
{
	UWorld* World = GetWorld();
	if (!World || !BasicAttackProjectileClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AProjectile* Projectile = World->SpawnActor<AProjectile>(BasicAttackProjectileClass,
		GetActorLocation() + Direction * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 20.f),
		Direction.Rotation(), SpawnParams);
	if (Projectile)
	{
		FProjectileLaunchParams Params;
		Params.Attacker = this;
		Params.Direction = Direction;
		Params.Speed = BasicAttackProjectileSpeed;
		Params.Damage = GetAttackDamage();
		Params.Kind = EDamageKind::BasicAttack;
		Params.HomingTarget = HomingTarget;
		Params.MaxRange = Stats.AttackRange + FreeShotExtraRange; // only matters without a homing target
		USfxSubsystem::Play(this, SwingSound, Projectile->GetActorLocation());
		Projectile->Launch(Params);
	}
}

// ---------------------------------------------------------------- Death + respawn

void AHero::HandleDeath(AActor* Killer)
{
	Super::HandleDeath(Killer);

	USfxSubsystem::Play(this, ESfx::HeroDeath, GetActorLocation());
	for (UAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Ability->OnOwnerDied();
		}
	}

	ClearAttackTarget();
	GetWorldTimerManager().ClearTimer(RangedShotTimer); // a shot still in the hand is never fired

	// With a death animation the body stays down until respawn; without one it just vanishes.
	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}
	else
	{
		SetActorHiddenInGame(true);
	}
}

void AHero::Respawn(const FVector& Location, const FRotator& Rotation)
{
	StatusComponent->ClearAll();
	ClearAttackTarget();
	CastLockEndTime = 0.0;
	GetWorldTimerManager().ClearTimer(CastLockTimer);
	SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::ResetPhysics);

	HealthComponent->Revive();
	CurrentMana = Stats.MaxMana;

	StopAnimMontage();
	SetActorHiddenInGame(false);
	USfxSubsystem::Play(this, ESfx::Respawn, Location);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	RefreshMoveSpeed();
}

void AHero::OnTeamChanged()
{
	UpdatePlaceholder();
}

void AHero::UpdatePlaceholder()
{
	// Hide the placeholder once a real skeletal mesh has been assigned in the Blueprint.
	const bool bHasRealMesh = GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr;
	PlaceholderBody->SetVisibility(!bHasRealMesh);
	PlaceholderNose->SetVisibility(!bHasRealMesh);
	if (bHasRealMesh)
	{
		return;
	}

	if (!PlaceholderMaterial)
	{
		PlaceholderMaterial = PlaceholderBody->CreateDynamicMaterialInstance(0);
	}
	if (!PlaceholderMaterial)
	{
		return;
	}

	FLinearColor Colour = FLinearColor::Gray;
	switch (GetTeam())
	{
	case ETeam::Blue: Colour = FLinearColor(0.05f, 0.25f, 1.f); break;
	case ETeam::Red:  Colour = FLinearColor(1.f, 0.1f, 0.05f);  break;
	default: break;
	}

	// We don't rely on the engine material's colour parameter having a particular
	// name: set every colour (vector) parameter it has.
	TArray<FMaterialParameterInfo> VectorParams;
	TArray<FGuid> ParamIds;
	PlaceholderMaterial->GetAllVectorParameterInfo(VectorParams, ParamIds);
	for (const FMaterialParameterInfo& Param : VectorParams)
	{
		PlaceholderMaterial->SetVectorParameterValue(Param.Name, Colour);
	}
	if (VectorParams.Num() == 0)
	{
		UE_LOG(LogAlleylock, Warning, TEXT("%s: placeholder material has no colour parameter, team colour not shown."), *GetName());
	}
}
