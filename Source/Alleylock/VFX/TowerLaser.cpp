#include "VFX/TowerLaser.h"
#include "VFX/TeamVisibleEffect.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** The engine cylinder is 100 cm tall and 100 cm wide, centred on its origin, along Z. */
	constexpr float CylinderSize = 100.f;
}

ATowerLaser::ATowerLaser()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	FriendlyBeam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FriendlyBeam"));
	EnemyBeam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnemyBeam"));
	for (UStaticMeshComponent* Beam : { FriendlyBeam.Get(), EnemyBeam.Get() })
	{
		Beam->SetupAttachment(RootComponent);
		Beam->SetUsingAbsoluteLocation(true);
		Beam->SetUsingAbsoluteRotation(true);
		Beam->SetUsingAbsoluteScale(true);
		Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Beam->SetCastShadow(false);
		Beam->SetCanEverAffectNavigation(false);
		if (Cylinder.Succeeded())
		{
			Beam->SetStaticMesh(Cylinder.Object);
		}
	}
}

ATowerLaser* ATowerLaser::Spawn(UWorld* World, ETeam InTeam, const FVector& InStart, AActor* InTarget, UMaterialInterface* Material,
	const FLinearColor& FriendlyColour, const FLinearColor& EnemyColour, float InDuration, float InThickness)
{
	if (!World || !InTarget)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATowerLaser* Laser = World->SpawnActor<ATowerLaser>(StaticClass(), FTransform(InStart), Params);
	if (!Laser)
	{
		return nullptr;
	}

	Laser->Team = InTeam;
	Laser->Start = InStart;
	Laser->Target = InTarget;
	Laser->End = InTarget->GetActorLocation();
	Laser->Duration = FMath::Max(0.05f, InDuration);
	Laser->Thickness = FMath::Max(1.f, InThickness);

	if (Material)
	{
		Laser->FriendlyBeam->CreateDynamicMaterialInstance(0, Material)->SetVectorParameterValue(TEXT("Colour"), FriendlyColour);
		Laser->EnemyBeam->CreateDynamicMaterialInstance(0, Material)->SetVectorParameterValue(TEXT("Colour"), EnemyColour);
	}

	ShowPerViewer(World, InTeam, Laser->FriendlyBeam, Laser->EnemyBeam);
	Laser->UpdateBeams();
	return Laser;
}

void ATowerLaser::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Duration)
	{
		Destroy();
		return;
	}
	UpdateBeams();
}

void ATowerLaser::UpdateBeams()
{
	// Keep the end on the target while it lives; if it is gone, stay where it was.
	if (const AActor* TargetActor = Target.Get())
	{
		End = TargetActor->GetActorLocation();
	}

	const FVector Offset = End - Start;
	const float Length = Offset.Size();
	if (Length < KINDA_SMALL_NUMBER)
	{
		return;
	}

	// Thins out to nothing over its lifetime.
	const float Width = Thickness * (1.f - Age / Duration);
	const FVector Scale(Width / CylinderSize, Width / CylinderSize, Length / CylinderSize);
	const FRotator Rotation = FRotationMatrix::MakeFromZ(Offset / Length).Rotator();
	const FVector Middle = Start + Offset * 0.5f;

	for (UStaticMeshComponent* Beam : { FriendlyBeam.Get(), EnemyBeam.Get() })
	{
		Beam->SetWorldLocationAndRotation(Middle, Rotation);
		Beam->SetWorldScale3D(Scale);
	}
}

void ATowerLaser::ShowPerViewer(UWorld* World, ETeam InTeam, UPrimitiveComponent* Friendly, UPrimitiveComponent* Enemy)
{
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller || !Controller->IsLocalController())
		{
			continue;
		}
		const bool bFriendly = ATeamVisibleEffect::GetViewerTeam(Controller) == InTeam;
		UPrimitiveComponent* Shown = bFriendly ? Friendly : Enemy;
		UPrimitiveComponent* Hidden = bFriendly ? Enemy : Friendly;
		Controller->HiddenPrimitiveComponents.Remove(Shown); // in case this player's side changed
		Controller->HiddenPrimitiveComponents.AddUnique(Hidden);
	}
}

void ATowerLaser::ClearPerViewer(UWorld* World, UPrimitiveComponent* Friendly, UPrimitiveComponent* Enemy)
{
	if (!World)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* Controller = It->Get())
		{
			Controller->HiddenPrimitiveComponents.Remove(Friendly);
			Controller->HiddenPrimitiveComponents.Remove(Enemy);
		}
	}
}

void ATowerLaser::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearPerViewer(GetWorld(), FriendlyBeam, EnemyBeam);
	Super::EndPlay(EndPlayReason);
}
