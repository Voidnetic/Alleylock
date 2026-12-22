#include "VFX/FadingMeshEffect.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AFadingMeshEffect::AFadingMeshEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorEnableCollision(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bReceivesDecals = false;
	Mesh->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		Mesh->SetStaticMesh(PlaneMesh.Object);
	}
}

void AFadingMeshEffect::SetColour(const FLinearColor& NewColour)
{
	if (UMaterialInstanceDynamic* Dynamic = GetDynamicMaterial())
	{
		Dynamic->SetVectorParameterValue(TEXT("Colour"), NewColour);
	}
}

void AFadingMeshEffect::SetLifetime(float Seconds)
{
	Lifetime = FMath::Max(0.01f, Seconds);
}

void AFadingMeshEffect::BeginPlay()
{
	Super::BeginPlay();
	UpdateEffect(0.f); // look right on the very first frame
}

void AFadingMeshEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	const float Alpha = FMath::Clamp(Age / Lifetime, 0.f, 1.f);
	UpdateEffect(Alpha); // virtual: each effect animates its own way

	if (Alpha >= 1.f)
	{
		Destroy();
	}
}

void AFadingMeshEffect::SetMaterialScalar(FName Name, float Value)
{
	if (UMaterialInstanceDynamic* Dynamic = GetDynamicMaterial())
	{
		Dynamic->SetScalarParameterValue(Name, Value);
	}
}

UMaterialInstanceDynamic* AFadingMeshEffect::GetDynamicMaterial()
{
	if (!DynamicMaterial && Material)
	{
		DynamicMaterial = Mesh->CreateDynamicMaterialInstance(0, Material);
	}
	return DynamicMaterial;
}
