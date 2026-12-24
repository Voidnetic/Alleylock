#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "ProjectileAbility.generated.h"

class AProjectile;

/** Fires a skillshot toward the aim point. Hits the first enemy in its path. */
UCLASS()
class ALLEYLOCK_API UProjectileAbility : public UAbility
{
	GENERATED_BODY()

public:
	UProjectileAbility();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Projectile")
	float ProjectileSpeed = 1800.f;

	/** Swap for a Blueprint child of AProjectile to give it a custom look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Projectile")
	TSubclassOf<AProjectile> ProjectileClass;

	/**
	 * How far through this ability's cast montage (0 = start, 1 = end) the projectile leaves the hand,
	 * so it flies in step with the animation. 0 fires the moment the ability is cast.
	 * Mana and cooldown are spent at cast time either way. Ignored when the hero has no montage for it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Projectile", meta = (ClampMin = "0", ClampMax = "1"))
	float ReleasePoint = 0.f;

	/** The moment the projectile leaves (the cast sound is the charge before it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Sounds")
	ESfx ReleaseSound = ESfx::None;

	/** See UAbility::ChooseBotAim. */
	virtual bool ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const override;

	/** The lane the projectile sweeps: as wide as the projectile and always its full flight. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

	/** The hero stands still at least until the projectile has left the hand. */
	virtual float GetCastLockDuration() const override;

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	/** Seconds from the cast until the projectile leaves (ReleasePoint of the montage's real length). */
	float GetReleaseDelay() const;

	/** How far in front of the hero's centre the projectile starts (just outside the hero's body). */
	float GetLaunchOffset() const;

	/** Spawns and launches the projectile. Called at once or by ReleaseTimer. */
	bool LaunchProjectile(FVector Direction);

	/** Fires the delayed projectile; skipped if the hero died in the meantime. */
	void ReleaseDelayedProjectile(FVector Direction);

	FTimerHandle ReleaseTimer;
};
