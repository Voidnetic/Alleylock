#include "VFX/EnemyHealthArcSubsystem.h"
#include "VFX/TeamVisibleEffect.h"
#include "Characters/Hero.h"
#include "Characters/Minions/Minion.h"
#include "Combat/HealthComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void UEnemyHealthArcSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (ArcMaterial.IsNull())
	{
		ArcMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/VFX/M_UnitHealthArc.M_UnitHealthArc")));
	}
	LoadedMaterial = ArcMaterial.LoadSynchronous();
	PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!LoadedMaterial || !PlaneMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyHealthArc: material %s or the engine plane not found, no enemy health arcs."), *ArcMaterial.ToString());
	}
}

void UEnemyHealthArcSubsystem::Deinitialize()
{
	Arcs.Reset();
	Super::Deinitialize();
}

bool UEnemyHealthArcSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UEnemyHealthArcSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEnemyHealthArcSubsystem, STATGROUP_Tickables);
}

void UEnemyHealthArcSubsystem::Tick(float DeltaTime)
{
	if (!bEnabled || !LoadedMaterial || !PlaneMesh)
	{
		return;
	}

	TimeToRefresh -= DeltaTime;
	if (TimeToRefresh <= 0.f)
	{
		TimeToRefresh = RefreshInterval;
		AddArcsToNewUnits();
	}

	for (const FArc& Arc : Arcs)
	{
		UpdateArc(Arc);
	}
}

bool UEnemyHealthArcSubsystem::WantsArc(const AMobaCharacter* Unit) const
{
	if (!Unit || Unit->GetTeam() == ETeam::Neutral)
	{
		return false;
	}
	if (Unit->IsA<AMinion>())
	{
		return bShowOnMinions;
	}
	if (Unit->IsA<AHero>())
	{
		return bShowOnHeroes;
	}
	return false;
}

void UEnemyHealthArcSubsystem::AddArcsToNewUnits()
{
	// Forget units that were destroyed (their plane went with them).
	Arcs.RemoveAll([](const FArc& Arc) { return !Arc.Unit.IsValid() || !Arc.Plane.IsValid(); });

	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		AMobaCharacter* Unit = *It;
		if (!WantsArc(Unit) || Arcs.ContainsByPredicate([Unit](const FArc& Arc) { return Arc.Unit.Get() == Unit; }))
		{
			continue;
		}

		UCapsuleComponent* Capsule = Unit->GetCapsuleComponent();
		UStaticMeshComponent* Plane = NewObject<UStaticMeshComponent>(Unit, TEXT("EnemyHealthArc"));
		Plane->SetStaticMesh(PlaneMesh);
		Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plane->SetCastShadow(false);
		Plane->SetCanEverAffectNavigation(false);
		Plane->SetupAttachment(Capsule);
		// Follows the unit, but never turns or scales with it: the material works in world directions.
		Plane->SetUsingAbsoluteRotation(true);
		Plane->SetUsingAbsoluteScale(true);
		Plane->SetRelativeLocation(FVector(0.f, 0.f, -Capsule->GetScaledCapsuleHalfHeight() + HeightAboveFeet));
		Plane->SetWorldRotation(FRotator::ZeroRotator);
		Plane->RegisterComponent();

		UMaterialInstanceDynamic* Material = Plane->CreateDynamicMaterialInstance(0, LoadedMaterial);

		FArc& Arc = Arcs.AddDefaulted_GetRef();
		Arc.Unit = Unit;
		Arc.Plane = Plane;
		Arc.Material = Material;
	}
}

APlayerController* UEnemyHealthArcSubsystem::GetEnemyViewer(ETeam Team) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && Controller->IsLocalController() && ATeamVisibleEffect::GetViewerTeam(Controller) != Team)
		{
			return Controller;
		}
	}
	return nullptr;
}

void UEnemyHealthArcSubsystem::UpdateArc(const FArc& Arc) const
{
	AMobaCharacter* Unit = Arc.Unit.Get();
	UStaticMeshComponent* Plane = Arc.Plane.Get();
	UMaterialInstanceDynamic* Material = Arc.Material.Get();
	if (!Unit || !Plane || !Material)
	{
		return;
	}

	const ETeam Team = Unit->GetTeam();
	APlayerController* Viewer = GetEnemyViewer(Team);
	const bool bShow = Viewer && Unit->IsAlive() && !Unit->IsHidden();
	Plane->SetVisibility(bShow);
	if (!bShow)
	{
		return;
	}

	// Players on the unit's own team never see it.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller || !Controller->IsLocalController())
		{
			continue;
		}
		if (ATeamVisibleEffect::GetViewerTeam(Controller) == Team)
		{
			Controller->HiddenPrimitiveComponents.AddUnique(Plane);
		}
		else
		{
			Controller->HiddenPrimitiveComponents.Remove(Plane); // in case this player's side changed
		}
	}

	// Size: the band starts ArcGap outside the capsule; the plane is just big enough to hold it.
	const float InnerRadius = Unit->GetCapsuleComponent()->GetScaledCapsuleRadius() + ArcGap;
	const float OuterRadius = InnerRadius + ArcThickness;
	const float HalfSize = OuterRadius * 1.05f;
	Plane->SetWorldScale3D(FVector(HalfSize * 2.f / 100.f)); // the engine plane is 100 cm across

	// South = towards the bottom of the viewer's screen (opposite to where the camera looks).
	const float CameraYaw = Viewer->PlayerCameraManager ? Viewer->PlayerCameraManager->GetCameraRotation().Yaw : 0.f;
	const FVector South = -FRotator(0.f, CameraYaw, 0.f).Vector();

	const UHealthComponent* Health = Unit->GetHealthComponent();
	const float MaxHP = Health ? Health->GetMaxHealth() : 0.f;
	const float Fraction = MaxHP > 0.f ? FMath::Clamp(Health->GetHealth() / MaxHP, 0.f, 1.f) : 0.f;

	Material->SetVectorParameterValue(TEXT("Colour"), ArcColour);
	Material->SetVectorParameterValue(TEXT("Dir"), FLinearColor(South.X, South.Y, 0.f, 0.f));
	Material->SetScalarParameterValue(TEXT("Health"), Fraction);
	Material->SetScalarParameterValue(TEXT("Inner"), InnerRadius / HalfSize);
	Material->SetScalarParameterValue(TEXT("Outer"), OuterRadius / HalfSize);
	Material->SetScalarParameterValue(TEXT("Span"), ArcSpan);
	Material->SetScalarParameterValue(TEXT("EmptyAlpha"), EmptyAlpha);
	Material->SetScalarParameterValue(TEXT("Alpha"), 1.f);
}
