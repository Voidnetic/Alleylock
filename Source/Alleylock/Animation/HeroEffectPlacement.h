#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"

/**
 * Where the effect notifies put their effects: on the ground under a hero,
 * turned the way the hero faces. Shared by UAnimNotify_HeroEffect and
 * UAnimNotify_TeamEffect so both use the same space (X forward, Z up).
 */
namespace HeroEffectPlacement
{
	/** The hero's feet (the bottom of its capsule), plus Offset in hero space, facing the hero's way plus ExtraRotation. */
	inline FTransform GetFeetTransform(const AActor* Owner, const FVector& Offset, const FRotator& ExtraRotation)
	{
		const FRotator Facing(0.f, Owner->GetActorRotation().Yaw, 0.f);
		FVector Feet = Owner->GetActorLocation();
		if (const ACharacter* Character = Cast<ACharacter>(Owner))
		{
			Feet.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		}
		const FQuat Rotation = Facing.Quaternion() * ExtraRotation.Quaternion();
		return FTransform(Rotation, Feet + Facing.RotateVector(Offset));
	}
}
