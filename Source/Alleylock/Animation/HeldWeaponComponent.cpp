#include "Animation/HeldWeaponComponent.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"

UHeldWeaponComponent::UHeldWeaponComponent()
{
	// A held weapon is only for looks: no collision, no shadow-casting cost worth worrying about.
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
}

void UHeldWeaponComponent::OnRegister()
{
	Super::OnRegister();

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	if (Body && (GetAttachParent() != Body || GetAttachSocketName() != HandSocket))
	{
		AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, HandSocket);
	}
}
