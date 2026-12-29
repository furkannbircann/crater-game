#pragma once

#include "CoreMinimal.h"
#include "SKraterScreen.h"

class SButton;
enum class EKraterShop : uint8;

/**
 * What the tablet of the workbench, of the machine seller or of the gear shop shows: a list of the things on sale, and beside it all that can be bought
 * for the chosen one, on enamel between rusty strips. What is chosen is a cast plate, what waits is drawn in chalk. Reads the crew's levels as it is drawn and asks the player's character to buy; it changes nothing itself.
 */
class SKraterShop : public SKraterScreen
{
public:
	SLATE_BEGIN_ARGS(SKraterShop) {}
	SLATE_END_ARGS()

	/** Shows what this shop has on sale. */
	void Construct(const FArguments& Args, AKraterDigger* InDigger, EKraterShop Shop);

	/** The big picture of an EKraterFigure. The digging tool has one for each of its levels. */
	static FName GetPicture(int32 Figure, int32 Tool);

	virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override;
	virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override;

private:
	/** A line about what an offer gives. It is left out while Now is empty. */
	struct FFact
	{
		FText Name;
		TFunction<FText()> Now;
		TFunction<FText()> Next = [] { return FText::GetEmpty(); };
	};
	/** One thing that can be paid for. All but the facts' names is read anew each time it is drawn. */
	struct FOffer
	{
		TFunction<FText()> Name;
		TFunction<int32()> Have;
		int32 Top = 1;
		TArray<FFact> Facts;
		TFunction<TOptional<double>()> Price;
		/** What stands in place of the price when there is none. */
		TFunction<FText()> NoPrice;
		TFunction<bool()> Buy;
		/** Leaves the offer out while it answers false. */
		TFunction<bool()> OnSale = [] { return true; };
	};
	/** A line of the list, and the page it opens. */
	struct FThing
	{
		FText Name;
		FText Does;
		TFunction<int32()> Figure;
		TFunction<FText()> State;
		TFunction<bool()> IsLocked = [] { return false; };
		TArray<FOffer> Offers;
		TSharedPtr<SWidget> Button;
		TArray<TSharedPtr<SWidget>> Cards;
	};

	FThing Upgrade(int32 Kind, const FText& Name, const FText& Does, TFunction<int32()> Figure) const;
	FThing Machine(int32 Machine, int32 Kind, const FText& Name, const FText& Does, int32 Figure) const;
	FThing Gear(int32 Gear, const FText& Name, const FText& Does, int32 Figure) const;
	FOffer LevelOffer(int32 Kind) const;
	TSharedRef<SWidget> MakeButton(int32 Index);
	TSharedRef<SWidget> MakePage(FThing& Thing);
	TSharedRef<SWidget> MakeCard(const FOffer& Offer);
	/** Whether an offer is the one that a press would buy: the one under the mouse, or else the one with the keys. */
	bool IsPicked(const TWeakPtr<SButton>& Card) const;
	/** Opens a thing's page. */
	void Choose(int32 Index);
	/** The first card on the open page, or the one this many away from the card that has the keys. */
	TSharedPtr<SWidget> FindCard(int32 Away) const;
	/** What a level gives, by name. */
	TArray<TPair<FText, FText>> Describe(int32 Kind, int32 Level) const;
	bool CanPay(const TOptional<double>& Price) const;

	TArray<FThing> Things;
	int32 Chosen = 0;
	/** When a page was last opened, in Slate's seconds. */
	double ChosenAt = -1;
};
