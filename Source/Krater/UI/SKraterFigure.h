#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/** The things that are drawn on the shops' screens. */
namespace EKraterFigure
{
	enum Type : int32 { Shovel, Drill, Cutter, Bag, Jet, Furnace, Hoist, Belt, Shaker, Bore, Mole, Tank, Count };
}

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

private:
	TAttribute<int32> Figure;
	float Thick = 2;
};
