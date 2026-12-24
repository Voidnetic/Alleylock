#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireWall.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/** Size, look and timing of a wall of fire. */
USTRUCT(BlueprintType)
struct FFireWallSettings
{
	GENERATED_BODY()

	/** How high the flames stand once the first burst has settled (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "10"))
	float Height = 300.f;

	/** Half the width of one flame (cm). Keep it small: the wall should look like a cut, not a bonfire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "5"))
	float FlameWidth = 55.f;

	/** Distance between two flames (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "10"))
	float FlameSpacing = 28.f;

	/** Sparks that rise out of the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0"))
	int32 Embers = 70;

	/** Seconds the fire needs from the sword to the far end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.01"))
	float RaceTime = 0.28f;

	/** Seconds the wall burns, counted from the strike. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.1"))
	float BurnTime = 2.5f;

	/** Seconds the flames need to die down. The scorched crack takes a second longer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.01"))
	float FadeTime = 0.5f;

	/** Colour of the flames' edges. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	FLinearColor RimColour = FLinearColor(0.32f, 0.02f, 0.75f);

	/** Brightness of the light it throws on its surroundings. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", meta = (ClampMin = "0"))
	float LightIntensity = 60.f;
};

/**
 * A long, thin wall of fire that races along the ground, burns for a while and dies down.
 * Before that, while the caster charges, a crack creeps along the line, the weapon burns and
 * sparks are sucked into it. Purely visual: the ability that spawns it does the hitting (the
 * Assassin's Hellrend).
 *
 * The flames are flat cards. The material M_FireWall turns them to the camera, moves them and
 * draws the fire; this class only makes the cards and tells the material how old the fire is.
 * What a card is (EFireCard) travels in its texture coordinates. See-through material, so the
 * ultimate blackout does not swallow it.
 *
 * OOP: ENCAPSULATION. Callers only use the static Spawn(); mesh, material and lights are private.
 */
UCLASS()
class ALLEYLOCK_API AFireWall : public AActor
{
	GENERATED_BODY()

public:
	AFireWall();

	/** FloorPoints: evenly spaced points on the floor, first = where the fire starts. Weapon burns during the charge; may be null. */
	static AFireWall* Spawn(UWorld* World, const TArray<FVector>& FloorPoints, const FFireWallSettings& InSettings,
		const FLinearColor& Colour, float InChargeTime, UStaticMeshComponent* InWeapon);

	/** Sets it up without a running game, e.g. to take pictures of it. Spawn() uses this too. */
	UFUNCTION(BlueprintCallable, Category = "Effect")
	void Configure(const TArray<FVector>& FloorPoints, const FFireWallSettings& InSettings, const FLinearColor& Colour, float InChargeTime, UStaticMeshComponent* InWeapon);

	/** Shows the fire as it looks Seconds after the cast. Tick calls this. */
	UFUNCTION(BlueprintCallable, Category = "Effect")
	void ShowAt(float Seconds);

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Flames, sparks and the burning blade. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> Flames;

	/** The glowing crack in the floor. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> Crack;

	/** Spread along the wall. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UPointLightComponent>> Lights;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	TObjectPtr<UMaterialInterface> Material;

private:
	void BuildFlames(const TArray<FVector>& Points);
	void BuildCrack(const TArray<FVector>& Points);

	/** Tells the material where the blade is now. */
	void UpdateWeapon();

	/** The point at Share (0 to 1) of the way along the line. */
	static FVector GetPointAlong(const TArray<FVector>& Points, float Share);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FireMaterial;

	TWeakObjectPtr<UStaticMeshComponent> Weapon;
	FFireWallSettings Settings;
	float ChargeTime = 0.f;
	float Age = 0.f;
	bool bConfigured = false;
};
