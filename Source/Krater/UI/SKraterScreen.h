#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SCompoundWidget.h"

class AKraterDigger;
class AKraterGameState;

/** A button without the engine's blue line round it: a plate or a light shows where the keys are. */
class SPlainButton : public SButton
{
public:
	virtual const FSlateBrush* GetFocusBrush() const override { return FCoreStyle::Get().GetBrush("NoBrush"); }
};

/** A screen that has the mouse and the keys until E, Escape or the right button of a gamepad closes it. It gives all of them one look. */
class SKraterScreen : public SCompoundWidget
{
public:
	/** Starts a new visit. The screen itself is there all the time. */
	virtual void Open();

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;

protected:
	// An open page and its line in the list are one sheet: they share this colour
	static constexpr const TCHAR* Dark = TEXT("1b1218"), * Sheet = TEXT("33232c"), * Raised = TEXT("463039"), * Held = TEXT("6a4443");
	static constexpr const TCHAR* Bright = TEXT("fff1dc"), * Dim = TEXT("cdb7a4"), * Orange = TEXT("ff8a2b"), * Off = TEXT("5a4148"), * Gold = TEXT("ffb43d");
	static FLinearColor Colour(const TCHAR* Hex);
	static const FSlateBrush* White();
	static FSlateFontInfo Letters(int32 Size, bool bBold);
	/** Chalk and letters on enamel. */
	static FSlateColor Cream(float Alpha = 1);
	/** What stands on a cast plate. */
	static FSlateColor Engraved();
	/** Lets something shrink that is too wide for its place. */
	static TSharedRef<SWidget> Fitted(const TSharedRef<SWidget>& Of);
	static FText Amount(double Number);
	/** How far something that changed at this time has faded in. It starts empty for a few frames, in which the anti-aliasing forgets the old letters: or they shine through the new ones. */
	static FLinearColor FadeIn(double Since);
	/** The colour of a button that can be pressed: lighter while it has the keys or the mouse, and orange for a moment after this time. */
	static FSlateColor Lit(const TWeakPtr<SWidget>& Button, double UsedAt);

	/** What all screens have around them: their name, the crew's money, and in the last line what the player was just told, or else what the keys do. */
	TSharedRef<SWidget> Frame(const FText& Name, const TSharedRef<SWidget>& Body, const FText& Keys) const;
	const AKraterGameState* Crew() const;

	TWeakObjectPtr<AKraterDigger> Digger;
	/** When money last came or went here, in Slate's seconds. */
	double PaidAt = -1;
	/** A closing key went down on this screen. It closes as the key comes up, so the game does not see the same press. */
	bool bClosing = false;

private:
	/** When the player came to it, in the world's seconds. */
	double CameAt = 0;
};
