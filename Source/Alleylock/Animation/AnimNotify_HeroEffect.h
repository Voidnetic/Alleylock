#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_HeroEffect.generated.h"

class UNiagaraSystem;

/**
 * Placed on an ability montage to play a Niagara effect at an exact moment
 * of the animation (the frame the blade swings, the slam lands...).
 * The effect spawns at the hero's feet, turned the way the hero faces, so in
 * the effect X is forward, Y is right and Z is up.
 *
 * OOP: INHERITANCE + POLYMORPHISM. Extends Unreal's UAnimNotify and overrides
 * its virtual Notify(), which the animation system calls when the montage
 * reaches the notify.
 */
UCLASS(meta = (DisplayName = "Hero Effect"))
class ALLEYLOCK_API UAnimNotify_HeroEffect : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<UNiagaraSystem> Effect;

	/** Moves the effect from the hero's feet, in hero space (X forward, Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	FVector Offset = FVector::ZeroVector;

	/** Extra turn on top of the hero's facing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	FRotator Rotation = FRotator::ZeroRotator;

	/** Follow the hero while it plays. Off: it stays where it started. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	bool bAttachToHero = true;

	/** Hand the effect User.Colour (otherwise it keeps the colour saved in the effect). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	bool bOverrideColour = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (EditCondition = "bOverrideColour"))
	FLinearColor Colour = FLinearColor(0.08f, 1.f, 0.12f);

	/** Hand the effect User.Radius, e.g. the ability's hit radius (otherwise it keeps the radius saved in the effect). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	bool bOverrideRadius = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect", meta = (EditCondition = "bOverrideRadius", ClampMin = "0"))
	float Radius = 300.f;
};
