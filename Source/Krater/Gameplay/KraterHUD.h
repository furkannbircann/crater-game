#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KraterHUD.generated.h"

enum class EKraterShop : uint8;

/** Money, depth, what to do next, the bag, what E does here, and the last thing the player was told. Puts the shops on their tablets, and the other screens over the view. */
UCLASS()
class AKraterHUD : public AHUD
{
	GENERATED_BODY()

public:
	AKraterHUD();
	virtual void DrawHUD() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Shows how fast the game runs, or stops showing it. */
	void SwitchPace() { bPace = !bPace; }

private:
	/** Has the Turkish letters. */
	UPROPERTY()
	TObjectPtr<UFont> Font;

	/** Whether the pace is shown. Milliseconds a frame of the game, the drawing and the graphics card, evened out, and the longest frame of the last second. */
	bool bPace = false;
	float Paces[3] = {}, Longest = 0;
	double LongestAt = 0;
	void ShowPace();

	/** Counts up to the crew's money, so a sale can be watched. */
	double ShownMoney = 0;

	/** What is on the tablet of each shop, the friends, and the cheats when there are any. */
	TMap<EKraterShop, TSharedPtr<class SKraterScreen>> Screens;
	/** The screen that the mouse and the keys belong to now. */
	EKraterShop Open{};
	/** Hears the word that opens the cheats. */
	TSharedPtr<class IInputProcessor> Word;
	/** Shows what the number keys take: the tool, the scanner, the lamps and the machines that wait. In the middle at the bottom, but not before a place across the view. Says where it ends. */
	float ShowBelt(const class AKraterDigger& Digger, const class AKraterGameState& Crew, float From, float Scale);
	/** Covers the view of a friend whose ground is still on its way from the host's game. False when there is nothing to wait for. */
	bool ShowWaiting();
	void ShowScreens(class AKraterDigger* Digger);
	/** Puts a screen over the view, where it shows while the player is at it. */
	void Cover(EKraterShop Place, const TSharedRef<class SKraterScreen>& Screen);
	void AddCheats(class AKraterDigger* Digger);
	/** What to do next, and whether it can be done now. */
	FString Goal(const class AKraterGameState& Crew, bool& bOutReady) const;
	/** What the E key does at the furnace and the stations, all that is in reach in one line. Empty when none is. */
	FString AskHere(const class AKraterDigger& Digger) const;

	void Write(const FString& Text, float X, float Y, int32 Size, const FLinearColor& Color, bool bCentre, bool bPanel = false);
};
