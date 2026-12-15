#include "Animation/HeroAnimInstance.h"

#include "Characters/Hero.h"

void UHeroAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	FindOwningHero();
}

void UHeroAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// Pawn can be set after initialisation (and is empty in the editor preview).
	if (!OwningHero && !FindOwningHero())
	{
		return;
	}

	Speed = OwningHero->GetVelocity().Size2D();
	bIsMoving = Speed > MovingThreshold;
	bIsDead = !OwningHero->IsAlive();
	bIsStunned = OwningHero->IsStunned();
}

bool UHeroAnimInstance::FindOwningHero()
{
	OwningHero = Cast<AHero>(TryGetPawnOwner());
	return OwningHero != nullptr;
}
