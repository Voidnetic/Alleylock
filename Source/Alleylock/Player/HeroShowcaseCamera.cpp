#include "Player/HeroShowcaseCamera.h"
#include "Camera/CameraComponent.h"

AHeroShowcaseCamera::AHeroShowcaseCamera()
{
	UCameraComponent* Camera = GetCameraComponent();
	Camera->bConstrainAspectRatio = false; // fill this player's part of the screen
}

void AHeroShowcaseCamera::Frame(const AActor* Hero, const FVector2D& ScreenPosition, float Aspect, bool bOrbit, float DeltaSeconds)
{
	if (!Hero || Aspect <= 0.f)
	{
		return;
	}

	// Glide toward the requested spot on the screen.
	if (!bHasFramed)
	{
		CurrentScreenPosition = ScreenPosition;
		bHasFramed = true;
	}
	else
	{
		CurrentScreenPosition = FMath::Vector2DInterpTo(CurrentScreenPosition, ScreenPosition, DeltaSeconds, SmoothingSpeed);
	}

	// Stand in front of the hero (optionally swinging a little to each side), looking at its chest.
	float Yaw = Hero->GetActorRotation().Yaw;
	if (bOrbit)
	{
		OrbitTime += DeltaSeconds;
		Yaw += OrbitSwingDegrees * FMath::Sin(OrbitTime * UE_TWO_PI / OrbitPeriod);
	}
	const FVector Centre = Hero->GetActorLocation();
	const FVector Eye = Centre + FRotator(0.f, Yaw, 0.f).Vector() * Distance + FVector(0.f, 0.f, CameraHeight);
	const FVector Target = Centre + FVector(0.f, 0.f, LookHeight);
	FRotator View = (Target - Eye).Rotation();

	// Unreal's field of view is side to side; keep the top-to-bottom angle fixed so the
	// hero is the same size on a wide screen and on half of a split screen.
	const float HalfVertical = FMath::DegreesToRadians(VerticalFieldOfView * 0.5f);
	const float HalfHorizontal = FMath::Atan(FMath::Tan(HalfVertical) * Aspect);

	// Turn away from the hero so it lands at ScreenPosition instead of the centre
	// (turning right moves it left on screen, tilting down moves it up).
	View.Yaw -= FMath::RadiansToDegrees(FMath::Atan(CurrentScreenPosition.X * FMath::Tan(HalfHorizontal)));
	View.Pitch += FMath::RadiansToDegrees(FMath::Atan(CurrentScreenPosition.Y * FMath::Tan(HalfVertical)));

	SetActorLocationAndRotation(Eye, View);
	GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(HalfHorizontal * 2.f));
}
