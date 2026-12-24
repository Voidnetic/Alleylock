#include "Structures/Structure.h"
#include "Audio/SfxSubsystem.h"
#include "Alleylock.h"
#include "Combat/HealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Game/MobaGameMode.h"
#include "Characters/MobaCharacter.h"
#include "Characters/Hero.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Player/MobaPlayerState.h"
#include "Core/MobaQuery.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Navigation/DangerArea.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "VFX/TowerLaser.h"

AStructure::AStructure()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	// The model itself has no collision, so it never blocks mouse clicks; Blocker does the real work.
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Mesh);
	Blocker->SetUsingAbsoluteLocation(true); // placed in PlaceBlocker, not scaled with the mesh
	Blocker->SetUsingAbsoluteScale(true);
	// WorldDynamic so projectiles overlap it (they stop at WorldStatic walls), and it blocks pawns.
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Blocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore); // cursor-to-floor traces pass through
	Blocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocker->SetCanEverAffectNavigation(true);
	Blocker->SetHiddenInGame(true);

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	DangerArea = CreateDefaultSubobject<UDangerAreaComponent>(TEXT("DangerArea"));

	HealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
	HealthText->SetupAttachment(Mesh);
	HealthText->SetHorizontalAlignment(EHTA_Center);
	HealthText->SetVerticalAlignment(EVRTA_TextCenter);
	HealthText->SetWorldSize(80.f);
	HealthText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthText->SetUsingAbsoluteLocation(true);
	HealthText->SetUsingAbsoluteScale(true);
	HealthText->SetUsingAbsoluteRotation(true);
	HealthText->SetWorldRotation(FRotator(60.f, 180.f, 0.f)); // tilted up toward the top-down camera

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LaserMat(TEXT("/Game/Structures/VFX/M_TowerLaser.M_TowerLaser"));
	if (LaserMat.Succeeded())
	{
		LaserMaterial = LaserMat.Object;
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	FriendlyOrb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FriendlyOrb"));
	EnemyOrb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyOrb"));
	for (UStaticMeshComponent* Orb : { FriendlyOrb.Get(), EnemyOrb.Get() })
	{
		Orb->SetupAttachment(Mesh);
		Orb->SetUsingAbsoluteLocation(true); // placed in PlaceOrbs, not scaled with the mesh
		Orb->SetUsingAbsoluteScale(true);
		Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Orb->SetCanEverAffectNavigation(false);
		Orb->SetCastShadow(false);
		if (Sphere.Succeeded())
		{
			Orb->SetStaticMesh(Sphere.Object);
		}
	}

	// Range rings: the engine's flat 100 cm plane, laid on the floor and scaled to the range.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RingMat(TEXT("/Game/Structures/VFX/M_TowerRange.M_TowerRange"));
	if (RingMat.Succeeded())
	{
		RangeRingMaterial = RingMat.Object;
	}
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> HealFX(TEXT("/Game/Structures/VFX/NS_TowerHeal.NS_TowerHeal"));
	if (HealFX.Succeeded())
	{
		HealEffect = HealFX.Object;
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HealthMat(TEXT("/Game/Structures/VFX/M_TowerHealthRing.M_TowerHealthRing"));
	if (HealthMat.Succeeded())
	{
		HealthRingMaterial = HealthMat.Object;
	}
	FriendlyRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FriendlyRing"));
	EnemyRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyRing"));
	// Health rings use the same plane and size; the material only draws the band just inside the range ring.
	FriendlyHealthRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FriendlyHealthRing"));
	EnemyHealthRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyHealthRing"));
	for (UStaticMeshComponent* Ring : { FriendlyRing.Get(), EnemyRing.Get(), FriendlyHealthRing.Get(), EnemyHealthRing.Get() })
	{
		Ring->SetupAttachment(Mesh);
		Ring->SetUsingAbsoluteLocation(true); // placed in PlaceRings, not moved or scaled with the mesh
		Ring->SetUsingAbsoluteRotation(true);
		Ring->SetUsingAbsoluteScale(true);
		Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ring->SetCanEverAffectNavigation(false);
		Ring->SetCastShadow(false);
		if (Plane.Succeeded())
		{
			Ring->SetStaticMesh(Plane.Object);
		}
	}
}

void AStructure::BeginPlay()
{
	Super::BeginPlay();

	// Let the camera fade find the model when it hides a hero. It ignores every channel, so clicks,
	// movement and projectiles still only meet Blocker.
	Mesh->SetCollisionObjectType(ModelTraceChannel);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	HealthComponent->SetMaxHealth(MaxHealth, /*bKeepRatio=*/true); // starts full
	HealthComponent->OnDeath.AddDynamic(this, &AStructure::OnHealthDepleted);
	HealthComponent->OnHealthChanged.AddDynamic(this, &AStructure::OnHealthChanged);

	PlaceBlocker(); // again now the whole level is loaded (the floor may not have been when the actor was constructed)
	PlaceHealthText();
	HealthText->SetVisibility(bShowHealthText);
	UpdateHealthText();

	PlaceRings();
	SetRingLit(false);
	PlaceHealthRings();
	UpdateHealthRings();
	PlaceOrbs();
	FriendlyOrb->SetVisibility(bCanAttack);
	EnemyOrb->SetVisibility(bCanAttack);
	if (bCanAttack)
	{
		DangerArea->Mark(Team == ETeam::Blue ? UNavArea_BlueTower::StaticClass() : UNavArea_RedTower::StaticClass(), AttackRange, FloorZ);
		bOrbLit = false;
		SetOrbGlow(OrbIdleGlow);
		GetWorldTimerManager().SetTimer(AttackTimer, this, &AStructure::TryAttack, AttackInterval, /*bLoop=*/true);
		GetWorldTimerManager().SetTimer(OrbTimer, this, &AStructure::UpdateOrbs, OrbUpdateInterval, /*bLoop=*/true);
	}
	if (bHealsAllies)
	{
		GetWorldTimerManager().SetTimer(HealTimer, this, &AStructure::HealAllies, HealInterval, /*bLoop=*/true);
	}
}

void AStructure::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ATowerLaser::ClearPerViewer(GetWorld(), FriendlyOrb, EnemyOrb);
	ATowerLaser::ClearPerViewer(GetWorld(), FriendlyRing, EnemyRing);
	ATowerLaser::ClearPerViewer(GetWorld(), FriendlyHealthRing, EnemyHealthRing);
	TArray<TWeakObjectPtr<AHero>> Healed;
	HealEffects.GetKeys(Healed);
	for (const TWeakObjectPtr<AHero>& Hero : Healed)
	{
		SetHealEffect(Hero.Get(), false);
	}
	HealEffects.Empty();
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------- Orb

FVector AStructure::GetLaserStart() const
{
	// Top of the model as placed (its bounds in the world), so it works for any mesh, scale or floating height.
	const float ModelTopZ = Mesh->GetStaticMesh() ? Mesh->CalcBounds(Mesh->GetComponentTransform()).GetBox().Max.Z : FloorZ + 500.f;
	return FVector(GetActorLocation().X, GetActorLocation().Y, ModelTopZ + OrbHeightAboveModel);
}

void AStructure::PlaceOrbs()
{
	for (UStaticMeshComponent* Orb : { FriendlyOrb.Get(), EnemyOrb.Get() })
	{
		Orb->SetWorldLocation(GetLaserStart());
		Orb->SetWorldScale3D(FVector(OrbSize / 100.f)); // the engine sphere is 100 cm across
	}
}

void AStructure::SetOrbGlow(float Glow)
{
	if (!LaserMaterial)
	{
		return;
	}
	const TPair<UStaticMeshComponent*, FLinearColor> Orbs[] = { { FriendlyOrb.Get(), FriendlyLaserColour }, { EnemyOrb.Get(), EnemyLaserColour } };
	for (const TPair<UStaticMeshComponent*, FLinearColor>& Orb : Orbs)
	{
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Orb.Key->GetMaterial(0));
		if (!Material)
		{
			Material = Orb.Key->CreateDynamicMaterialInstance(0, LaserMaterial);
		}
		Material->SetVectorParameterValue(TEXT("Colour"), Orb.Value);
		Material->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
}

void AStructure::UpdateOrbs()
{
	// Players and their heroes can appear after the towers start, so this is redone each time.
	ATowerLaser::ShowPerViewer(GetWorld(), Team, FriendlyOrb, EnemyOrb);
	ATowerLaser::ShowPerViewer(GetWorld(), Team, FriendlyRing, EnemyRing);
	UpdateHealthRings();

	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const bool bPlaying = !GameMode || GameMode->IsMatchInProgress();
	const bool bShouldLight = IsAlive() && bPlaying && ChooseTarget() != nullptr;
	if (bShouldLight != bOrbLit)
	{
		bOrbLit = bShouldLight;
		SetOrbGlow(bOrbLit ? OrbActiveGlow : OrbIdleGlow);
		SetRingLit(bOrbLit);
	}
}

// ---------------------------------------------------------------- Range ring

void AStructure::PlaceRings()
{
	const bool bShow = bCanAttack && bShowRangeRing;
	const FVector Centre(GetActorLocation().X, GetActorLocation().Y, FloorZ + 3.f); // just above the floor, so it doesn't flicker
	for (UStaticMeshComponent* Ring : { FriendlyRing.Get(), EnemyRing.Get() })
	{
		Ring->SetWorldLocation(Centre);
		Ring->SetWorldRotation(FRotator::ZeroRotator);
		Ring->SetWorldScale3D(FVector(AttackRange * 2.f / 100.f, AttackRange * 2.f / 100.f, 1.f)); // the plane is 100 cm across
		Ring->SetVisibility(bShow);
	}
}

void AStructure::SetRingLit(bool bLit)
{
	if (!RangeRingMaterial)
	{
		return;
	}
	const float RingDiameter = FMath::Max(1.f, AttackRange * 2.f);
	const TPair<UStaticMeshComponent*, FLinearColor> Rings[] = { { FriendlyRing.Get(), FriendlyLaserColour }, { EnemyRing.Get(), EnemyLaserColour } };
	for (const TPair<UStaticMeshComponent*, FLinearColor>& Ring : Rings)
	{
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Ring.Key->GetMaterial(0));
		if (!Material)
		{
			Material = Ring.Key->CreateDynamicMaterialInstance(0, RangeRingMaterial);
		}
		Material->SetVectorParameterValue(TEXT("Colour"), Ring.Value);
		Material->SetScalarParameterValue(TEXT("Alpha"), bLit ? RangeRingActiveAlpha : RangeRingIdleAlpha);
		// The material's width is a share of the ring's radius; convert from cm.
		Material->SetScalarParameterValue(TEXT("RingWidth"), RangeRingWidth * 2.f / RingDiameter);
	}
}

// ---------------------------------------------------------------- Health ring

void AStructure::PlaceHealthRings()
{
	// Same centre and size as the range rings (a hair higher so the two never fight over the same pixels).
	const FVector Centre(GetActorLocation().X, GetActorLocation().Y, FloorZ + 4.f);
	for (UStaticMeshComponent* Ring : { FriendlyHealthRing.Get(), EnemyHealthRing.Get() })
	{
		Ring->SetWorldLocation(Centre);
		Ring->SetWorldRotation(FRotator::ZeroRotator);
		Ring->SetWorldScale3D(FVector(AttackRange * 2.f / 100.f, AttackRange * 2.f / 100.f, 1.f)); // the plane is 100 cm across
	}
}

void AStructure::UpdateHealthRings()
{
	if (!FriendlyHealthRing || !EnemyHealthRing)
	{
		return;
	}

	// In the editor (not playing) show one full ring so it's easy to see where it sits.
	const bool bPlaying = GetWorld() && GetWorld()->IsGameWorld();
	const bool bShow = bShowHealthRing && HealthRingMaterial && AttackRange > 0.f && (bPlaying ? IsActive() : true);
	const float MaxHP = HealthComponent ? HealthComponent->GetMaxHealth() : 0.f;
	const float Fraction = !bPlaying ? 1.f : MaxHP > 0.f ? FMath::Clamp(HealthComponent->GetHealth() / MaxHP, 0.f, 1.f) : 0.f;

	if (bPlaying)
	{
		ATowerLaser::ShowPerViewer(GetWorld(), Team, FriendlyHealthRing, EnemyHealthRing);
	}
	FriendlyHealthRing->SetVisibility(bShow);
	EnemyHealthRing->SetVisibility(bShow && bPlaying);
	if (!bShow)
	{
		return;
	}

	// The material's radii are shares of the plane's radius (= AttackRange). The range ring's line
	// reaches 2 x RangeRingWidth in from the rim, so the health band starts just inside that.
	const float Radius = AttackRange;
	const float Outer = FMath::Clamp((Radius - 2.f * RangeRingWidth - HealthRingGap) / Radius, 0.f, 1.f);
	const float Inner = FMath::Clamp(Outer - HealthRingThickness / Radius, 0.f, Outer);

	const TPair<UStaticMeshComponent*, FLinearColor> Rings[] = { { FriendlyHealthRing.Get(), FriendlyHealthColour }, { EnemyHealthRing.Get(), EnemyHealthColour } };
	for (const TPair<UStaticMeshComponent*, FLinearColor>& Ring : Rings)
	{
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Ring.Key->GetMaterial(0));
		if (!Material)
		{
			Material = Ring.Key->CreateDynamicMaterialInstance(0, HealthRingMaterial);
		}
		Material->SetVectorParameterValue(TEXT("Colour"), Ring.Value);
		Material->SetScalarParameterValue(TEXT("Health"), Fraction);
		Material->SetScalarParameterValue(TEXT("Inner"), Inner);
		Material->SetScalarParameterValue(TEXT("Outer"), Outer);
		Material->SetScalarParameterValue(TEXT("EmptyAlpha"), HealthRingEmptyAlpha);
		Material->SetScalarParameterValue(TEXT("Alpha"), 1.f);
	}
}

// ---------------------------------------------------------------- Healing

bool AStructure::IsInsideRangeRing(const AActor* Actor) const
{
	return Actor && FVector::DistSquared2D(GetActorLocation(), Actor->GetActorLocation()) <= FMath::Square(AttackRange);
}

bool AStructure::ShouldHeal(const AHero* Hero) const
{
	if (!Hero || Hero->IsHidden() || !Hero->IsAlive() || Hero->GetTeam() != Team)
	{
		return false;
	}
	const UHealthComponent* HeroHealth = Hero->GetHealthComponent();
	if (!HeroHealth || HeroHealth->GetHealth() >= HeroHealth->GetMaxHealth())
	{
		return false; // full health: nothing to heal, so no effect either
	}

	const float MyDistSq = FVector::DistSquared2D(GetActorLocation(), Hero->GetActorLocation());
	if (MyDistSq > FMath::Square(AttackRange))
	{
		return false;
	}

	// Where two friendly rings overlap, only the nearer structure heals, so healing never stacks.
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		const AStructure* Other = *It;
		if (Other == this || Other->Team != Team || !Other->IsAlive() || !Other->bHealsAllies)
		{
			continue;
		}
		const float OtherDistSq = FVector::DistSquared2D(Other->GetActorLocation(), Hero->GetActorLocation());
		if (OtherDistSq <= FMath::Square(Other->AttackRange) && OtherDistSq < MyDistSq)
		{
			return false;
		}
	}
	return true;
}

void AStructure::HealAllies()
{
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	const bool bPlaying = IsAlive() && (!GameMode || GameMode->IsMatchInProgress());

	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		AHero* Hero = *It;
		const bool bHeal = bPlaying && ShouldHeal(Hero);
		if (bHeal)
		{
			UHealthComponent* HeroHealth = Hero->GetHealthComponent();
			HeroHealth->Heal(HeroHealth->GetMaxHealth() * HealPercentPerSecond / 100.f * HealInterval);
		}
		SetHealEffect(Hero, bHeal);
	}

	// Forget heroes that no longer exist.
	for (auto Entry = HealEffects.CreateIterator(); Entry; ++Entry)
	{
		if (!Entry.Key().IsValid())
		{
			Entry.RemoveCurrent();
		}
	}
}

void AStructure::SetHealEffect(AHero* Hero, bool bOn)
{
	if (!Hero)
	{
		return;
	}
	TWeakObjectPtr<UNiagaraComponent>* Existing = HealEffects.Find(Hero);
	if (bOn)
	{
		if (!HealEffect || (Existing && Existing->IsValid() && (*Existing)->IsActive()))
		{
			return; // already playing
		}
		// Attached at the capsule centre, so the plus signs rise around the hero's body and follow them.
		UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAttached(HealEffect, Hero->GetRootComponent(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, /*bAutoDestroy=*/true);
		HealEffects.Add(Hero, Effect);
		USfxSubsystem::Play(this, ESfx::Heal, Hero->GetActorLocation());
	}
	else if (Existing)
	{
		if (UNiagaraComponent* Effect = Existing->Get())
		{
			Effect->Deactivate(); // stops new plus signs; the ones in the air finish, then it removes itself
		}
		HealEffects.Remove(Hero);
	}
}

// ---------------------------------------------------------------- Attack

void AStructure::TryAttack()
{
	if (!IsAlive())
	{
		return;
	}

	// Only while the match is being played (not in hero select or after the win).
	const AMobaGameMode* GameMode = GetWorld()->GetAuthGameMode<AMobaGameMode>();
	if (GameMode && !GameMode->IsMatchInProgress())
	{
		CurrentTarget.Reset();
		return;
	}

	AActor* Target = ChooseTarget();
	IDamageable* Damageable = Cast<IDamageable>(Target);
	if (!Damageable)
	{
		return;
	}

	ATowerLaser::Spawn(GetWorld(), Team, GetLaserStart(), Target, LaserMaterial, FriendlyLaserColour, EnemyLaserColour, LaserDuration, LaserThickness);

	// At the target: the laser gets there at once, and the orb is far above everyone's ears.
	USfxSubsystem::Play(this, ShotSound, Target->GetActorLocation());
	Damageable->ReceiveDamage(Target->IsA<AHero>() ? HeroAttackDamage : AttackDamage, this);
}

bool AStructure::IsValidTarget(const AActor* Candidate) const
{
	// Heroes and minions only (both are AMobaCharacter); never other structures.
	return Candidate && Candidate->IsA<AMobaCharacter>() && MobaQuery::CanTarget(this, Candidate)
		&& FVector::DistSquared2D(GetActorLocation(), Candidate->GetActorLocation()) <= FMath::Square(AttackRange);
}

AActor* AStructure::ChooseTarget()
{
	if (!IsValidTarget(CurrentTarget.Get()))
	{
		CurrentTarget = MobaQuery::FindNearestEnemy<AMobaCharacter>(this, GetActorLocation(), AttackRange);
	}
	return CurrentTarget.Get();
}

void AStructure::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PlaceBlocker();
	PlaceOrbs();
	FriendlyOrb->SetVisibility(bCanAttack);
	EnemyOrb->SetVisibility(bCanAttack);
	SetOrbGlow(OrbActiveGlow); // lit in the editor so it's easy to see where the laser starts
	PlaceRings();
	SetRingLit(true);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		EnemyRing->SetVisibility(false); // in the editor show one ring, not both on top of each other
	}
	PlaceHealthRings();
	UpdateHealthRings();
	PlaceHealthText();
	UpdateHealthText();
}

void AStructure::PlaceBlocker()
{
	// Footprint from the mesh's own box, scaled like the mesh (in the actor's local axes).
	FVector HalfSize(100.f, 100.f, 0.f);
	FVector CentreOffset = FVector::ZeroVector;
	if (BaseFootprintSize.X > 0.f && BaseFootprintSize.Y > 0.f)
	{
		// Only the part that stands on the floor, so nothing is blocked under a wide top.
		HalfSize = FVector(BaseFootprintSize * 0.5f, 0.f) * Mesh->GetComponentScale().GetAbs();
		CentreOffset = Mesh->GetComponentTransform().TransformVector(FVector(BaseFootprintCentre, 0.f));
		CentreOffset.Z = 0.f;
	}
	else if (const UStaticMesh* StaticMesh = Mesh->GetStaticMesh())
	{
		HalfSize = StaticMesh->GetBoundingBox().GetExtent() * Mesh->GetComponentScale().GetAbs();
	}
	HalfSize.X = FMath::Max(10.f, HalfSize.X + BlockerPadding);
	HalfSize.Y = FMath::Max(10.f, HalfSize.Y + BlockerPadding);
	HalfSize.Z = BlockerHeight * 0.5f;
	Blocker->SetBoxExtent(HalfSize);

	// Stand it on the floor under the actor.
	FloorZ = GetActorLocation().Z;
	if (const UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(StructureFloor), false, this);
		const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 50.f);
		const FVector End = GetActorLocation() - FVector(0.f, 0.f, 5000.f);
		if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) // Blocker ignores Visibility, so it never finds itself
		{
			FloorZ = Hit.ImpactPoint.Z;
		}
	}
	FVector Location = GetActorLocation() + CentreOffset;
	Location.Z = FloorZ + HalfSize.Z;
	Blocker->SetWorldLocation(Location);
}

FVector AStructure::GetApproachPoint(const FVector& From, float WalkerRadius) const
{
	// Just outside the footprint, on the side facing From.
	const FVector Centre = GetActorLocation();
	FVector Away = From - Centre;
	Away.Z = 0.f;
	Away = Away.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	FVector Point = Centre + Away * (GetSimpleCollisionRadius() + WalkerRadius + ApproachPadding);
	Point.Z = FloorZ;

	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation OnNavMesh;
	if (NavSystem && NavSystem->ProjectPointToNavigation(Point, OnNavMesh, ApproachSearchExtent))
	{
		return OnNavMesh.Location;
	}
	return Point;
}

void AStructure::GetSimpleCollisionCylinder(float& CollisionRadius, float& CollisionHalfHeight) const
{
	// Heroes measure attack range to this radius, so use the footprint (average of its two half-widths).
	// They measure from the actor's origin, so an off-centre box adds its offset: melee reaches it from every side.
	const FVector Extent = Blocker->GetUnscaledBoxExtent();
	CollisionRadius = (Extent.X + Extent.Y) * 0.5f + FVector::Dist2D(Blocker->GetComponentLocation(), GetActorLocation());
	CollisionHalfHeight = Extent.Z;
}

void AStructure::PlaceHealthText()
{
	HealthText->SetWorldLocation(GetActorLocation() + FVector(0.f, 0.f, HealthTextHeight));
	HealthText->SetVisibility(bShowHealthText);
}

float AStructure::ReceiveDamage(float Amount, AActor* Attacker)
{
	if (!IsAlive() || Amount <= 0.f)
	{
		return 0.f;
	}

	// Only the opposing team can hurt a structure (this also blocks neutral attackers).
	if (!IDamageable::AreEnemies(Attacker, this))
	{
		return 0.f;
	}

	// Structures behind the front one are invulnerable.
	if (!IsActive())
	{
		return 0.f;
	}

	const float Damage = Amount * 100.f / (100.f + FMath::Max(0.f, Armor));
	return HealthComponent->ApplyDamage(Damage, Attacker);
}

bool AStructure::IsAlive() const
{
	return HealthComponent && !HealthComponent->IsDead();
}

bool AStructure::IsActive() const
{
	if (!IsAlive())
	{
		return false;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector Centre = GetLaneCentre();
	const float MyDistSq = FVector::DistSquared2D(Centre, GetActorLocation());

	for (TActorIterator<AStructure> It(World); It; ++It)
	{
		const AStructure* Other = *It;
		if (Other != this && Other->Team == Team && Other->IsAlive()
			&& FVector::DistSquared2D(Centre, Other->GetActorLocation()) < MyDistSq)
		{
			return false; // a teammate structure stands in front of this one
		}
	}
	return true;
}

AStructure* AStructure::FindActiveStructure(const UWorld* World, ETeam ForTeam)
{
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AStructure> It(World); It; ++It)
	{
		if (It->Team == ForTeam && It->IsActive())
		{
			return *It;
		}
	}
	return nullptr;
}

FVector AStructure::GetLaneCentre() const
{
	if (const UWorld* World = GetWorld())
	{
		if (const AMobaGameMode* GameMode = World->GetAuthGameMode<AMobaGameMode>())
		{
			FVector BlueBase, RedBase;
			if (GameMode->GetBaseLocation(ETeam::Blue, BlueBase) && GameMode->GetBaseLocation(ETeam::Red, RedBase))
			{
				return (BlueBase + RedBase) * 0.5f;
			}
		}
	}
	return FVector::ZeroVector;
}

void AStructure::OnHealthDepleted(AActor* Killer)
{
	HandleDestroyed(Killer);
	RefreshAllStructures();
}

void AStructure::OnHealthChanged(float NewHealth, float NewMaxHealth)
{
	UpdateHealthText();
	UpdateHealthRings();
}

void AStructure::HandleDestroyed(AActor* Killer)
{
	UE_LOG(LogAlleylock, Log, TEXT("%s (%s) was destroyed by %s"), *GetName(), *UEnum::GetValueAsString(Team), *GetNameSafe(Killer));

	USfxSubsystem::Play(this, DestroyedSound, GetActorLocation());

	// Hidden actors are skipped by MobaQuery, so heroes stop targeting it straight away.
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	GetWorldTimerManager().ClearTimer(AttackTimer); // destroyed towers stop shooting
	GetWorldTimerManager().ClearTimer(OrbTimer);
	CurrentTarget.Reset();
	DangerArea->Clear();

	// A destroyed structure stops healing; a nearer living one takes over on its next tick.
	GetWorldTimerManager().ClearTimer(HealTimer);
	TArray<TWeakObjectPtr<AHero>> Healed;
	HealEffects.GetKeys(Healed);
	for (const TWeakObjectPtr<AHero>& Hero : Healed)
	{
		SetHealEffect(Hero.Get(), false);
	}
	HealEffects.Empty();

	GiveXPBounty();
	OnStructureDestroyed.Broadcast(this);
}

void AStructure::GiveXPBounty() const
{
	if (XPBountyLevels <= 0.f)
	{
		return;
	}

	const ETeam WinningTeam = GetOpposingTeam(Team);
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		AMobaPlayerState* HeroState = It->GetTeam() == WinningTeam ? It->GetPlayerState<AMobaPlayerState>() : nullptr;
		if (!HeroState || HeroState->GetHeroLevel() >= AHero::MaxLevel)
		{
			continue;
		}

		// Where the hero is now, in levels (4.5 = halfway from level 4 to 5), and where the bounty takes it.
		const float Progress = HeroState->GetHeroLevel() + HeroState->GetXPIntoLevel() / HeroState->GetXPNeededForNextLevel();
		const float Target = FMath::Min(Progress + XPBountyLevels, static_cast<float>(AHero::MaxLevel));

		// Back to XP points: each level costs more than the last, so go through the level table.
		const int32 TargetLevel = FMath::FloorToInt32(Target);
		const float TargetXP = FMath::Lerp(AMobaPlayerState::GetTotalXPForLevel(TargetLevel),
			AMobaPlayerState::GetTotalXPForLevel(TargetLevel + 1), Target - TargetLevel);
		const float XP = TargetXP - HeroState->GetTotalXP();
		HeroState->AddExperience(XP);
		UE_LOG(LogAlleylock, Log, TEXT("%s gets %.0f XP for %s: level %.2f -> %.2f"), *It->GetName(), XP, *GetName(), Progress, Target);
	}
}

void AStructure::UpdateHealthText()
{
	if (!HealthText)
	{
		return;
	}

	// In the editor (not playing) just show the starting health.
	const bool bPlaying = GetWorld() && GetWorld()->IsGameWorld();
	const bool bActive = bPlaying ? IsActive() : true;
	const float Current = bPlaying ? HealthComponent->GetHealth() : MaxHealth;
	const float Max = bPlaying ? HealthComponent->GetMaxHealth() : MaxHealth;
	HealthText->SetText(FText::FromString(FString::Printf(TEXT("%.0f / %.0f%s"),
		Current, Max, bActive ? TEXT("") : TEXT("  (invulnerable)"))));

	FColor Colour = Team == ETeam::Blue ? FColor(80, 150, 255) : Team == ETeam::Red ? FColor(255, 80, 80) : FColor::White;
	if (!bActive)
	{
		Colour = FColor(140, 140, 140);
	}
	HealthText->SetTextRenderColor(Colour);
}

void AStructure::RefreshAllStructures() const
{
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		It->UpdateHealthText();
		It->UpdateHealthRings(); // the next structure in line becomes active and shows its ring
	}
}
