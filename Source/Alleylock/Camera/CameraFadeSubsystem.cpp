#include "Camera/CameraFadeSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Structures/Structure.h"

namespace CameraFade
{
	const FName TextureParam(TEXT("SlateUI"));
	const FName TintParam(TEXT("TintColorAndOpacity"));
	const FName OpacityFromTextureParam(TEXT("OpacityFromTexture"));
}

void UCameraFadeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// The engine's translucent 3D-widget material: unlit, see-through, takes a texture and a tint.
	if (FadeMaterial.IsNull())
	{
		FadeMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
			TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent")));
	}
	LoadedFadeMaterial = FadeMaterial.LoadSynchronous();
	WhiteTexture = LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
}

void UCameraFadeSubsystem::Deinitialize()
{
	for (FFadedMesh& Fade : Fades)
	{
		Restore(Fade);
	}
	Fades.Reset();
	Super::Deinitialize();
}

bool UCameraFadeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UCameraFadeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCameraFadeSubsystem, STATGROUP_Tickables);
}

void UCameraFadeSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World || !LoadedFadeMaterial)
	{
		return;
	}

	for (FFadedMesh& Fade : Fades)
	{
		Fade.Coverage = 0.f;
	}

	// Check each local player's hero (split screen has two cameras).
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController() && PC->PlayerCameraManager && PC->GetPawn()
			&& PC->GetViewTarget() == PC->GetPawn()) // not on the title screen, whose camera isn't on the hero
		{
			MarkBlockers(PC->PlayerCameraManager->GetCameraLocation(), PC->GetPawn());
		}
	}

	// Each mesh's fade follows how much of the hero it hides; solid again -> real materials back.
	const float Step = FadeTime > 0.f ? DeltaTime / FadeTime : 1.f;
	for (int32 Index = Fades.Num() - 1; Index >= 0; --Index)
	{
		FFadedMesh& Fade = Fades[Index];
		if (!Fade.Mesh.IsValid())
		{
			Fades.RemoveAtSwap(Index);
			continue;
		}

		const float Target = FullFadeCoverage > 0.f ? FMath::Clamp(Fade.Coverage / FullFadeCoverage, 0.f, 1.f) : 1.f;
		SetProgress(Fade, FMath::FInterpConstantTo(Fade.Progress, Target, 1.f, Step));

		if (Fade.Coverage <= 0.f && Fade.Progress <= 0.f)
		{
			Restore(Fade);
			Fades.RemoveAtSwap(Index);
		}
	}
}

void UCameraFadeSubsystem::MarkBlockers(const FVector& CameraLocation, const APawn* Hero)
{
	// The hero's collision capsule: sample a 3 x 3 grid on it, as seen from the camera.
	const FBoxSphereBounds& HeroBounds = Hero->GetRootComponent()->Bounds;
	const FVector Center = HeroBounds.Origin;
	const float HalfHeight = HeroBounds.BoxExtent.Z;
	const float Radius = FMath::Min(HeroBounds.BoxExtent.X, HeroBounds.BoxExtent.Y);
	const float FeetZ = Center.Z - HalfHeight;

	FVector Right = FVector::CrossProduct(FVector::UpVector, Center - CameraLocation).GetSafeNormal();
	if (Right.IsNearlyZero())
	{
		Right = FVector::RightVector; // camera straight overhead
	}

	const float Columns[] = { -0.8f, 0.f, 0.8f };  // left edge, middle, right edge (x radius)
	const float Rows[] = { -0.7f, 0.f, 0.8f };     // near the feet, waist, near the head (x half height)
	constexpr float NumSamples = 9.f;

	TMap<UStaticMeshComponent*, int32> HiddenCount;
	TArray<UStaticMeshComponent*> Meshes;
	for (const float Row : Rows)
	{
		for (const float Column : Columns)
		{
			const FVector Point = Center + Right * (Column * Radius) + FVector(0.f, 0.f, Row * HalfHeight);
			Meshes.Reset();
			FindBlockers(CameraLocation, Point, Hero, FeetZ, Meshes);
			for (UStaticMeshComponent* Mesh : Meshes)
			{
				++HiddenCount.FindOrAdd(Mesh);
			}
		}
	}

	for (const TPair<UStaticMeshComponent*, int32>& Pair : HiddenCount)
	{
		if (FFadedMesh* Fade = FindOrAddFade(Pair.Key))
		{
			// Two players behind the same wall: the one hidden more wins.
			Fade->Coverage = FMath::Max(Fade->Coverage, Pair.Value / NumSamples);
		}
	}
}

void UCameraFadeSubsystem::FindBlockers(const FVector& Start, const FVector& End, const APawn* Hero, float FeetZ,
	TArray<UStaticMeshComponent*>& OutMeshes) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraFade), /*bTraceComplex=*/false, Hero);
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);

	// An object-type trace returns every mesh along the line, not just the first.
	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, End, Objects, Params);

	// Towers and cores: their models are on a channel of their own (see AStructure::BeginPlay), traced
	// against the real shape because it is thin at the bottom and wide on top.
	FCollisionQueryParams StructureParams(SCENE_QUERY_STAT(CameraFadeStructures), /*bTraceComplex=*/true, Hero);
	TArray<FHitResult> StructureHits;
	GetWorld()->LineTraceMultiByObjectType(StructureHits, Start, End, FCollisionObjectQueryParams(AStructure::ModelTraceChannel), StructureParams);
	Hits.Append(StructureHits);

	const UObject* StandingOn = Hero->GetMovementBaseObject();

	for (const FHitResult& Hit : Hits)
	{
		UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
		if (!Mesh || Mesh == StandingOn || !Mesh->IsVisible() || Cast<APawn>(Mesh->GetOwner()))
		{
			continue;
		}
		// Floors, spawn pads and anything else flat at the hero's feet stay solid.
		if (Mesh->Bounds.GetBox().Max.Z <= FeetZ + FloorHeight)
		{
			continue;
		}
		OutMeshes.AddUnique(Mesh);
	}
}

FFadedMesh* UCameraFadeSubsystem::FindOrAddFade(UStaticMeshComponent* Mesh)
{
	for (FFadedMesh& Fade : Fades)
	{
		if (Fade.Mesh.Get() == Mesh)
		{
			return &Fade;
		}
	}

	const int32 NumSlots = Mesh->GetNumMaterials();
	if (NumSlots == 0)
	{
		return nullptr;
	}

	FFadedMesh& Fade = Fades.AddDefaulted_GetRef();
	Fade.Mesh = Mesh;
	for (int32 Slot = 0; Slot < NumSlots; ++Slot)
	{
		UMaterialInterface* Original = Mesh->GetMaterial(Slot);
		UTexture* Texture = FindColorTexture(Original);

		UMaterialInstanceDynamic* FadeMID = UMaterialInstanceDynamic::Create(LoadedFadeMaterial, this);
		FadeMID->SetTextureParameterValue(CameraFade::TextureParam, Texture ? Texture : WhiteTexture.Get());
		FadeMID->SetScalarParameterValue(CameraFade::OpacityFromTextureParam, 0.f);

		Fade.OriginalMaterials.Add(Original);
		Fade.FadeMaterials.Add(FadeMID);
		Mesh->SetMaterial(Slot, FadeMID);
	}
	SetProgress(Fade, 0.f);
	return &Fade;
}

void UCameraFadeSubsystem::Restore(FFadedMesh& Fade)
{
	if (UStaticMeshComponent* Mesh = Fade.Mesh.Get())
	{
		for (int32 Slot = 0; Slot < Fade.OriginalMaterials.Num(); ++Slot)
		{
			Mesh->SetMaterial(Slot, Fade.OriginalMaterials[Slot]);
		}
	}
}

void UCameraFadeSubsystem::SetProgress(FFadedMesh& Fade, float Progress) const
{
	Fade.Progress = Progress;
	// Smoothstep: slow at the start and end of the fade, quicker in the middle.
	const float Opacity = FMath::Lerp(1.f, FadedOpacity, FMath::SmoothStep(0.f, 1.f, Progress));
	const FLinearColor Tint(FadeTint.R, FadeTint.G, FadeTint.B, Opacity);
	for (UMaterialInstanceDynamic* FadeMID : Fade.FadeMaterials)
	{
		FadeMID->SetVectorParameterValue(CameraFade::TintParam, Tint);
	}
}

UTexture* UCameraFadeSubsystem::FindColorTexture(const UMaterialInterface* Material)
{
	if (!Material)
	{
		return nullptr;
	}

	// Common names for a colour texture parameter.
	static const FName Names[] = {
		TEXT("BaseColor"), TEXT("Base Color"), TEXT("BaseColorTexture"), TEXT("BaseTexture"),
		TEXT("Diffuse"), TEXT("DiffuseTexture"), TEXT("Albedo"), TEXT("Texture"), TEXT("Color")
	};
	for (const FName& Name : Names)
	{
		UTexture* Texture = nullptr;
		if (Material->GetTextureParameterValue(FHashedMaterialParameterInfo(Name), Texture) && Texture)
		{
			return Texture;
		}
	}

	// Otherwise the first texture it uses that isn't a normal map or mask (some of those are only recognisable by name).
	const auto IsDataMap = [](const UTexture& Texture)
	{
		const FString Name = Texture.GetName();
		return Name.Contains(TEXT("roughness")) || Name.Contains(TEXT("metallic")) || Name.Contains(TEXT("normal"));
	};
	TArray<UTexture*> Used;
	Material->GetUsedTextures(Used);
	for (UTexture* Texture : Used)
	{
		if (Texture && Texture->CompressionSettings != TC_Normalmap && Texture->CompressionSettings != TC_Masks && !IsDataMap(*Texture))
		{
			return Texture;
		}
	}
	return nullptr;
}
