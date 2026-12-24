#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "ScreenTearCameraModifier.generated.h"

class APlayerController;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** How the screen tear looks and how long each part takes. Tweak it on the ability that uses it. */
USTRUCT(BlueprintType)
struct FScreenTearSettings
{
	GENERATED_BODY()

	/** Direction of the cut (degrees): 0 = flat, positive = rising to the right. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "-90", ClampMax = "90"))
	float Angle = 24.f;

	/** Half the width of the open tear, as a share of the screen height. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0", ClampMax = "0.3"))
	float GapWidth = 0.075f;

	/** How far the two halves slip past each other along the cut, as a share of the screen height. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0", ClampMax = "0.3"))
	float Slide = 0.05f;

	/** Seconds the blade takes to cross the screen. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0.01"))
	float CutTime = 0.08f;

	/** Seconds for the halves to rip apart. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0.01"))
	float OpenTime = 0.1f;

	/** Seconds the tear stays open. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0"))
	float HoldTime = 0.35f;

	/** Seconds for it to snap shut. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0.01"))
	float CloseTime = 0.14f;

	/** Seconds the scar of light lingers after that. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0.01"))
	float ScarTime = 0.25f;

	/** Strength of the coloured flash over the whole screen as it rips open. 0 = none. */
	UPROPERTY(EditAnywhere, Category = "Screen Tear", meta = (ClampMin = "0", ClampMax = "1"))
	float Flash = 0.25f;

	float GetTotalTime() const { return CutTime + OpenTime + HoldTime + CloseTime + ScarTime; }
};

/**
 * Cuts one player's screen in two: a blade of light crosses it, the two halves of the
 * picture rip apart, stay open a moment and snap shut again. The Fighter's ultimate ends
 * with it. Runs per camera, so in split-screen only the caster's half is torn.
 *
 * Use the static Play(); it adds the modifier to the player's camera when needed.
 * Material: Content/VFX/UltimateBlackout/M_ScreenTear (post process, after tonemapping).
 *
 * OOP: INHERITANCE + POLYMORPHISM. UCameraModifier -> UScreenTearCameraModifier, overrides
 *      ModifyPostProcess(), which the camera manager calls through the base class.
 * OOP: ENCAPSULATION. The timeline is private; callers only say "play this".
 */
UCLASS()
class ALLEYLOCK_API UScreenTearCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	/** Tears this player's screen. Does nothing without a local player or a material. */
	static void Play(APlayerController* Player, UMaterialInterface* Material, const FScreenTearSettings& Settings, const FLinearColor& Colour);

protected:
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TearMID;

	FScreenTearSettings Settings;
	float Age = 0.f;
	bool bPlaying = false;
};
