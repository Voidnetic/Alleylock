#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LightningStrike.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UProceduralMeshComponent;

/** Size, shape and timing of one lightning strike. The Mage's ultimate has two: the small bolts and the grand one. */
USTRUCT(BlueprintType)
struct FLightningStrikeSettings
{
	GENERATED_BODY()

	/** How far up the bolt starts (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "100"))
	float Height = 1500.f;

	/** Radius of the white-hot core (cm). The coloured shell around it is ShellScale times as wide. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0.5"))
	float CoreRadius = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "1"))
	float ShellScale = 2.2f;

	/** How far the bolt strays from a straight line, as a share of its height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0", ClampMax = "0.5"))
	float Jaggedness = 0.09f;

	/** Forks that split off the bolt and end in the air. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0"))
	int32 Branches = 5;

	/** Thinner bolts twisting around the main one, from the same cloud to the same spot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0"))
	int32 SideStrands = 0;

	/** Sparks that crawl outward over the floor from where it lands, up to GroundRadius away. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0"))
	int32 GroundArcs = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = "0"))
	float GroundRadius = 150.f;

	/** Seconds the bolt needs from the cloud to the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.01"))
	float FallTime = 0.05f;

	/** Flashes after it lands. Each one jumps to a new jagged path, like real lightning re-striking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "1"))
	int32 Flashes = 5;

	/** Seconds per flash. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.01"))
	float FlashTime = 0.07f;

	/** Seconds the last flash takes to thin out to nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0.01"))
	float FadeTime = 0.18f;

	/** Brightness of the light it throws on the units and ground around it. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", meta = (ClampMin = "0"))
	float LightIntensity = 60.f;

	/** Colour of the forks and ground sparks. The main bolt uses the ability's Effect Colour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look")
	FLinearColor BranchColour = FLinearColor(1.f, 0.18f, 0.55f);
};

/**
 * One lightning bolt made of real 3D geometry: hard, jagged tubes with a white core and a
 * coloured shell, not a soft glowing sprite. It shoots down from the sky, forks, flashes a few
 * times along new paths, sends sparks over the floor, lights up its surroundings and thins out.
 * Purely visual; the ability that spawns it does the hitting (the Mage's Thunderstorm).
 *
 * The path is made by midpoint displacement: take a straight line, push its middle sideways by a
 * random amount, then do the same to both halves with a smaller push, and so on.
 *
 * Material: Content/VFX/Lightning/M_Lightning (unlit; parameters Reveal, Width, Glow, Edge).
 * It is see-through on paper, so the ultimate blackout does not swallow it.
 *
 * OOP: ENCAPSULATION. Callers only use the static Spawn(); path, mesh, light and timing are private.
 */
UCLASS()
class ALLEYLOCK_API ALightningStrike : public AActor
{
	GENERATED_BODY()

public:
	ALightningStrike();

	/** Strikes GroundPoint (a point on the floor). */
	static ALightningStrike* Spawn(UWorld* World, const FVector& GroundPoint, const FLightningStrikeSettings& InSettings, const FLinearColor& Colour);

	/** Sets it up without a running game, e.g. to take pictures of it. Spawn() uses this too. */
	UFUNCTION(BlueprintCallable, Category = "Effect")
	void Configure(const FLightningStrikeSettings& InSettings, const FLinearColor& InColour);

	/** Shows the strike as it looks Seconds after it started. Tick calls this. */
	UFUNCTION(BlueprintCallable, Category = "Effect")
	void ShowAt(float Seconds);

	virtual void Tick(float DeltaSeconds) override;

protected:
	/** White-hot middle of every bolt. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> Core;

	/** Coloured layer around the core. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> Shell;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	TObjectPtr<UMaterialInterface> Material;

private:
	/** Mesh data being collected for one component. */
	struct FTubeMesh
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs; // X = how far down the bolt (0 cloud, 1 floor, up to 2 = sparks), Y = radius in cm
		TArray<FLinearColor> Colours;
	};

	/** A new random bolt: main path, side strands, forks and floor sparks. */
	void BuildBolt();

	/** Jagged line from Start to End. Each of the Splits rounds halves every piece. */
	static TArray<FVector> MakeJaggedPath(const FVector& Start, const FVector& End, float Offset, int32 Splits);

	/** Adds the path to both meshes, going from StartRadius to EndRadius. StartU / EndU: when it is revealed. */
	void AddBolt(const TArray<FVector>& Path, float StartRadius, float EndRadius, float StartU, float EndU, const FLinearColor& ShellColour);

	static void AddTube(FTubeMesh& Mesh, const TArray<FVector>& Path, float StartRadius, float EndRadius, float StartU, float EndU, const FLinearColor& Colour);

	void SetMaterialScalar(FName Name, float CoreValue, float ShellValue);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CoreMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShellMaterial;

	FTubeMesh CoreMesh;
	FTubeMesh ShellMesh;
	FLightningStrikeSettings Settings;
	FLinearColor BoltColour = FLinearColor::White;
	float Age = 0.f;
	int32 ShownFlash = INDEX_NONE;
	bool bConfigured = false;
};
