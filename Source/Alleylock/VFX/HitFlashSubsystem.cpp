#include "VFX/HitFlashSubsystem.h"
#include "Characters/MobaCharacter.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void UHitFlashSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (FlashMaterial.IsNull())
	{
		FlashMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
			TEXT("/Game/VFX/HitFlash/M_HitFlash.M_HitFlash")));
	}
	LoadedMaterial = FlashMaterial.LoadSynchronous();
	if (!LoadedMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("HitFlash: material %s not found, units won't glow when hit."), *FlashMaterial.ToString());
	}
}

bool UHitFlashSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only while playing, never in the editor viewport.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHitFlashSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHitFlashSubsystem, STATGROUP_Tickables);
}

void UHitFlashSubsystem::Tick(float DeltaTime)
{
	if (!bEnabled || !LoadedMaterial)
	{
		return;
	}

	// Forget units that were destroyed mid-glow.
	for (auto It = Flashing.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}

	const float Duration = FMath::Max(0.02f, FlashDuration);
	for (TActorIterator<AMobaCharacter> It(GetWorld()); It; ++It)
	{
		AMobaCharacter* Unit = *It;
		const float Fade = 1.f - Unit->GetTimeSinceLastDamaged() / Duration; // 1 = just hit, 0 or less = over
		TObjectPtr<UMaterialInstanceDynamic>* Found = Flashing.Find(Unit);

		if (Fade <= 0.f)
		{
			if (Found)
			{
				SetOverlay(Unit, nullptr);
				Flashing.Remove(Unit);
			}
			continue;
		}

		UMaterialInstanceDynamic* Glow = Found ? Found->Get() : nullptr;
		if (!Glow)
		{
			Glow = UMaterialInstanceDynamic::Create(LoadedMaterial, this);
			Glow->SetVectorParameterValue(TEXT("Colour"), FlashColour);
			Flashing.Add(Unit, Glow);
			SetOverlay(Unit, Glow);
		}
		Glow->SetScalarParameterValue(TEXT("Intensity"), FlashStrength * Fade);
	}
}

void UHitFlashSubsystem::SetOverlay(const AMobaCharacter* Unit, UMaterialInterface* Overlay)
{
	TInlineComponentArray<UMeshComponent*> Meshes(Unit);
	for (UMeshComponent* Mesh : Meshes)
	{
		// The health arc on the floor is a mesh of the unit too, but not part of its model.
		if (!Mesh->GetName().StartsWith(TEXT("EnemyHealthArc")))
		{
			Mesh->SetOverlayMaterial(Overlay);
		}
	}
}
