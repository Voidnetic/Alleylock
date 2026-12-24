#include "VFX/RockEruption.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "VFX/UltimateBlackoutSubsystem.h"

ARockEruption::ARockEruption()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorEnableCollision(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->bReceivesDecals = false;
	Mesh->SetCanEverAffectNavigation(false);
}

void ARockEruption::Erupt(float SizeScale, float ExtraHold)
{
	const UStaticMesh* RockMesh = Mesh->GetStaticMesh();
	if (!RockMesh)
	{
		Destroy();
		return;
	}

	// Scale to Height and stand the rock on its base, wherever the model's own pivot is.
	const FBox Bounds = RockMesh->GetBoundingBox();
	const float RockHeight = FMath::Max(1.f, Height * SizeScale * (1.f + FMath::FRandRange(-SizeVariation, SizeVariation)));
	const float Scale = RockHeight / FMath::Max(1.f, static_cast<float>(Bounds.GetSize().Z));
	const FVector Base(Bounds.GetCenter().X, Bounds.GetCenter().Y, Bounds.Min.Z);

	// Random turn, then lean the way the actor faces.
	const FQuat Rotation = FRotator(-LeanAngle, 0.f, 0.f).Quaternion() * FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Quaternion();
	Mesh->SetRelativeScale3D(FVector(Scale));
	Mesh->SetRelativeRotation(Rotation);

	RaisedLocation = -Rotation.RotateVector(Base * Scale) - FVector(0.f, 0.f, RockHeight * BuriedShare);
	// A leaning rock's base corner sticks up a little, so go a bit deeper than its height.
	HiddenDepth = RockHeight * 1.2f;

	// Rocks are solid, so the ultimate blackout would swallow them unless they are marked as visible.
	const UUltimateBlackoutSubsystem* Blackout = GetWorld()->GetSubsystem<UUltimateBlackoutSubsystem>();
	if (Blackout && Blackout->IsAnyActive())
	{
		Mesh->SetRenderCustomDepth(true);
		Mesh->SetCustomDepthStencilValue(UUltimateBlackoutSubsystem::VisibleStencil);
	}

	HoldTime += FMath::Max(0.f, ExtraHold);
	Age = 0.f;
	bErupting = true;
	SetRaised(0.f);
}

void ARockEruption::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bErupting)
	{
		return;
	}

	Age += DeltaSeconds;
	if (Age < RiseTime)
	{
		SetRaised(FMath::InterpEaseOut(0.f, 1.f, Age / RiseTime, 3.f)); // fast burst, then settles
	}
	else if (Age < RiseTime + HoldTime)
	{
		SetRaised(1.f);
	}
	else
	{
		const float Sink = (Age - RiseTime - HoldTime) / SinkTime;
		if (Sink >= 1.f)
		{
			Destroy();
			return;
		}
		SetRaised(FMath::InterpEaseIn(1.f, 0.f, Sink, 2.f));
	}
}

void ARockEruption::SetRaised(float Raised)
{
	Mesh->SetRelativeLocation(RaisedLocation - FVector(0.f, 0.f, HiddenDepth * (1.f - Raised)));
}
