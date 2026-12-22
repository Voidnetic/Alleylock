#include "VFX/AfterimageEffect.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AAfterimageEffect::AAfterimageEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorEnableCollision(false);

	Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCastShadow(false);
	Body->bReceivesDecals = false;
	Body->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GhostMaterial(TEXT("/Game/VFX/Blink/M_Afterimage.M_Afterimage"));
	if (GhostMaterial.Succeeded())
	{
		Material = GhostMaterial.Object;
	}
}

AAfterimageEffect* AAfterimageEffect::SpawnFrom(TSubclassOf<AAfterimageEffect> Class, USkeletalMeshComponent* Source,
	const FTransform& MeshTransform, const FLinearColor& Colour, float Duration)
{
	UWorld* World = Source ? Source->GetWorld() : nullptr;
	if (!World || !Class || !Source->GetSkeletalMeshAsset())
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAfterimageEffect* Ghost = World->SpawnActor<AAfterimageEffect>(Class, MeshTransform, Params);
	if (!Ghost)
	{
		return nullptr;
	}
	if (!Ghost->Material)
	{
		Ghost->Destroy(); // without its see-through material it would look like a second hero
		return nullptr;
	}

	Ghost->Lifetime = FMath::Max(0.01f, Duration);
	Ghost->Body->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
	Ghost->Body->CopyPoseFromSkeletalComponent(Source);

	Ghost->DynamicMaterial = UMaterialInstanceDynamic::Create(Ghost->Material, Ghost);
	Ghost->DynamicMaterial->SetVectorParameterValue(TEXT("Colour"), Colour);
	Ghost->DynamicMaterial->SetScalarParameterValue(TEXT("Opacity"), Ghost->StartOpacity);
	for (int32 Slot = 0; Slot < Ghost->Body->GetNumMaterials(); ++Slot)
	{
		Ghost->Body->SetMaterial(Slot, Ghost->DynamicMaterial);
	}
	return Ghost;
}

void AAfterimageEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}
	if (DynamicMaterial)
	{
		DynamicMaterial->SetScalarParameterValue(TEXT("Opacity"), StartOpacity * FMath::Square(1.f - Age / Lifetime));
	}
}
