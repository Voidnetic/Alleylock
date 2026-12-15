#include "VFX/TeamVisibleEffect.h"
#include "Characters/Hero.h"
#include "Combat/Damageable.h"
#include "Combat/HealthComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"

namespace
{
	/** The team a local player is on: their hero's team, or whatever their camera is looking at. */
	ETeam GetViewerTeam(const APlayerController* Controller)
	{
		if (const IDamageable* Pawn = Cast<IDamageable>(Controller->GetPawn()))
		{
			return Pawn->GetTeam();
		}
		if (const IDamageable* ViewTarget = Cast<IDamageable>(Controller->GetViewTarget()))
		{
			return ViewTarget->GetTeam();
		}
		return ETeam::Neutral;
	}
}

ATeamVisibleEffect::ATeamVisibleEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // only ticks while following a target

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	FriendlyEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FriendlyEffect"));
	FriendlyEffect->SetupAttachment(RootComponent);
	FriendlyEffect->SetAutoActivate(false);

	EnemyEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("EnemyEffect"));
	EnemyEffect->SetupAttachment(RootComponent);
	EnemyEffect->SetAutoActivate(false);
}

ATeamVisibleEffect* ATeamVisibleEffect::Spawn(UWorld* World, ETeam InTeam, UNiagaraSystem* FriendlySystem, UNiagaraSystem* EnemySystem,
	const FTransform& Transform, float Lifetime, float Delay, AActor* FollowActor, float InFadeOutTime)
{
	if (!World || (!FriendlySystem && !EnemySystem))
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATeamVisibleEffect* Effect = World->SpawnActor<ATeamVisibleEffect>(StaticClass(), Transform, Params);
	if (!Effect)
	{
		return nullptr;
	}

	Effect->Team = InTeam;
	Effect->FadeOutTime = FMath::Max(0.f, InFadeOutTime);
	Effect->FriendlyEffect->SetAsset(FriendlySystem);
	Effect->EnemyEffect->SetAsset(EnemySystem);
	Effect->HideFromWrongTeams();

	if (FollowActor)
	{
		Effect->AttachToActor(FollowActor, FAttachmentTransformRules::KeepWorldTransform);
		Effect->Followed = FollowActor;
		Effect->SetActorTickEnabled(true);
	}

	FTimerManager& Timers = World->GetTimerManager();
	if (Delay > 0.f)
	{
		Timers.SetTimer(Effect->ShowTimer, Effect, &ATeamVisibleEffect::Show, Delay, false);
	}
	else
	{
		Effect->Show();
	}
	// Lifetime counts from when it appears. A missing lifetime still ends it, so nothing lingers forever.
	Timers.SetTimer(Effect->FadeTimer, Effect, &ATeamVisibleEffect::FadeOut, Delay + (Lifetime > 0.f ? Lifetime : 10.f), false);
	return Effect;
}

void ATeamVisibleEffect::SetFloatParameter(FName Name, float Value)
{
	FriendlyEffect->SetVariableFloat(Name, Value);
	EnemyEffect->SetVariableFloat(Name, Value);
}

void ATeamVisibleEffect::StartHealingArea(float Radius, float HealFractionPerSecond)
{
	if (Radius <= 0.f || HealFractionPerSecond <= 0.f)
	{
		return;
	}
	HealRadius = Radius;
	HealFraction = HealFractionPerSecond;
	GetWorldTimerManager().SetTimer(HealTimer, this, &ATeamVisibleEffect::HealTeamInside, HealInterval, true);
}

void ATeamVisibleEffect::HealTeamInside()
{
	// Not while still waiting to appear (Spawn's Delay).
	if (GetWorldTimerManager().IsTimerActive(ShowTimer))
	{
		return;
	}
	const FVector Centre = GetActorLocation();
	const float RadiusSq = FMath::Square(HealRadius);
	for (TActorIterator<AHero> It(GetWorld()); It; ++It)
	{
		AHero* Hero = *It;
		if (Hero->GetTeam() == Team && Hero->IsAlive() && FVector::DistSquared2D(Centre, Hero->GetActorLocation()) <= RadiusSq)
		{
			UHealthComponent* Health = Hero->GetHealthComponent();
			Health->Heal(Health->GetMaxHealth() * HealFraction * HealInterval);
		}
	}
}

void ATeamVisibleEffect::HideFromWrongTeams()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (!Controller || !Controller->IsLocalController())
		{
			continue;
		}
		const bool bFriendly = GetViewerTeam(Controller) == Team;
		Controller->HiddenPrimitiveComponents.AddUnique(bFriendly ? EnemyEffect.Get() : FriendlyEffect.Get());
	}
}

void ATeamVisibleEffect::Show()
{
	for (UNiagaraComponent* Effect : { FriendlyEffect.Get(), EnemyEffect.Get() })
	{
		if (Effect->GetAsset())
		{
			Effect->Activate(true);
		}
	}
}

void ATeamVisibleEffect::FadeOut()
{
	GetWorldTimerManager().ClearTimer(ShowTimer);
	GetWorldTimerManager().ClearTimer(HealTimer); // healing stops as the smoke starts to thin
	if (FadeOutTime <= 0.f)
	{
		Destroy();
		return;
	}
	// Stop spawning; particles already out finish their own fade.
	FriendlyEffect->Deactivate();
	EnemyEffect->Deactivate();
	SetLifeSpan(FadeOutTime);
}

void ATeamVisibleEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The followed unit died (or was removed): the mark goes with it.
	const IDamageable* Target = Cast<IDamageable>(Followed.Get());
	if (!Followed.IsValid() || (Target && !Target->IsAlive()))
	{
		Destroy();
	}
}

void ATeamVisibleEffect::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* Controller = It->Get())
			{
				Controller->HiddenPrimitiveComponents.Remove(FriendlyEffect.Get());
				Controller->HiddenPrimitiveComponents.Remove(EnemyEffect.Get());
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}
