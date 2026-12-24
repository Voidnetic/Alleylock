#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeutralCamp.generated.h"

class AMinion;
class AMobaCharacter;
class UDangerAreaComponent;
class UMaterialInterface;
class UStaticMeshComponent;

/**
 * A neutral minion camp: a peach circle on the floor with a few minions in it
 * that fight both teams (they are on ETeam::Camp).
 *
 * - Attack: anyone who steps into the circle (hero or lane minion, either
 *   team) is attacked by the whole camp. So is someone who shoots the camp
 *   from outside the circle, while bRetaliates is on.
 * - Chase: the camp keeps after them until they are further than ChaseRange
 *   from the centre of the circle, die, or hide in tall grass.
 * - Go home: then the minions walk back to their spots, and heal once nobody
 *   has hit the camp for HealDelay seconds.
 * - Respawn: when the last minion dies a ring fills up inside the circle; when
 *   it is full, after RespawnTime seconds, the whole camp comes back.
 *
 * The camp decides who is fair game and when to heal; each minion's
 * ACampMinionAIController does the walking and shooting.
 *
 * OOP: ABSTRACTION + INHERITANCE. UCLASS(Abstract): ASmallCamp, AMediumCamp and
 *      ALargeCamp only fill in their minions and respawn time.
 * OOP: OBSERVER PATTERN. Listens to AMinion::OnAttacked, so minions don't know camps exist.
 * OOP: ENCAPSULATION. The list of intruders is private; the minions' brains
 *      only ask ChooseTargetFor().
 */
UCLASS(Abstract)
class ALLEYLOCK_API ANeutralCamp : public AActor
{
	GENERATED_BODY()

public:
	ANeutralCamp();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Who Member should attack: Current while the camp is still after it, else the nearest intruder. Null = go home. */
	AActor* ChooseTargetFor(const AMinion& Member, AActor* Current) const;

	/** Any of its minions alive? */
	UFUNCTION(BlueprintPure, Category = "Camp")
	bool IsCampAlive() const { return !bRespawning; }

	/** Seconds until the camp comes back (0 while it is alive). */
	UFUNCTION(BlueprintPure, Category = "Camp")
	float GetRespawnTimeRemaining() const { return bRespawning ? RespawnRemaining : 0.f; }

	/** Radius of the circle (cm). */
	float GetCampRadius() const { return CampRadius; }

	/** The camp gives up on someone further than this from its centre (cm). */
	float GetChaseRange() const { return FMath::Max(CampRadius, ChaseRange); }

	/** Its living minions. */
	TArray<AMinion*> GetLivingMinions() const;

protected:
	virtual void BeginPlay() override;

	/** The minions living here. One stands in the middle, more stand in a ring. */
	UPROPERTY(EditAnywhere, Category = "Camp")
	TArray<TSubclassOf<AMinion>> Minions;

	/** Seconds after the last minion dies before the camp comes back. */
	UPROPERTY(EditAnywhere, Category = "Camp", meta = (ClampMin = "0.1"))
	float RespawnTime = 15.f;

	/** The minions give this many times their normal gold and XP. */
	UPROPERTY(EditAnywhere, Category = "Camp", meta = (ClampMin = "0"))
	float BountyMultiplier = 1.5f;

	/** Distance from the centre to each minion when there is more than one (cm). */
	UPROPERTY(EditAnywhere, Category = "Camp", meta = (ClampMin = "0"))
	float MinionSpacing = 160.f;

	/** Radius of the circle (cm). Stepping into it makes the camp attack. */
	UPROPERTY(EditAnywhere, Category = "Camp|Fighting", meta = (ClampMin = "50"))
	float CampRadius = 400.f;

	/** The camp gives up on someone further than this from the centre of the circle (cm). */
	UPROPERTY(EditAnywhere, Category = "Camp|Fighting", meta = (ClampMin = "50"))
	float ChaseRange = 1000.f;

	/** Also go after someone who hits the camp from outside the circle (within ChaseRange). */
	UPROPERTY(EditAnywhere, Category = "Camp|Fighting")
	bool bRetaliates = true;

	/** Seconds without being hit before the minions start healing (they also have to be back in the circle). */
	UPROPERTY(EditAnywhere, Category = "Camp|Healing", meta = (ClampMin = "0"))
	float HealDelay = 4.f;

	/** Share of max health healed per second (percent). */
	UPROPERTY(EditAnywhere, Category = "Camp|Healing", meta = (ClampMin = "0"))
	float HealPercentPerSecond = 15.f;

	/** Colour of the circle on the floor. */
	UPROPERTY(EditAnywhere, Category = "Camp|Look")
	FLinearColor CircleColour = FLinearColor(1.f, 0.55f, 0.32f);

	UPROPERTY(EditAnywhere, Category = "Camp|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float CircleAlpha = 0.7f;

	/** Width of the circle's line (cm). */
	UPROPERTY(EditAnywhere, Category = "Camp|Look", meta = (ClampMin = "1"))
	float CircleWidth = 14.f;

	/** Colour of the respawn timer ring. */
	UPROPERTY(EditAnywhere, Category = "Camp|Look")
	FLinearColor TimerColour = FLinearColor(1.f, 0.62f, 0.4f);

	/** Width of the respawn timer ring (cm). */
	UPROPERTY(EditAnywhere, Category = "Camp|Look", meta = (ClampMin = "1"))
	float TimerThickness = 35.f;

	/** Opacity of the part of the timer ring that isn't filled yet. */
	UPROPERTY(EditAnywhere, Category = "Camp|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float TimerEmptyAlpha = 0.12f;

	/** Needs vector "Colour" and scalars "Alpha", "RingWidth" (the towers' range ring). */
	UPROPERTY(EditAnywhere, Category = "Camp|Look")
	TObjectPtr<UMaterialInterface> CircleMaterial;

	/** Needs vector "Colour" and scalars "Health", "Inner", "Outer", "EmptyAlpha", "Alpha" (the towers' health ring). */
	UPROPERTY(EditAnywhere, Category = "Camp|Look")
	TObjectPtr<UMaterialInterface> TimerMaterial;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Circle;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TimerRing;

	/** Marks the circle on the nav mesh, so the bot doesn't wander into it by accident. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDangerAreaComponent> DangerArea;

private:
	void SpawnMinions();

	/** Adds whoever stepped into the circle and forgets whoever got away. */
	void UpdateIntruders();

	/** Still worth chasing: a living hero or minion the camp can see, within ChaseRange. */
	bool IsFairGame(const AMinion& Member, const AActor* Candidate) const;

	void HealMinions(float DeltaSeconds);

	/** One of the camp's minions was hit. */
	void OnMinionAttacked(AActor* Attacker);

	/** Lays both rings on the floor and sets their colours. */
	void PlaceRings();

	/** How full the timer ring is (0..1), and whether it shows at all. */
	void UpdateTimerRing(bool bShow, float Fraction);

	/** The camp's living minions. */
	TArray<TWeakObjectPtr<AMinion>> Members;

	/** Everyone the camp is after right now. */
	TArray<TWeakObjectPtr<AMobaCharacter>> Intruders;

	/** World time of the last hit on any of the minions. */
	double LastAttackedTime = -1000.0;

	bool bRespawning = false;
	float RespawnRemaining = 0.f;
};
