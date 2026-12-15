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

		const float Target = Fade.bBlocking ? FadedOpacity : 1.f;
		SetOpacity(Fade, FMath::FInterpConstantTo(Fade.Opacity, Target, DeltaTime, FadeSpeed));

		if (!Fade.bBlocking && Fade.Opacity >= 1.f)
		{
			Restore(Fade);
			Fades.RemoveAtSwap(Index);
		}
	}
}

void UCameraFadeSubsystem::MarkBlockers(const FVector& CameraLocation, const APawn* Hero)
{
	const FVector HeroLocation = Hero->GetActorLocation();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraFade), /*bTraceComplex=*/false, Hero);
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);

	// An object-type sweep returns every mesh along the way, not just the first.
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, CameraLocation, HeroLocation, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(TraceRadius), Params);

	// Never fade the floor the hero stands on.
	const UObject* Floor = Hero->GetMovementBaseObject();

	for (const FHitResult& Hit : Hits)
	{
		UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
		if (!Mesh || Mesh == Floor || !Mesh->IsVisible() || Cast<APawn>(Mesh->GetOwner()))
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
	SetOpacity(Fade, 1.f);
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

void UCameraFadeSubsystem::SetOpacity(FFadedMesh& Fade, float Opacity) const
{
	Fade.Opacity = Opacity;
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
