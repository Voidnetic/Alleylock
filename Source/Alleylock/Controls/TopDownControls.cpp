#include "Controls/TopDownControls.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Characters/Hero.h"
#include "Combat/Damageable.h"
#include "Core/MobaQuery.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "NavigationSystem.h"
#include "Player/MobaPlayerController.h"
#include "Structures/Structure.h"

UTopDownControls::UTopDownControls()
{
	// Mouse-wheel zoom range for the overhead camera.
	MinZoomDistance = 800.f;
	MaxZoomDistance = 2500.f;
	ZoomStep = 150.f;
}

void UTopDownControls::CreateMappings()
{
	RightClickAction = MakeAction(TEXT("IA_TopDown_RightClick"), EInputActionValueType::Boolean);
	StickMoveAction  = MakeAction(TEXT("IA_TopDown_StickMove"), EInputActionValueType::Axis2D);
	StickAimAction   = MakeAction(TEXT("IA_TopDown_StickAim"), EInputActionValueType::Axis2D);

	// Player 1: mouse + keyboard
	MapKey(RightClickAction, EKeys::RightMouseButton);
	// Attack button: hits the nearest enemy close by, or swings toward the cursor if nobody is.
	MapKey(BasicAttackAction, EKeys::LeftMouseButton);
	MapKey(BasicAttackAction, EKeys::A);
	MapKey(AbilityActions[0], EKeys::Q);
	MapKey(AbilityActions[1], EKeys::W);
	MapKey(AbilityActions[2], EKeys::E);
	MapKey(AbilityActions[3], EKeys::R);

	// Player 2: gamepad
	MapStick(StickMoveAction, EKeys::Gamepad_Left2D);
	MapStick(StickAimAction, EKeys::Gamepad_Right2D);
	MapKey(BasicAttackAction, EKeys::Gamepad_FaceButton_Bottom);
	MapKey(BasicAttackAction, EKeys::Gamepad_RightTrigger);
	MapKey(AbilityActions[0], EKeys::Gamepad_FaceButton_Left);
	MapKey(AbilityActions[1], EKeys::Gamepad_FaceButton_Top);
	MapKey(AbilityActions[2], EKeys::Gamepad_FaceButton_Right);
	MapKey(AbilityActions[3], EKeys::Gamepad_RightShoulder);
}

void UTopDownControls::BindActions()
{
	BindInput(RightClickAction, ETriggerEvent::Started, this, &UTopDownControls::OnRightClickPressed);
	BindInput(RightClickAction, ETriggerEvent::Triggered, this, &UTopDownControls::OnRightClickHeld);
	BindInput(StickMoveAction, ETriggerEvent::Triggered, this, &UTopDownControls::HandleMove);
	BindInput(StickAimAction, ETriggerEvent::Triggered, this, &UTopDownControls::OnStickAim);
}

void UTopDownControls::ApplyInputMode()
{
	AMobaPlayerController* PC = GetController();
	if (!PC)
	{
		return;
	}

	if (UsesGamepad())
	{
		PC->SetShowMouseCursor(false);
		return;
	}

	// Only Player 1 owns the mouse.
	PC->SetShowMouseCursor(true);
	PC->DefaultMouseCursor = EMouseCursor::Crosshairs;

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);
}

void UTopDownControls::ConfigureHero(AHero* Hero)
{
	if (!Hero)
	{
		return;
	}

	// Camera stays at a fixed world angle; it doesn't rotate with the hero.
	USpringArmComponent* Boom = Hero->GetCameraBoom();
	Boom->SetUsingAbsoluteRotation(true);
	Boom->SetWorldRotation(FRotator(CameraPitch, CameraYaw, 0.f));
	Boom->TargetArmLength = GetZoomedDistance(CameraDistance); // keeps the player's mouse-wheel zoom
	Boom->SocketOffset = FVector::ZeroVector;
	Boom->bUsePawnControlRotation = false;
	Boom->bDoCollisionTest = false;

	// Hero turns to face where it walks.
	Hero->bUseControllerRotationYaw = false;
	Hero->GetCharacterMovement()->bOrientRotationToMovement = true;
	Hero->GetCharacterMovement()->bUseControllerDesiredRotation = false;
}

void UTopDownControls::OnRightClickPressed()
{
	AMobaPlayerController* PC = GetController();
	if (!PC || PC->IsShopOpen()) // clicks belong to the shop
	{
		return;
	}

	// ECC_Pawn hits both the floor and characters.
	FHitResult Hit;
	if (!PC->GetHitResultUnderCursor(ECC_Pawn, false, Hit))
	{
		return;
	}

	// Clicked an enemy -> attack it. Clicked anything else -> walk there.
	AActor* HitActor = Hit.GetActor();
	const bool bHiddenEnemy = HitActor && !UStealthSubsystem::CanTarget(GetHero(), HitActor); // in tall grass: the click must not notice it
	bRightClickedEnemy = HitActor && !bHiddenEnemy && IDamageable::AreEnemies(GetHero(), HitActor);
	if (bRightClickedEnemy)
	{
		PC->RequestBasicAttack(HitActor);
	}
	else
	{
		// Debug help: clicked a unit that isn't an enemy (e.g. its Team is still Neutral).
		if (HitActor && !bHiddenEnemy && HitActor != GetHero() && Cast<IDamageable>(HitActor) && GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Orange,
				FString::Printf(TEXT("%s is not an enemy - check its Team"), *HitActor->GetName()));
		}
		if (AHero* Hero = GetHero())
		{
			Hero->ClearAttackTarget(); // walking cancels the attack order
		}
		// The Pawn trace can stop on a unit or a tower's hit box; walk to the floor under the cursor instead.
		FHitResult FloorHit;
		const bool bHitFloor = HitActor && PC->GetHitResultUnderCursor(ECC_Visibility, false, FloorHit);
		MoveTo(bHitFloor ? FloorHit.Location : Hit.Location);
	}
}

bool UTopDownControls::IsCursorOnEnemy() const
{
	const AHero* Hero = GetHero();
	const AMobaPlayerController* PC = GetController();
	if (!Hero || !Hero->IsAlive() || !PC || UsesGamepad())
	{
		return false;
	}

	// The same trace as a right click, so red means a click attacks.
	FHitResult Hit;
	if (!PC->GetHitResultUnderCursor(ECC_Pawn, false, Hit) || !IDamageable::AreEnemies(Hero, Hit.GetActor()))
	{
		return false;
	}
	if (const AStructure* Structure = Cast<AStructure>(Hit.GetActor()))
	{
		return Structure->IsActive(); // one behind another tower can't be hurt yet
	}
	const IDamageable* Target = Cast<IDamageable>(Hit.GetActor());
	return Target && Target->IsAlive() && UStealthSubsystem::CanTarget(Hero, Hit.GetActor()); // no red cursor over a hero hidden in tall grass
}

void UTopDownControls::OnRightClickHeld()
{
	// Holding right mouse keeps walking toward the cursor (like LoL).
	AMobaPlayerController* PC = GetController();
	if (!PC || bRightClickedEnemy || PC->IsShopOpen())
	{
		return;
	}

	const double Now = PC->GetWorld()->GetTimeSeconds();
	if (Now - LastRepathTime < RepathInterval)
	{
		return;
	}

	FHitResult Hit;
	if (PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		MoveTo(Hit.Location);
	}
}

void UTopDownControls::MoveTo(const FVector& Location)
{
	if (AMobaPlayerController* PC = GetController())
	{
		// Clicks on spots the hero can't stand (inside a tower's footprint, on a wall or prop) would make
		// the path search fail and the hero just stop. Snap them to the nearest walkable ground instead.
		FVector Destination = Location;
		const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(PC->GetWorld());
		FNavLocation OnNavMesh;
		if (NavSystem && NavSystem->ProjectPointToNavigation(Location, OnNavMesh, ClickSnapExtent))
		{
			Destination = OnNavMesh.Location;
		}
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(PC, Destination);
		LastRepathTime = PC->GetWorld()->GetTimeSeconds();
	}
}

void UTopDownControls::HandleMove(const FInputActionValue& Value)
{
	AHero* Hero = GetHero();
	if (!Hero)
	{
		return;
	}

	// Moving with the stick cancels any click-to-move path and attack order.
	if (AMobaPlayerController* PC = GetController())
	{
		PC->StopMovement();
	}
	Hero->ClearAttackTarget();
	Hero->AddMovementInput(StickToWorld(Value.Get<FVector2D>()));
}

void UTopDownControls::OnStickAim(const FInputActionValue& Value)
{
	LastStickAim = Value.Get<FVector2D>();
}

FVector UTopDownControls::StickToWorld(const FVector2D& Stick) const
{
	// Stick up = screen up = camera forward.
	return FRotator(0.f, CameraYaw, 0.f).RotateVector(FVector(Stick.Y, Stick.X, 0.f));
}

FVector UTopDownControls::GetAimTarget() const
{
	const AHero* Hero = GetHero();
	const AMobaPlayerController* PC = GetController();
	if (!Hero || !PC)
	{
		return FVector::ZeroVector;
	}

	const FVector HeroLocation = Hero->GetActorLocation();

	if (UsesGamepad())
	{
		// Aim in the right-stick direction, or straight ahead if the stick was never used.
		const FVector Direction = LastStickAim.IsNearlyZero()
			? Hero->GetActorForwardVector()
			: StickToWorld(LastStickAim).GetSafeNormal();
		return HeroLocation + Direction * GamepadAimDistance;
	}

	// Mouse: whatever is under the cursor...
	FHitResult Hit;
	if (PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		return Hit.Location;
	}

	// ...or, if the cursor is over empty space, where it meets the hero's ground height.
	FVector MouseOrigin, MouseDirection;
	if (PC->DeprojectMousePositionToWorld(MouseOrigin, MouseDirection))
	{
		return FMath::LinePlaneIntersection(MouseOrigin, MouseOrigin + MouseDirection * 100000.f, HeroLocation, FVector::UpVector);
	}
	return HeroLocation + Hero->GetActorForwardVector() * GamepadAimDistance;
}
