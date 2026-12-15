#include "Camera/CameraFadeSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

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
		Fade.bBlocking = false;
	}

	// One sweep per local player (split screen has two cameras).
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController() && PC->PlayerCameraManager && PC->GetPawn())
		{
			MarkBlockers(PC->PlayerCameraManager->GetCameraLocation(), PC->GetPawn());
		}
	}

	// Fade blockers out and everything else back in; drop entries that are solid again.
	for (int32 Index = Fades.Num() - 1; Index >= 0; --Index)
	{
		FFadedMesh& Fade = Fades[Index];
		if (!Fade.Mesh.IsValid())
		{
			Fades.RemoveAtSwap(Index);
			continue;
		}

		// Progress moves linearly over FadeTime; SetProgress eases it so the fade starts and ends softly.
		const float Step = FadeTime > 0.f ? DeltaTime / FadeTime : 1.f;
		const float Target = Fade.bBlocking ? 1.f : 0.f;
		SetProgress(Fade, FMath::FInterpConstantTo(Fade.Progress, Target, 1.f, Step));

		if (!Fade.bBlocking && Fade.Progress <= 0.f)
		{
			Restore(Fade);
			Fades.RemoveAtSwap(Index);
		}
	}
}

void UCameraFadeSubsystem::MarkBlockers(const FVector& CameraLocation, const APawn* Hero)
{
	const FVector HeroLocation = Hero->GetActorLocation();

	// Feet = bottom of the hero's collision; ground targets sit just above it so sweeps don't touch the floor.
	const FBoxSphereBounds& HeroBounds = Hero->GetRootComponent()->Bounds;
	const float FeetZ = HeroBounds.Origin.Z - HeroBounds.BoxExtent.Z;
	const float GroundZ = FeetZ + TraceRadius + 10.f;

	// 1. The hero itself.
	SweepAndMark(CameraLocation, HeroLocation, Hero, FeetZ);

	if (ClearRadius <= 0.f)
	{
		return;
	}

	// 2. Ground around the hero on the camera's side (and to the left/right), so walls
	//    between the camera and the hero's surroundings fade too.
	FVector ToCamera = (CameraLocation - HeroLocation).GetSafeNormal2D();
	if (ToCamera.IsNearlyZero())
	{
		ToCamera = FVector(-1.f, 0.f, 0.f); // camera straight overhead: any direction works
	}
	const FVector Side = FVector::CrossProduct(FVector::UpVector, ToCamera);
	const FVector Directions[] = {
		ToCamera, (ToCamera + Side).GetSafeNormal(), (ToCamera - Side).GetSafeNormal(), Side, -Side
	};
	for (const FVector& Direction : Directions)
	{
		FVector Target = HeroLocation + Direction * ClearRadius;
		Target.Z = GroundZ;
		SweepAndMark(CameraLocation, Target, Hero, FeetZ);
	}

	// 3. The ground under the camera and halfway to it: that's the bottom of the screen.
	const FVector UnderCamera(CameraLocation.X, CameraLocation.Y, GroundZ);
	const FVector HeroGround(HeroLocation.X, HeroLocation.Y, GroundZ);
	SweepAndMark(CameraLocation, UnderCamera, Hero, FeetZ);
	SweepAndMark(CameraLocation, (UnderCamera + HeroGround) * 0.5f, Hero, FeetZ);
}

void UCameraFadeSubsystem::SweepAndMark(const FVector& Start, const FVector& End, const APawn* Hero, float FeetZ)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraFade), /*bTraceComplex=*/false, Hero);
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);

	// An object-type sweep returns every mesh along the way, not just the first.
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(TraceRadius), Params);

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
		if (FFadedMesh* Fade = FindOrAddFade(Mesh))
		{
			Fade->bBlocking = true;
		}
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

	// Otherwise the first texture it uses that isn't a normal map or mask.
	TArray<UTexture*> Used;
	Material->GetUsedTextures(Used);
	for (UTexture* Texture : Used)
	{
		if (Texture && Texture->CompressionSettings != TC_Normalmap && Texture->CompressionSettings != TC_Masks)
		{
			return Texture;
		}
	}
	return nullptr;
}
