#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AKraterDigger;
class AKraterGameState;
enum class EKraterShop : uint8;

/**
 * What the tablet of the workbench or of the machine seller shows: a list of the things on sale, and beside it all that can be bought
 * for the chosen one. Reads the crew's levels as it is drawn and asks the player's character to buy; it changes nothing itself.
 */
class SKraterShop : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKraterShop) {}
	SLATE_END_ARGS()

	/** Shows what this shop has on sale. */
	void Construct(const FArguments& Args, AKraterDigger* InDigger, EKraterShop Shop);
	/** Starts a new visit. The screen itself stays on its tablet between visits. */
	void Open();

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override;

private:
	/** A line about what an offer gives. It is left out while Now is empty. */
	struct FFact
	{
		FText Name;
		TFunction<FText()> Now;
		TFunction<FText()> Next = [] { return FText::GetEmpty(); };
	};
	/** One thing that can be paid for. All but the facts' names and the number of pips is read anew each time it is drawn. */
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
		TArray<FOffer> Offers;
		TSharedPtr<SWidget> Button;
		TArray<TSharedPtr<SWidget>> Cards;
	};

	FThing Upgrade(int32 Kind, const FText& Name, const FText& Does, TFunction<int32()> Figure) const;
	FThing Machine(int32 Machine, int32 Kind, const FText& Name, const FText& Does, int32 Figure) const;
	FOffer LevelOffer(int32 Kind) const;
	TSharedRef<SWidget> MakeButton(int32 Index);
	TSharedRef<SWidget> MakePage(FThing& Thing);
	TSharedRef<SWidget> MakeCard(const FOffer& Offer);
	/** Opens a thing's page. */
	void Choose(int32 Index);
	/** The first card on the open page, or the one this many away from the card that has the keys. */
	TSharedPtr<SWidget> FindCard(int32 Away) const;
	/** What a level gives, by name. */
	static TArray<TPair<FText, FText>> Describe(int32 Kind, int32 Level);
	const AKraterGameState* Crew() const;
	bool CanPay(const TOptional<double>& Price) const;

	TWeakObjectPtr<AKraterDigger> Digger;
	TArray<FThing> Things;
	int32 Chosen = 0;
	/** When a page was last opened and when something was last bought, in Slate's seconds. */
	double ChosenAt = -1;
	double BoughtAt = -1;
	/** A closing key went down on this screen. It closes as the key comes up, so the game does not see the same press. */
	bool bClosing = false;
	/** When the player came to it, in the world's seconds. */
	double CameAt = 0;
};
