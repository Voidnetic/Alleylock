#include "Animation/AnimNotify_TeamEffect.h"
#include "Animation/HeroEffectPlacement.h"
#include "Combat/Damageable.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "VFX/TeamVisibleEffect.h"

void UAnimNotify_TeamEffect::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const FTransform Spawn = HeroEffectPlacement::GetFeetTransform(Owner, Offset, FRotator::ZeroRotator);

	// The animation editor's preview has no teams or players: just show the friendly version.
	if (!World->IsGameWorld())
	{
		if (FriendlyEffect)
		{
			UNiagaraComponent* Preview = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, FriendlyEffect, Spawn.GetLocation(), Spawn.Rotator());
			if (Preview && bOverrideRadius)
			{
				Preview->SetVariableFloat(TEXT("User.Radius"), Radius);
			}
		}
		return;
	}

	const IDamageable* Unit = Cast<IDamageable>(Owner);
	const ETeam Team = Unit ? Unit->GetTeam() : ETeam::Neutral;
	ATeamVisibleEffect* Effect = ATeamVisibleEffect::Spawn(World, Team, FriendlyEffect, EnemyEffect, Spawn, Lifetime, 0.f, nullptr, FadeOutTime);
	if (!Effect)
	{
		return;
	}
	if (bOverrideRadius)
	{
		Effect->SetFloatParameter(TEXT("User.Radius"), Radius);
	}
	Effect->StartHealingArea(Radius, HealPerSecond);
}

FString UAnimNotify_TeamEffect::GetNotifyName_Implementation() const
{
	return FriendlyEffect ? FriendlyEffect->GetName() : TEXT("Team Effect");
}
