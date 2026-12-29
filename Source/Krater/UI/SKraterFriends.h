#pragma once

#include "SKraterScreen.h"
#include "KraterParty.h"

/**
 * The friends' screen, over the game: who is online, whom to invite, and the way to close the dig again or to leave the one of a friend. It asks UKraterParty
 * and changes nothing itself.
 * Implements docs/superpowers/specs/2026-12-25-coop-design.md, "Steam".
 */
class SKraterFriends : public SKraterScreen
{
public:
	SLATE_BEGIN_ARGS(SKraterFriends) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AKraterDigger* InDigger, UKraterParty* InParty);

	virtual void Open() override;
	virtual void Tick(const FGeometry& Geometry, const double Now, const float DeltaSeconds) override;
	virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override;
	virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override;
	virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	void ShowRows();
	TSharedRef<SWidget> MakeRow(const FKraterPal& Friend);
	TSharedRef<SWidget> MakeEnd();
	void PressEnd();
	/** What the player has to know before anything else on this screen. */
	FText Describe() const;
	/** In the dig of somebody else, where only its host invites and closes. */
	bool IsGuest() const;
	bool IsHere(const FKraterPal& Friend) const;
	int32 CountPlayers() const;
	/** Whether this button is the plate now: the mouse goes before the keys. */
	bool IsPicked(const TWeakPtr<SWidget>& Button) const;

	TWeakObjectPtr<UKraterParty> Party;
	TSharedPtr<class SScrollBox> Rows;
	/** The button of everybody who is listed, by their account. */
	TMap<FString, TSharedPtr<SWidget>> Buttons;
	TSharedPtr<SWidget> End;
	/** Who is listed now, or unset before the first answer. */
	TOptional<TArray<FKraterPal>> Shown;
	double AskedAt = 0;
	/** The button at the end waits for a second press. */
	bool bAsking = false;
};
