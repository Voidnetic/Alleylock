#include "VFX/EnemyHealthArcSubsystem.h"
#include "VFX/TeamVisibleEffect.h"
#include "Stealth/StealthSubsystem.h"
#include "VFX/UltimateBlackoutSubsystem.h"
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

bool UEnemyHealthArcSubsystem::WantsArc(const AMobaCharacter* Unit, bool bFriendly) const
{
	if (!Unit || Unit->GetTeam() == ETeam::Neutral)
	{
		return false;
	}
	if (Unit->GetTeam() == ETeam::Camp && bFriendly)
	{
		return false; // nobody plays for the camps, so both players see the enemy arc
	}
	if (Unit->IsA<AMinion>())
	{
		return bFriendly ? bShowOnFriendlyMinions : bShowOnMinions;
	}
	if (Unit->IsA<AHero>())
	{
		return bFriendly ? bShowOnOwnHeroInBlackout : bShowOnHeroes; // your own: only when the HUD is hidden, see GetAlphaFor
	}
	return false;
}

void UEnemyHealthArcSubsystem::AddArcsToNewUnits()
{
	// Forget units that were destroyed (their plane went with them).
	Arcs.RemoveAll([](const FArc& Arc) { return !Arc.Unit.IsValid() || !Arc.Plane.IsValid(); });

	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		for (const bool bFriendly : { false, true })
		{
			if (WantsArc(*It, bFriendly) && !Arcs.ContainsByPredicate([Unit = *It, bFriendly](const FArc& Arc)
				{ return Arc.Unit.Get() == Unit && Arc.bFriendly == bFriendly; }))
			{
				AddArc(*It, bFriendly);
			}
		}
	}
}

void UEnemyHealthArcSubsystem::AddArc(AMobaCharacter* Unit, bool bFriendly)
{
	UCapsuleComponent* Capsule = Unit->GetCapsuleComponent();
	// HitFlashSubsystem leaves out meshes whose name starts with "EnemyHealthArc".
	UStaticMeshComponent* Plane = NewObject<UStaticMeshComponent>(Unit, bFriendly ? TEXT("EnemyHealthArcFriendly") : TEXT("EnemyHealthArc"));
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
	// Different paint for every unit, so no two arcs look like copies.
	Material->SetScalarParameterValue(TEXT("Seed"), FMath::FRandRange(0.f, 100.f));

	FArc& Arc = Arcs.AddDefaulted_GetRef();
	Arc.Unit = Unit;
	Arc.Plane = Plane;
	Arc.Material = Material;
	Arc.bFriendly = bFriendly;
}

float UEnemyHealthArcSubsystem::GetAlphaFor(const APlayerController* Controller, const FArc& Arc, const AMobaCharacter& Unit) const
{
	if ((ATeamVisibleEffect::GetViewerTeam(Controller) == Unit.GetTeam()) != Arc.bFriendly)
	{
		return 0.f;
	}
	if (UStealthSubsystem::IsHiddenFromTeam(&Unit, ATeamVisibleEffect::GetViewerTeam(Controller)))
	{
		return 0.f; // hidden in tall grass: the arc would give it away
	}
	if (Arc.bFriendly && Unit.IsA<AHero>())
	{
		// Stands in for the health bar on the HUD, so it fades in and out with the blackout.
		const UUltimateBlackoutSubsystem* Blackout = GetWorld()->GetSubsystem<UUltimateBlackoutSubsystem>();
		return Blackout ? Blackout->GetAmount(Controller) : 0.f;
	}
	return 1.f;
}

APlayerController* UEnemyHealthArcSubsystem::GetViewer(const FArc& Arc, const AMobaCharacter& Unit) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && Controller->IsLocalController() && GetAlphaFor(Controller, Arc, Unit) > 0.f)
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

	APlayerController* Viewer = GetViewer(Arc, *Unit);
	const bool bShow = Viewer && Unit->IsAlive() && !Unit->IsHidden();
	Plane->SetVisibility(bShow);
	if (!bShow)
	{
		return;
	}

	// Only one side sees it: the unit's own team (friendly arc) or the other one.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller || !Controller->IsLocalController())
		{
			continue;
		}
		if (GetAlphaFor(Controller, Arc, *Unit) <= 0.f)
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
	const float HalfSize = OuterRadius * 1.05f + ArcThickness * 0.25f * HandDrawnAmount; // room for uneven ink lines
	Plane->SetWorldScale3D(FVector(HalfSize * 2.f / 100.f)); // the engine plane is 100 cm across

	// South = towards the bottom of the viewer's screen (opposite to where the camera looks).
	const float CameraYaw = Viewer->PlayerCameraManager ? Viewer->PlayerCameraManager->GetCameraRotation().Yaw : 0.f;
	const FVector South = -FRotator(0.f, CameraYaw, 0.f).Vector();

	const UHealthComponent* Health = Unit->GetHealthComponent();
	const float MaxHP = Health ? Health->GetMaxHealth() : 0.f;
	const float Fraction = MaxHP > 0.f ? FMath::Clamp(Health->GetHealth() / MaxHP, 0.f, 1.f) : 0.f;

	Material->SetVectorParameterValue(TEXT("Colour"), Arc.bFriendly ? FriendlyArcColour : ArcColour);
	Material->SetVectorParameterValue(TEXT("OutlineColour"), Arc.bFriendly ? FriendlyOutlineColour : OutlineColour);
	Material->SetScalarParameterValue(TEXT("OutlineWidth"), OutlineThickness / FMath::Max(1.f, ArcThickness)); // share of the band
	Material->SetScalarParameterValue(TEXT("Roughness"), HandDrawnAmount);
	Material->SetVectorParameterValue(TEXT("Dir"), FLinearColor(South.X, South.Y, 0.f, 0.f));
	Material->SetScalarParameterValue(TEXT("Health"), Fraction);
	Material->SetScalarParameterValue(TEXT("Inner"), InnerRadius / HalfSize);
	Material->SetScalarParameterValue(TEXT("Outer"), OuterRadius / HalfSize);
	Material->SetScalarParameterValue(TEXT("Span"), ArcSpan);
	Material->SetScalarParameterValue(TEXT("EmptyAlpha"), EmptyAlpha);
	Material->SetScalarParameterValue(TEXT("Alpha"), GetAlphaFor(Viewer, Arc, *Unit));
}
