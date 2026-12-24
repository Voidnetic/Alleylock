#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SfxBank.generated.h"

class USoundAttenuation;
class USoundBase;

/**
 * Every moment in the game that makes a sound. Code only ever names the moment; which file plays, how loud
 * and how often is in the bank asset (USfxBank). Saved by name, so new ones can go anywhere in the list.
 */
UENUM(BlueprintType)
enum class ESfx : uint8
{
	None,

	// Menus
	UiHover, UiClick, UiBack, UiOpen, UiToggle, UiSlider, UiWarning, UiRefused,
	ShopBuy, ShopSell, SkillUp, AbilityReady,

	// Title, hero select, popups, start and end of the match
	TitleNeon, TitleThunder, TitleEnter, HeroSelectOpen, HeroLockIn, LogoSlam, CountdownTick, CountdownFight,
	WaveSpawn, LevelUp, GoldGain, HeroSlain, PlayerDeath, TowerFallen, TowerLost, Victory, Defeat,

	// Basic attacks
	SwingBlade, SwingHeavy, SwingMagic, HitBlade, HitHeavy, HitMagic, HitStone,

	// Fighter
	LungeDash, LungeHit, CleaveWindup, CleaveHit, BattleCry, DecimateVanish, DecimateSlash, DecimateFinish,

	// Assassin
	ShadowDash, ShadowHit, VenomFlip, VenomHit, SmokeBurst, HellrendCharge, HellrendErupt, HellrendBurn,

	// Mage
	ArcBoltCharge, ArcBoltLaunch, ArcBoltHit, StaticCharge, StaticHit, Blink, StormCharge, StormBolt, StormGrand,

	// Tank
	SlamWindup, SlamHit, RockBurst, IronSkin, GrappleLaunch, GrappleHit, QuakeWindup, QuakeSlam, QuakeRing,

	// Any unit
	ShieldHit, ShieldBreak, Stunned, HeroDeath, Respawn, Heal,
	MinionShot, MinionHit, MinionDeath, BigMinionDeath,

	// Towers and cores
	TowerShot, TowerDestroyed, CoreDestroyed
};

/** Where a sound can be heard. */
UENUM(BlueprintType)
enum class ESfxReach : uint8
{
	/** Everywhere at full level, also while the game is paused: menus, popups, the end of the match. */
	Screen,
	/** Around the spot where it happens. */
	Near,
	/** Carries across much of the lane: ultimates, towers, hero deaths. */
	Far
};

/** One moment's sound and how it is played. */
USTRUCT(BlueprintType)
struct FSfxEntry
{
	GENERATED_BODY()

	/** One of these is picked each time, never the same one twice in a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx")
	TArray<TObjectPtr<USoundBase>> Sounds;

	/** 0 = silent, 1 = as loud as the file. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx", meta = (ClampMin = "0", ClampMax = "2"))
	float Volume = 0.5f;

	/** Each play is up to this much higher or lower (0.05 = 5%) and a little quieter, so repeats don't sound mechanical. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx", meta = (ClampMin = "0", ClampMax = "0.5"))
	float Variation = 0.f;

	/** Asked for again within this many seconds: skipped. Also stops the two HUDs of a split screen playing it twice. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx", meta = (ClampMin = "0"))
	float MinGap = 0.f;

	/** At most this many at once; another one replaces the furthest or oldest. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx", meta = (ClampMin = "0"))
	int32 MaxVoices = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx")
	ESfxReach Reach = ESfxReach::Near;

	/** The music drops to this share of its volume while the sound plays (1 = the music doesn't care). For big moments only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx", meta = (ClampMin = "0", ClampMax = "1"))
	float MusicLevel = 1.f;

	/** Seconds until the music comes back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx", meta = (ClampMin = "0"))
	float MusicHold = 0.f;
};

/**
 * The list of all sound effects: Content/Audio/SFX/DA_SfxBank. Open it in the editor to swap a sound or change
 * its volume; no code or Blueprint has to be touched.
 *
 * The asset is filled by Tools/Sfx/import_sounds.py, which overwrites changes made by hand (see README).
 *
 * OOP: ABSTRACTION. The game says what happened (ESfx::TowerShot); this asset decides what that sounds like.
 */
UCLASS(BlueprintType)
class ALLEYLOCK_API USfxBank : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx")
	TMap<ESfx, FSfxEntry> Entries;

	/** How sounds with Reach = Near fade with distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx")
	TObjectPtr<USoundAttenuation> NearAttenuation;

	/** The same for Reach = Far. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sfx")
	TObjectPtr<USoundAttenuation> FarAttenuation;
};
