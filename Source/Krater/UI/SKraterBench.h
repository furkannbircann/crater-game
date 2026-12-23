#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AKraterDigger;
class AKraterGameState;

/**
 * The workbench screen: one row for each upgrade, with what it gives now, what the next level gives and its price.
 * Reads the crew's levels as it is drawn and asks the player's character to buy; it changes nothing itself.
 */
class SKraterBench : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKraterBench) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AKraterDigger* InDigger);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override { return FNavigationReply::Stop(); }

private:
	TSharedRef<SWidget> MakeRow(int32 Kind);
	const AKraterGameState* Crew() const;
	int32 LevelOf(int32 Kind) const;
	bool CanBuy(int32 Kind) const;
	/** What a level gives, in words. */
	FText Describe(int32 Kind, int32 Level) const;

	TWeakObjectPtr<AKraterDigger> Digger;
	TSharedPtr<SWidget> First;
	/** A closing key went down on this screen. It closes as the key comes up, so the game does not see the same press. */
	bool bClosing = false;
};
