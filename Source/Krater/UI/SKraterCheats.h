#pragma once

#include "SKraterScreen.h"
#include "KraterGameState.h"

class UKraterCheats;

/**
 * The cheat screen, over the game: what stays on until it is turned off, what works once, and jumps into the layers. It asks the player's cheats and
 * changes nothing itself. The HUD makes one only for a player who has cheats, so there is none in a shipping build.
 * Implements design/game-brief.md, Features: "Hile ekranı".
 */
class SKraterCheats : public SKraterScreen
{
public:
	SLATE_BEGIN_ARGS(SKraterCheats) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AKraterDigger* InDigger, UKraterCheats* InCheats);

	virtual void Open() override;
	virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override;
	virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override;

private:
	/** The cheats from the first one up to this one, under each other. */
	TSharedRef<SWidget> MakeColumn(const FText& Name, int32 First, int32 End);
	TSharedRef<SWidget> MakeButton(int32 Cheat);
	void Press(int32 Cheat);
	static FText GetName(int32 Cheat);
	/** The line under the name: what it does, with the numbers of now. */
	FText Describe(int32 Cheat) const;
	bool IsOn(int32 Cheat) const;

	TWeakObjectPtr<UKraterCheats> Cheats;
	/** By EKraterCheat, like the times at which they were last used, in Slate's seconds. */
	TSharedPtr<SWidget> Buttons[EKraterCheat::Count];
	double UsedAt[EKraterCheat::Count] = {};
	/** The one that was pressed last, and the one that waits for a second press. */
	int32 Chosen = 0;
	int32 Asking = INDEX_NONE;
	/** When the dig was left that GoBack brings back. */
	TOptional<FDateTime> Aside;
};
