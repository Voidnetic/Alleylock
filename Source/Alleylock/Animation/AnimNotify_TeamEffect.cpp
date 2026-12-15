#include "Animation/AnimNotify_TeamEffect.h"
#include "Animation/HeroEffectPlacement.h"
#include "Combat/Damageable.h"
#include "Components/SkeletalMeshComponent.h"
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
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, FriendlyEffect, Spawn.GetLocation(), Spawn.Rotator());
		}
		return;
	}

	const IDamageable* Unit = Cast<IDamageable>(Owner);
	const ETeam Team = Unit ? Unit->GetTeam() : ETeam::Neutral;
	ATeamVisibleEffect::Spawn(World, Team, FriendlyEffect, EnemyEffect, Spawn, Lifetime, 0.f, nullptr, FadeOutTime);
}

FString UAnimNotify_TeamEffect::GetNotifyName_Implementation() const
{
	return FriendlyEffect ? FriendlyEffect->GetName() : TEXT("Team Effect");
}
