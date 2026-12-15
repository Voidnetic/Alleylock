#pragma once

#include "CoreMinimal.h"
#include "Combat/Projectile.h"
#include "SwordWave.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

/**
 * The crescent of energy a melee hero's sword throws forward on every basic
 * attack. Flies a short distance, passes through enemies (hitting each one
 * once for the basic attack's damage) and stops at walls.
 *
 * OOP: INHERITANCE + POLYMORPHISM. A specialised AProjectile: it overrides
 * CanHit (skip the swing's own target and anyone already hit) and
 * HandleImpact (damage, but keep flying instead of being used up). The base
 * class still does the movement, range and wall handling.
 */
UCLASS()
class ALLEYLOCK_API ASwordWave : public AProjectile
{
	GENERATED_BODY()

public:
	ASwordWave();

	/** This actor was already hit by the swing itself: the wave flies through it without hitting it again. */
	void SetPassThrough(AActor* Actor) { PassThroughActor = Actor; }

protected:
	virtual void BeginPlay() override;
	virtual bool CanHit(const AActor* Target) const override;
	virtual void HandleImpact(AActor* Target) override;

	/** Plays the wave visual (NS_SwordWave). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> Effect;

	/** Niagara system for the wave. Its user parameter "Colour" gets WaveColour. */
	UPROPERTY(EditDefaultsOnly, Category = "Sword Wave")
	TSoftObjectPtr<UNiagaraSystem> WaveEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Sword Wave")
	FLinearColor WaveColour = FLinearColor(0.35f, 0.75f, 1.f);

	/** Half the width of the wave's hit area. */
	UPROPERTY(EditDefaultsOnly, Category = "Sword Wave", meta = (ClampMin = "1"))
	float HitRadius = 55.f;

private:
	TWeakObjectPtr<AActor> PassThroughActor;
	TArray<TWeakObjectPtr<AActor>> AlreadyHit;
};
