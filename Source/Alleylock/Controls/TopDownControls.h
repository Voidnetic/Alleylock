#pragma once

#include "CoreMinimal.h"
#include "Controls/ControlScheme.h"
#include "TopDownControls.generated.h"

/**
 * Option A: League of Legends style.
 *   Camera  - high above, angled down, follows the hero.
 *   Player 1 (mouse): right-click ground = walk there (pathfinding),
 *                     right-click enemy = attack, Q/W/E = abilities at cursor, R = ultimate.
 *   Player 2 (gamepad): left stick = move, right stick = aim,
 *                       A or RT = attack, X/Y/B = abilities, RB = ultimate.
 *
 * Click-to-move needs a Nav Mesh Bounds Volume covering the floor.
 */
UCLASS()
class ALLEYLOCK_API UTopDownControls : public UControlScheme
{
	GENERATED_BODY()

public:
	UTopDownControls();

	virtual void ConfigureHero(AHero* Hero) override;
	virtual FVector GetAimTarget() const override;
	virtual bool IsCursorOnEnemy() const override;
	virtual void HandleMove(const FInputActionValue& Value) override;

protected:
	virtual void CreateMappings() override;
	virtual void BindActions() override;
	virtual void ApplyInputMode() override;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraDistance = 800.f;

	/** Negative = looking down. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraPitch = -60.f;

	/** Which way "up" on the screen points in the world. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraYaw = 0.f;

	/** How far in front of the hero the gamepad aims. */
	UPROPERTY(EditAnywhere, Category = "Aim")
	float GamepadAimDistance = 800.f;

	/** While right mouse is held, re-path to the cursor this often (seconds). */
	UPROPERTY(EditAnywhere, Category = "Movement")
	float RepathInterval = 0.1f;

	/** A move click this close (cm) to walkable ground walks to the nearest walkable spot (e.g. clicks inside a tower's footprint). */
	UPROPERTY(EditAnywhere, Category = "Movement")
	FVector ClickSnapExtent = FVector(400.f, 400.f, 250.f);

private:
	void OnRightClickPressed();
	void OnRightClickHeld();
	void OnStickAim(const FInputActionValue& Value);

	/** Converts a stick direction into a world direction based on the camera yaw. */
	FVector StickToWorld(const FVector2D& Stick) const;
	void MoveTo(const FVector& Location);

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RightClickAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StickMoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StickAimAction;

	FVector2D LastStickAim = FVector2D::ZeroVector;
	double LastRepathTime = -1.0;
	bool bRightClickedEnemy = false;
};
