#include "Player/HeroShowcaseCamera.h"
#include "Camera/CameraComponent.h"
#include "Characters/Hero.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UStaticMeshComponent* MakeStagePiece(AActor* Owner, const FName Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Piece = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Piece->SetupAttachment(Owner->GetRootComponent());
		Piece->SetStaticMesh(Mesh);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(false);
		Piece->SetGenerateOverlapEvents(false);
		Piece->SetUsingAbsoluteLocation(true); // placed in the world each frame, not carried by the camera
		Piece->SetUsingAbsoluteRotation(true);
		Piece->SetUsingAbsoluteScale(true);
		return Piece;
	}

	UPointLightComponent* MakeStageLight(AActor* Owner, const FName Name)
	{
		UPointLightComponent* Light = Owner->CreateDefaultSubobject<UPointLightComponent>(Name);
		Light->SetupAttachment(Owner->GetRootComponent());
		Light->SetUsingAbsoluteLocation(true);
		Light->IntensityUnits = ELightUnits::Candelas;
		Light->CastShadows = false;
		return Light;
	}
}

AHeroShowcaseCamera::AHeroShowcaseCamera()
{
	UCameraComponent* Camera = GetCameraComponent();
	Camera->bConstrainAspectRatio = false; // fill this player's part of the screen

	// Darker corners, like a studio shot.
	Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
	Camera->PostProcessSettings.VignetteIntensity = 0.8f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	StageMaterial = ShapeMaterial.Object;

	Backdrop = MakeStagePiece(this, TEXT("Backdrop"), PlaneMesh.Object);
	Floor = MakeStagePiece(this, TEXT("Floor"), PlaneMesh.Object);
	Ring = MakeStagePiece(this, TEXT("Ring"), CylinderMesh.Object);
	Pad = MakeStagePiece(this, TEXT("Pad"), CylinderMesh.Object);
	RimLight = MakeStageLight(this, TEXT("RimLight"));
	RimLight->SetAttenuationRadius(700.f);
	KeyLight = MakeStageLight(this, TEXT("KeyLight"));
	KeyLight->SetAttenuationRadius(1400.f);
	KeyLight->SetLightColor(FLinearColor(FColor(255, 236, 214)));
}

void AHeroShowcaseCamera::BeginPlay()
{
	Super::BeginPlay();

	bStageReady = false;
	if (bShowStage && StageMaterial)
	{
		// One coloured copy of the material per piece.
		auto Paint = [this](UStaticMeshComponent* Piece, const FLinearColor& Colour) -> UMaterialInstanceDynamic*
		{
			UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(StageMaterial, this);
			Material->SetVectorParameterValue(TEXT("Color"), Colour);
			Piece->SetMaterial(0, Material);
			return Material;
		};
		Paint(Backdrop, BackdropColour);
		Paint(Floor, FloorColour);
		Paint(Pad, FloorColour);
		RingMaterial = Paint(Ring, FLinearColor::White);

		// Without a "Color" parameter every piece would be the material's own colour: skip the stage.
		FLinearColor Check;
		bStageReady = StageMaterial->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Color")), Check);
	}

	for (USceneComponent* Piece : TArray<USceneComponent*>{ Backdrop, Floor, Ring, Pad, RimLight, KeyLight })
	{
		Piece->SetVisibility(bStageReady);
	}
}

void AHeroShowcaseCamera::Frame(const AActor* Hero, const FVector2D& ScreenPosition, float Aspect, bool bOrbit, float DeltaSeconds)
{
	if (!Hero || Aspect <= 0.f)
	{
		return;
	}

	// Glide toward the requested spot on the screen.
	if (!bHasFramed)
	{
		CurrentScreenPosition = ScreenPosition;
		bHasFramed = true;
	}
	else
	{
		CurrentScreenPosition = FMath::Vector2DInterpTo(CurrentScreenPosition, ScreenPosition, DeltaSeconds, SmoothingSpeed);
	}

	// Stand in front of the hero (optionally swinging a little to each side), looking at its chest.
	float Yaw = Hero->GetActorRotation().Yaw;
	if (bOrbit)
	{
		OrbitTime += DeltaSeconds;
		Yaw += OrbitSwingDegrees * FMath::Sin(OrbitTime * UE_TWO_PI / OrbitPeriod);
	}
	// Unreal's field of view is side to side; keep the top-to-bottom angle fixed so the
	// hero is the same size on a wide screen and on half of a split screen.
	const float HalfVertical = FMath::DegreesToRadians(VerticalFieldOfView * 0.5f);
	const float HalfHorizontal = FMath::Atan(FMath::Tan(HalfVertical) * Aspect);

	// Frame the model itself (heroes differ in size): stand far enough back that it
	// fills FillHeight of the screen, a little less on a narrow half of a split screen.
	FVector Centre = Hero->GetActorLocation();
	float WantedDistance = Distance;
	const ACharacter* Character = Cast<ACharacter>(Hero);
	if (Character && Character->GetMesh())
	{
		// A mesh's bounds can be far bigger than the model (a loose physics asset or bounds
		// scale), which would push the camera out through the walls. So the measured height
		// is only trusted within MinBodyScale..MaxBodyScale of the collision capsule's.
		float CapsuleRadius = 0.f;
		float CapsuleHalfHeight = 0.f;
		Hero->GetSimpleCollisionCylinder(CapsuleRadius, CapsuleHalfHeight);
		const float CapsuleHeight = FMath::Max(CapsuleHalfHeight * 2.f, 50.f);

		const FBoxSphereBounds& Bounds = Character->GetMesh()->Bounds;
		const float MeshHeight = Bounds.BoxExtent.Z * 2.f;
		const bool bBoundsBelievable = MeshHeight >= CapsuleHeight * MinBodyScale && MeshHeight <= CapsuleHeight * MaxBodyScale;
		const float BodyHeight = bBoundsBelievable ? MeshHeight : CapsuleHeight;
		if (bBoundsBelievable)
		{
			Centre.Z = Bounds.Origin.Z;
		}
		const float Fill = FillHeight * FMath::Clamp(Aspect, 0.8f, 1.f);
		WantedDistance = BodyHeight / (Fill * 2.f * FMath::Tan(HalfVertical));
	}
	CurrentDistance = bHasDistance ? FMath::FInterpTo(CurrentDistance, WantedDistance, DeltaSeconds, SmoothingSpeed) : WantedDistance;
	bHasDistance = true;

	const FVector Eye = Centre + FRotator(0.f, Yaw, 0.f).Vector() * CurrentDistance + FVector(0.f, 0.f, CameraHeight);
	const FVector Target = Centre + FVector(0.f, 0.f, LookHeight);
	FRotator View = (Target - Eye).Rotation();

	// Turn away from the hero so it lands at ScreenPosition instead of the centre
	// (turning right moves it left on screen, tilting down moves it up).
	View.Yaw -= FMath::RadiansToDegrees(FMath::Atan(CurrentScreenPosition.X * FMath::Tan(HalfHorizontal)));
	View.Pitch += FMath::RadiansToDegrees(FMath::Atan(CurrentScreenPosition.Y * FMath::Tan(HalfVertical)));

	SetActorLocationAndRotation(Eye, View);
	GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(HalfHorizontal * 2.f));

	if (bStageReady)
	{
		PlaceStage(Hero, Eye, View, HalfHorizontal, HalfVertical);
	}
}

void AHeroShowcaseCamera::PlaceStage(const AActor* Hero, const FVector& Eye, const FRotator& View, float HalfHorizontal, float HalfVertical)
{
	float Radius = 0.f;
	float HalfHeight = 0.f;
	Hero->GetSimpleCollisionCylinder(Radius, HalfHeight);
	const FVector Centre = Hero->GetActorLocation();
	const float FloorZ = Centre.Z - HalfHeight;

	// Backdrop: a wall square to the camera, far enough behind the hero to fill the whole view.
	const FVector Ahead = FRotator(0.f, View.Yaw, 0.f).Vector();
	const float WallDistance = FVector::Dist2D(Eye, Centre) + BackdropDistance;
	const float WallWidth = 2.f * WallDistance * FMath::Tan(HalfHorizontal) * 1.5f + 400.f;
	const float WallHeight = 2.f * WallDistance * FMath::Tan(HalfVertical + FMath::DegreesToRadians(FMath::Abs(View.Pitch))) + 600.f;
	const float WallSize = FMath::Max(WallWidth, WallHeight); // square, so it doesn't matter which way the plane turns
	FVector WallCentre = Eye + Ahead * WallDistance;
	WallCentre.Z = FloorZ - 100.f + WallSize * 0.5f; // reaches under the floor so no seam shows
	Backdrop->SetWorldLocationAndRotation(WallCentre, FRotationMatrix::MakeFromZ(-Ahead).Rotator()); // face the camera
	Backdrop->SetWorldScale3D(FVector(WallSize / 100.f, WallSize / 100.f, 1.f)); // the plane is 100 x 100

	// Floor: covers the ground from in front of the camera to the wall.
	const float FloorSize = (WallDistance + 300.f) * 2.f;
	Floor->SetWorldLocationAndRotation(FVector(Centre.X, Centre.Y, FloorZ + 1.f), FRotator::ZeroRotator);
	Floor->SetWorldScale3D(FVector(FloorSize / 100.f, FloorSize / 100.f, 1.f));

	// Ring round the feet in the hero's colour (the cylinder is 100 across and 100 tall, pivot in the middle).
	const AHero* AsHero = Cast<AHero>(Hero);
	const FLinearColor Theme = AsHero ? AsHero->GetThemeColour() : FLinearColor(0.1f, 0.8f, 0.75f);
	if (RingMaterial)
	{
		RingMaterial->SetVectorParameterValue(TEXT("Color"), Theme);
	}
	Ring->SetWorldLocation(FVector(Centre.X, Centre.Y, FloorZ + 2.f));
	Ring->SetWorldScale3D(FVector(RingRadius / 50.f, RingRadius / 50.f, 0.02f));
	const float PadRadius = RingRadius - 8.f;
	Pad->SetWorldLocation(FVector(Centre.X, Centre.Y, FloorZ + 2.5f));
	Pad->SetWorldScale3D(FVector(PadRadius / 50.f, PadRadius / 50.f, 0.02f));

	// Coloured light behind the hero: outlines the model and paints a glow on the wall.
	const FVector Away = (Centre - Eye).GetSafeNormal2D();
	RimLight->SetWorldLocation(Centre + Away * 140.f + FVector(0.f, 0.f, HalfHeight * 0.6f));
	RimLight->SetLightColor(Theme);
	RimLight->SetIntensity(RimLightIntensity);

	// Soft white light from just above the camera, so the hero's front is never in shadow.
	KeyLight->SetWorldLocation(Eye + FVector(0.f, 0.f, 120.f) - Away * 60.f);
	KeyLight->SetIntensity(KeyLightIntensity);
}
