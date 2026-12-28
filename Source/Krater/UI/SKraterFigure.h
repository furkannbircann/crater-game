#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/** The things that are drawn on the shops' screens and on the tool belt. */
namespace EKraterFigure
{
	enum Type : int32 { Shovel, Drill, Cutter, Bag, Jet, Furnace, Hoist, Belt, Shaker, Bore, Mole, Tank, Scanner, Lamp, Pump, Charger, Gate, Nest, Catcher, Laser, Bridge, Mirror, Crystal, Count };
}

/** A line of a figure. */
struct FKraterFigureLine
{
	/** In the second colour: what moves, cuts or burns. */
	bool bBright;
	/** In a square of 100, down from its upper left corner. */
	TArray<FVector2f> Points;

	FLinearColor GetInk() const { return FLinearColor::FromSRGBColor(FColor::FromHex(bBright ? TEXT("ff9a3d") : TEXT("e4efe6"))); }
};

/** A thing drawn in thin lines, as on a workshop plan. */
class SKraterFigure : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKraterFigure) : _Figure(0), _Thick(2) {}
		/** An EKraterFigure. */
		SLATE_ATTRIBUTE(int32, Figure)
		SLATE_ARGUMENT(float, Thick)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(32, 32); }

	/** The lines of an EKraterFigure. */
	static TConstArrayView<FKraterFigureLine> GetStrokes(int32 Figure);
	/** The figure of the crew's digging tool at this level. */
	static int32 OfTool(int32 Level);

private:
	TAttribute<int32> Figure;
	float Thick = 2;
};
