#include "Characters/Hero.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AHero::AHero()
{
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
	const FStatBlock NewStats = BaseStats + GrowthPerLevel * static_cast<float>(Level - 1) + ItemStats;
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

void AHero::HandleDeath(AActor* Killer)
{
	Super::HandleDeath(Killer);

	// Week 4: tell the game mode so it can award gold/XP and start the respawn timer.
	SetActorHiddenInGame(true);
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
	if (PlaceholderMaterial)
	{
		FLinearColor Colour = FLinearColor::Gray;
		switch (GetTeam())
		{
		case ETeam::Blue: Colour = FLinearColor(0.05f, 0.25f, 1.f); break;
		case ETeam::Red:  Colour = FLinearColor(1.f, 0.1f, 0.05f);  break;
		default: break;
		}
		// "Color" is the parameter name in /Engine/BasicShapes/BasicShapeMaterial.
		PlaceholderMaterial->SetVectorParameterValue(TEXT("Color"), Colour);
	}
}
