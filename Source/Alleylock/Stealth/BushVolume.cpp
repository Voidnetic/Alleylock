#include "Stealth/BushVolume.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Stealth/StealthSubsystem.h"
#include "UObject/ConstructorHelpers.h"

ABushVolume::ABushVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	Area->SetupAttachment(RootComponent);
	Area->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Area->SetGenerateOverlapEvents(false);
	Area->SetCanEverAffectNavigation(false);
	Area->ShapeColor = FColor(80, 220, 90);

	Grass = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Grass"));
	Grass->SetupAttachment(RootComponent);
	Grass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Grass->SetGenerateOverlapEvents(false);
	Grass->SetCanEverAffectNavigation(false); // minions and click-to-move walk straight through
	Grass->SetCastShadow(false); // hundreds of plants shading each other turn the patch into a black blob

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plant(
		TEXT("/Game/YunseondoGarden/Mesh/Vegetation/Plant/SM_GrassPlant.SM_GrassPlant"));
	if (Plant.Succeeded())
	{
		GrassMesh = Plant.Object;
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PlantMaterial(TEXT("/Game/VFX/Stealth/M_BushGrass.M_BushGrass"));
	if (PlantMaterial.Succeeded())
	{
		GrassMaterial = PlantMaterial.Object;
	}
}

void ABushVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

void ABushVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UStealthSubsystem* Stealth = GetWorld()->GetSubsystem<UStealthSubsystem>())
	{
		Stealth->RegisterBush(this);
	}
}

void ABushVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UStealthSubsystem* Stealth = GetWorld() ? GetWorld()->GetSubsystem<UStealthSubsystem>() : nullptr)
	{
		Stealth->UnregisterBush(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ABushVolume::Contains(const FVector& Location) const
{
	// In the patch's own directions, so rotated patches work too.
	constexpr float HeightSlack = 100.f;
	const FVector Local = GetActorTransform().InverseTransformPosition(Location);
	return FMath::Abs(Local.X) <= PatchSize.X * 0.5f
		&& FMath::Abs(Local.Y) <= PatchSize.Y * 0.5f
		&& Local.Z >= -HeightSlack && Local.Z <= AreaHeight + HeightSlack;
}

void ABushVolume::Rebuild()
{
	Area->SetBoxExtent(FVector(PatchSize * 0.5f, AreaHeight * 0.5f));
	Area->SetRelativeLocation(FVector(0.f, 0.f, AreaHeight * 0.5f));

	Grass->ClearInstances();
	Grass->SetStaticMesh(GrassMesh);
	Grass->SetMaterial(0, GrassMaterial); // null = the model's own
	if (!GrassMesh)
	{
		return;
	}

	const FBox MeshBox = GrassMesh->GetBoundingBox();
	const float MeshHeight = FMath::Max(1.f, static_cast<float>(MeshBox.GetSize().Z));
	const float MeshHalfWidth = static_cast<float>(FMath::Max(MeshBox.GetExtent().X, MeshBox.GetExtent().Y));

	// Plant the outer rows far enough in that the leaves end at the edge of the area, not past it.
	const float LeafReach = MeshHalfWidth * (GrassHeight / MeshHeight) * WidthScale * 0.6f;
	const FVector2D Planted(FMath::Max(0.0, PatchSize.X - 2.f * LeafReach), FMath::Max(0.0, PatchSize.Y - 2.f * LeafReach));
	const int32 Columns = FMath::Max(1, FMath::RoundToInt32(Planted.X / PlantSpacing) + 1);
	const int32 Rows = FMath::Max(1, FMath::RoundToInt32(Planted.Y / PlantSpacing) + 1);

	FRandomStream Random(RandomSeed);
	TArray<FTransform> Plants;
	Plants.Reserve(Columns * Rows);
	for (int32 Column = 0; Column < Columns; ++Column)
	{
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			// An even grid, each plant nudged a little so it looks grown rather than built.
			const float AlongX = Columns > 1 ? static_cast<float>(Column) / (Columns - 1) - 0.5f : 0.f;
			const float AlongY = Rows > 1 ? static_cast<float>(Row) / (Rows - 1) - 0.5f : 0.f;
			const float NudgeX = Random.FRandRange(-Scatter, Scatter) * PlantSpacing;
			const float NudgeY = Random.FRandRange(-Scatter, Scatter) * PlantSpacing;
			const FVector Location(AlongX * Planted.X + NudgeX, AlongY * Planted.Y + NudgeY, 0.0);

			const float Height = GrassHeight * (1.f + Random.FRandRange(-HeightVariation, HeightVariation)) / MeshHeight;
			const FVector Scale(Height * WidthScale, Height * WidthScale, Height);
			const FRotator Turn(Random.FRandRange(-MaxLean, MaxLean), Random.FRandRange(0.f, 360.f), Random.FRandRange(-MaxLean, MaxLean));
			Plants.Emplace(Turn, Location, Scale);
		}
	}
	Grass->AddInstances(Plants, /*bShouldReturnIndices=*/false);
}
