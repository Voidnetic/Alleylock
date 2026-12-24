#include "Camera/TitleScene.h"
#include "Audio/SfxSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Structures/Core.h"
#include "UI/TitleScreen.h"

ATitleScene::ATitleScene()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	Camera->bConstrainAspectRatio = false;

	// Colour grading of this camera only.
	FPostProcessSettings& Look = Camera->PostProcessSettings;
	Look.bOverride_SceneColorTint = true;
	Look.bOverride_ColorSaturation = true;
	Look.ColorSaturation = FVector4(1.0, 1.0, 1.0, 0.7);
	Look.bOverride_ColorContrast = true;
	Look.ColorContrast = FVector4(1.0, 1.0, 1.0, 1.1);
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = 0.7f;
	Look.bOverride_BloomIntensity = true;
	Look.BloomIntensity = 1.f;

	// Far away, so much bigger than the bolts in a fight.
	StrikeSettings.Height = 5200.f;
	StrikeSettings.CoreRadius = 15.f;
	StrikeSettings.ShellScale = 2.6f;
	StrikeSettings.Jaggedness = 0.08f;
	StrikeSettings.Branches = 8;
	StrikeSettings.GroundArcs = 0;
	StrikeSettings.GroundRadius = 1500.f; // reach of its light
	StrikeSettings.LightIntensity = 4000.f;
	StrikeSettings.BranchColour = FLinearColor(0.6f, 0.2f, 1.f);
}

ATitleScene* ATitleScene::Spawn(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	const ACore* RedCore = nullptr;
	const ACore* BlueCore = nullptr;
	for (TActorIterator<ACore> It(World); It; ++It)
	{
		(It->GetTeam() == ETeam::Red ? RedCore : BlueCore) = *It;
	}
	if (!RedCore || !BlueCore)
	{
		return nullptr;
	}

	ATitleScene* Scene = World->SpawnActor<ATitleScene>();
	if (Scene)
	{
		Scene->Target = RedCore->GetActorLocation();
		Scene->LaneDirection = (BlueCore->GetActorLocation() - Scene->Target).GetSafeNormal2D();
		Scene->FloorZ = RedCore->GetModelMesh()->Bounds.GetBox().Min.Z;
		Scene->UpdateCamera();
		Scene->SetRingsHidden(true);
	}
	return Scene;
}

void ATitleScene::EndPlay(const EEndPlayReason::Type Reason)
{
	SetRingsHidden(false);
	Super::EndPlay(Reason);
}

void ATitleScene::SetRingsHidden(bool bHide) const
{
	for (TActorIterator<AStructure> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			// Hidden in game, not visibility: the structure itself keeps switching that.
			if (Mesh->GetName().EndsWith(TEXT("Ring")))
			{
				Mesh->SetHiddenInGame(bHide);
			}
		}
	}
}

void ATitleScene::Enter(float Duration)
{
	EnteredAt = Age;
	EnterDuration = FMath::Max(Duration, 0.1f);
	Strike(FVector(Target.X, Target.Y, FloorZ) - LaneDirection * 250.f, 1.f);
}

float ATitleScene::GetFlash() const
{
	// Flickers while the bolt re-strikes, then dies away.
	const float Since = Age - StruckAt;
	if (Since < 0.f || Since > 1.2f)
	{
		return 0.f;
	}
	const float Flicker = 0.7f + 0.3f * FMath::Cos(Since * 2.f * PI / FMath::Max(StrikeSettings.FlashTime * 2.f, 0.01f));
	return StrikeStrength * FMath::Exp(-4.5f * Since) * Flicker;
}

void ATitleScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (EnteredAt < 0.f && Age >= NextStrikeAt)
	{
		// Somewhere behind the core and to one side of it, so it is never hidden by the keyhole.
		const FVector Right = FVector::CrossProduct(FVector::UpVector, LaneDirection);
		const float Side = FMath::RandBool() ? 1.f : -1.f;
		const FVector Ground = FVector(Target.X, Target.Y, FloorZ)
			- LaneDirection * FMath::FRandRange(2200.f, 4200.f) + Right * Side * FMath::FRandRange(1300.f, 3000.f);
		Strike(Ground, FMath::FRandRange(0.55f, 0.9f));
		NextStrikeAt = Age + FMath::FRandRange(StrikeInterval.X, StrikeInterval.Y);
	}
	UpdateCamera();
}

void ATitleScene::Strike(const FVector& GroundPoint, float Strength)
{
	StruckAt = Age;
	StrikeStrength = Strength;
	ALightningStrike::Spawn(GetWorld(), GroundPoint, StrikeSettings, StrikeColour);
	USfxSubsystem::Play(this, ESfx::TitleThunder);
}

void ATitleScene::UpdateCamera()
{
	// Glides in from a little further back at the start, then keeps swaying.
	const float Arriving = FMath::Exp(-0.7f * Age);
	const FVector Right = FVector::CrossProduct(FVector::UpVector, LaneDirection);
	FVector Location = FVector(Target.X, Target.Y, FloorZ + Height + 200.f * Arriving)
		+ LaneDirection * (Distance + Drift.Y * FMath::Sin(Age * 0.17f) + 130.f * Arriving)
		+ Right * Drift.X * FMath::Sin(Age * 0.23f);

	// The rush: slow while the lock turns, then faster and faster, with a widening view.
	const float Rush = EnteredAt < 0.f ? 0.f : FMath::Pow(FMath::Clamp((Age - EnteredAt) / EnterDuration, 0.f, 1.f), 3.f);
	Location = FMath::Lerp(Location, Target + LaneDirection * 350.f, Rush);
	const float ViewAngle = FMath::Lerp(FieldOfView, 105.f, Rush);

	// Aim a bit under the core, so that it appears where the keyhole is: above the middle of the screen.
	float Aspect = 16.f / 9.f;
	if (const UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		FVector2D Size;
		Viewport->GetViewportSize(Size);
		if (Size.X > 0.0 && Size.Y > 0.0)
		{
			Aspect = Size.X / Size.Y;
		}
	}
	const float HalfHeight = FMath::Tan(FMath::DegreesToRadians(ViewAngle * 0.5f)) / Aspect;
	FRotator Rotation = (Target - Location).Rotation();
	Rotation.Pitch -= FMath::RadiansToDegrees(FMath::Atan((1.f - 2.f * UTitleScreen::LockHeight) * HalfHeight));

	SetActorLocationAndRotation(Location, Rotation);
	Camera->SetFieldOfView(ViewAngle);
	Camera->PostProcessSettings.SceneColorTint = FMath::Lerp(NightTint, FlashTint, FMath::Clamp(GetFlash(), 0.f, 1.f));
}
