#pragma once

#include "CoreMinimal.h"
#include "KraterLoad.h"
#include "KraterLook.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

/** What the gauges show. The HUD fills it in for every frame. */
struct FKraterGauges
{
	/** Metres under the crater floor, and the deepest that anybody of the crew has been. */
	float Depth = 0, Deepest = 0;
	FString Layer, Clock;
	/** On the moon: its layers from the ground down, each with how many metres down it ends. Empty in the pit. */
	TArray<TPair<int32, float>> Shells;
	struct FFriend { FString Name; float Depth; };
	TArray<FFriend> Friends;
	/** The names over the friends' heads, whatever stands before them: where, as shares of the view, and how many metres away. */
	struct FName { FString Name; FVector2f At; float Metres; };
	TArray<FName> Names;

	FString Money;
	/** What to do next, and whether that can be done now, or asks for it. */
	TArray<FKraterKeyLine> Goal;
	bool bGoalCalls = false;
	/** The card that helps a new crew: which of so many steps it is, what to do, and how. It is there while Step is over 0; one more than Steps says that all are done. Fresh goes from 1 to 0 after a new step has come. */
	struct FGuide { int32 Step = 0, Steps = 0; FString Title, Line; float Fresh = 0; };
	FGuide Guide;
	/** The key of the friends' screen, or nothing. */
	TArray<FKraterKeyLine> Crew;

	FKraterLoad Bag;
	double BagCap = 1;
	/** How full the tank is, the share that the way home takes, and how full the head lamp's battery is. */
	float Fuel = 1, Home = 0, Charge = 1;
	bool bLampOn = true;
	/** Whether the tank and the battery ask for more. */
	bool bFuelCalls = false, bChargeCalls = false;
	/** Something about where the player stands, over the kilos. */
	FString Spot;

	/** What a number key takes: an EKraterFigure or INDEX_NONE, and how many there are, or INDEX_NONE where that says nothing. Shut goes from 1 to 0 while it gets ready, with the seconds that are left. */
	struct FPocket { int32 Figure = INDEX_NONE; int32 Count = INDEX_NONE; bool bInHand = false; float Shut = 0; int32 Seconds = 0; };
	/** The last one has no key: it is there only with something in it that is kept for later. */
	FPocket Pockets[5];
	/** The level of the crew's digging tool, for every one looks different. */
	int32 Tool = 1;

	TArray<FKraterKeyLine> Prompt;
	FString Notice;
	int32 NoticeCrystal = INDEX_NONE;
	bool bNoticeBad = false;
	/** How dark it is before the eyes, from 0 to 1. */
	float Dark = 0;
	/** How fast the game runs, or nothing. */
	TArray<TPair<FString, FString>> Pace;
	/** How much of a friend's ground has come, while the player waits for it. It covers all else. */
	TOptional<float> Coming;
	/** Whether the player is in the game, and not at a screen. */
	bool bPlaying = false;
	TOptional<FVector2D> DanceCursor;
	/** How big all of this is drawn: 1 is as it was made. */
	float Scale = 1;
};

/**
 * The game's gauges, on enamelled plates out of the workshop: a ruler for the depth, the pack, and the belt, where what is in the hand comes off the drawing as the thing itself.
 */
class SKraterGauges : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKraterGauges) {}
		/** The core all the way down, from the pit's own paint. */
		SLATE_ARGUMENT(UTexture2D*, Core)
		/** The grain of the ground in the pack. */
		SLATE_ARGUMENT(UTexture2D*, Grain)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	FKraterGauges Now;

	/** The layers in a bag from the bottom up, each as a share of what the bag holds. Crystals count to the ground they came with. */
	static TArray<TPair<int32, float>> Stack(const FKraterLoad& Bag, double Cap);
	/** The name of the picture of a thing in the hand: of an EKraterFigure, with the level of the digging tool. Nothing for what never comes into the hand. */
	static FName GetHeld(int32 Figure, int32 Tool);
	/** The two pictures. Whoever asks for them keeps them. */
	static UTexture2D* PaintCore();
	static UTexture2D* PaintGrain();

private:
	void PaintDepth(FKraterPen& Pen) const;
	void PaintLayers(FKraterPen& Pen, float Zero, float Unit, float Down) const;
	void PaintPack(FKraterPen& Pen, float Tall) const;
	void PaintBelt(FKraterPen& Pen, const FVector2f& Size) const;
	void PaintRight(FKraterPen& Pen, float Wide) const;
	void PaintNames(FKraterPen& Pen, const FVector2f& Size) const;
	void PaintGuide(FKraterPen& Pen, float Wide) const;

	FSlateBrush Core, Grain;
};
