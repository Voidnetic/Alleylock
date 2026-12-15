#include "Animation/AnimNotify_HeroEffect.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/HeroEffectPlacement.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

void UAnimNotify_HeroEffect::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (!Effect || !Owner)
	{
		return;
	}

	const FTransform Spawn = HeroEffectPlacement::GetFeetTransform(Owner, Offset, Rotation);
	UNiagaraComponent* Component = nullptr;
	if (bAttachToHero)
	{
		Component = UNiagaraFunctionLibrary::SpawnSystemAttached(Effect, Owner->GetRootComponent(), NAME_None,
			Spawn.GetLocation(), Spawn.Rotator(), EAttachLocation::KeepWorldPosition, /*bAutoDestroy=*/true);
	}
	else
	{
		Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Owner, Effect, Spawn.GetLocation(), Spawn.Rotator());
	}

	if (Component && bOverrideColour)
	{
		Component->SetVariableLinearColor(TEXT("Colour"), Colour);
	}
	if (Component && bOverrideRadius)
	{
		Component->SetVariableFloat(TEXT("Radius"), Radius);
	}
}

FString UAnimNotify_HeroEffect::GetNotifyName_Implementation() const
{
	return Effect ? Effect->GetName() : TEXT("Hero Effect");
}
