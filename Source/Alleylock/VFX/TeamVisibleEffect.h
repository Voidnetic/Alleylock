#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MobaTypes.h"
#include "TeamVisibleEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class APlayerController;

/**
 * A visual effect that looks different depending on whose screen it is on.
 * It holds two Niagara effects: FriendlyEffect is drawn only for players on
 * the effect's team, EnemyEffect only for everyone else. Either can be left
 * empty to show nothing to that side. Works per screen, so in split-screen
 * each player sees their own version.
 *
 * Used for the Assassin's Smoke Veil (see-through for her team, a dark wall
 * for the enemy) and the Death Mark skull (only the caster's team sees it).
 * It can also heal its own team's heroes while they stand inside it (the smoke).
 *
 * OOP: ENCAPSULATION. Callers only use Spawn(); which player sees which
 * effect, the delay, following a target and cleaning up stay inside.
 */
UCLASS()
class ALLEYLOCK_API ATeamVisibleEffect : public AActor
{
	GENERATED_BODY()

public:
	ATeamVisibleEffect();

	/**
	 * Spawns the effect at Transform for Team.
	 * @param Lifetime  seconds the effect runs; it then stops spawning and fades out over FadeOutTime.
	 * @param Delay     seconds before it appears (e.g. to wait for the hit in an animation).
	 * @param FollowActor  if set, the effect sticks to this actor and ends early when it dies.
	 */
	static ATeamVisibleEffect* Spawn(UWorld* World, ETeam Team, UNiagaraSystem* FriendlySystem, UNiagaraSystem* EnemySystem,
		const FTransform& Transform, float Lifetime, float Delay = 0.f, AActor* FollowActor = nullptr, float FadeOutTime = 1.5f);

	/** Sets a float User parameter (e.g. "User.Size") on both effects. */
	void SetFloatParameter(FName Name, float Value);

	/**
	 * Heals living heroes on the effect's team while they stand within Radius
	 * of the effect's centre (measured flat): HealFractionPerSecond of their
	 * max health each second, until the effect starts fading out.
	 */
	void StartHealingArea(float Radius, float HealFractionPerSecond);

	virtual void Tick(float DeltaSeconds) override;

	/** The team a local player is on: their hero's team, or whatever their camera is looking at. Neutral if neither. */
	static ETeam GetViewerTeam(const APlayerController* Controller);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Drawn for players on the effect's team. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> FriendlyEffect;

	/** Drawn for everyone else. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UNiagaraComponent> EnemyEffect;

private:
	/** Hides the effect each local player shouldn't see (their PlayerController's hidden list). */
	void HideFromWrongTeams();

	void Show();
	void FadeOut();
	void HealTeamInside();

	/** Seconds between heals; each gives HealFraction * HealInterval of max health. */
	static constexpr float HealInterval = 0.25f;

	ETeam Team = ETeam::Neutral;
	float FadeOutTime = 1.5f;
	TWeakObjectPtr<AActor> Followed;
	FTimerHandle ShowTimer;
	FTimerHandle FadeTimer;
	FTimerHandle HealTimer;
	float HealRadius = 0.f;
	float HealFraction = 0.f;
};
