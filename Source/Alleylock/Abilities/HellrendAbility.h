#pragma once

#include "CoreMinimal.h"
#include "Abilities/AreaAbility.h"
#include "VFX/FireWall.h"
#include "HellrendAbility.generated.h"

/**
 * The Assassin's ultimate (Hellrend): she charges her katana, drives it into the ground and a
 * long, thin wall of fire races away from it.
 *
 *   Charge    Delay seconds: the lane is shown, a glowing crack creeps along it and the blade burns.
 *   Eruption  the ordinary line hit of UAreaAbility, step by step: full damage and the burn.
 *   Wall      stays for Fire.BurnTime. Walking into it sets you on fire too, but without the big
 *             hit. Each cast can burn an enemy only once.
 *
 * If she dies while charging, nothing erupts.
 *
 * OOP: INHERITANCE + POLYMORPHISM. The line, its steps, the warning and the aim preview come from
 * UAreaAbility. This class extends Activate() (shows the charge) and StartLine() (keeps the wall
 * burning), both calling Super, and overrides GetEffectiveRange().
 */
UCLASS()
class ALLEYLOCK_API UHellrendAbility : public UAreaAbility
{
	GENERATED_BODY()

public:
	UHellrendAbility();

	/** Look and timing of the fire. Its colour is Effect Colour. Race Time is worked out from the line's steps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Hellrend")
	FFireWallSettings Fire;

	/** The burning wall, from the strike until it dies down (its file is as long as Fire > Burn Time). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Sounds")
	ESfx BurnSound = ESfx::HellrendBurn;

	/** Seconds between two checks for enemies walking into the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Hellrend", meta = (ClampMin = "0.02"))
	float WallCheckInterval = 0.1f;

	/** The bot only casts it this close (share of Line Length); from further away it is too easy to dodge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Hellrend", meta = (ClampMin = "0.1", ClampMax = "1"))
	float BotRangeShare = 0.55f;

	/** Camera kick (cm) on the caster's screen when the sword hits the ground. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Hellrend", meta = (ClampMin = "0"))
	float StrikeShake = 26.f;

	virtual float GetEffectiveRange() const override { return LineLength * BotRangeShare; }

protected:
	virtual bool Activate(const FVector& AimTarget) override;
	virtual void StartLine() override;

private:
	/** Sets enemies standing in the wall on fire, if this cast hasn't hit them yet. */
	void BurnEnemiesInWall();

	/** Points on the floor along the line, so the fire follows bumps. */
	TArray<FVector> FindFloorAlongLine() const;

	TWeakObjectPtr<AFireWall> Wall;
	FTimerHandle WallTimer;
	double WallEndTime = 0.0;
};
