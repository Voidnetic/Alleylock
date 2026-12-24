#pragma once

#include "CoreMinimal.h"
#include "Abilities/AreaAbility.h"
#include "VFX/LightningStrike.h"
#include "ThunderstormAbility.generated.h"

/**
 * The Mage's ultimate (Thunderstorm): small lightning bolts strike one after another in a
 * circle around her, then the grand bolt comes down at the aim point.
 *
 *   Ring    RingBolts bolts, RingRadius from where she cast it, going round the circle. The
 *           first lands after RingStartDelay, the rest RingInterval apart. Each hits enemies
 *           within RingBoltRadius for RingDamageShare of the ultimate's damage (no slow).
 *   Finish  the ordinary area hit of UAreaAbility after Delay: full damage and the slow.
 *
 * Every spot shows a warning on the floor from the cast on, so both parts can be dodged.
 *
 * OOP: INHERITANCE + POLYMORPHISM. The finish, its warning, the range and the aim preview all
 * come from UAreaAbility. This class extends Activate() with the ring (and calls Super) and
 * overrides PlayHitEffects() to show the grand bolt.
 */
UCLASS()
class ALLEYLOCK_API UThunderstormAbility : public UAreaAbility
{
	GENERATED_BODY()

public:
	UThunderstormAbility();

	/** Number of small bolts around the hero. 0 = only the grand bolt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm", meta = (ClampMin = "0"))
	int32 RingBolts = 6;

	/** Distance (cm) from the hero to the small bolts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm", meta = (ClampMin = "0"))
	float RingRadius = 350.f;

	/** Each small bolt hits enemies this close to it (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm", meta = (ClampMin = "0"))
	float RingBoltRadius = 150.f;

	/** Damage of one small bolt as a share of the grand bolt's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm", meta = (ClampMin = "0"))
	float RingDamageShare = 0.2f;

	/** Seconds from the cast to the first small bolt. The last one should land before Delay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm", meta = (ClampMin = "0.01"))
	float RingStartDelay = 0.25f;

	/** Seconds between one small bolt and the next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm", meta = (ClampMin = "0.01"))
	float RingInterval = 0.1f;

	/** Look of the small bolts (colour = Effect Colour). Ground Radius is set to Ring Bolt Radius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm|Look")
	FLightningStrikeSettings RingBoltLook;

	/** Look of the grand bolt. Ground Radius is set to Radius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm|Look")
	FLightningStrikeSettings GrandBoltLook;

	/** Camera kick (cm) on the caster's screen with each small bolt and with the grand one. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm|Look", meta = (ClampMin = "0"))
	float RingShake = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Thunderstorm|Look", meta = (ClampMin = "0"))
	float GrandShake = 32.f;

protected:
	virtual bool Activate(const FVector& AimTarget) override;
	virtual void PlayHitEffects(const FVector& Center) override;

private:
	/** The next small bolt: damage and lightning. */
	void StrikeNextRingBolt();

	/** Where small bolt number Index lands (at the hero's height, like the other hit centres). */
	FVector GetRingPoint(int32 Index) const;

	/** One bolt of lightning on the floor under Location. */
	void SpawnBolt(const FVector& Location, FLightningStrikeSettings Look, float GroundRadius) const;

	void ShakeCamera(float Strength, float Seconds) const;

	FTimerHandle RingTimer;
	FVector RingCentre = FVector::ZeroVector;
	FVector RingForward = FVector::ForwardVector;
	int32 RingBoltsDone = 0;
};
