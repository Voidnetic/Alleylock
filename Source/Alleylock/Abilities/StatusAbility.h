#pragma once

#include "CoreMinimal.h"
#include "Abilities/Ability.h"
#include "StatusAbility.generated.h"

class AMobaCharacter;

/**
 * Puts a status effect (the Status setting) on yourself or on one enemy:
 * shields and buffs on yourself, stuns/slows/poison on an enemy.
 * When targeting an enemy it picks the one nearest the aim point within Range,
 * and does nothing (no mana or cooldown spent) if there isn't one.
 */
UCLASS()
class ALLEYLOCK_API UStatusAbility : public UAbility
{
	GENERATED_BODY()

public:
	UStatusAbility();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status")
	bool bTargetSelf = true;

	/**
	 * Seconds from the cast until the hit (or the buff) lands, to line it up with the blade in the montage.
	 * If the hero dies or gets stunned before that, it never lands. 0 = right away.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Status", meta = (ClampMin = "0"))
	float HitDelay = 0.f;

	/**
	 * Shown on the enemy this hits for as long as Status lasts, following it
	 * (e.g. a mark over its head). Only the caster's team sees it. Leave empty for none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "!bTargetSelf"))
	TObjectPtr<UNiagaraSystem> TargetMarkEffect;

	/** Seconds after the cast before the mark appears, to line it up with the hit in the montage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (ClampMin = "0", EditCondition = "!bTargetSelf"))
	float TargetMarkDelay = 0.f;

	/** Mark size as a share of the target's height (0.2 = 20%). Sent to the effect as User.Size, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (ClampMin = "0", EditCondition = "!bTargetSelf"))
	float TargetMarkSizeRatio = 0.2f;

	/** Gap in cm between the top of the target's head and the bottom of the mark. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects", meta = (EditCondition = "!bTargetSelf"))
	float TargetMarkHeadGap = 25.f;

	/**
	 * The visuals come from effect notifies in the hero's montage for this ability,
	 * so don't draw the placeholder debug shapes when Cast/Impact Effect are empty.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Effects")
	bool bEffectsInMontage = false;

	/** See UAbility::ChooseBotAim. */
	virtual bool ChooseBotAim(const FBotCast& Cast, FVector& OutAim) const override;

	/** Self-buffs: a ring around the hero, or the cloud it leaves. Otherwise the range and the enemy it will hit. */
	virtual FAbilityAimPreview GetAimPreview(const FVector& AimTarget) const override;

	/** How far from the aim point it looks for an enemy before falling back to the nearest one in range. */
	static constexpr float AimSnapRadius = 300.f;

protected:
	virtual bool Activate(const FVector& AimTarget) override;

private:
	/** The hit itself, HitDelay after the cast: damage, status, mark and impact effect on Target, or the buff on yourself (Target = the hero). */
	void Land(TWeakObjectPtr<AMobaCharacter> Target);

	/** The enemy a cast at AimTarget would hit, or null. Used by the cast and the preview, so they always agree. */
	AMobaCharacter* FindTarget(const FVector& AimTarget) const;

	/** How far (between centres) an enemy can be and still get hit. */
	float GetReach() const;
};
