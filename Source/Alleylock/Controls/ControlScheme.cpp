#include "Controls/ControlScheme.h"
#include "Characters/Hero.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Player/MobaPlayerController.h"

void UControlScheme::Activate(AMobaPlayerController* InController, UEnhancedInputComponent* InInput)
{
	Controller = InController;
	BoundInput = InInput;

	// Build the actions and key mappings once per scheme object.
	if (!MappingContext)
	{
		MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_ControlScheme"));

		BasicAttackAction = MakeAction(TEXT("IA_BasicAttack"), EInputActionValueType::Boolean);
		for (int32 Slot = 0; Slot < NumAbilitySlots; ++Slot)
		{
			AbilityActions.Add(MakeAction(*FString::Printf(TEXT("IA_Ability%d"), Slot + 1), EInputActionValueType::Boolean));
		}

		// Mouse-wheel zoom (only Player 1 has a mouse, so the gamepad player is unaffected).
		ZoomAction = MakeAction(TEXT("IA_Zoom"), EInputActionValueType::Axis1D);
		MapKey(ZoomAction, EKeys::MouseWheelAxis);

		CreateMappings(); // virtual: subclass maps its keys
	}

	if (const ULocalPlayer* LocalPlayer = InController ? InController->GetLocalPlayer() : nullptr)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}

	// Shared actions
	BindInput(BasicAttackAction, ETriggerEvent::Started, this, &UControlScheme::OnBasicAttackPressed);
	BindInput(AbilityActions[0], ETriggerEvent::Started, this, &UControlScheme::OnAbility1Pressed);
	BindInput(AbilityActions[1], ETriggerEvent::Started, this, &UControlScheme::OnAbility2Pressed);
	BindInput(AbilityActions[2], ETriggerEvent::Started, this, &UControlScheme::OnAbility3Pressed);
	BindInput(AbilityActions[3], ETriggerEvent::Started, this, &UControlScheme::OnAbility4Pressed);
	// Holding an ability key aims (the HUD shows its range); releasing it casts.
	BindInput(AbilityActions[0], ETriggerEvent::Completed, this, &UControlScheme::OnAbility1Released);
	BindInput(AbilityActions[1], ETriggerEvent::Completed, this, &UControlScheme::OnAbility2Released);
	BindInput(AbilityActions[2], ETriggerEvent::Completed, this, &UControlScheme::OnAbility3Released);
	BindInput(AbilityActions[3], ETriggerEvent::Completed, this, &UControlScheme::OnAbility4Released);
	BindInput(ZoomAction, ETriggerEvent::Triggered, this, &UControlScheme::OnZoom);

	BindActions();    // virtual: subclass binds its own actions
	ApplyInputMode(); // virtual: cursor / capture rules
}

void UControlScheme::Deactivate()
{
	if (UEnhancedInputComponent* Input = BoundInput.Get())
	{
		for (const uint32 Handle : BindingHandles)
		{
			Input->RemoveBindingByHandle(Handle);
		}
	}
	BindingHandles.Reset();

	const AMobaPlayerController* PC = Controller.Get();
	if (const ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->RemoveMappingContext(MappingContext);
		}
	}
}

UInputAction* UControlScheme::MakeAction(FName Name, EInputActionValueType ValueType)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = ValueType;
	return Action;
}

void UControlScheme::MapKey(UInputAction* Action, const FKey& Key)
{
	MappingContext->MapKey(Action, Key);
}

void UControlScheme::MapKeyToY(UInputAction* Action, const FKey& Key, bool bNegate)
{
	FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
	Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext)); // default order YXZ: X -> Y
	if (bNegate)
	{
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}
}

void UControlScheme::MapKeyToX(UInputAction* Action, const FKey& Key, bool bNegate)
{
	FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
	if (bNegate)
	{
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}
}

void UControlScheme::MapStick(UInputAction* Action, const FKey& Key)
{
	FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
	Mapping.Modifiers.Add(NewObject<UInputModifierDeadZone>(MappingContext));
}

AHero* UControlScheme::GetHero() const
{
	const AMobaPlayerController* PC = Controller.Get();
	return PC ? Cast<AHero>(PC->GetPawn()) : nullptr;
}

bool UControlScheme::UsesGamepad() const
{
	const AMobaPlayerController* PC = Controller.Get();
	return PC && PC->UsesGamepad();
}

void UControlScheme::OnBasicAttackPressed()
{
	if (AMobaPlayerController* PC = Controller.Get())
	{
		PC->RequestBasicAttack(nullptr);
	}
}

void UControlScheme::OnAbility1Pressed() { if (AMobaPlayerController* PC = Controller.Get()) { PC->PressAbility(0); } }
void UControlScheme::OnAbility2Pressed() { if (AMobaPlayerController* PC = Controller.Get()) { PC->PressAbility(1); } }
void UControlScheme::OnAbility3Pressed() { if (AMobaPlayerController* PC = Controller.Get()) { PC->PressAbility(2); } }
void UControlScheme::OnAbility4Pressed() { if (AMobaPlayerController* PC = Controller.Get()) { PC->PressAbility(3); } }
void UControlScheme::OnAbility1Released() { if (AMobaPlayerController* PC = Controller.Get()) { PC->ReleaseAbility(0); } }
void UControlScheme::OnAbility2Released() { if (AMobaPlayerController* PC = Controller.Get()) { PC->ReleaseAbility(1); } }
void UControlScheme::OnAbility3Released() { if (AMobaPlayerController* PC = Controller.Get()) { PC->ReleaseAbility(2); } }
void UControlScheme::OnAbility4Released() { if (AMobaPlayerController* PC = Controller.Get()) { PC->ReleaseAbility(3); } }

float UControlScheme::GetZoomedDistance(float Default) const
{
	return CurrentZoomDistance > 0.f ? CurrentZoomDistance : Default;
}

void UControlScheme::OnZoom(const FInputActionValue& Value)
{
	AHero* Hero = GetHero();
	USpringArmComponent* Boom = Hero ? Hero->GetCameraBoom() : nullptr;
	if (!Boom)
	{
		return;
	}

	// Wheel up gives +1 per notch: move the camera closer. Wheel down: further away.
	const float Notches = Value.Get<float>();
	CurrentZoomDistance = FMath::Clamp(Boom->TargetArmLength - Notches * ZoomStep, MinZoomDistance, MaxZoomDistance);
	Boom->TargetArmLength = CurrentZoomDistance;
}
