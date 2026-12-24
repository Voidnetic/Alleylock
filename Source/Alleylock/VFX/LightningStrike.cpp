#include "VFX/LightningStrike.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Corners of a bolt's cross-section. */
	constexpr int32 TubeSides = 6;

	/** The last bit of the bolt before the floor, as a height for sparks so they don't sink into it. */
	constexpr float FloorGap = 6.f;
}

ALightningStrike::ALightningStrike()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorEnableCollision(false);

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Shell = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Shell"));
	Core = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Core"));
	for (UProceduralMeshComponent* Mesh : { Shell.Get(), Core.Get() })
	{
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCastShadow(false);
		Mesh->bReceivesDecals = false;
		Mesh->SetCanEverAffectNavigation(false);
	}
	Core->SetTranslucentSortPriority(1); // always drawn over its own shell

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.f);
	Light->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BoltMaterial(TEXT("/Game/VFX/Lightning/M_Lightning.M_Lightning"));
	if (BoltMaterial.Succeeded())
	{
		Material = BoltMaterial.Object;
	}
}

ALightningStrike* ALightningStrike::Spawn(UWorld* World, const FVector& GroundPoint, const FLightningStrikeSettings& InSettings, const FLinearColor& Colour)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ALightningStrike* Strike = World->SpawnActor<ALightningStrike>(StaticClass(), GroundPoint, FRotator::ZeroRotator, Params);
	if (Strike)
	{
		Strike->Configure(InSettings, Colour);
	}
	return Strike;
}

void ALightningStrike::Configure(const FLightningStrikeSettings& InSettings, const FLinearColor& InColour)
{
	Settings = InSettings;
	BoltColour = InColour;
	if (Material)
	{
		CoreMaterial = UMaterialInstanceDynamic::Create(Material, this);
		ShellMaterial = UMaterialInstanceDynamic::Create(Material, this);
	}
	SetMaterialScalar(TEXT("Edge"), 0.f, 1.f); // the core is one solid white, the shell gets a darker rim

	// Hangs over the landing spot, high enough to light the units around it from above.
	Light->SetRelativeLocation(FVector(0.f, 0.f, FMath::Min(Settings.Height * 0.25f, 300.f)));
	Light->SetAttenuationRadius(FMath::Max(400.f, Settings.GroundRadius * 3.f));
	Light->SetLightColor(BoltColour);

	Age = 0.f;
	ShownFlash = INDEX_NONE;
	bConfigured = true;
	ShowAt(0.f);
}

void ALightningStrike::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bConfigured)
	{
		return;
	}

	Age += DeltaSeconds;
	if (Age >= Settings.FallTime + Settings.FlashTime * Settings.Flashes + Settings.FadeTime)
	{
		Destroy();
		return;
	}
	ShowAt(Age);
}

void ALightningStrike::ShowAt(float Seconds)
{
	const float SinceLanding = Seconds - Settings.FallTime;
	const int32 LastFlash = FMath::Max(1, Settings.Flashes) - 1;
	const int32 Flash = FMath::Clamp(FMath::FloorToInt32(SinceLanding / Settings.FlashTime), 0, LastFlash);
	if (Flash != ShownFlash)
	{
		ShownFlash = Flash;
		BuildBolt();
	}

	float Reveal = 2.f; // everything, sparks included
	float Width = 1.f;
	float Brightness = 1.f;
	if (SinceLanding < 0.f)
	{
		// Still falling: thinner than the strike itself, tip at Reveal.
		Reveal = FMath::Clamp(Seconds / Settings.FallTime, 0.f, 1.f);
		Width = 0.55f;
		Brightness = 0.5f;
	}
	else
	{
		// Every flash starts bright and thick and sinks back; each is a little weaker than the one before.
		const float FlashAlpha = FMath::Clamp((SinceLanding - Flash * Settings.FlashTime) / Settings.FlashTime, 0.f, 1.f);
		const float Strength = FMath::Lerp(1.f, 0.7f, static_cast<float>(Flash) / FMath::Max(1, LastFlash));
		Brightness = Strength * FMath::Lerp(1.f, 0.55f, FlashAlpha);
		Width = Strength * FMath::Lerp(1.15f, 0.8f, FlashAlpha);
		if (Flash == 0)
		{
			Reveal = 1.f + FMath::Clamp(FlashAlpha * 2.f, 0.f, 1.f); // the sparks race out over the floor
		}

		const float FadeAlpha = FMath::Clamp((SinceLanding - Settings.FlashTime * (LastFlash + 1)) / Settings.FadeTime, 0.f, 1.f);
		Width *= 1.f - FadeAlpha;
		Brightness *= 1.f - FadeAlpha * 0.6f;
	}

	SetMaterialScalar(TEXT("Reveal"), Reveal, Reveal);
	SetMaterialScalar(TEXT("Width"), Width, Width);
	SetMaterialScalar(TEXT("Glow"), 14.f * Brightness, 3.f * Brightness);
	Light->SetIntensity(SinceLanding < 0.f ? 0.f : Settings.LightIntensity * Brightness * Width);
}

void ALightningStrike::BuildBolt()
{
	CoreMesh = FTubeMesh();
	ShellMesh = FTubeMesh();

	// The cloud end is a little off to the side, so the bolt comes down at a slant.
	const float Height = Settings.Height;
	const float Offset = Height * Settings.Jaggedness;
	const FVector Cloud(FMath::FRandRange(-1.f, 1.f) * Height * 0.12f, FMath::FRandRange(-1.f, 1.f) * Height * 0.12f, Height);
	const TArray<FVector> Main = MakeJaggedPath(Cloud, FVector::ZeroVector, Offset, 6);
	const float Radius = Settings.CoreRadius;
	AddBolt(Main, Radius, Radius, 0.f, 1.f, BoltColour);

	for (int32 Index = 0; Index < Settings.SideStrands; ++Index)
	{
		// Follows the main bolt loosely: meets it at a few of its points and goes its own way in between.
		TArray<FVector> Strand;
		constexpr int32 Meetings = 4;
		const int32 Step = (Main.Num() - 1) / Meetings;
		for (int32 Part = 0; Part < Meetings; ++Part)
		{
			TArray<FVector> Piece = MakeJaggedPath(Main[Part * Step], Main[(Part + 1) * Step], Offset * 0.6f, 4);
			if (Part > 0)
			{
				Piece.RemoveAt(0); // same point as the end of the piece before
			}
			Strand.Append(Piece);
		}
		AddBolt(Strand, Radius * 0.4f, Radius * 0.4f, 0.f, 1.f, BoltColour);
	}

	for (int32 Index = 0; Index < Settings.Branches; ++Index)
	{
		// Splits off somewhere in the middle and heads down and outward, thinning to a point.
		const int32 From = FMath::RandRange(Main.Num() / 8, Main.Num() * 3 / 4);
		const float FromU = static_cast<float>(From) / (Main.Num() - 1);
		const FVector Out = FRotator(0.f, 360.f * (Index + FMath::FRand() * 0.7f) / Settings.Branches, 0.f).Vector();
		const float Length = FMath::Min(Height * FMath::FRandRange(0.15f, 0.32f), Main[From].Z * 0.9f);
		const FVector Tip = Main[From] + (Out * FMath::FRandRange(0.5f, 0.9f) - FVector::UpVector).GetSafeNormal() * Length;
		const TArray<FVector> Branch = MakeJaggedPath(Main[From], Tip, Length * 0.13f, 4);
		const float TipU = FMath::Min(1.f, FromU + Length / Height);
		AddBolt(Branch, Radius * 0.5f, 0.3f, FromU, TipU, Settings.BranchColour);

		// A twig on the branch.
		const int32 TwigFrom = Branch.Num() / 2;
		const FVector TwigDirection = (Branch.Last() - Branch[0]).GetSafeNormal() + FMath::VRand() * 0.8f;
		const FVector TwigTip = Branch[TwigFrom] + TwigDirection.GetSafeNormal() * Length * 0.35f;
		AddBolt(MakeJaggedPath(Branch[TwigFrom], TwigTip, Length * 0.05f, 3), Radius * 0.25f, 0.2f, (FromU + TipU) * 0.5f, TipU, Settings.BranchColour);
	}

	for (int32 Index = 0; Index < Settings.GroundArcs; ++Index)
	{
		const FVector Out = FRotator(0.f, 360.f * (Index + FMath::FRand() * 0.8f) / Settings.GroundArcs, 0.f).Vector();
		const float Length = Settings.GroundRadius * FMath::FRandRange(0.6f, 1.f);
		TArray<FVector> Arc = MakeJaggedPath(FVector::ZeroVector, Out * Length, Length * 0.18f, 4);
		for (int32 Point = 1; Point < Arc.Num(); ++Point)
		{
			// Hug the floor, with small hops.
			Arc[Point].Z = FloorGap + FMath::Abs(Arc[Point].Z) * 0.4f;
		}
		// Half the sparks in each colour.
		AddBolt(Arc, Radius * 0.45f, 0.3f, 1.f, 2.f, Index % 2 ? Settings.BranchColour : BoltColour);
	}

	const TArray<FProcMeshTangent> NoTangents;
	Core->CreateMeshSection_LinearColor(0, CoreMesh.Vertices, CoreMesh.Triangles, CoreMesh.Normals, CoreMesh.UVs, CoreMesh.Colours, NoTangents, false);
	Shell->CreateMeshSection_LinearColor(0, ShellMesh.Vertices, ShellMesh.Triangles, ShellMesh.Normals, ShellMesh.UVs, ShellMesh.Colours, NoTangents, false);
	Core->SetMaterial(0, CoreMaterial);
	Shell->SetMaterial(0, ShellMaterial);
}

TArray<FVector> ALightningStrike::MakeJaggedPath(const FVector& Start, const FVector& End, float Offset, int32 Splits)
{
	TArray<FVector> Path = { Start, End };
	for (int32 Round = 0; Round < Splits; ++Round)
	{
		TArray<FVector> Finer;
		Finer.Reserve(Path.Num() * 2);
		for (int32 Index = 0; Index + 1 < Path.Num(); ++Index)
		{
			// Push the middle sideways only, so the bolt never folds back on itself.
			const FVector Along = (Path[Index + 1] - Path[Index]).GetSafeNormal();
			const FVector Sideways = FVector::VectorPlaneProject(FMath::VRand(), Along).GetSafeNormal();
			Finer.Add(Path[Index]);
			Finer.Add((Path[Index] + Path[Index + 1]) * 0.5f + Sideways * Offset * FMath::FRandRange(0.4f, 1.f));
		}
		Finer.Add(Path.Last());
		Path = MoveTemp(Finer);
		Offset *= 0.52f;
	}
	return Path;
}

void ALightningStrike::AddBolt(const TArray<FVector>& Path, float StartRadius, float EndRadius, float StartU, float EndU, const FLinearColor& ShellColour)
{
	AddTube(CoreMesh, Path, StartRadius, EndRadius, StartU, EndU, FMath::Lerp(ShellColour, FLinearColor::White, 0.85f));
	AddTube(ShellMesh, Path, StartRadius * Settings.ShellScale, EndRadius * Settings.ShellScale, StartU, EndU, ShellColour);
}

void ALightningStrike::AddTube(FTubeMesh& Mesh, const TArray<FVector>& Path, float StartRadius, float EndRadius, float StartU, float EndU, const FLinearColor& Colour)
{
	const int32 First = Mesh.Vertices.Num();
	FVector Side = FVector::ZeroVector;
	for (int32 Point = 0; Point < Path.Num(); ++Point)
	{
		const FVector Before = Path[FMath::Max(0, Point - 1)];
		const FVector After = Path[FMath::Min(Path.Num() - 1, Point + 1)];
		const FVector Along = (After - Before).GetSafeNormal();

		// Carry the same side direction down the tube so it doesn't twist.
		Side = FVector::VectorPlaneProject(Side, Along).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			FVector Unused;
			Along.FindBestAxisVectors(Side, Unused);
		}
		const FVector Other = FVector::CrossProduct(Along, Side);

		const float Alpha = static_cast<float>(Point) / (Path.Num() - 1);
		const float Radius = FMath::Lerp(StartRadius, EndRadius, Alpha);
		for (int32 Corner = 0; Corner < TubeSides; ++Corner)
		{
			const float Angle = UE_TWO_PI * Corner / TubeSides;
			const FVector Normal = Side * FMath::Cos(Angle) + Other * FMath::Sin(Angle);
			Mesh.Vertices.Add(Path[Point] + Normal * Radius);
			Mesh.Normals.Add(Normal);
			Mesh.UVs.Add(FVector2D(FMath::Lerp(StartU, EndU, Alpha), Radius));
			Mesh.Colours.Add(Colour);
		}
	}

	for (int32 Point = 0; Point + 1 < Path.Num(); ++Point)
	{
		for (int32 Corner = 0; Corner < TubeSides; ++Corner)
		{
			const int32 A = First + Point * TubeSides + Corner;
			const int32 B = First + Point * TubeSides + (Corner + 1) % TubeSides;
			const int32 C = A + TubeSides;
			const int32 D = B + TubeSides;
			Mesh.Triangles.Append({ A, C, B, B, C, D });
		}
	}
}

void ALightningStrike::SetMaterialScalar(FName Name, float CoreValue, float ShellValue)
{
	if (CoreMaterial && ShellMaterial)
	{
		CoreMaterial->SetScalarParameterValue(Name, CoreValue);
		ShellMaterial->SetScalarParameterValue(Name, ShellValue);
	}
}
