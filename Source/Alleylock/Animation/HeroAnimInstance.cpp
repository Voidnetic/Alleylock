#include "Animation/HeroAnimInstance.h"

#include "Animation/AnimMontage.h"
#include "Characters/Hero.h"
#include "Components/SkeletalMeshComponent.h"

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

	UpdateAttackFollowThrough();
	UpdateIdleTilt(DeltaSeconds);
}

void UHeroAnimInstance::UpdateAttackFollowThrough()
{
	if (!bCancelAttackFollowThroughOnMove)
	{
		return;
	}

	// Only basic attacks start the attack lock, so the montage playing during it is the swing.
	// (Skipped while cast-locked so an ability montage is never mistaken for it.)
	if (OwningHero->IsAttackLocked())
	{
		if (!OwningHero->IsCastLocked())
		{
			if (UAnimMontage* Current = GetCurrentActiveMontage())
			{
				AttackSwingMontage = Current;
			}
		}
		return;
	}

	// Swing has landed and the hero is walking away: drop the follow-through, back to the run.
	if (bIsMoving && AttackSwingMontage && Montage_IsPlaying(AttackSwingMontage))
	{
		Montage_Stop(AttackCancelBlendTime, AttackSwingMontage);
		AttackSwingMontage = nullptr;
	}
}

void UHeroAnimInstance::UpdateIdleTilt(float DeltaSeconds)
{
	USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!Mesh || (IdleTiltBack == 0.f && IdleTiltSide == 0.f && IdleTurn == 0.f))
	{
		return;
	}
	if (!bHasBaseMeshRotation)
	{
		BaseMeshRotation = Mesh->GetRelativeRotation().Quaternion();
		bHasBaseMeshRotation = true;
	}

	// Full tilt when standing still, none at IdleTiltFadeSpeed or during a montage.
	const float TargetAmount = (bIsDead || IsAnyMontagePlaying()) ? 0.f : 1.f - FMath::Clamp(Speed / IdleTiltFadeSpeed, 0.f, 1.f);
	CurrentIdleAmount = FMath::FInterpTo(CurrentIdleAmount, TargetAmount, DeltaSeconds, IdleTiltInterpSpeed);
	if (CurrentIdleAmount < 0.001f && TargetAmount == 0.f)
	{
		CurrentIdleAmount = 0.f;
	}

	// Pitch about the capsule's right axis (positive leans the top of the model backwards)
	// roll about its forward axis (positive leans it to its right) and yaw about the vertical
	// axis (positive turns it to its right).
	// The mesh pivots at its origin (the feet), so the feet stay planted.
	const FQuat Tilt = FRotator(IdleTiltBack * CurrentIdleAmount, IdleTurn * CurrentIdleAmount, IdleTiltSide * CurrentIdleAmount).Quaternion();
	Mesh->SetRelativeRotation(Tilt * BaseMeshRotation);
}

bool UHeroAnimInstance::FindOwningHero()
{
	OwningHero = Cast<AHero>(TryGetPawnOwner());
	return OwningHero != nullptr;
}
