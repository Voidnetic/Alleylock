#pragma once

#include "CoreMinimal.h"
#include "Controls/ControlScheme.h"
#include "ThirdPersonControls.generated.h"

/**
 * Option B: Deadlock style.
 *   Camera  - over the shoulder, turned with the mouse / right stick.
 *   Player 1 (keyboard + mouse): WASD = move, mouse = look,
 *                                left click = attack, Q/E/R = abilities, F = ultimate.
 *   Player 2 (gamepad): left stick = move, right stick = look,
 *                       A or RT = attack, X/Y/B = abilities, RB = ultimate.
 *   Everything aims at the crosshair in the centre of the screen.
 */
UCLASS()
class ALLEYLOCK_API UThirdPersonControls : public UControlScheme
{
	GENERATED_BODY()

public:
	UThirdPersonControls();

	virtual void ConfigureHero(AHero* Hero) override;
	virtual FVector GetAimTarget() const override;
	virtual void HandleMove(const FInputActionValue& Value) override;
	virtual bool WantsCrosshair() const override { return true; }

protected:
	virtual void CreateMappings() override;
	virtual void BindActions() override;
	virtual void ApplyInputMode() override;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraDistance = 150.f;

	/** Right/up offset so the hero isn't blocking the crosshair. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector ShoulderOffset = FVector(0.f, 60.f, 70.f);

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MinPitch = -70.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MaxPitch = 50.f;

	UPROPERTY(EditAnywhere, Category = "Look")
	float MouseSensitivity = 2.5f;

	/** Degrees per second at full stick. */
	UPROPERTY(EditAnywhere, Category = "Look")
	float StickLookRate = 150.f;

	UPROPERTY(EditAnywhere, Category = "Look")
	bool bInvertLookY = false;

	/** How far the aim trace reaches. */
	UPROPERTY(EditAnywhere, Category = "Aim")
	float MaxAimDistance = 5000.f;

private:
	void OnMouseLook(const FInputActionValue& Value);
	void OnStickLook(const FInputActionValue& Value);
	void AddLook(float YawDelta, float PitchDelta);

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StickLookAction;
};
