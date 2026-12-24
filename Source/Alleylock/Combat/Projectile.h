#pragma once

#include "CoreMinimal.h"
#include "Audio/SfxBank.h"
#include "GameFramework/Actor.h"
#include "Core/MobaTypes.h"
#include "Projectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

/** Everything a projectile needs to know when it is fired. */
struct FProjectileLaunchParams
{
	/** Who fired it (gets the kill credit). */
	AActor* Attacker = nullptr;
	FVector Direction = FVector::ForwardVector;
	float Speed = 1800.f;
	/** Disappears after travelling this far (skillshots). */
	float MaxRange = 1000.f;
	float Damage = 0.f;
	EDamageKind Kind = EDamageKind::Ability;
	/** If set, the projectile chases this actor and can only hit it (ranged basic attacks). */
	AActor* HomingTarget = nullptr;
	bool bApplyStatus = false;
	FStatusEffect Status;
	/** Played where it hurts someone. Basic attacks leave it empty: AHero plays theirs. */
	ESfx HitSound = ESfx::None;
};

/**
 * A shot that flies until it hits an enemy or a wall.
 * Used by UProjectileAbility (skillshots) and by ranged basic attacks.
 * Towers can use it too: anything can fire one, since it only needs an Attacker.
 */
UCLASS()
class ALLEYLOCK_API AProjectile : public AActor
{
	GENERATED_BODY()

public:
	AProjectile();

	/** Call right after spawning to send it on its way. */
	void Launch(const FProjectileLaunchParams& Params);

	/** Size of the ball that hits things (cm). Also works on the class default object, for the aim preview. */
	float GetCollisionRadius() const;

protected:
	/** What happens on hitting an enemy: ApplyHit, then the projectile is used up. Virtual so a subclass can e.g. pierce. */
	virtual void HandleImpact(AActor* Target);

	/** Whether Target can be hit now (an enemy, not the shooter, not already used up). Subclasses can add rules. */
	virtual bool CanHit(const AActor* Target) const;

	/** Deals the damage (through the shooter, so passives apply) and status to Target. Doesn't destroy anything. */
	void ApplyHit(AActor* Target);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	/** Placeholder sphere until Rayyan's effect replaces it. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Hit a wall (or a structure, which blocks). */
	UFUNCTION()
	void OnStopped(const FHitResult& ImpactResult);

	FProjectileLaunchParams LaunchParams;
	TWeakObjectPtr<AActor> Attacker;
	TWeakObjectPtr<AActor> HomingTarget;
	bool bHasHit = false;
};
