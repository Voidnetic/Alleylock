#pragma once

#include "CoreMinimal.h"
#include "Shop/ShopItem.h"
#include "UI/NeonPainter.h"
#include "ShopMenu.generated.h"

class AMobaPlayerController;
class UTexture2D;

/** An icon on its way from the shop into a loadout slot. */
USTRUCT(BlueprintType)
struct FShopFlight
{
	GENERATED_BODY()

	/** Index in the item list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	int32 Item = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	int32 Slot = 0;

	/** Seconds since it took off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	float Age = 0.f;
};

/** What the mouse can point at in the shop. */
UENUM(BlueprintType)
enum class EShopButton : uint8
{
	None,
	/** Buy, equip or unequip. */
	Use,
	Sell
};

/** Everything one picture of the shop depends on. */
USTRUCT(BlueprintType)
struct FShopMenuView
{
	GENERATED_BODY()

	/** 0 = closed, 1 = open. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	float Openness = 1.f;

	/** Seconds since it opened (the cards come in one after another). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	float Age = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	TArray<FShopItem> Items;

	/** The loadout; an empty slot has no Id. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	TArray<FShopItem> Slots;

	/** Ids of the items that are owned but not equipped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	TArray<FName> Stored;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	int32 Gold = 0;

	/** Gold for selling the selected item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	int32 SellPrice = 0;

	/** Selected item, and seconds since it was chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	int32 Selected = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	float SelectedAge = 10.f;

	/** Item under the mouse, or -1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	int32 Hovered = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	EShopButton HoveredButton = EShopButton::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	TArray<FShopFlight> Flights;

	/** What the last action said. MessageAge in seconds, negative = nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	FString Message;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	float MessageAge = -1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	bool bMessageGood = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop Menu")
	bool bGamepad = false;
};

/**
 * The item shop: a button prompt while the hero stands at their own final tower, and behind it the shop with
 * its 25 items (one row per rarity), the details of the chosen one, and the player's loadout below it.
 * The game keeps running while it is open.
 *
 * Keys: arrows choose, Enter / Space buys, equips or unequips, Backspace sells, 1-5 jump to a loadout slot, B or
 * Escape closes. Mouse: click an item or a slot, double-click or the button to buy, equip or unequip.
 * Gamepad: D-pad, A, X sells, B or View closes.
 *
 * The HUD calls Update() every frame. What may be bought is decided by the game mode; this only asks the
 * player controller. Draw() depends only on the FShopMenuView it is given, so Tools/Shop/preview.py can make
 * pictures of it.
 *
 * OOP: INHERITANCE. The glow, line and text drawing comes from UNeonPainter.
 */
UCLASS(EditInlineNew)
class ALLEYLOCK_API UShopMenu : public UNeonPainter
{
	GENERATED_BODY()

public:
	UShopMenu();

	/** Reads the keys and mouse, then draws the prompt or the shop. Mouse is null for a player without one. HudTop: where the bars at the bottom begin. */
	void Update(UCanvas* Canvas, AMobaPlayerController* PC, const FVector2D* Mouse, float HudTop);

	UFUNCTION(BlueprintCallable, Category = "Shop Menu")
	void Draw(UCanvas* Canvas, const FShopMenuView& View);

	/** The button prompt. Shown: 0 = away, 1 = there. */
	UFUNCTION(BlueprintCallable, Category = "Shop Menu")
	void DrawPrompt(UCanvas* Canvas, float Shown, float Time, float HudTop, bool bGamepad);

	/** One per rarity. The icons use the same colours (Tools/Shop/make_icons.js). */
	UPROPERTY(EditAnywhere, Category = "Shop Menu")
	TArray<FLinearColor> RarityColours;

	/** How dark the game gets behind the shop (0 = not at all, 1 = black). */
	UPROPERTY(EditAnywhere, Category = "Shop Menu", meta = (ClampMin = "0", ClampMax = "1"))
	float Darkness = 0.6f;

	/** Seconds to open or close. */
	UPROPERTY(EditAnywhere, Category = "Shop Menu", meta = (ClampMin = "0.01"))
	float FadeTime = 0.2f;

	/** Seconds a new item takes to fly into its slot. */
	UPROPERTY(EditAnywhere, Category = "Shop Menu", meta = (ClampMin = "0.05"))
	float FlightTime = 0.45f;

	UPROPERTY(EditAnywhere, Category = "Shop Menu")
	FLinearColor GoldColour = FLinearColor(1.f, 0.72f, 0.2f);

	UPROPERTY(EditAnywhere, Category = "Shop Menu")
	FLinearColor BuffColour = FLinearColor(0.25f, 0.95f, 0.45f);

	UPROPERTY(EditAnywhere, Category = "Shop Menu")
	FLinearColor DownsideColour = FLinearColor(1.f, 0.22f, 0.25f);

	UPROPERTY(EditAnywhere, Category = "Shop Menu")
	TObjectPtr<UTexture2D> GoldIcon;

private:
	static constexpr int32 Columns = 5;
	static constexpr int32 MaxRows = 5;
	static constexpr int32 MaxLoadout = 5;

	/** Where everything is on a screen of this size; drawing and the mouse both use it. */
	struct FLayout
	{
		/** Size compared with a 1080p screen. */
		float S = 1.f;
		FBox2D Shop;
		FBox2D Cards[Columns * MaxRows];
		FBox2D Details;
		FBox2D UseButton;
		FBox2D SellButton;
		FBox2D Loadout;
		FBox2D Slots[MaxLoadout];
	};
	static FLayout MakeLayout(const FVector2D& Screen, float Rise);

	void HandleKeys(AMobaPlayerController* PC, const FShopMenuView& View);
	void HandleMouse(AMobaPlayerController* PC, FShopMenuView& View, const FVector2D& Mouse, const FLayout& Layout);

	/** Fills in what the player owns, has and chose. */
	void ReadGame(const AMobaPlayerController& PC, FShopMenuView& View) const;

	FLinearColor GetColour(const FShopItem& Item) const;
	void DrawPanel(const FBox2D& Box, float S, float Alpha);
	void DrawCard(const FLayout& Layout, const FShopMenuView& View, int32 Index, float Alpha);
	void DrawDetails(const FLayout& Layout, const FShopMenuView& View, float Alpha);
	void DrawButton(const FBox2D& Box, float S, const FString& Text, const FString& Key, const FLinearColor& Colour, bool bEnabled, bool bHovered, float Alpha);
	void DrawLoadout(const FLayout& Layout, const FShopMenuView& View, float Alpha);

	/** A number with the gold coin in front of it, centred. */
	void DrawPrice(const FString& Text, const FVector2D& Centre, int32 FontSize, const FLinearColor& Colour);

	/** Text split into lines no wider than Width. */
	TArray<FString> Wrap(const FString& Text, int32 FontSize, float Width) const;

	/** The largest size up to FontSize at which Text fits into Width. */
	int32 FitText(const FString& Text, int32 FontSize, float Width) const;

	/** What was on screen last frame; the closing shop keeps showing it. */
	UPROPERTY(Transient)
	FShopMenuView Shown;

	float PromptShown = 0.f;
	float LastTime = -1.f;
	bool bWasOpen = false;

	/** Gold on screen; counts toward the real amount. */
	float ShownGold = 0.f;

	/** For double clicks: the item clicked last, and when. */
	int32 LastClicked = INDEX_NONE;
	float LastClickTime = -10.f;
};
