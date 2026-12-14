#include "Animation/HeroAnimInstance.h"

#include "Characters/Hero.h"

void UHeroAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwningHero = Cast<AHero>(TryGetPawnOwner());
}

void UHeroAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwningHero)
	{
		// Pawn can be set after initialisation (and is empty in the editor preview).
		OwningHero = Cast<AHero>(TryGetPawnOwner());
		if (!OwningHero)
		{
			return;
		}
	}

	Speed = OwningHero->GetVelocity().Size2D();
	bIsMoving = Speed > MovingThreshold;
	bIsDead = !OwningHero->IsAlive();
	bIsStunned = OwningHero->IsStunned();
}
