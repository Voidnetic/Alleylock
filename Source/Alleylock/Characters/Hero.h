#pragma once

#include "CoreMinimal.h"
#include "Characters/MobaCharacter.h"
#include "Core/MobaTypes.h"
#include "Core/StatBlock.h"
#include "Hero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Abstract base for the playable heroes (ATank, AFighter, AMage, AAssassin).
 *
 * Adds what only heroes have: a class, a camera, levels, mana, and stats
 * that grow per level. Each subclass sets its own BaseStats and
 * GrowthPerLevel in its constructor; that's where class identity comes from.
 *
 * The camera is configured by whichever UControlScheme the player controller
 * uses (top-down or third-person), so this class doesn't care which one it is.
 *
 * Week 2: basic attack + TArray<UAbility*> Abilities (composition).
 */
UCLASS(Abstract)
class ALLEYLOCK_API AHero : public AMobaCharacter
{
	GENERATED_BODY()

public:
	AHero();

	static constexpr int32 MaxLevel = 18;

	EHeroClass GetHeroClass() const { return HeroClass; }
	int32 GetLevel() const { return Level; }

	/** Sets the level (1..MaxLevel) and recalculates stats. */
	void SetLevel(int32 NewLevel);

	/** Sets the total bonus from items (the shop will call this in week 4). */
	void SetItemStats(const FStatBlock& NewItemStats);

	float GetMana() const { return CurrentMana; }

	/** Spends mana if there is enough. Returns false (and spends nothing) otherwise. */
	bool TrySpendMana(float Cost);

	void RestoreMana(float Amount);

	USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

protected:
	virtual void BeginPlay() override;
	virtual void OnTeamChanged() override;
	virtual void HandleDeath(AActor* Killer) override;

	/** Stats = BaseStats + GrowthPerLevel * (Level - 1) + ItemStats */
	void RecalculateStats();

	/** Set in each subclass constructor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	EHeroClass HeroClass = EHeroClass::Fighter;

	/** Stats at level 1. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats")
	FStatBlock BaseStats;

	/** Added once per level after level 1. */
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Stats")
	FStatBlock GrowthPerLevel;

private:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Coloured cylinder shown until Rayyan assigns a real skeletal mesh. */
	UPROPERTY(VisibleAnywhere, Category = "Placeholder")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	/** Small block on the front so you can see which way the hero faces. */
	UPROPERTY(VisibleAnywhere, Category = "Placeholder")
	TObjectPtr<UStaticMeshComponent> PlaceholderNose;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PlaceholderMaterial;

	UPROPERTY(VisibleInstanceOnly, Category = "Hero")
	int32 Level = 1;

	UPROPERTY(VisibleInstanceOnly, Category = "Hero")
	float CurrentMana = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Hero|Stats")
	FStatBlock ItemStats;

	void UpdatePlaceholder();
};
