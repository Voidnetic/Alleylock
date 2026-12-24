#include "Controls/ThirdPersonControls.h"
#include "Characters/Hero.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "Player/MobaPlayerController.h"

UThirdPersonControls::UThirdPersonControls()
{
	// Mouse-wheel zoom range for the over-the-shoulder camera.
	MinZoomDistance = 150.f;
	MaxZoomDistance = 800.f;
	ZoomStep = 50.f;
}

void UThirdPersonControls::CreateMappings()
{
	MoveAction      = MakeAction(TEXT("IA_ThirdPerson_Move"), EInputActionValueType::Axis2D);
	MouseLookAction = MakeAction(TEXT("IA_ThirdPerson_MouseLook"), EInputActionValueType::Axis2D);
	StickLookAction = MakeAction(TEXT("IA_ThirdPerson_StickLook"), EInputActionValueType::Axis2D);

	// Player 1: keyboard + mouse
	MapKeyToY(MoveAction, EKeys::W, /*bNegate=*/false);
	MapKeyToY(MoveAction, EKeys::S, /*bNegate=*/true);
	MapKeyToX(MoveAction, EKeys::D, /*bNegate=*/false);
	MapKeyToX(MoveAction, EKeys::A, /*bNegate=*/true);
	MapKey(MouseLookAction, EKeys::Mouse2D);
	MapKey(BasicAttackAction, EKeys::LeftMouseButton);
	MapKey(AbilityActions[0], EKeys::Q);
	MapKey(AbilityActions[1], EKeys::E);
	MapKey(AbilityActions[2], EKeys::R);
	MapKey(AbilityActions[3], EKeys::F);

	// Player 2: gamepad
	MapStick(MoveAction, EKeys::Gamepad_Left2D);
	MapStick(StickLookAction, EKeys::Gamepad_Right2D);
	MapKey(BasicAttackAction, EKeys::Gamepad_FaceButton_Bottom);
	MapKey(BasicAttackAction, EKeys::Gamepad_RightTrigger);
	MapKey(AbilityActions[0], EKeys::Gamepad_FaceButton_Left);
	MapKey(AbilityActions[1], EKeys::Gamepad_FaceButton_Top);
	MapKey(AbilityActions[2], EKeys::Gamepad_FaceButton_Right);
	MapKey(AbilityActions[3], EKeys::Gamepad_RightShoulder);
}

void UThirdPersonControls::BindActions()
{
	BindInput(MoveAction, ETriggerEvent::Triggered, this, &UThirdPersonControls::HandleMove);
	BindInput(MouseLookAction, ETriggerEvent::Triggered, this, &UThirdPersonControls::OnMouseLook);
	BindInput(StickLookAction, ETriggerEvent::Triggered, this, &UThirdPersonControls::OnStickLook);
}

void UThirdPersonControls::ApplyInputMode()
{
	AMobaPlayerController* PC = GetController();
	if (!PC)
	{
		return;
	}

	PC->SetShowMouseCursor(false);
	if (!UsesGamepad())
	{
		// Mouse is captured and moves the camera instead of a cursor.
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void UThirdPersonControls::ConfigureHero(AHero* Hero)
{
	if (!Hero)
	{
		return;
	}

	// Boom follows the controller's rotation, i.e. the mouse.
	USpringArmComponent* Boom = Hero->GetCameraBoom();
	Boom->SetUsingAbsoluteRotation(false);
	Boom->SetRelativeRotation(FRotator::ZeroRotator);
	Boom->TargetArmLength = GetZoomedDistance(CameraDistance); // keeps the player's mouse-wheel zoom
	Boom->SocketOffset = ShoulderOffset;
	Boom->bUsePawnControlRotation = true;
	Boom->bDoCollisionTest = true; // pull the camera in front of walls

	// Hero always faces where the camera looks (strafing, like a shooter).
	Hero->bUseControllerRotationYaw = true;
	Hero->GetCharacterMovement()->bOrientRotationToMovement = false;
	Hero->GetCharacterMovement()->bUseControllerDesiredRotation = false;

	// Start looking the same way the hero faces.
	if (AMobaPlayerController* PC = GetController())
	{
		PC->SetControlRotation(FRotator(0.f, Hero->GetActorRotation().Yaw, 0.f));
	}
}

void UThirdPersonControls::HandleMove(const FInputActionValue& Value)
{
	AHero* Hero = GetHero();
	const AMobaPlayerController* PC = GetController();
	if (!Hero || !PC)
	{
		return;
	}

	Hero->ClearAttackTarget();

	// Move relative to where the camera faces (ignore pitch).
	const FVector2D Input = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, PC->GetControlRotation().Yaw, 0.f);
	Hero->AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Input.Y);
	Hero->AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Input.X);
}

void UThirdPersonControls::OnMouseLook(const FInputActionValue& Value)
{
	if (const AMobaPlayerController* PC = GetController(); PC && PC->IsShopOpen())
	{
		return; // the mouse moves the cursor in the shop
	}
	const FVector2D Delta = Value.Get<FVector2D>() * MouseSensitivity;
	AddLook(Delta.X, Delta.Y);
}

void UThirdPersonControls::OnStickLook(const FInputActionValue& Value)
{
	const AMobaPlayerController* PC = GetController();
	if (!PC)
	{
		return;
	}
	// A stick reports a position, not a delta, so scale by frame time.
	const FVector2D Delta = Value.Get<FVector2D>() * StickLookRate * PC->GetWorld()->GetDeltaSeconds();
	AddLook(Delta.X, Delta.Y);
}

void UThirdPersonControls::AddLook(float YawDelta, float PitchDelta)
{
	AMobaPlayerController* PC = GetController();
	if (!PC)
	{
		return;
	}

	FRotator Rotation = PC->GetControlRotation();
	Rotation.Yaw += YawDelta;
	Rotation.Pitch = FMath::ClampAngle(Rotation.Pitch + (bInvertLookY ? -PitchDelta : PitchDelta), MinPitch, MaxPitch);
	Rotation.Roll = 0.f;
	PC->SetControlRotation(Rotation);
}

FVector UThirdPersonControls::GetAimTarget() const
{
	const AMobaPlayerController* PC = GetController();
	if (!PC)
	{
		return FVector::ZeroVector;
	}

	// Trace from the camera through the crosshair (centre of this player's view).
	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);
	const FVector TraceEnd = CameraLocation + CameraRotation.Vector() * MaxAimDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ThirdPersonAim), false, GetHero());
	FHitResult Hit;
	if (PC->GetWorld()->LineTraceSingleByChannel(Hit, CameraLocation, TraceEnd, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}
	return TraceEnd;
}
