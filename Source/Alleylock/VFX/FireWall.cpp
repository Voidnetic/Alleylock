#include "VFX/FireWall.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** What a card shows. (The numbers are used by the material M_FireWall.) */
	enum class EFireCard : uint8
	{
		Flame = 0,      // part of the wall
		Ember = 1,      // spark rising from the wall
		Crack = 2,      // strip on the floor
		BladeFlame = 3, // small flame on the weapon
		ChargeSpark = 4 // spark flying into the weapon
	};

	constexpr int32 LightCount = 3;
	constexpr int32 BladeFlames = 16;
	constexpr int32 ChargeSparks = 36;
	constexpr float CrackHalfWidth = 60.f;

	/** Seconds the scorched crack outlives the flames. */
	constexpr float ScorchTime = 1.f;

	/** Mesh data being collected for one component. */
	struct FCardMesh
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> Corners; // X: -1 left, 1 right. Y: 0 bottom, 1 top
		TArray<FVector2D> Kinds;   // X: EFireCard, Y: random number 0 to 1
		TArray<FVector2D> Places;  // X: how far along the wall or blade (0 to 1), Y: size

		void AddCorner(const FVector& Position, const FVector2D& Corner, EFireCard Kind, float Seed, float Along, float Size)
		{
			Vertices.Add(Position);
			Normals.Add(FVector::UpVector);
			Corners.Add(Corner);
			Kinds.Add(FVector2D(static_cast<float>(Kind), Seed));
			Places.Add(FVector2D(Along, Size));
		}

		/** All four corners sit on one point; the material pulls them apart so the card faces the camera. */
		void AddCard(const FVector& Position, EFireCard Kind, float Along, float Size)
		{
			const int32 First = Vertices.Num();
			const float Seed = FMath::FRand();
			for (const FVector2D& Corner : { FVector2D(-1, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(-1, 1) })
			{
				AddCorner(Position, Corner, Kind, Seed, Along, Size);
			}
			Triangles.Append({ First, First + 1, First + 2, First, First + 2, First + 3 });
		}

		void Send(UProceduralMeshComponent& Component) const
		{
			Component.CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, Corners, Kinds, Places, {}, {}, {}, false);
		}
	};
}

AFireWall::AFireWall()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // after the animation, so the fire sits on the blade
	SetActorEnableCollision(false);

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Crack = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Crack"));
	Flames = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Flames"));
	for (UProceduralMeshComponent* Mesh : { Crack.Get(), Flames.Get() })
	{
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCastShadow(false);
		Mesh->bReceivesDecals = false;
		Mesh->SetCanEverAffectNavigation(false);
	}
	Flames->SetTranslucentSortPriority(1); // always drawn over the crack

	for (int32 Index = 0; Index < LightCount; ++Index)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Light%d"), Index));
		Light->SetupAttachment(RootComponent);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(0.f);
		Light->SetAttenuationRadius(700.f);
		Light->SetCastShadows(false);
		Lights.Add(Light);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> WallMaterial(TEXT("/Game/VFX/FireWall/M_FireWall.M_FireWall"));
	if (WallMaterial.Succeeded())
	{
		Material = WallMaterial.Object;
	}
}

AFireWall* AFireWall::Spawn(UWorld* World, const TArray<FVector>& FloorPoints, const FFireWallSettings& InSettings,
	const FLinearColor& Colour, float InChargeTime, UStaticMeshComponent* InWeapon)
{
	if (!World || FloorPoints.Num() < 2)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// Never rotated: the material treats offsets in the actor's space as world offsets.
	AFireWall* Wall = World->SpawnActor<AFireWall>(StaticClass(), FloorPoints[0], FRotator::ZeroRotator, Params);
	if (Wall)
	{
		Wall->Configure(FloorPoints, InSettings, Colour, InChargeTime, InWeapon);
	}
	return Wall;
}

void AFireWall::Configure(const TArray<FVector>& FloorPoints, const FFireWallSettings& InSettings, const FLinearColor& Colour, float InChargeTime, UStaticMeshComponent* InWeapon)
{
	if (FloorPoints.Num() < 2)
	{
		return;
	}
	Settings = InSettings;
	ChargeTime = InChargeTime;
	Weapon = InWeapon;

	TArray<FVector> Points;
	float Length = 0.f;
	for (const FVector& Point : FloorPoints)
	{
		Points.Add(Point - GetActorLocation());
		if (Points.Num() > 1)
		{
			Length += FVector::Dist(Points.Last(), Points.Last(1));
		}
	}

	if (Material)
	{
		FireMaterial = UMaterialInstanceDynamic::Create(Material, this);
		FireMaterial->SetVectorParameterValue(TEXT("Colour"), Colour);
		FireMaterial->SetVectorParameterValue(TEXT("RimColour"), Settings.RimColour);
		FireMaterial->SetScalarParameterValue(TEXT("Height"), Settings.Height);
		FireMaterial->SetScalarParameterValue(TEXT("FlameWidth"), Settings.FlameWidth);
		FireMaterial->SetScalarParameterValue(TEXT("Length"), Length);
		FireMaterial->SetScalarParameterValue(TEXT("RaceTime"), Settings.RaceTime);
		FireMaterial->SetScalarParameterValue(TEXT("BurnTime"), Settings.BurnTime);
		FireMaterial->SetScalarParameterValue(TEXT("FadeTime"), Settings.FadeTime);
	}

	BuildCrack(Points);
	BuildFlames(Points);

	for (int32 Index = 0; Index < Lights.Num(); ++Index)
	{
		Lights[Index]->SetRelativeLocation(GetPointAlong(Points, (Index + 0.5f) / Lights.Num()) + FVector(0.f, 0.f, 120.f));
		Lights[Index]->SetLightColor(Colour);
	}

	Age = 0.f;
	bConfigured = true;
	ShowAt(0.f);
}

void AFireWall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bConfigured)
	{
		return;
	}

	Age += DeltaSeconds;
	if (Age >= ChargeTime + Settings.BurnTime + Settings.FadeTime + ScorchTime)
	{
		Destroy();
		return;
	}
	ShowAt(Age);
}

void AFireWall::ShowAt(float Seconds)
{
	const float SinceStrike = Seconds - ChargeTime;
	if (FireMaterial)
	{
		FireMaterial->SetScalarParameterValue(TEXT("Age"), SinceStrike);
		FireMaterial->SetScalarParameterValue(TEXT("Charge"), ChargeTime > 0.f ? FMath::Clamp(Seconds / ChargeTime, 0.f, 1.f) : 1.f);
		UpdateWeapon();
	}

	for (int32 Index = 0; Index < Lights.Num(); ++Index)
	{
		// Flares up when the fire gets there, flickers, and goes out with the flames.
		const float LitFor = SinceStrike - Settings.RaceTime * (Index + 0.5f) / Lights.Num();
		const float Burst = 1.f + 1.5f * FMath::Exp(-6.f * FMath::Max(0.f, LitFor));
		const float Flicker = 1.f + 0.12f * FMath::Sin(Seconds * 23.f + Index * 2.f) + 0.08f * FMath::Sin(Seconds * 37.f + Index * 5.f);
		const float Fade = 1.f - FMath::Clamp((SinceStrike - Settings.BurnTime) / Settings.FadeTime, 0.f, 1.f);
		Lights[Index]->SetIntensity(LitFor > 0.f ? Settings.LightIntensity * Burst * Flicker * Fade : 0.f);
	}
}

void AFireWall::UpdateWeapon()
{
	const UStaticMeshComponent* Blade = Weapon.Get();
	const UStaticMesh* Mesh = Blade ? Blade->GetStaticMesh().Get() : nullptr;
	FireMaterial->SetScalarParameterValue(TEXT("HasWeapon"), Mesh ? 1.f : 0.f);
	if (!Mesh)
	{
		return;
	}

	// The blade runs along the longest side of the model; the end further from the hand is the tip.
	const FBox Bounds = Mesh->GetBoundingBox();
	const FVector Extent = Bounds.GetExtent();
	const int32 Axis = Extent.X >= Extent.Y && Extent.X >= Extent.Z ? 0 : (Extent.Y >= Extent.Z ? 1 : 2);
	FVector Hilt = Bounds.GetCenter();
	FVector Tip = Hilt;
	Hilt[Axis] = Bounds.Min[Axis];
	Tip[Axis] = Bounds.Max[Axis];
	Hilt = Blade->GetComponentTransform().TransformPosition(Hilt);
	Tip = Blade->GetComponentTransform().TransformPosition(Tip);

	const USceneComponent* Hand = Blade->GetAttachParent();
	const FVector Grip = Hand ? Hand->GetSocketLocation(Blade->GetAttachSocketName()) : Hilt;
	if (FVector::DistSquared(Grip, Tip) < FVector::DistSquared(Grip, Hilt))
	{
		Swap(Hilt, Tip);
	}
	FireMaterial->SetVectorParameterValue(TEXT("BladeHilt"), FLinearColor(Hilt - GetActorLocation()));
	FireMaterial->SetVectorParameterValue(TEXT("BladeTip"), FLinearColor(Tip - GetActorLocation()));
}

FVector AFireWall::GetPointAlong(const TArray<FVector>& Points, float Share)
{
	const float Position = FMath::Clamp(Share, 0.f, 1.f) * (Points.Num() - 1);
	const int32 Index = FMath::Min(FMath::FloorToInt32(Position), Points.Num() - 2);
	return FMath::Lerp(Points[Index], Points[Index + 1], Position - Index);
}

void AFireWall::BuildFlames(const TArray<FVector>& Points)
{
	FCardMesh Cards;
	const float Length = FVector::Dist(Points[0], Points.Last());
	const int32 Count = FMath::Clamp(FMath::RoundToInt32(Length / FMath::Max(10.f, Settings.FlameSpacing)), 2, 300);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Along = FMath::Clamp((Index + FMath::FRandRange(-0.3f, 0.3f)) / (Count - 1), 0.f, 1.f);
		// Lower toward both ends, so the wall doesn't stop dead.
		const float Taper = FMath::Min(1.f, 0.55f + 4.f * FMath::Min(Along, 1.f - Along));
		Cards.AddCard(GetPointAlong(Points, Along), EFireCard::Flame, Along, Taper * FMath::FRandRange(0.7f, 1.1f));
	}
	for (int32 Index = 0; Index < Settings.Embers; ++Index)
	{
		const float Along = FMath::FRand();
		Cards.AddCard(GetPointAlong(Points, Along), EFireCard::Ember, Along, FMath::FRandRange(0.5f, 1.f));
	}
	for (int32 Index = 0; Index < BladeFlames; ++Index)
	{
		Cards.AddCard(FVector::ZeroVector, EFireCard::BladeFlame, 0.3f + 0.7f * (Index + 0.5f) / BladeFlames, FMath::FRandRange(0.7f, 1.1f));
	}
	for (int32 Index = 0; Index < ChargeSparks; ++Index)
	{
		Cards.AddCard(FVector::ZeroVector, EFireCard::ChargeSpark, FMath::FRand(), FMath::FRandRange(0.5f, 1.f));
	}
	Cards.Send(*Flames);
	Flames->SetMaterial(0, FireMaterial);

	// The cards have no size until the material opens them, so the box used for culling has to be widened.
	Flames->SetBoundsScale(4.f);
}

void AFireWall::BuildCrack(const TArray<FVector>& Points)
{
	FCardMesh Strip;
	const FVector Side = FVector::CrossProduct(FVector::UpVector, (Points.Last() - Points[0]).GetSafeNormal2D());
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const float Along = static_cast<float>(Index) / (Points.Num() - 1);
		const FVector Middle = Points[Index] + FVector(0.f, 0.f, 4.f);
		Strip.AddCorner(Middle - Side * CrackHalfWidth, FVector2D(-1, Along), EFireCard::Crack, 0.f, Along, 1.f);
		Strip.AddCorner(Middle + Side * CrackHalfWidth, FVector2D(1, Along), EFireCard::Crack, 0.f, Along, 1.f);
		if (Index > 0)
		{
			const int32 A = Index * 2 - 2;
			Strip.Triangles.Append({ A, A + 2, A + 1, A + 1, A + 2, A + 3 });
		}
	}
	Strip.Send(*Crack);
	Crack->SetMaterial(0, FireMaterial);
}
