#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/Damageable.h"
#include "Core/MobaTypes.h"
#include "Structure.generated.h"

class UHealthComponent;
class UStaticMeshComponent;
class UBoxComponent;
class UTextRenderComponent;

/**
 * Base class for everything a team has to defend in the lane: towers and the core.
 *
 * Rules shared by every structure:
 *   - It belongs to a team (Blue or Red), set per actor in the Details panel.
 *   - Only the opposing team can damage it (no friendly fire, no neutral damage).
 *   - Only the team's "front" structure is active: the living one closest to
 *     the centre of the lane. Every other structure of that team is
 *     invulnerable until the ones in front of it are destroyed. So towers
 *     fall outer -> middle -> inner -> base gate -> core.
 *
 * OOP: INHERITANCE. AActor -> AStructure -> ATower / ACore.
 * OOP: INTERFACE. Implements IDamageable, so heroes, projectiles and abilities
 *      hit it with the same code they use on heroes and minions.
 * OOP: ABSTRACTION. UCLASS(Abstract): only the concrete subclasses go in the level.
 * OOP: POLYMORPHISM. HandleDestroyed() is virtual: ACore overrides it to end the match.
 * OOP: COMPOSITION. Has a UHealthComponent (the same one heroes use) and a mesh.
 *
 * Collision: the tall mesh has none, so mouse clicks aimed at the floor behind
 * a tower reach the floor. A short invisible box at its base (Blocker) stops
 * heroes, catches right-click attacks and projectiles, and carves the nav mesh.
 */
UCLASS(Abstract)
class ALLEYLOCK_API AStructure : public AActor, public IDamageable
{
	GENERATED_BODY()

public:
	AStructure();

	// IDamageable
	virtual float ReceiveDamage(float Amount, AActor* Attacker) override;
	virtual ETeam GetTeam() const override { return Team; }
	virtual bool IsAlive() const override;

	/**
	 * True if this structure can take damage right now: it is alive and no
	 * living structure of its own team stands closer to the lane centre.
	 */
	UFUNCTION(BlueprintPure, Category = "Structure")
	bool IsActive() const;

	/** Middle of the lane: halfway between the two teams' Player Starts (world origin if the level has none). */
	FVector GetLaneCentre() const;

	UFUNCTION(BlueprintPure, Category = "Structure")
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	/** Places the blocker and health text whenever the actor is placed, moved or edited in the level. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Size used for attack range ("distance to the edge"): the blocker's footprint, not the tall mesh. */
	virtual void GetSimpleCollisionCylinder(float& CollisionRadius, float& CollisionHalfHeight) const override;

protected:
	virtual void BeginPlay() override;

	/** Called once when health reaches 0. Base version hides the mesh and turns off collision. */
	virtual void HandleDestroyed(AActor* Killer);

	/** Which side owns this structure. Set it on each placed actor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure")
	ETeam Team = ETeam::Blue;

	/** Health it starts the match with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure", meta = (ClampMin = "1"))
	float MaxHealth = 3000.f;

	/** Same formula as heroes: 100 armor = take half damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure", meta = (ClampMin = "0"))
	float Armor = 0.f;

	/** Show "HP / max" above the structure (placeholder until the real health bars). */
	UPROPERTY(EditAnywhere, Category = "Structure|Debug")
	bool bShowHealthText = true;

	/** How high above the actor's origin the health text floats (cm). */
	UPROPERTY(EditAnywhere, Category = "Structure|Debug")
	float HealthTextHeight = 900.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Height of the invisible box at the base. Taller = easier to right-click, but it hides more floor behind it from clicks. */
	UPROPERTY(EditAnywhere, Category = "Structure|Collision", meta = (ClampMin = "10"))
	float BlockerHeight = 300.f;

	/** Added to each side of the box's footprint (which is sized from the mesh). Negative shrinks it. */
	UPROPERTY(EditAnywhere, Category = "Structure|Collision")
	float BlockerPadding = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> HealthText;

private:
	UFUNCTION()
	void OnHealthDepleted(AActor* Killer);

	UFUNCTION()
	void OnHealthChanged(float NewHealth, float NewMaxHealth);

	/** Refreshes the text: team colour when active, grey when invulnerable. */
	void UpdateHealthText();

	/** Puts the text HealthTextHeight above the actor, unaffected by the mesh scale. */
	void PlaceHealthText();

	/** Sizes the box to the mesh footprint and stands it on the floor under the actor (the core's model floats). */
	void PlaceBlocker();

	/** A structure died, so the next one in line may have become active: refresh every structure's text. */
	void RefreshAllStructures() const;
};
