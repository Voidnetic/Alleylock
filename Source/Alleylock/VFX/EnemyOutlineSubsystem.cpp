#include "VFX/EnemyOutlineSubsystem.h"
#include "VFX/EnemyOutlineCameraModifier.h"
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
	if (!bEnabled || !LoadedMaterial)
	{
		return;
	}

	TimeToRefresh -= DeltaTime;
	if (TimeToRefresh > 0.f)
	{
		return;
	}
	TimeToRefresh = RefreshInterval;

	AddModifiersToPlayers();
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
		MarkActor(*It, bOutlineMinions && It->IsAlive() ? StencilFor(It->GetTeam()) : 0);
	}

	for (TActorIterator<AHero> It(World); It; ++It)
	{
		MarkActor(*It, bOutlineHeroes && It->IsAlive() ? StencilFor(It->GetTeam()) : 0);
	}

	// Structures: only the model, not the orb, range ring or invisible hit box.
	for (TActorIterator<AStructure> It(World); It; ++It)
	{
		const uint8 Stencil = bOutlineStructures && It->IsAlive() ? StencilFor(It->GetTeam()) : 0;
		if (UStaticMeshComponent* Model = It->GetModelMesh())
		{
			const bool bOn = Stencil != 0;
			if (Model->bRenderCustomDepth != bOn || Model->CustomDepthStencilValue != Stencil)
			{
				Model->SetRenderCustomDepth(bOn);
				Model->SetCustomDepthStencilValue(Stencil);
			}
		}
	}
}

void UEnemyOutlineSubsystem::MarkActor(AActor* Actor, uint8 Stencil)
{
	const bool bOn = Stencil != 0;

	TInlineComponentArray<UMeshComponent*> Meshes(Actor);
	for (UMeshComponent* Mesh : Meshes)
	{
		// Only change what differs, so the render state isn't rebuilt every refresh.
		if (Mesh->bRenderCustomDepth != bOn || Mesh->CustomDepthStencilValue != Stencil)
		{
			Mesh->SetRenderCustomDepth(bOn);
			Mesh->SetCustomDepthStencilValue(Stencil);
		}
	}
}
