#include "Animation/HeroAnimInstance.h"

#include "Characters/Hero.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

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

	UpdateLean(DeltaSeconds);
}

bool UHeroAnimInstance::FindOwningHero()
{
	OwningHero = Cast<AHero>(TryGetPawnOwner());
	if (!OwningHero || !OwningHero->GetMesh())
	{
		OwningHero = nullptr;
		return false;
	}

	// Only once: if the animation is re-initialised mid-run, the mesh is already tilted.
	if (!bHasBaseMeshRotation)
	{
		BaseMeshRotation = OwningHero->GetMesh()->GetRelativeRotation().Quaternion();
		bHasBaseMeshRotation = true;
	}
	return true;
}

void UHeroAnimInstance::UpdateLean(float DeltaSeconds)
{
	USkeletalMeshComponent* Mesh = OwningHero->GetMesh();
	const float MaxSpeed = OwningHero->GetCharacterMovement()->GetMaxSpeed();

	// How fast the hero moves along the way it faces: +1 full run forward, -1 full run backward.
	float ForwardRatio = 0.f;
	if (MaxSpeed > KINDA_SMALL_NUMBER && !bIsDead && !bIsStunned)
	{
		const FVector LocalVelocity = OwningHero->GetActorRotation().UnrotateVector(OwningHero->GetVelocity());
		ForwardRatio = FMath::Clamp(LocalVelocity.X / MaxSpeed, -1.f, 1.f);
	}

	// Ease toward the target so starting and stopping don't snap.
	LeanAngle = FMath::FInterpTo(LeanAngle, ForwardRatio * MaxLeanAngle, DeltaSeconds, LeanInterpSpeed);

	// Negative pitch tips the top of the mesh forward. The lean is applied in the
	// capsule's space, on top of the mesh's own -90 yaw, so it works for any hero.
	const FQuat Lean = FRotator(-LeanAngle, 0.f, 0.f).Quaternion();
	Mesh->SetRelativeRotation(Lean * BaseMeshRotation);
}
