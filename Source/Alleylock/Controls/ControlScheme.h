#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "ControlScheme.generated.h"

class AMobaPlayerController;
class AHero;
class UInputAction;
class UInputMappingContext;

/**
 * How the player moves, aims and sees the game (camera + controls).
 *
 * OOP: STRATEGY PATTERN + ABSTRACT CLASS. The player controller holds one
 * UControlScheme and calls the same methods (HandleMove, GetAimTarget, ...)
 * whichever subclass it is:
 *     UTopDownControls      - League-style: right-click to move, aim at cursor
 *     UThirdPersonControls  - Deadlock-style: WASD + mouse, aim at crosshair
 * Swapping the scheme changes no gameplay code.
 *
 * OOP: TEMPLATE METHOD. Activate() runs the same steps for every scheme and
 * calls the virtual CreateMappings() / BindActions() / ApplyInputMode()
 * that each subclass fills in.
 *
 * Every scheme gets mouse-wheel zoom from this base class; each subclass
 * only sets its own zoom range in its constructor (OOP: INHERITANCE).
 *
 * Input actions are created in code (not as editor assets), so there are no
 * binary files to merge and you can read every key binding right here.
 */
UCLASS(Abstract, Blueprintable)
class ALLEYLOCK_API UControlScheme : public UObject
{
	GENERATED_BODY()

public:
	/** Creates the key mappings, binds them to this scheme and enables them for this player. */
	void Activate(AMobaPlayerController* InController, UEnhancedInputComponent* InInput);

	/** Removes this scheme's bindings and mappings (used when switching schemes). */
	void Deactivate();

	/** Sets up the hero's camera boom and rotation rules for this style. */
	virtual void ConfigureHero(AHero* Hero) PURE_VIRTUAL(UControlScheme::ConfigureHero, );

	/** World-space point the player is aiming at (abilities fire toward it). */
	virtual FVector GetAimTarget() const PURE_VIRTUAL(UControlScheme::GetAimTarget, return FVector::ZeroVector;);

	/** Movement from a stick or WASD (2D axis). */
	virtual void HandleMove(const FInputActionValue& Value) PURE_VIRTUAL(UControlScheme::HandleMove, );

	/** Whether the HUD should draw a crosshair in the middle of the screen. */
	virtual bool WantsCrosshair() const { return false; }

	/** The mouse is over an enemy that can be attacked right now: the cursor turns red. */
	virtual bool IsCursorOnEnemy() const { return false; }

protected:
	/** Subclass adds its own actions and maps keys to them (plus to the shared actions below). */
	virtual void CreateMappings() PURE_VIRTUAL(UControlScheme::CreateMappings, );

	/** Subclass binds its own actions with BindInput(). */
	virtual void BindActions() PURE_VIRTUAL(UControlScheme::BindActions, );

	/** Mouse cursor visible or captured, etc. */
	virtual void ApplyInputMode() PURE_VIRTUAL(UControlScheme::ApplyInputMode, );

	// ---- Helpers for subclasses ----

	UInputAction* MakeAction(FName Name, EInputActionValueType ValueType);
	void MapKey(UInputAction* Action, const FKey& Key);
	/** For W/S: turns a 1D key press into the Y axis of a 2D value. */
	void MapKeyToY(UInputAction* Action, const FKey& Key, bool bNegate);
	/** For A/D: X axis of a 2D value. */
	void MapKeyToX(UInputAction* Action, const FKey& Key, bool bNegate);
	/** For thumbsticks: adds a dead zone so a resting stick doesn't drift. */
	void MapStick(UInputAction* Action, const FKey& Key);

	/**
	 * OOP: TEMPLATES. Binds any member function of any class to an input action
	 * and remembers the binding so Deactivate() can remove it.
	 */
	template <class UserClass, typename FuncType>
	void BindInput(const UInputAction* Action, ETriggerEvent Event, UserClass* Object, FuncType Func)
	{
		if (UEnhancedInputComponent* Input = BoundInput.Get())
		{
			BindingHandles.Add(Input->BindAction(Action, Event, Object, Func).GetHandle());
		}
	}

	AMobaPlayerController* GetController() const { return Controller.Get(); }
	AHero* GetHero() const;
	bool UsesGamepad() const;

	/** Camera distance to use when (re)configuring a hero: the player's last zoom, or Default if they haven't zoomed. */
	float GetZoomedDistance(float Default) const;

	/** Closest the mouse wheel can bring the camera (spring arm length). */
	UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
	float MinZoomDistance = 200.f;

	/** Furthest the mouse wheel can push the camera back. */
	UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
	float MaxZoomDistance = 2500.f;

	/** How much one wheel notch changes the camera distance. */
	UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
	float ZoomStep = 100.f;

	/** Actions every scheme has; subclasses decide which keys trigger them. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BasicAttackAction;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> AbilityActions;

	static constexpr int32 NumAbilitySlots = 4; // Q, W, E + ultimate

private:
	void OnBasicAttackPressed();
	void OnAbility1Pressed();
	void OnAbility2Pressed();
	void OnAbility3Pressed();
	void OnAbility4Pressed();
	void OnAbility1Released();
	void OnAbility2Released();
	void OnAbility3Released();
	void OnAbility4Released();
	void OnZoom(const FInputActionValue& Value);

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;

	/** Distance the player zoomed to, kept so respawning doesn't reset it. Negative = not zoomed yet. */
	float CurrentZoomDistance = -1.f;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	TWeakObjectPtr<AMobaPlayerController> Controller;
	TWeakObjectPtr<UEnhancedInputComponent> BoundInput;
	TArray<uint32> BindingHandles;
};
