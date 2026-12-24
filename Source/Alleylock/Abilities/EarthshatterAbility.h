#pragma once

#include "CoreMinimal.h"
#include "Abilities/AreaAbility.h"
#include "EarthshatterAbility.generated.h"

/**
 * The Tank's ultimate (Earthshatter): a slam that throws enemies outward through ring after
 * ring of rocks, each ring bigger than the one before.
 *
 *   Slam     after Delay, the ordinary area hit of UAreaAbility on everyone inside Radius: full
 *            damage and the stun. It knocks them back onto the first ring's spot.
 *   Rings    RingInterval later the first ring of rocks bursts out under them, hits them for
 *            RingDamageShare of the damage and throws them onto the next ring's spot, and so
 *            on. The last ring only hits. Each ring catches everyone between the ring before
 *            it and itself, so an enemy who was too far away for the slam can still get caught.
 *
 * Heroes and minions get thrown; towers and cores only take the damage.
 *
 * OOP: INHERITANCE + POLYMORPHISM. The slam, the stun and the warning come from UAreaAbility.
 * This class extends Detonate() with the knockback and the rings, and overrides PlayHitEffects()
 * (the rings replace the single ring of rocks) and GetAimPreview() (shows how far the rings reach).
 */
UCLASS()
class ALLEYLOCK_API UEarthshatterAbility : public UAreaAbility
{
	GENERATED_BODY()

public:
	/** Distance (cm) of each ring from the slam, nearest first. One entry per ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter")
	TArray<float> RingDistances = { 250.f, 450.f, 650.f };

	/** A ring still hits enemies this far outside it (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter", meta = (ClampMin = "0"))
	float RingReach = 90.f;

	/** Seconds from the slam to the first ring, and from each ring to the next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter", meta = (ClampMin = "0.1"))
	float RingInterval = 0.4f;

	/** Damage of one ring as a share of the slam's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter", meta = (ClampMin = "0"))
	float RingDamageShare = 0.25f;

	/** Stun (seconds) from each ring. Keep it above Ring Interval, so nobody walks off mid-throw. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter", meta = (ClampMin = "0"))
	float RingStun = 0.5f;

	/** Rocks of the first and the last ring, as a share of Rock Scale. Rings in between are in between. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter|Look", meta = (ClampMin = "0.1"))
	float FirstRingRockSize = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter|Look", meta = (ClampMin = "0.1"))
	float LastRingRockSize = 1.25f;

	/** Gap (cm) between full-size rocks in a ring; bigger rocks stand further apart. (Ring Rock Count is not used here.) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter|Look", meta = (ClampMin = "20"))
	float RockSpacing = 160.f;

	/** Camera kick (cm) on the caster's screen: the slam, and each ring. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter|Look", meta = (ClampMin = "0"))
	float SlamShake = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Earthshatter|Look", meta = (ClampMin = "0"))
	float RingShake = 16.f;

	/** How far the slam hits, plus the circle the last ring reaches. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

protected:
	virtual void Detonate(FVector Center) override;
	virtual void PlayHitEffects(const FVector& Center) override;

private:
	/** The next ring: rocks, damage, stun and the throw to the ring after it. */
	void EruptNextRing();

	/** Throws one unit straight away from the slam until it is Distance from it. */
	void ThrowTo(AActor* Target, float Distance) const;

	void SpawnRing(int32 Index) const;

	/** How far out ring Index hits. Index -1 = 0. */
	float GetRingEdge(int32 Index) const;

	void ShakeCamera(float Strength, float Seconds) const;

	FTimerHandle RingTimer;
	FVector SlamCentre = FVector::ZeroVector;
	int32 RingsDone = 0;
};
