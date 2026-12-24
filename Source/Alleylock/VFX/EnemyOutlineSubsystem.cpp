#include "VFX/EnemyOutlineSubsystem.h"
#include "VFX/EnemyOutlineCameraModifier.h"
#include "VFX/UltimateBlackoutSubsystem.h"
#include "Characters/Hero.h"
#include "Characters/Minions/Minion.h"
#include "Structures/Structure.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

void UEnemyOutlineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (OutlineMaterial.IsNull())
	{
		OutlineMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
			TEXT("/Game/VFX/Outline/M_EnemyOutline.M_EnemyOutline")));
	}
	LoadedMaterial = OutlineMaterial.LoadSynchronous();
	if (!LoadedMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemyOutline: material %s not found, no outlines will be drawn."), *OutlineMaterial.ToString());
	}
}

bool UEnemyOutlineSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UEnemyOutlineSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEnemyOutlineSubsystem, STATGROUP_Tickables);
}

void UEnemyOutlineSubsystem::Tick(float DeltaTime)
{
	const UUltimateBlackoutSubsystem* Blackout = GetWorld()->GetSubsystem<UUltimateBlackoutSubsystem>();
	const bool bBlackoutNow = Blackout && Blackout->IsAnyActive();
	const bool bBlackoutChanged = bBlackoutNow != bBlackout;
	bBlackout = bBlackoutNow;

	// The marks are also what keeps units visible in an ultimate's blackout, so those need them even without outlines.
	if (!HasOutlines() && !bBlackout && !bBlackoutChanged)
	{
		return;
	}

	// Right away when a blackout starts or ends, otherwise a few times a second.
	TimeToRefresh -= DeltaTime;
	if (TimeToRefresh > 0.f && !bBlackoutChanged)
	{
		return;
	}
	TimeToRefresh = RefreshInterval;

	if (HasOutlines())
	{
		AddModifiersToPlayers();
	}
	RefreshMarks();
}

uint8 UEnemyOutlineSubsystem::StencilFor(ETeam Team) const
{
	switch (Team)
	{
	case ETeam::Blue: return static_cast<uint8>(FMath::Clamp(BlueStencil, 1, 255));
	case ETeam::Red:  return static_cast<uint8>(FMath::Clamp(RedStencil, 1, 255));
	default:          return 0;
	}
}

uint8 UEnemyOutlineSubsystem::MarkFor(bool bOutlined, ETeam Team) const
{
	// Camp minions have no outline (they are nobody's team), so in a blackout they need the plain mark.
	const uint8 TeamStencil = StencilFor(Team);
	if (bOutlined && HasOutlines() && TeamStencil != 0)
	{
		return TeamStencil;
	}
	return bBlackout ? UUltimateBlackoutSubsystem::VisibleStencil : 0;
}

void UEnemyOutlineSubsystem::AddModifiersToPlayers()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller || !Controller->IsLocalController() || !Controller->PlayerCameraManager)
		{
			continue;
		}

		APlayerCameraManager* Camera = Controller->PlayerCameraManager;
		if (Camera->FindCameraModifierByClass(UEnemyOutlineCameraModifier::StaticClass()))
		{
			continue;
		}

		if (UEnemyOutlineCameraModifier* Modifier = Cast<UEnemyOutlineCameraModifier>(
			Camera->AddNewCameraModifier(UEnemyOutlineCameraModifier::StaticClass())))
		{
			Modifier->Setup(LoadedMaterial, OutlineColour, OutlineThickness, OutlineOpacity,
				StencilFor(ETeam::Blue), StencilFor(ETeam::Red));
		}
	}
}

void UEnemyOutlineSubsystem::RefreshMarks()
{
	UWorld* World = GetWorld();

	for (TActorIterator<AMinion> It(World); It; ++It)
	{
		MarkActor(*It, MarkFor(bOutlineMinions && It->IsAlive(), It->GetTeam()));
	}

	for (TActorIterator<AHero> It(World); It; ++It)
	{
		MarkActor(*It, MarkFor(bOutlineHeroes && It->IsAlive(), It->GetTeam()));
	}

	// Structures: outline only the model, not the orb, range ring or invisible hit box.
	for (TActorIterator<AStructure> It(World); It; ++It)
	{
		const UMeshComponent* Model = It->GetModelMesh();
		TInlineComponentArray<UMeshComponent*> Meshes(*It);
		for (UMeshComponent* Mesh : Meshes)
		{
			MarkMesh(*Mesh, MarkFor(Mesh == Model && bOutlineStructures && It->IsAlive(), It->GetTeam()));
		}
	}
}

void UEnemyOutlineSubsystem::MarkActor(AActor* Actor, uint8 Stencil)
{
	TInlineComponentArray<UMeshComponent*> Meshes(Actor);
	for (UMeshComponent* Mesh : Meshes)
	{
		MarkMesh(*Mesh, Stencil);
	}
}

void UEnemyOutlineSubsystem::MarkMesh(UMeshComponent& Mesh, uint8 Stencil)
{
	// Only change what differs, so the render state isn't rebuilt every refresh.
	const bool bOn = Stencil != 0;
	if (Mesh.bRenderCustomDepth != bOn || Mesh.CustomDepthStencilValue != Stencil)
	{
		Mesh.SetRenderCustomDepth(bOn);
		Mesh.SetCustomDepthStencilValue(Stencil);
	}
}
