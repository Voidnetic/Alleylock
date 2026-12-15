#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_TeamEffect.generated.h"

class UNiagaraSystem;

/**
 * Placed on an ability montage to leave an effect on the ground that the
 * hero's team and the enemy team see differently (an ATeamVisibleEffect):
 * e.g. the Assassin's smoke cloud, see-through for her team, a dark wall for
 * the enemy. It stays where it was dropped for Lifetime seconds, then fades.
 * Optionally it heals the hero's team while they stand inside it.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Like UAnimNotify_HeroEffect, it overrides
 * UAnimNotify::Notify.
 */
UCLASS(meta = (DisplayName = "Team Effect"))
class ALLEYLOCK_API UAnimNotify_TeamEffect : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

	/** What the hero's own team sees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<UNiagaraSystem> FriendlyEffect;

	/** What the other team sees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<UNiagaraSystem> EnemyEffect;

	/** Seconds the effect keeps going before it fades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0.1"))
	float Lifetime = 3.f;

	/** Hand both effects this User.Radius instead of the radius saved in them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	bool bOverrideRadius = false;

	/** Size of the area in cm: the effects' User.Radius (if overridden) and the healing area. 200 = the smoke's saved size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float Radius = 200.f;

	/**
	 * Share of max health per second healed on the hero's team while they stand
	 * within Radius (0.04 = 4% a second). Stops once the effect starts fading. 0 = no healing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0", ClampMax = "1"))
	float HealPerSecond = 0.f;

	/** Seconds to fade out once Lifetime is up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float FadeOutTime = 1.5f;

	/** Moves the effect from the hero's feet, in hero space (X forward, Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	FVector Offset = FVector::ZeroVector;
};
