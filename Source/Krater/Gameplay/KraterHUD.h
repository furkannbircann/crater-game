#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KraterHUD.generated.h"

class AKraterDigger;
class AKraterGameState;
enum class EKraterShop : uint8;
struct FKraterGauges;
struct FKraterKeyLine;

/** Finds out what the gauges show, and what the keys do where the player stands. Puts the shops on their tablets, and the gauges and the other screens over the view. */
UCLASS()
class AKraterHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	static bool IsGameplayView(const AKraterDigger& Digger, const APlayerController& Player);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Shows how fast the game runs, or stops showing it. */
	void SwitchPace() { bPace = !bPace; }

	/** Draws all the screens that lie over the view at once, behind the loading screen, or puts them away again. */
	void Rehearse(bool bOn);

private:
	TSharedPtr<class SKraterGauges> Gauges;
	/** Tells that the story is over. */
	TSharedPtr<class SKraterEnding> Ending;
	void ShowEnding(AKraterDigger& Digger, bool bPlaying);
	/** The gauges' pictures of the ground. */
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Core;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Grain;
	void Fill(FKraterGauges& Now, const AKraterDigger& Digger);

	/** Whether the pace is shown. Milliseconds a frame of the game, the drawing and the graphics card, evened out, and the longest frame of the last second. */
	bool bPace = false;
	float Paces[3] = {}, Longest = 0;
	double LongestAt = 0;
	void FillPace(FKraterGauges& Now);

	/** The step of the first ones that the card shows, and when that came. */
	int32 Guided = 0;
	double GuidedAt = 0;
	/** Fills in the card with the next of the first steps. Not when the crew knows its way. */
	void Guide(FKraterGauges& Now, const AKraterDigger& Digger, const AKraterGameState& Crew);

	/** Counts up to the crew's money, so a sale can be watched. */
	double ShownMoney = 0;

	/** What is on the tablet of each shop, the friends, and the cheats when there are any. */
	TMap<EKraterShop, TSharedPtr<class SKraterScreen>> Screens;
	/** Whether the gear shop's screen has the mirrors. */
	bool bMirrorsSold = false;
	/** The screen that the mouse and the keys belong to now. */
	EKraterShop Open{};
	/** Hears the word that opens the cheats. */
	TSharedPtr<class IInputProcessor> Word;
	/** What the number keys take: the tool, the scanner, the lamps and the machines that wait. */
	static void FillBelt(FKraterGauges& Now, const AKraterDigger& Digger, const AKraterGameState& Crew);
	/** How much of a friend's ground has come from the host's game, or nothing when there is nothing to wait for. */
	TOptional<float> GetComing() const;
	void ShowScreens(AKraterDigger* Digger);
	/** Puts a screen over the view, where it shows while the player is at it. */
	void Cover(EKraterShop Place, const TSharedRef<class SKraterScreen>& Screen);
	void AddCheats(AKraterDigger* Digger);
	/** What to do next, and whether it can be done now. */
	FKraterKeyLine Goal(const AKraterGameState& Crew, bool& bOutReady) const;
	/** What there is to do with the core of the world, which goes before that, or nothing. */
	TOptional<FKraterKeyLine> GoalOfCore(const AKraterDigger& Digger, const AKraterGameState& Crew) const;
	/** What the keys do where the player stands and looks. */
	TArray<FKraterKeyLine> Ask(const AKraterDigger& Digger, const AKraterGameState& Crew) const;
	/** What the E key does in the camp, for the place that is looked at, and what fills up meanwhile. Empty away from all of them. */
	TArray<FKraterKeyLine> AskHere(const AKraterDigger& Digger) const;
};
