#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AKraterDigger;
class AKraterGameState;
enum class EKraterShop : uint8;

/**
 * What the tablet of the workbench or of the machine seller shows: a row for each thing on sale, with what there is now, what the
 * next step brings and its price. Reads the crew's levels as it is drawn and asks the player's character to buy; it
 * changes nothing itself.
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
	virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override { return FNavigationReply::Stop(); }

private:
	/** One thing on sale. Everything but the name and the number of pips is read anew each time it is drawn. */
	struct FRow
	{
		FText Name;
		int32 Top = 1;
		TFunction<int32()> Have;
		TFunction<FText()> Now;
		TFunction<FText()> Next;
		TFunction<TOptional<double>()> Price;
		TFunction<bool()> Buy;
		/** Leaves the row out while it answers false. */
		TFunction<bool()> OnSale = [] { return true; };
	};

	FRow UpgradeRow(int32 Kind, const FText& Name) const;
	FRow MachineRow(int32 Machine, const FText& Name, const FText& Does) const;
	TSharedRef<SWidget> MakeRow(const FRow& Row);
	const AKraterGameState* Crew() const;
	bool CanPay(const TOptional<double>& Price) const;
	/** What a level gives, in words. */
	static FText Describe(int32 Kind, int32 Level);

	TWeakObjectPtr<AKraterDigger> Digger;
	TSharedPtr<SWidget> First;
	/** A closing key went down on this screen. It closes as the key comes up, so the game does not see the same press. */
	bool bClosing = false;
	/** When the player came to it, in the world's seconds. */
	double CameAt = 0;
};
