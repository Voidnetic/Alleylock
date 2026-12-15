#include "Combat/SwordWave.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

ASwordWave::ASwordWave()
{
	WaveEffect = TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(TEXT("/Game/VFX/SwordWave/NS_SwordWave.NS_SwordWave")));

	Effect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Effect"));
	Effect->SetupAttachment(Collision);
	Effect->bAutoActivate = false;
}

void ASwordWave::BeginPlay()
{
	Collision->SetSphereRadius(HitRadius);

	if (UNiagaraSystem* System = WaveEffect.LoadSynchronous())
	{
		Mesh->SetVisibility(false); // the effect replaces the placeholder sphere
		Effect->SetAsset(System);
		Effect->SetVariableLinearColor(TEXT("Colour"), WaveColour);
		Effect->Activate(true);
	}
	else
	{
		// No effect asset yet: show a flat, wide placeholder so the wave is still visible.
		Mesh->SetRelativeScale3D(FVector(0.15f, HitRadius / 50.f, 0.4f));
	}

	Super::BeginPlay();
}

bool ASwordWave::CanHit(const AActor* Target) const
{
	if (!Target || Target == PassThroughActor.Get())
	{
		return false;
	}
	for (const TWeakObjectPtr<AActor>& Hit : AlreadyHit)
	{
		if (Hit.Get() == Target)
		{
			return false;
		}
	}
	return Super::CanHit(Target);
}

void ASwordWave::HandleImpact(AActor* Target)
{
	// Pierce: damage this enemy and keep flying (the base version would destroy the wave).
	AlreadyHit.Add(Target);
	ApplyHit(Target);
}
