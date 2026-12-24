#pragma once

#include "CoreMinimal.h"
#include "Audio/SfxBank.h"
#include "GameFramework/Actor.h"
#include "Combat/Damageable.h"
#include "Core/MobaTypes.h"
#include "Structure.generated.h"

class UHealthComponent;
class UStaticMeshComponent;
class UBoxComponent;
class UTextRenderComponent;
class UMaterialInterface;
class UNiagaraSystem;
class UNiagaraComponent;
class AHero;
class AStructure;
class UDangerAreaComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnStructureDestroyed, AStructure* /*Structure*/);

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
 *
 * Attack: every AttackInterval it shoots the nearest enemy hero or minion in
 * AttackRange (sticking to the same target while it stays in range) with an
 * ATowerLaser, blue for its own team's screens and red for the other team's.
 * The laser leaves from a glowing orb (same colours) that stays dim with no
 * enemy in range and lights up while there is one.
 *
 * Range ring: a flat ring on the floor at AttackRange (same per-screen
 * blue/red), faint normally and bright while an enemy is in range.
 *
 * Health ring: a solid arc just inside the range ring that shrinks as the
 * structure loses health, green on its own team's screens and red on the
 * other team's. Shown only while the structure is active (can be damaged).
 *
 * Healing: every living structure (active or not) heals heroes of its own team
 * standing inside its range ring (never minions). Where rings overlap, only the
 * nearest structure heals, so it never stacks. While a hero is being healed,
 * small green plus signs float up from them (NS_TowerHeal).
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

	/** Fires once when this structure is destroyed. The HUD listens, so structures don't need to know about any UI. */
	FOnStructureDestroyed OnStructureDestroyed;

	/**
	 * True if this structure can take damage right now: it is alive and no
	 * living structure of its own team stands closer to the lane centre.
	 */
	UFUNCTION(BlueprintPure, Category = "Structure")
	bool IsActive() const;

	/** Middle of the lane: halfway between the two teams' Player Starts (world origin if the level has none). */
	FVector GetLaneCentre() const;

	/** The structure of this team that can be damaged right now (its front one), or null if the team has none left. Minions walk to the enemy one and spawn at their own. */
	static AStructure* FindActiveStructure(const UWorld* World, ETeam ForTeam);

	/** True if Actor stands inside the range ring on the floor (AttackRange). The shop is open to a team's hero inside its core's ring. */
	bool IsInsideRangeRing(const AActor* Actor) const;

	/** How far it shoots and heals: the size of its ring (cm). */
	float GetAttackRange() const { return AttackRange; }

	/** Damage per second to a hero, before armor. */
	float GetHeroDamagePerSecond() const { return bCanAttack ? HeroAttackDamage / AttackInterval : 0.f; }

	float GetArmor() const { return Armor; }

	float GetHealPercentPerSecond() const { return bHealsAllies ? HealPercentPerSecond : 0.f; }

	/** Who it is shooting at right now (null = nobody). Everyone can see its laser. */
	AActor* GetCurrentTarget() const { return CurrentTarget.Get(); }

	/** The invisible box at the base that takes the hits. Homing shots aim at it rather than the actor origin (the core's model floats high above it). */
	UBoxComponent* GetHitBox() const { return Blocker; }

	/**
	 * A walkable spot just outside the hit box, on the side facing From. The hit box cuts a hole in the
	 * nav mesh, so a path to the structure's centre fails: heroes and minions walk here instead.
	 * WalkerRadius is the walker's own radius, so it ends up with its edge just clear of the box.
	 */
	FVector GetApproachPoint(const FVector& From, float WalkerRadius) const;

	UFUNCTION(BlueprintPure, Category = "Structure")
	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	/** The tower/core model itself (not the orb, range ring or hit box). The enemy outline marks only this. */
	UStaticMeshComponent* GetModelMesh() const { return Mesh; }

	/** Object type of the model while playing. Only the camera fade (Camera/CameraFadeSubsystem) traces for it. */
	static constexpr ECollisionChannel ModelTraceChannel = ECC_Destructible;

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

	/**
	 * XP for destroying it, in levels rather than points (2.5 = two and a half levels from wherever the hero
	 * is now), so an early tower and a late one feel equally rewarding. Every hero of the other team gets it,
	 * wherever they are and whoever landed the last hit. 0 = none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure|Rewards", meta = (ClampMin = "0"))
	float XPBountyLevels = 0.f;

	/** Show "HP / max" above the structure. Off by default: the health ring replaced it. */
	UPROPERTY(EditAnywhere, Category = "Structure|Debug")
	bool bShowHealthText = false;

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

	/**
	 * Size (X, Y) of the part of the model that stands on the floor, in the mesh's own unscaled units.
	 * Set it when the model is much wider overhead than at its base; 0 = use the whole model's width.
	 */
	UPROPERTY(EditAnywhere, Category = "Structure|Collision", meta = (ClampMin = "0"))
	FVector2D BaseFootprintSize = FVector2D::ZeroVector;

	/** Middle of that part, measured from the mesh's origin in the same units. Only used with BaseFootprintSize. */
	UPROPERTY(EditAnywhere, Category = "Structure|Collision")
	FVector2D BaseFootprintCentre = FVector2D::ZeroVector;

	/** Extra gap (cm) past the hit box when picking a walkable spot next to it (GetApproachPoint). */
	UPROPERTY(EditAnywhere, Category = "Structure|Collision", meta = (ClampMin = "0"))
	float ApproachPadding = 50.f;

	/** How far (cm) around that spot to look for walkable ground. */
	UPROPERTY(EditAnywhere, Category = "Structure|Collision")
	FVector ApproachSearchExtent = FVector(300.f, 300.f, 500.f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	/** Marks the range on the nav mesh while the structure stands, so the bot can find a way round it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDangerAreaComponent> DangerArea;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UTextRenderComponent> HealthText;

	// ---- Attack ----

	/** Shoots enemy heroes and minions in range. Every structure can, even the ones that can't be damaged yet. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack")
	bool bCanAttack = true;

	/** How far it shoots, from its centre to the target's centre (cm). */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack", meta = (ClampMin = "0", EditCondition = "bCanAttack"))
	float AttackRange = 1600.f;

	/** Damage per shot to a minion, before its armor. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack", meta = (ClampMin = "0", EditCondition = "bCanAttack"))
	float AttackDamage = 60.f;

	/** Damage per shot to a hero, before its armor. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack", meta = (ClampMin = "0", EditCondition = "bCanAttack"))
	float HeroAttackDamage = 100.f;

	/** Seconds between shots. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack", meta = (ClampMin = "0.1", EditCondition = "bCanAttack"))
	float AttackInterval = 1.f;
	/** Where the orb and laser start: this far above the top of the model (cm). Negative sinks the orb into the model. */
	/** Where the laser starts: this high above the floor under the structure (cm). */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Laser")
	float OrbHeightAboveModel = 40.f;

	/** Needs a vector parameter "Colour". */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Laser")
	TObjectPtr<UMaterialInterface> LaserMaterial;

	/** What players on this structure's team see. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Laser")
	FLinearColor FriendlyLaserColour = FLinearColor(0.1f, 0.4f, 1.f);

	/** What the other team sees. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Laser")
	FLinearColor EnemyLaserColour = FLinearColor(1.f, 0.08f, 0.05f);

	/** Seconds the laser stays visible. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Laser", meta = (ClampMin = "0.05"))
	float LaserDuration = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Structure|Sounds")
	ESfx ShotSound = ESfx::TowerShot;

	/** The moment it falls. */
	UPROPERTY(EditAnywhere, Category = "Structure|Sounds")
	ESfx DestroyedSound = ESfx::TowerDestroyed;

	/** Laser width when it fires (cm); it thins out over LaserDuration. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Laser", meta = (ClampMin = "1"))
	float LaserThickness = 8.f;

	/** Diameter of the orb the laser fires from (cm). It sits OrbHeightAboveModel above the top of the model. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Orb", meta = (ClampMin = "1"))
	float OrbSize = 60.f;

	/** Orb brightness while no enemy is in range. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Orb", meta = (ClampMin = "0"))
	float OrbIdleGlow = 0.3f;

	/** Orb brightness while an enemy is in range. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Orb", meta = (ClampMin = "0"))
	float OrbActiveGlow = 15.f;

	/** The orb in the colour this structure's own team sees. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FriendlyOrb;

	/** The orb in the colour the other team sees. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EnemyOrb;

	// ---- Range ring ----

	/** Draw a ring on the floor at AttackRange, so players can see where the tower starts shooting. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Range Ring", meta = (EditCondition = "bCanAttack"))
	bool bShowRangeRing = true;

	/** Needs vector "Colour" and scalars "Glow", "Alpha", "RingWidth", "Fill" (M_TowerRange). */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Range Ring")
	TObjectPtr<UMaterialInterface> RangeRingMaterial;

	/** Ring opacity while no enemy is in range. */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Range Ring", meta = (ClampMin = "0", ClampMax = "1"))
	float RangeRingIdleAlpha = 0.35f;

	/** Ring opacity while an enemy is in range (it lights up with the orb). */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Range Ring", meta = (ClampMin = "0", ClampMax = "1"))
	float RangeRingActiveAlpha = 0.9f;

	/** Ring line width (cm). */
	UPROPERTY(EditAnywhere, Category = "Structure|Attack|Range Ring", meta = (ClampMin = "1"))
	float RangeRingWidth = 20.f;

	/** The ring in the colour this structure's own team sees (same colours as the laser). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FriendlyRing;

	/** The ring in the colour the other team sees. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EnemyRing;

	// ---- Health ring ----

	/** Draw this structure's health as an arc just inside the range ring (only while it is active). */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring")
	bool bShowHealthRing = true;

	/** Needs vector "Colour" and scalars "Health", "Inner", "Outer", "EmptyAlpha", "Alpha" (M_TowerHealthRing). */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring")
	TObjectPtr<UMaterialInterface> HealthRingMaterial;

	/** What players on this structure's team see. */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring")
	FLinearColor FriendlyHealthColour = FLinearColor(0.f, 2.f, 0.04f);

	/** What the other team sees. */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring")
	FLinearColor EnemyHealthColour = FLinearColor(2.5f, 0.f, 0.f);

	/** How wide the health band is (cm). */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring", meta = (ClampMin = "1"))
	float HealthRingThickness = 70.f;

	/** Space between the range ring's inner edge and the health band (cm). 0 = touching. */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring", meta = (ClampMin = "0"))
	float HealthRingGap = 0.f;

	/** Opacity of the lost-health part of the circle (0 = not drawn at all). */
	UPROPERTY(EditAnywhere, Category = "Structure|Health Ring", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthRingEmptyAlpha = 0.f;

	/** The health ring in the colour this structure's own team sees (green). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FriendlyHealthRing;

	/** The health ring in the colour the other team sees (red). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EnemyHealthRing;

	// ---- Healing ----

	/** Heal heroes of this structure's team inside its range ring (AttackRange). Works whether or not it is active. */
	UPROPERTY(EditAnywhere, Category = "Structure|Healing")
	bool bHealsAllies = true;

	/** Share of the hero's max health restored per second, in percent (4 = a 600 HP hero gets 24 HP/s). */
	UPROPERTY(EditAnywhere, Category = "Structure|Healing", meta = (ClampMin = "0", EditCondition = "bHealsAllies"))
	float HealPercentPerSecond = 4.f;

	/** Seconds between heal ticks (smaller = smoother, same total). */
	UPROPERTY(EditAnywhere, Category = "Structure|Healing", meta = (ClampMin = "0.05", EditCondition = "bHealsAllies"))
	float HealInterval = 0.25f;

	/** Plays on a hero while it is being healed (green plus signs floating up). */
	UPROPERTY(EditAnywhere, Category = "Structure|Healing", meta = (EditCondition = "bHealsAllies"))
	TObjectPtr<UNiagaraSystem> HealEffect;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Gives XPBountyLevels levels' worth of XP to every hero of the other team. */
	void GiveXPBounty() const;

	/** Runs every AttackInterval: picks a target and shoots it. */
	void TryAttack();

	/** Alive, visible, an enemy hero or minion, and within AttackRange. */
	bool IsValidTarget(const AActor* Candidate) const;

	/** Keeps shooting the same target while it stays valid; otherwise the nearest enemy in range. */
	AActor* ChooseTarget();

	/** Stands the orbs at the laser start point. */
	void PlaceOrbs();

	/** Runs a few times a second: lights the orb while an enemy is in range, and keeps each screen's orb colour right. */
	void UpdateOrbs();

	/** Sets the orbs' material: team colours at the given brightness. */
	void SetOrbGlow(float Glow);

	/** Lays the rings flat on the floor under the structure, sized to AttackRange. */
	void PlaceRings();

	/** Sets the rings' material: team colours, bright (an enemy is in range) or faint. */
	void SetRingLit(bool bLit);

	/** Lays the health rings on the floor under the structure, the same size as the range rings. */
	void PlaceHealthRings();

	/** Shows the health rings only while the structure is active, and sets how much of the circle is filled. */
	void UpdateHealthRings();

	FVector GetLaserStart() const;

	/** Runs every HealInterval: heals the friendly heroes this structure looks after and keeps their effects on/off. */
	void HealAllies();

	/** True if this structure should heal the hero now: same team, alive, hurt, in range, and no nearer friendly structure has it in range. */
	bool ShouldHeal(const AHero* Hero) const;

	/** Turns the plus-sign effect on a hero on or off. Off lets the particles already in the air finish. */
	void SetHealEffect(AHero* Hero, bool bOn);

	/** The plus-sign effect this structure started on each hero it is healing. */
	TMap<TWeakObjectPtr<AHero>, TWeakObjectPtr<UNiagaraComponent>> HealEffects;

	FTimerHandle HealTimer;

	TWeakObjectPtr<AActor> CurrentTarget;
	FTimerHandle AttackTimer;
	FTimerHandle OrbTimer;
	bool bOrbLit = false;

	/** Seconds between orb checks (faster than shots, so it lights up as soon as someone walks in). */
	static constexpr float OrbUpdateInterval = 0.1f;

	/** Floor height under the structure, found by PlaceBlocker. */
	float FloorZ = 0.f;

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
