#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Core/MobaTypes.h"
#include "EnemyOutlineCameraModifier.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * Draws the enemy outline on one player's screen. UEnemyOutlineSubsystem adds
 * one to every local player's camera manager. Each frame it looks at which
 * team that player is on and adds the outline post-process material to their
 * view, set to outline the OTHER team's stencil value. Because it runs per
 * camera, in split-screen each half outlines its own enemies.
 *
 * OOP: INHERITANCE. UCameraModifier -> UEnemyOutlineCameraModifier.
 * OOP: POLYMORPHISM. Overrides ModifyPostProcess(); the engine's camera
 *      manager calls it through the base class with every other modifier.
 */
UCLASS()
class ALLEYLOCK_API UEnemyOutlineCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	/** Material and look to use. Called by the subsystem right after it adds the modifier. */
	void Setup(UMaterialInterface* OutlineMaterial, const FLinearColor& Colour, float Thickness, float Opacity, uint8 InBlueStencil, uint8 InRedStencil);

protected:
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

private:
	/** Stencil value the given team's units are drawn with (0 = nothing). */
	uint8 StencilFor(ETeam Team) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> OutlineMID;

	uint8 BlueStencil = 1;
	uint8 RedStencil = 2;
};
