#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HitFlashSubsystem.generated.h"

class AMobaCharacter;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Makes heroes and minions glow red for a moment whenever they take damage.
 * Runs by itself in every game world, nothing to place.
 *
 * It asks every unit how long ago it was last damaged
 * (AMobaCharacter::GetTimeSinceLastDamaged) and, while that is less than
 * FlashDuration, lays a red see-through material (M_HitFlash) over its model
 * that fades out. The unit's own materials are never touched, so it works for
 * every hero and minion without setting anything up on them.
 *
 * Values live in Config/DefaultGame.ini under
 * [/Script/Alleylock.HitFlashSubsystem] (defaults below if missing).
 *
 * OOP: INHERITANCE. Derives from UTickableWorldSubsystem and overrides
 *      Initialize / Tick / DoesSupportWorldType (POLYMORPHISM).
 * OOP: ENCAPSULATION. Only uses AMobaCharacter's public getter, so the damage
 *      code does not know the flash exists.
 */
UCLASS(Config = Game)
class ALLEYLOCK_API UHitFlashSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Turn the whole effect on or off. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Hit Flash")
	bool bEnabled = true;

	/** Glow colour (above 1 = brighter). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Hit Flash")
	FLinearColor FlashColour = FLinearColor(4.f, 0.08f, 0.04f);

	/** Seconds the glow takes to fade out after a hit. */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Hit Flash", meta = (ClampMin = "0.02"))
	float FlashDuration = 0.25f;

	/** How solid the glow is at the moment of the hit (0 = invisible, 1 = strongest). */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Hit Flash", meta = (ClampMin = "0", ClampMax = "1"))
	float FlashStrength = 0.85f;

	/** Needs a vector parameter "Colour" and a scalar parameter "Intensity". */
	UPROPERTY(Config, EditAnywhere, Category = "VFX|Hit Flash")
	TSoftObjectPtr<UMaterialInterface> FlashMaterial;

private:
	/** Puts the glow over every model mesh of the unit; null takes it off again. */
	static void SetOverlay(const AMobaCharacter* Unit, UMaterialInterface* Overlay);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LoadedMaterial;

	/** Units glowing right now, each with its own material so they fade separately. */
	UPROPERTY(Transient)
	TMap<TWeakObjectPtr<AMobaCharacter>, TObjectPtr<UMaterialInstanceDynamic>> Flashing;
};
